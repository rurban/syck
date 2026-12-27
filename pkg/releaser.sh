#!/bin/bash
# pkg/releaser.sh - update the Fedora and Debian packages of syck after a release
#
# SYNOPSIS
#   pkg/releaser.sh [options] [VERSION]
#   pkg/releaser.sh -h|--help
#
# VERSION defaults to the AC_INIT version of configure.ac. The GitHub release
# VERSION and its tag must exist, unless -n is given.
#
# OPTIONS
#   -n, --no-publish  build and test only: no copr, koji, GitHub or mentors
#                     uploads
#   --mock            also build the SRPM in mock, fedora-rawhide-x86_64
#   --koji            also do koji scratch builds for rawhide and the newest fNN
#   --mentors         sign the Debian source with debsign and dput it to
#                     mentors.debian.net
#   --fedora-only     skip the Debian part
#   --debian-only     skip the Fedora part
#   -h, --help        this text
#
# WHAT IT DOES
#   Fedora, in pkg/fedora:
#     1. bumps syck.spec to VERSION-1 with rpmdev-bumpspec when the spec has
#        an older version, and sets yts_commit to the tests/yaml-test-suite
#        submodule commit
#     2. downloads the sources with spectool, and runs %prep: it stops when a
#        patch does not apply anymore, because it is upstream now
#     3. builds the SRPM; with --mock also the RPMs in mock
#     4. unless -n: koji scratch builds (--koji), a copr build in rurban/syck,
#        and uploads syck.spec and the SRPM to the GitHub release VERSION
#   Debian, in a debian:sid container:
#     1. bumps pkg/debian/changelog to VERSION+ds-1 with dch when it is older
#     2. repacks the tag archive to syck_VERSION+ds.orig.tar.xz with
#        mk-origtargz (Files-Excluded of debian/copyright), and adds the
#        yaml-test-suite as orig-yts component
#     3. builds the source and binary packages, runs lintian and autopkgtest
#     4. copies the results and logs to pkg/debian-out/ (not in git), and
#        stops on lintian errors or test failures
#     5. with --mentors and without -n: debsign and dput mentors
#
# RELEASING THE NEXT VERSION
#   1. Release upstream as usual: bump AC_INIT in configure.ac, RELEASE and
#      ChangeLog, commit, tag VERSION and push. The Github CI release job
#      creates the GitHub release with syck-VERSION.tar.gz.
#   2. Drop the package patches which are upstream now:
#        pkg/fedora:  Patch0 syck-0.71-export-symbols.patch, Source4 (the lua
#                     README), and the php config.m4 and python setup.py
#                     seds in %prep, when they are fixed upstream
#        pkg/debian:  the same patches in debian/patches/ and series
#      Check with
#        pkg/releaser.sh -n
#      which bumps both changelogs and builds and tests everything, without
#      publishing. Fix and repeat until it passes.
#   3. Review and commit the bumped pkg/fedora/syck.spec and
#      pkg/debian/changelog (edit the "Update to"/"New upstream release"
#      entries if needed). With new or removed library symbols update
#      pkg/debian/libsyck1.symbols from the dpkg-gensymbols diff in
#      pkg/debian-out/build.log.
#   4. Publish:
#        pkg/releaser.sh --koji --mentors
#      Fedora: the copr build, koji scratch builds and the GitHub uploads.
#      Once the package is in Fedora, import the SRPM with
#        fedpkg clone syck && cd syck && fedpkg import ../syck-*.src.rpm
#        fedpkg push && fedpkg build   (and for each fNN branch)
#      Debian: the source is on mentors.debian.net; ask the sponsor to
#      upload it (ITP #1159355 for the first upload).
#   5. Commit and push pkg/.
#
# REQUIREMENTS
#   Runs on Fedora only, and stops elsewhere. It needs git, curl, rpmbuild,
#   spectool, rpmdev-bumpspec (rpmdevtools), copr-cli, gh, koji with a
#   kerberos ticket (fkinit) for --koji, sudo podman for the Debian
#   container, and debsign and dput (devscripts, dput) with a mentors
#   entry in ~/.dput.cf for --mentors.
set -euo pipefail

die() { echo "releaser: $*" >&2; exit 1; }
log() { echo "==> $*"; }

publish=1 mock=0 koji=0 mentors=0 do_fedora=1 do_debian=1 version=
while [ $# -gt 0 ]; do
    case $1 in
        -n|--no-publish) publish=0 ;;
        --mock) mock=1 ;;
        --koji) koji=1 ;;
        --mentors) mentors=1 ;;
        --fedora-only) do_debian=0 ;;
        --debian-only) do_fedora=0 ;;
        -h|--help) sed -n '2,/^set -e/{/^set -e/d;s/^# \{0,1\}//;p}' "$0"; exit 0 ;;
        -*) die "unknown option $1" ;;
        *) version=$1 ;;
    esac
    shift
done

[ -r /etc/os-release ] && . /etc/os-release
[ "${ID:-}" = fedora ] || die "this script runs on Fedora only (found ${ID:-unknown})"

top=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)
cd "$top"
[ -n "$version" ] || version=$(sed -n 's/^AC_INIT(\[syck\],\[\([^]]*\)\].*/\1/p' configure.ac)
[ -n "$version" ] || die "no version in configure.ac"
packager="Reini Urban <reini.urban@gmail.com>"
repo=rurban/syck

need() { for t; do command -v "$t" >/dev/null || die "$t not found"; done; }
need git curl
[ $publish = 1 ] && need gh
gh release view "$version" --repo $repo >/dev/null 2>&1 || [ $publish = 0 ] ||
    die "no GitHub release $version"

