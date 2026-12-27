%global yts_commit 6ad3d2c62885d82fc349026c136ef560838fdf3d
%global ini_name  40-syck.ini
# Fedora builds no php for i686
%ifarch %{ix86}
%bcond php 0
%else
%bcond php 1
%endif

Name:           syck
Version:        0.71
Release:        4%{?dist}
Summary:        YAML 1.0, 1.1 and 1.2 parser and emitter library

# The source is dual MIT or D&R ("Death and Repudiation"); MIT is chosen.
# yaml-test-suite (Source1) is only used by %%check.
License:        MIT
URL:            https://github.com/rurban/syck
Source0:        %{url}/releases/download/%{version}/%{name}-%{version}.tar.gz
Source1:        https://github.com/yaml/yaml-test-suite/archive/%{yts_commit}/yaml-test-suite-%{yts_commit}.tar.gz
# the release tarball has no ext/; take the php, python and lua extensions
# from the tag
Source2:        %{url}/archive/refs/tags/%{version}.tar.gz#/%{name}-%{version}-ext.tar.gz
# the lua test framework, not in Fedora; only used by %%check (BSD-2-Clause)
Source3:        https://raw.githubusercontent.com/bluebird75/luaunit/LUAUNIT_V3_4/luaunit.lua
# upstream ext/lua/README.md, added after 0.71
Source4:        syck-lua-README.md
# export syck_str_read and syck_set_debug from the -fvisibility=hidden libsyck.so
Patch0:         syck-0.71-export-symbols.patch

# configure requires bison, even though the generated gram.c is shipped
BuildRequires:  bison
BuildRequires:  gcc
BuildRequires:  make
BuildRequires:  lua
BuildRequires:  lua-devel
BuildRequires:  lua-rpm-macros
%if %{with php}
BuildRequires:  php-devel
%endif
BuildRequires:  python3-devel

%description
Syck is a YAML 1.0, 1.1 and 1.2 parser and emitter written in C, for
scripting language bindings. It parses YAML 1.2 by default and passes
the YAML test suite; a YAML 1.0 or 1.1 version directive selects the
older specs.
It loads a YAML document into a C structure which can be easily
translated into a scripting language's native data types.

This package contains the C library libsyck.

%package        devel
Summary:        Development files for %{name}
Requires:       %{name}%{?_isa} = %{version}-%{release}

%description    devel
The %{name}-devel package contains the header files and the shared
library link for developing applications that use libsyck.

%if %{with php}
%package     -n php-syck
Summary:        YAML loader and dumper for PHP with libsyck
# ext/php is under the PHP license 3.01
License:        PHP-3.01
Requires:       %{name}%{?_isa} = %{version}-%{release}
Requires:       php(zend-abi) = %{php_zend_api}
Requires:       php(api) = %{php_core_api}

%description -n php-syck
The syck PHP extension loads YAML into PHP arrays and dumps PHP data as
YAML: syck_load() and syck_dump().
%endif

%package     -n python3-syck
Summary:        YAML loader and dumper for Python with libsyck
Requires:       %{name}%{?_isa} = %{version}-%{release}

%description -n python3-syck
The syck Python module loads YAML into Python objects and dumps them as
YAML: syck.load(), syck.load_documents() and syck.dump().

%package     -n lua-syck
Summary:        YAML loader and dumper for Lua with libsyck
Requires:       %{name}%{?_isa} = %{version}-%{release}
Requires:       lua(abi) = %{lua_version}

%description -n lua-syck
The syck Lua module loads YAML into Lua tables and dumps them as YAML,
with the yaml.lua wrapper.

%prep
%autosetup -p1
# the yaml-test-suite data branch, a git submodule upstream
mkdir -p tests/yaml-test-suite
tar xzf %{SOURCE1} -C tests/yaml-test-suite --strip-components=1
tar xzf %{SOURCE2} --strip-components=1 \
    %{name}-%{version}/ext/php %{name}-%{version}/ext/python %{name}-%{version}/ext/lua
