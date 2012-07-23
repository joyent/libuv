if UNIXLIKE
ACLOCAL_AMFLAGS = -I ../../m4

include_HEADERS = ../../include/uv.h
privateincludedir = $(includedir)/uv-private
privateinclude_HEADERS = ../../include/uv-private/uv-unix.h

lib_LTLIBRARIES = libuv.la
libuv_la_CPPFLAGS = @UV_CPPFLAGS@ $(CFLAGS) -D_LARGEFILE_SOURCE -D_FILE_OFFSET_BITS=64
libuv_la_LDFLAGS = -version-info @LIBUVABI@ @LINKFLAGS@ $(LDFLAGS)
libuv_la_SOURCES = ../fs-poll.c ../uv-common.c ../cares.c \
                   async.c core.c dl.c error.c fs.c loop.c \
                   loop-watcher.c pipe.c poll.c process.c \
                   stream.c tcp.c thread.c timer.c tty.c \
                   udp.c uv-eio.c

###############################################################################
# How to build the platform dependant shared and static library.
###############################################################################

#<platform sources=True>
if Linux
libuv_la_SOURCES += linux/linux-core.c \
                    linux/inotify.c \
                    linux/syscalls.c
endif
if Darwin
libuv_la_SOURCES += darwin.c kqueue.c
endif
if SunOS
libuv_la_SOURCES += sunos.c
endif
if FreeBSD
libuv_la_SOURCES += freebsd.c kqueue.c
endif
if NetBSD
libuv_la_SOURCES += netbsd.c kqueue.c
endif
if OpenBSD
libuv_la_SOURCES += openbsd.c kqueue.c
endif
#</platform>

###############################################################################
# Some platforms have all the dependencies provided.  Configure should have
# determined this for us.  If the platform does not provide what we need, use
# the internally provided sources to fill the gaps. Note the resulting library
# may or may not be re-distributable due to licensing restrictions.  I am not 
# a lawyer, just making you ``the end user/packager`` aware.
###############################################################################

#<extra sources=True>
if NEEDARES
libuv_la_CPPFLAGS += @ARES_CONFIG@
libuv_la_SOURCES += ../ares/ares__close_sockets.c \
                    ../ares/ares__get_hostent.c \
                    ../ares/ares__read_line.c \
                    ../ares/ares__timeval.c \
                    ../ares/ares_cancel.c \
                    ../ares/ares_data.c \
                    ../ares/ares_destroy.c \
                    ../ares/ares_expand_name.c \
                    ../ares/ares_expand_string.c \
                    ../ares/ares_fds.c \
                    ../ares/ares_free_hostent.c \
                    ../ares/ares_free_string.c \
                    ../ares/ares_gethostbyaddr.c \
                    ../ares/ares_gethostbyname.c \
                    ../ares/ares_getnameinfo.c \
                    ../ares/ares_getopt.c \
                    ../ares/ares_getsock.c \
                    ../ares/ares_init.c \
                    ../ares/ares_library_init.c \
                    ../ares/ares_llist.c \
                    ../ares/ares_mkquery.c \
                    ../ares/ares_nowarn.c \
                    ../ares/ares_options.c \
                    ../ares/ares_parse_a_reply.c \
                    ../ares/ares_parse_aaaa_reply.c \
                    ../ares/ares_parse_mx_reply.c \
                    ../ares/ares_parse_naptr_reply.c \
                    ../ares/ares_parse_ns_reply.c \
                    ../ares/ares_parse_ptr_reply.c \
                    ../ares/ares_parse_soa_reply.c \
                    ../ares/ares_parse_srv_reply.c \
                    ../ares/ares_parse_txt_reply.c \
                    ../ares/ares_process.c \
                    ../ares/ares_query.c \
                    ../ares/ares_search.c \
                    ../ares/ares_send.c \
                    ../ares/ares_strcasecmp.c \
                    ../ares/ares_strdup.c \
                    ../ares/ares_strerror.c \
                    ../ares/ares_timeout.c \
                    ../ares/ares_version.c \
                    ../ares/ares_writev.c \
                    ../ares/bitncmp.c \
                    ../ares/inet_net_pton.c \
                    ../ares/inet_ntop.c
else
libuv_la_LDFLAGS += -lcares
endif
if NEEDEIO
libuv_la_SOURCES += eio/eio.c
libuv_la_CPPFLAGS += -DEIO_STACKSIZE=262144
libuv_la_CPPFLAGS += -DEIO_CONFIG_H=\"@EIO_CONFIG@\"
else
libuv_la_LDFLAGS += -leio
endif
if NEEDEV
libuv_la_CPPFLAGS += -Iev -DEV_CONFIG_H=\"@EV_CONFIG@\"
libuv_la_SOURCES += ev/ev.c
else
libuv_la_LDFLAGS += -levent
endif
#</extra>
endif #/UNIXLIKE
