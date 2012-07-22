ACLOCAL_AMFLAGS = -I m4
EXTRA_DIST = src m4 test LICENSE README.md AUTHORS

CPPLAGS = @CPPFLAGS@

include_HEADERS = include/uv.h
privateincludedir = $(includedir)/uv-private
privateinclude_HEADERS = include/uv-private/uv-unix.h include/uv-private/uv-win.h

lib_LTLIBRARIES = libuv.la

#default sources
libuv_la_SOURCES = src/fs-poll.c src/uv-common.c src/cares.c

#<platform sources=True>
if Linux
libuv_la_SOURCES += src/unix/linux/linux-core.c \
                    src/unix/linux/inotify.c \
                    src/unix/linux/syscalls.c
endif
if Darwin
libuv_la_SOURCES += src/unix/darwin.c \
                    src/unix/kqueue.c
endif
if SunOS
libuv_la_SOURCES += src/unix/sunos.c
endif
if FreeBSD
libuv_la_SOURCES += src/unix/freebsd.c \
                    src/unix/kqueue.c
endif
if NetBSD
libuv_la_SOURCES += src/unix/netbsd.c \
                    src/unix/kqueue.c
endif
if OpenBSD
libuv_la_SOURCES += src/unix/openbsd.c \
                    src/unix/kqueue.c
endif
if CYGWIN
libuv_la_SOURCES += src/unix/cygwin.c
libuv_la_SOURCES += src/win/*.c
else #we are unix
libuv_la_SOURCES += src/unix/async.c src/unix/core.c src/unix/dl.c \
                    src/unix/error.c src/unix/fs.c src/unix/loop.c \
                    src/unix/loop-watcher.c src/unix/pipe.c src/unix/poll.c \
                    src/unix/process.c src/unix/stream.c src/unix/tcp.c \
                    src/unix/thread.c src/unix/timer.c src/unix/tty.c \
                    src/unix/udp.c
endif
#</platform>

#determine if we need to add internal shipped library resources
if NEEDARES
CPPFLAGS += @ARES_CONFIG@
# windows needs some extra sources for ares
if CYGWIN
libuv_la_SOURCES += src/ares/windows_port.c \
                    src/ares/ares_platform.c
endif
libuv_la_SOURCES += src/ares/ares__close_sockets.c \
                    src/ares/ares__get_hostent.c \
                    src/ares/ares__read_line.c \
                    src/ares/ares__timeval.c \
                    src/ares/ares_cancel.c \
                    src/ares/ares_data.c \
                    src/ares/ares_destroy.c \
                    src/ares/ares_expand_name.c \
                    src/ares/ares_expand_string.c \
                    src/ares/ares_fds.c \
                    src/ares/ares_free_hostent.c \
                    src/ares/ares_free_string.c \
                    src/ares/ares_gethostbyaddr.c \
                    src/ares/ares_gethostbyname.c \
                    src/ares/ares_getnameinfo.c \
                    src/ares/ares_getopt.c \
                    src/ares/ares_getsock.c \
                    src/ares/ares_init.c \
                    src/ares/ares_library_init.c \
                    src/ares/ares_llist.c \
                    src/ares/ares_mkquery.c \
                    src/ares/ares_nowarn.c \
                    src/ares/ares_options.c \
                    src/ares/ares_parse_a_reply.c \
                    src/ares/ares_parse_aaaa_reply.c \
                    src/ares/ares_parse_mx_reply.c \
                    src/ares/ares_parse_naptr_reply.c \
                    src/ares/ares_parse_ns_reply.c \
                    src/ares/ares_parse_ptr_reply.c \
                    src/ares/ares_parse_soa_reply.c \
                    src/ares/ares_parse_srv_reply.c \
                    src/ares/ares_parse_txt_reply.c \
                    src/ares/ares_process.c \
                    src/ares/ares_query.c \
                    src/ares/ares_search.c \
                    src/ares/ares_send.c \
                    src/ares/ares_strcasecmp.c \
                    src/ares/ares_strdup.c \
                    src/ares/ares_strerror.c \
                    src/ares/ares_timeout.c \
                    src/ares/ares_version.c \
                    src/ares/ares_writev.c \
                    src/ares/bitncmp.c \
                    src/ares/inet_net_pton.c \
                    src/ares/inet_ntop.c
else
LDFLAGS += -lcares
endif
if NEEDEIO
if CYGWIN
STACKSIZE=65536
else
STACKSIZE=262144
endif
libuv_la_SOURCES += src/unix/eio/eio.c
CPPFLAGS += -DEIO_STACKSIZE=$(STACKSIZE) -DEIO_CONFIG_H=\"@EIO_CONFIG@\"
else
LDFLAGS += -leio
endif
if NEEDEV
libuv_la_SOURCES += src/unix/ev/ev.c
else
LDFLAGS += -levent
endif

libuv_la_LDFLAGS = -version-info @LIBUVABI@ @LINKFLAGS@ $(LDFLAGS)
