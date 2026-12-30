#
# I feel like saying, "The magic happens here!"  But it doesn't.
#
ACLOCAL_AMFLAGS = -I m4
SUBDIRS = lib tests

EXTRA_DIST = m4/ax_append_compile_flags.m4 \
	m4/ax_append_flag.m4 \
	m4/ax_check_compile_flag.m4 \
	m4/ax_gcc_func_attribute.m4 \
	m4/ax_require_defined.m4
dist_doc_DATA = README README.BYTECODE README.EXT ChangeLog TODO RELEASE AUTHORS

.PHONY: ext ext-test ext-clean fuzz check-release-deps check-release release

# The tools of the release, and of pkg/releaser.sh with --koji --mentors
RELEASE_TOOLS = git gpg gh curl rpmbuild rpmspec spectool rpmdev-bumpspec \
	rpmdev-vercmp copr-cli koji klist podman sudo debsign

check-release-deps:
	@fail=0; \
	for t in $(RELEASE_TOOLS); do \
	  command -v $$t >/dev/null || { echo "missing: $$t"; fail=1; }; \
	done; \
	. /etc/os-release 2>/dev/null; \
	test "$$ID" = fedora || { echo "pkg/releaser.sh runs on Fedora only"; fail=1; }; \
	gh auth status >/dev/null 2>&1 || { echo "gh: not logged in (gh auth login)"; fail=1; }; \
	klist -s 2>/dev/null || { echo "koji: no kerberos ticket (fkinit)"; fail=1; }; \
	grep -qs '^DEBSIGN_KEYID=' ~/.devscripts || { echo "debsign: no DEBSIGN_KEYID in ~/.devscripts"; fail=1; }; \
	key=`git config user.signingkey`; \
	gpg --list-secret-keys $$key >/dev/null 2>&1 || { echo "gpg: no secret key $$key to sign the tag"; fail=1; }; \
	test $$fail = 0

# A signed "Release VERSION" commit at HEAD, no uncommitted changes, no tag
# VERSION yet but at HEAD, distcheck and the package builds without publishing.
check-release: check-release-deps
	@set -e; cd $(srcdir); \
	test "`git log -1 --format=%s`" = "Release $(VERSION)" || \
	  { echo "HEAD is not the commit \"Release $(VERSION)\""; exit 1; }; \
	test "`git log -1 --format=%G?`" = G || \
	  { echo "the Release $(VERSION) commit has no good signature (git commit -S)"; exit 1; }; \
	git diff --quiet HEAD -- || { echo "uncommitted changes:"; git status --short -uno; exit 1; }; \
	head=`git rev-parse HEAD`; \
	tag=`git rev-parse -q --verify "refs/tags/$(VERSION)^{commit}" || :`; \
	test -z "$$tag" || test "$$tag" = "$$head" || \
	  { echo "tag $(VERSION) exists already, not at HEAD"; exit 1; }; \
	tag=`git ls-remote --tags origin "refs/tags/$(VERSION)" "refs/tags/$(VERSION)^{}" | sort -k2 | tail -n 1 | cut -f1`; \
	test -z "$$tag" || test "$$tag" = "$$head" || \
	  { echo "tag $(VERSION) exists on origin already, not at HEAD"; exit 1; }; \
	grep -q "^- version: $(VERSION)$$" ChangeLog || { echo "no $(VERSION) in ChangeLog"; exit 1; }; \
	grep -q "version: $(VERSION) }" RELEASE || { echo "no $(VERSION) in RELEASE"; exit 1; }; \
	grep -q "syck-$(VERSION)\.tar\.gz" RELEASE || { echo "no syck-$(VERSION).tar.gz in RELEASE"; exit 1; }; \
	grep -q "\[ version $(VERSION) \]" README || { echo "no $(VERSION) in README"; exit 1; }; \
	grep -q "SYCK_VERSION *\"$(VERSION)\"" lib/syck.h || { echo "no $(VERSION) in lib/syck.h"; exit 1; }; \
	grep -q "lua_pushliteral (L, \"$(VERSION)\")" ext/lua/syck.c || { echo "no $(VERSION) in ext/lua/syck.c"; exit 1; }; \
	grep -q "version=\"$(VERSION)\"" ext/python/setup.py || { echo "no $(VERSION) in ext/python/setup.py"; exit 1; }
	$(MAKE) $(AM_MAKEFLAGS) distcheck
	@echo "check-release: $(VERSION) ok. pkg/releaser.sh -n runs in make release, after the tag."

# Tag and push the release. The CI release job creates the GitHub release,
# then pkg/releaser.sh builds and tests the packages (-n), and publishes them.
release: check-release
	cd $(srcdir) && { git rev-parse -q --verify refs/tags/$(VERSION) >/dev/null || \
	  git tag -s $(VERSION) -m "syck $(VERSION)"; }
	cd $(srcdir) && git push --atomic origin HEAD:master refs/tags/$(VERSION)
	@echo "waiting for the GitHub release $(VERSION) of the CI release job"; \
	i=0; until gh release view $(VERSION) >/dev/null 2>&1; do \
	  i=`expr $$i + 1`; test $$i -le 60 || { echo "no GitHub release $(VERSION) after 30 min"; exit 1; }; \
	  sleep 30; \
	done
	cd $(srcdir) && pkg/releaser.sh -n $(VERSION)
	cd $(srcdir) && pkg/releaser.sh --koji --mentors $(VERSION)
	@echo "release: $(VERSION) done. Review and commit pkg/fedora/syck.spec, pkg/debian/changelog and push."

# fuzz the parser with AFL++. See tests/Makefile.am
fuzz:
	$(MAKE) -C tests fuzz
ext:
	$(MAKE) -C ext/ruby
	cd ext/php && phpize && ./configure --with-syck=$(prefix) && make
	$(MAKE) -C ext/yamlbyte
	$(MAKE) -C ext/lua
	cd ext/perl && perl Makefile.PL && make

ext-test:
	$(MAKE) -C ext/ruby test
	$(MAKE) -C ext/php test
	$(MAKE) -C ext/yamlbyte test
	$(MAKE) -C ext/lua test
	$(MAKE) -C ext/perl test

ext-clean:
	$(MAKE) -C ext/ruby clean
	$(MAKE) -C ext/php  clean
	$(MAKE) -C ext/yamlbyte  clean
	$(MAKE) -C ext/lua  clean
	-$(MAKE) -C ext/perl  clean;
	$(MAKE) -C ext/perl  clean;
