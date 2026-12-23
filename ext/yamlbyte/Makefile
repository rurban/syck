.PHONEY: all test check
LIBTOOL = ../../libtool
INCDIR = ../../lib
LIBDIR = ../../lib
# as with the libsyck build, e.g. for a sanitizer
CC = gcc
CFLAGS =

all: ybext
ybext: ybext.c $(LIBDIR)/libsyck.la
	$(LIBTOOL) --mode=compile $(CC) $(CFLAGS) -c -fPIC -DTEST_YBEXT -I$(INCDIR) ybext.c -o ybext.lo
	$(LIBTOOL) --mode=link $(CC) $(CFLAGS) ybext.lo $(LIBDIR)/libsyck.la -o ybext
test check: ybext $(LIBDIR)/libsyck.la
	$(LIBTOOL) --mode=execute ./ybext > ybext.trs
	cmp ybext.exp ybext.trs
clean:
	-rm -rf .libs
	-rm -f ybext.lo ybext.o ybext ybext.trs
