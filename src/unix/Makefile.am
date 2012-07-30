if UNIXLIKE
ACLOCAL_AMFLAGS = -I ../../m4

noinst_LTLIBRARIES = libunix.la
libunix_la_CPPFLAGS = @UV_CPPFLAGS@ @PLATFORM_INCLUDES@ @PLATFORM_CPPFLAGS@
libunix_la_SOURCES = async.c core.c dl.c error.c fs.c loop.c \
                   loop-watcher.c pipe.c poll.c process.c \
                   stream.c tcp.c thread.c timer.c tty.c \
                   udp.c uv-eio.c
libunix_la_LDFLAGS = @LINKFLAGS@ $(LDFLAGS)

###############################################################################
# How to build the platform dependant shared and static library.
###############################################################################

#<platform sources=True>
if SunOS
libunix_la_SOURCES += sunos.c
endif
if Linux
libunix_la_SOURCES += linux/linux-core.c \
                      linux/inotify.c \
                      linux/syscalls.c
endif
if Darwin
libunix_la_SOURCES += darwin.c kqueue.c
endif
if FreeBSD
libunix_la_SOURCES += freebsd.c kqueue.c
endif
if NetBSD
libunix_la_SOURCES += netbsd.c kqueue.c
endif
if OpenBSD
libunix_la_SOURCES += openbsd.c kqueue.c
endif
#</platform>

endif #/UNIXLIKE
