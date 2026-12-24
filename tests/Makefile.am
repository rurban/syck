AM_CPPFLAGS = -I$(top_srcdir)/lib
WARN_CFLAGS = @WARN_CFLAGS@
YTS_WFLAGS = @WNO_DISCARDED_QUALIFIERS@ -Wno-missing-field-initializers
YTS_FULL_WFLAGS = @WNO_FORMAT_TRUNCATION@ @WNO_SWITCH_ENUM@
AM_CFLAGS   = -I. $(WARN_CFLAGS)
AM_LDFLAGS  = -static
AM_LIBTOOLFLAGS = --tag=CC
LDADD = $(top_builddir)/lib/.libs/libsyck.la
CUSRC = CuTest.c CuTest.h

EXTRA_DIST = YTS-lib.h test-yts-full-asan fuzz-yaml.dict
TESTS = test-basic test-parse test-emit test-yts test-yts-full test-yts-perl
noinst_PROGRAMS = test-basic test-parse test-emit test-yts test-yts-full yts-stream test-yts-perl

test_basic_SOURCES = Basic.c $(CUSRC)
test_parse_SOURCES = Parse.c $(CUSRC)
test_emit_SOURCES = Emit.c $(CUSRC)
test_yts_SOURCES = YTS.c YTS-lib.c $(CUSRC)
test_yts_CFLAGS = $(AM_CFLAGS) $(YTS_WFLAGS)
test_yts_full_SOURCES = YTS-full.c YTS-lib.c $(CUSRC)
test_yts_full_CFLAGS = $(AM_CFLAGS) $(YTS_FULL_WFLAGS)
yts_stream_SOURCES = YTS-stream.c YTS-lib.c $(CUSRC)
test_yts_perl_SOURCES = YTS-perl.c YTS-lib.c $(CUSRC)
test_yts_perl_CFLAGS = $(AM_CFLAGS) $(YTS_WFLAGS)

# The fuzzing harness with the configured compiler, to reproduce crashes:
#   make -C tests fuzz-yaml && tests/fuzz-yaml tests/afl/out/default/crashes/id...
EXTRA_PROGRAMS = fuzz-yaml
fuzz_yaml_SOURCES = fuzz-yaml.c

# make fuzz                        fuzz the parser with AFL++, until ^C
# make fuzz FUZZ_FLAGS='-V 600'    for 10 minutes
# A 2nd run continues with the previous tests/afl/out.
AFL_CC = afl-cc
AFL_FUZZ = afl-fuzz
AFL_CFLAGS = -g -O2
FUZZ_FLAGS =
AFL_DIR = afl
AFL_ENV = AFL_SKIP_CPUFREQ=1 AFL_I_DONT_CARE_ABOUT_MISSING_CRASHES=1
AFL_LIBSRCS = \
	$(top_srcdir)/lib/handler.c \
	$(top_srcdir)/lib/node.c \
	$(top_srcdir)/lib/syck.c \
	$(top_srcdir)/lib/syck_st.c \
	$(top_srcdir)/lib/token.c \
	$(top_srcdir)/lib/implicit.c \
	$(top_srcdir)/lib/yaml2byte.c \
	$(top_srcdir)/lib/gram.c \
	$(top_srcdir)/lib/emitter.c \
	$(top_srcdir)/lib/bytecode.c

$(AFL_DIR)/fuzz-yaml: $(srcdir)/fuzz-yaml.c $(AFL_LIBSRCS) $(top_srcdir)/lib/syck.h
	$(MKDIR_P) $(AFL_DIR)
	AFL_USE_ASAN=1 AFL_USE_UBSAN=1 $(AFL_CC) $(DEFS) -I$(top_builddir) \
	  -I$(top_srcdir)/lib $(AFL_CFLAGS) -o $@ $(srcdir)/fuzz-yaml.c $(AFL_LIBSRCS)

$(AFL_DIR)/in: yaml-test-suite
	$(MKDIR_P) $@
	cd $(srcdir) && for f in `find yaml-test-suite -name in.yaml`; do \
	  cp $$f $(abs_builddir)/$@/`echo $$f | sed -e 's,^yaml-test-suite/,,' -e 's,/,-,g'`; \
	done

.PHONY: fuzz
fuzz: $(AFL_DIR)/fuzz-yaml $(AFL_DIR)/in
	in=$(AFL_DIR)/in; test -d $(AFL_DIR)/out/default/queue && in=-; \
	unset ASAN_OPTIONS UBSAN_OPTIONS; \
	$(AFL_ENV) $(AFL_FUZZ) -i $$in -o $(AFL_DIR)/out -x $(srcdir)/fuzz-yaml.dict \
	  $(FUZZ_FLAGS) -- $(AFL_DIR)/fuzz-yaml

test-yts-full$(EXTEXT): yaml-test-suite
yaml-test-suite:
	-git submodule update --init