# the yaml-test-suite submodule commit, the test data of both packages
yts=$(git ls-tree HEAD tests/yaml-test-suite | awk '{print $3}')
[ -n "$yts" ] || die "no tests/yaml-test-suite submodule"

fedora() {
    need rpmbuild spectool rpmdev-bumpspec copr-cli
    local d=pkg/fedora spec=pkg/fedora/syck.spec cur
    cur=$(rpmspec -q --srpm --qf '%{version}' $spec)
    if [ "$cur" != "$version" ]; then
        log "fedora: $cur -> $version"
        rpmdev-bumpspec -n "$version" -u "$packager" -c "Update to $version" $spec
        sed -i 's/^Release:\( *\)[0-9]*%{?dist}/Release:\11%{?dist}/' $spec
    fi
    sed -i "s/^%global yts_commit .*/%global yts_commit $yts/" $spec
    (cd $d && spectool -g -C . syck.spec >/dev/null)
    # fail early when a patch is applied upstream now
    rpmbuild -bp --nodeps --define "_sourcedir $top/$d" \
        --define "_builddir $(mktemp -d)" $spec >/dev/null ||
        die "fedora: %prep fails, drop the patches applied upstream in $spec"
    rm -f $d/syck-*.src.rpm
    rpmbuild -bs --define "_sourcedir $top/$d" --define "_srcrpmdir $top/$d" $spec
    local srpm
    srpm=$(ls $d/syck-"$version"-*.src.rpm)
    if [ $mock = 1 ]; then
        log "fedora: mock"
        sudo mock -r fedora-rawhide-x86_64 --resultdir="$top/$d/fedora-rawhide-x86_64" "$srpm"
    fi
    [ $publish = 1 ] || { log "fedora: built $srpm, not published"; return; }
    if [ $koji = 1 ]; then
        need koji
        local f
        f=$(koji list-targets --quiet | awk '{print $1}' | grep -E '^f[0-9]+$' | sort -V | tail -1)
        log "fedora: koji scratch builds rawhide $f"
        for t in rawhide $f; do koji build --scratch --nowait $t "$srpm"; done
    fi
    log "fedora: copr $repo"
    copr-cli build --nowait syck "$srpm"
    log "fedora: GitHub release $version"
    gh release upload "$version" $spec "$srpm" --repo $repo --clobber
}

debian() {
    need podman
    local out=$top/pkg/debian-out cur work
    cur=$(sed -n '1s/^syck (\([^)]*\)).*/\1/p' pkg/debian/changelog)
    mkdir -p "$out"
    rm -f "$out"/syck_* "$out"/*.deb "$out"/*.log
    work=$(mktemp -d)
    cp -r pkg/debian "$work/debian"
    curl -sfL -o "$work/syck-$version.tar.gz" \
        "https://github.com/$repo/archive/refs/tags/$version.tar.gz"
    curl -sfL -o "$work/yts.tar.gz" \
        "https://github.com/yaml/yaml-test-suite/archive/$yts.tar.gz"
    cat > "$work/build.sh" <<EOF
set -euo pipefail
apt-get update -qq
DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends \
  build-essential devscripts equivs lintian autopkgtest >/dev/null
cd /work
if [ "$cur" != "$version+ds-1" ] && ! dpkg --compare-versions "$cur" gt "$version+ds-1"; then
  DEBFULLNAME="Reini Urban" DEBEMAIL=reini.urban@gmail.com \
    dch -c debian/changelog -v "$version+ds-1" -D unstable "New upstream release."
fi
mk-origtargz --package syck --version "$version" --repack-suffix +ds --compression xz \
  --copyright-file debian/copyright -C . syck-$version.tar.gz
cp yts.tar.gz syck_$version+ds.orig-yts.tar.gz
mkdir src && tar xf syck_$version+ds.orig.tar.xz -C src --strip-components=1
mkdir src/yts && tar xzf yts.tar.gz -C src/yts --strip-components=1
cp -r debian src/debian
cd src
mk-build-deps -i -r -t "apt-get -y -qq --no-install-recommends" debian/control >/dev/null
dpkg-buildpackage -us -uc -j\$(nproc)
cd ..
lintian -EviIL +pedantic --profile debian syck_*.changes | tee lintian.log
autopkgtest syck_*.changes -- null | tee autopkgtest.log
EOF
    log "debian: build $version+ds-1 in debian:sid"
    sudo podman run --rm -v "$work:/work:Z" docker.io/library/debian:sid \
        bash /work/build.sh 2>&1 | tee "$out/build.log"
    sudo chown -R "$(id -u):$(id -g)" "$work"
    cp "$work/src/debian/changelog" pkg/debian/changelog
    cp "$work"/syck_* "$work"/*.deb "$work"/*.log "$out"/
    rm -rf "$work"
    grep -qE '^E:' "$out/lintian.log" && die "debian: lintian errors, see $out/lintian.log"
    grep -qE 'FAIL' "$out/autopkgtest.log" && die "debian: autopkgtest failed, see $out/autopkgtest.log"
    if [ $mentors = 1 ] && [ $publish = 1 ]; then
        need debsign dput
        log "debian: sign and upload to mentors"
        debsign "$out"/syck_*_source.changes 2>/dev/null || debsign "$out"/syck_*.changes
        dput mentors "$out"/syck_*.changes
    fi
    log "debian: results in $out"
}

[ $do_fedora = 1 ] && fedora
[ $do_debian = 1 ] && debian
log "done: $version"