cp -p %{SOURCE4} ext/lua/README.md
# link against libsyck of this tree, without an rpath to it
sed -i '/runtime_library_dirs=/d' ext/python/setup.py
sed -i 's/PHP_ADD_LIBRARY_WITH_PATH(\$LIBNAME, \$SYCK_DIR\/lib, SYCK_SHARED_LIBADD)/PHP_ADD_LIBRARY($LIBNAME, 1, SYCK_SHARED_LIBADD)/' \
  ext/php/config.m4
grep -q 'PHP_ADD_LIBRARY(\$LIBNAME, 1' ext/php/config.m4

%generate_buildrequires
cd ext/python
%pyproject_buildrequires

%build
# the generated gram.c, token.c, implicit.c, bytecode.c are shipped, re2c is
# not needed. -Werror is upstream's development default.
%configure --disable-static --disable-werror
%make_build

%if %{with php}
pushd ext/php
phpize
CFLAGS="%{optflags} -I../../lib" LDFLAGS="%{build_ldflags} -L../../lib/.libs" \
  %configure --with-syck=. --with-php-config=%{_bindir}/php-config
%make_build
popd
%endif

pushd ext/python
%pyproject_wheel
popd

%make_build -C ext/lua \
  CFLAGS="%{optflags} -fPIC -I%{_includedir} -I../../lib" \
  LIBS="%{build_ldflags} -L../../lib/.libs -lsyck"

%install
%make_install
rm -f %{buildroot}%{_libdir}/libsyck.la
rm -rf %{buildroot}%{_docdir}/%{name}

%if %{with php}
make -C ext/php install INSTALL_ROOT=%{buildroot}
install -D -p -m 0644 /dev/stdin %{buildroot}%{php_inidir}/%{ini_name} <<'EOF'
; Enable the syck extension module
extension=syck.so
EOF
%endif

pushd ext/python
%pyproject_install
%pyproject_save_files syck
popd

install -D -p -m 0755 ext/lua/syck.so %{buildroot}%{lua_libdir}/syck.so
install -D -p -m 0644 ext/lua/yaml.lua %{buildroot}%{lua_pkgdir}/yaml.lua

%check
%make_build check

export LD_LIBRARY_PATH=%{buildroot}%{_libdir}
%if %{with php}
pushd ext/php
php -n -d extension=%{buildroot}%{php_extdir}/syck.so -m | grep -x syck
NO_INTERACTION=1 REPORT_EXIT_STATUS=1 \
  php -n run-tests.php -q -P \
  -d extension=%{buildroot}%{php_extdir}/syck.so tests
popd
%endif

pushd ext/python
PYTHONPATH=%{buildroot}%{python3_sitearch} %{python3} -m unittest discover -v -s tests
popd

pushd ext/lua
cp -p %{SOURCE3} .
LUA_CPATH="%{buildroot}%{lua_libdir}/?.so" \
  LUA_PATH="%{buildroot}%{lua_pkgdir}/?.lua;./?.lua" lua test.lua
popd

%files
%license COPYING
%doc README ChangeLog AUTHORS RELEASE TODO
%{_libdir}/libsyck.so.1{,.*}

%files devel
%doc README.EXT README.BYTECODE
%{_includedir}/syck.h
%{_includedir}/syck_st.h
%{_libdir}/libsyck.so

%if %{with php}
%files -n php-syck
%doc ext/php/CHANGELOG
%config(noreplace) %{php_inidir}/%{ini_name}
%{php_extdir}/syck.so
%endif

%files -n python3-syck -f %{pyproject_files}
%doc ext/python/README.md

%files -n lua-syck
%doc ext/lua/README.md
%{lua_libdir}/syck.so
%{lua_pkgdir}/yaml.lua

%changelog
* Sun Dec 27 2026 Reini Urban <reini.urban@gmail.com> - 0.71-4
- php-syck: License PHP-3.01, the license of ext/php

* Sun Dec 27 2026 Reini Urban <reini.urban@gmail.com> - 0.71-3
- Export syck_set_debug instead of syckdebug, upstream 76a457a: the
  syckdebug declaration broke -Werror builds

* Sun Dec 27 2026 Reini Urban <reini.urban@gmail.com> - 0.71-2
- Move README.EXT and README.BYTECODE to syck-devel
- Add the ext/lua README to lua-syck

* Sun Dec 27 2026 Reini Urban <reini.urban@gmail.com> - 0.71-1
- Initial package, with the php, python and lua extensions
