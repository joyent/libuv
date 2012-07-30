ACLOCAL_AMFLAGS = -I m4
EXTRA_DIST = src m4 test LICENSE README.md AUTHORS

#run the following make files
SUBDIRS = src/unix src/win src test .

#handle pkg config setup here, this will take care of
#some of the system compatibility issues we may have.
pkgconfigdir = $(libdir)/pkgconfig
pkgconfig_DATA = libuv.pc

#handle header installation
uvincludedir = $(includedir)/libuv
uvinclude_HEADERS = include/uv.h
privateincludedir = $(uvincludedir)/uv-private
privateinclude_HEADERS = include/uv-private/ngx-queue.h
if Cygwin
E = .exe
privateinclude_HEADERS += include/uv-private/uv-win.h include/uv-private/tree.h
else #UNIX private headers
privateinclude_HEADERS += include/uv-private/uv-unix.h
if NEEDEV
privateinclude_HEADERS += include/uv-private/ev.h
endif
if NEEDEIO
privateinclude_HEADERS += include/uv-private/eio.h
endif
endif

#we can't count on a working version of cares.
#we also can't count on someone wanting to install
#a version of cares that doesn't work with libuv.
#so we will install the ares headers we know work
#into our include dir, fortunately pkg-config will
#ease the burdon of this decision.  this decision
#was made to appease system packagers and keep
#developers relatively happy.
if NEEDARES
compatdir = $(uvincludedir)/compat
compat_HEADERS = include/ares.h include/ares_version.h
endif

check: all
	@test/runtest$(E)

bench: all
	@test/runbenchmark$(E)
