ACLOCAL_AMFLAGS = -I m4
EXTRA_DIST = src m4 test LICENSE README.md AUTHORS
SUBDIRS = src/unix src/win test .

pkgconfigdir = $(libdir)/pkgconfig
pkgconfig_DATA = libuv.pc

if Cygwin
E = .exe
endif

check: all
	@test/runtest$(E)

bench: all
	@test/runbenchmark$(E)
