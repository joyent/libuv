ACLOCAL_AMFLAGS = -I ../m4

lib_LTLIBRARIES = libuv.la
libuv_la_CPPFLAGS = @UV_CPPFLAGS@ $(CFLAGS)
libuv_la_LDFLAGS = -version-info @LIBUVABI@ $(LDFLAGS)
libuv_la_SOURCES = fs-poll.c uv-common.c cares.c

###############################################################################
#gracefully handle dependencies that will appended below.
###############################################################################
libuv_la_DEPENDENCY =
libuv_la_LIBADD =

###############################################################################
# Some platforms have all the dependencies provided.  Configure should have
# determined this for us.  If the platform does not provide what we need, use
# the internally provided sources to fill the gaps. Note the resulting library
# may or may not be re-distributable due to licensing restrictions.  I am not 
# a lawyer, just making you ``the end user/packager`` aware.
###############################################################################

C99_FLAGS = -D_GNU_SOURCE
if SunOS
C99_FLAGS += -D_XOPEN_SOURCE=600 -D__EXTENSIONS__ -D_REENTRANT
endif

if USING_GCC
C99_FLAGS += --std=c99
else
if SunOS
C99_FLAGS += -xc99=all -xCC -fast
endif
endif

if NEEDARES
noinst_LTLIBRARIES = libcares.la
#libuv needs a reference to the c-ares headers as well
libuv_la_CPPFLAGS += @ARES_CONFIG@ $(C99_FLAGS)
libcares_la_CPPFLAGS = @ARES_CONFIG@ -I../include
libcares_la_SOURCES = ares/ares__close_sockets.c \
                      ares/ares__get_hostent.c \
                      ares/ares__read_line.c \
                      ares/ares__timeval.c \
                      ares/ares_cancel.c \
                      ares/ares_data.c \
                      ares/ares_destroy.c \
                      ares/ares_expand_name.c \
                      ares/ares_expand_string.c \
                      ares/ares_fds.c \
                      ares/ares_free_hostent.c \
                      ares/ares_free_string.c \
                      ares/ares_gethostbyaddr.c \
                      ares/ares_gethostbyname.c \
                      ares/ares_getnameinfo.c \
                      ares/ares_getopt.c \
                      ares/ares_getsock.c \
                      ares/ares_init.c \
                      ares/ares_library_init.c \
                      ares/ares_llist.c \
                      ares/ares_mkquery.c \
                      ares/ares_nowarn.c \
                      ares/ares_options.c \
                      ares/ares_parse_a_reply.c \
                      ares/ares_parse_aaaa_reply.c \
                      ares/ares_parse_mx_reply.c \
                      ares/ares_parse_naptr_reply.c \
                      ares/ares_parse_ns_reply.c \
                      ares/ares_parse_ptr_reply.c \
                      ares/ares_parse_soa_reply.c \
                      ares/ares_parse_srv_reply.c \
                      ares/ares_parse_txt_reply.c \
                      ares/ares_process.c \
                      ares/ares_query.c \
                      ares/ares_search.c \
                      ares/ares_send.c \
                      ares/ares_strcasecmp.c \
                      ares/ares_strdup.c \
                      ares/ares_strerror.c \
                      ares/ares_timeout.c \
                      ares/ares_version.c \
                      ares/ares_writev.c \
                      ares/bitncmp.c \
                      ares/inet_net_pton.c \
                      ares/inet_ntop.c
libuv_la_DEPENDENCY += libcares.la
libuv_la_LIBADD += libcares.la
else
libuv_la_LDFLAGS += -lcares
endif

if NEEDEIO
noinst_LTLIBRARIES = libeio.la
libeio_la_SOURCES = unix/eio/eio.c
libeio_la_CPPFLAGS = -DEIO_STACKSIZE=@EIO_STACK_SIZE@ -I../include/uv-private -Iunix/eio
libeio_la_CPPFLAGS += -DEIO_CONFIG_H=\"@EIO_CONFIG@\" $(C99_FLAGS)
libuv_la_DEPENDENCY += libeio.la
libuv_la_LIBADD += libeio.la
else
libuv_la_LDFLAGS += -leio
endif

if NEEDEV
noinst_LTLIBRARIES = libev.la
libev_la_SOURCES = unix/ev/ev.c
libev_la_CPPFLAGS = -Iunix/ev -I../include/uv-private
libev_la_CPPFLAGS += -DEV_CONFIG_H=\"@EV_CONFIG@\" $(C99_FLAGS)
libuv_la_DEPENDENCY += libev.la
libuv_la_LIBADD += libev.la
else
libuv_la_LDFLAGS += -lev
endif

###############################################################################
# How to build the platform dependant shared and static library.
###############################################################################
if UNIXLIKE
libuv_la_DEPENDENCY += libunix.la
libuv_la_LIBADD += unix/libunix.la
else
libuv_la_DEPENDENCY += libwin.la
libuv_la_LIBADD += win/libwin.la
endif
