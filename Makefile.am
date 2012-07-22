ACLOCAL_AMFLAGS = -I m4
EXTRA_DIST = src m4 test LICENSE README.md AUTHORS

include_HEADERS = include/uv.h
privateincludedir = $(includedir)/uv-private
privateinclude_HEADERS = include/uv-private/uv-unix.h include/uv-private/uv-win.h

lib_LTLIBRARIES = libuv.la
libuv_la_CPPFLAGS = @UV_CPPFLAGS@ $(CFLAGS)
libuv_la_SOURCES = src/fs-poll.c src/uv-common.c src/cares.c 
libuv_la_LDFLAGS = -version-info @LIBUVABI@ @LINKFLAGS@ $(LDFLAGS)

###############################################################################
# How to build the platform dependant shared and static library.
###############################################################################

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

#IF CYGWIN/Windows
if MSVC
libuv_la_SOURCES += src/unix/cygwin.c
libuv_la_SOURCES += src/win/async.c src/win/core.c src/win/dl.c \
                    src/win/error.c src/win/fs.c src/win/fs-event.c \
                    src/win/getaddrinfo.c src/win/handle.c src/win/loop-watcher.c \
                    src/win/pipe.c src/win/poll.c src/win/process.c \
                    src/win/process-stdio.c src/win/req.c src/win/stream.c \
                    src/win/tcp.c src/win/thread.c src/win/threadpool.c \
                    src/win/timer.c src/win/tty.c src/win/udp.c \
                    src/win/util.c src/win/winapi.c src/win/winsock.c
libuv_la_CPPFLAGS += --std=gnu89 -D_WIN32_WINNT=0x0600
else #UNIX-like OS
libuv_la_CPPFLAGS += -D_LARGEFILE_SOURCE -D_FILE_OFFSET_BITS=64
libuv_la_SOURCES += src/unix/async.c src/unix/core.c src/unix/dl.c \
                    src/unix/error.c src/unix/fs.c src/unix/loop.c \
                    src/unix/loop-watcher.c src/unix/pipe.c src/unix/poll.c \
                    src/unix/process.c src/unix/stream.c src/unix/tcp.c \
                    src/unix/thread.c src/unix/timer.c src/unix/tty.c \
                    src/unix/udp.c src/unix/uv-eio.c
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
# windows needs some extra sources for ares
if MSVC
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
libuv_la_LDFLAGS += -lcares
endif
if NEEDEIO
if MSVC
STACKSIZE=65536
else
STACKSIZE=262144
endif
libuv_la_SOURCES += src/unix/eio/eio.c
libuv_la_CPPFLAGS += -DEIO_STACKSIZE=$(STACKSIZE)
libuv_la_CPPFLAGS += -DEIO_CONFIG_H=\"@EIO_CONFIG@\"
else
libuv_la_LDFLAGS += -leio
endif
if NEEDEV
libuv_la_CPPFLAGS += -Isrc/unix/ev -DEV_CONFIG_H=\"@EV_CONFIG@\"
libuv_la_SOURCES += src/unix/ev/ev.c
else
libuv_la_LDFLAGS += -levent
endif
#</extra>

###############################################################################
# We do this the old fashioned way, because it is easier than using autotools.
###############################################################################
UVTESTS = test/blackhole-server.c \
          test/echo-server.c \
          test/test-async.c \
          test/test-callback-order.c \
          test/test-callback-stack.c \
          test/test-connection-fail.c \
          test/test-counters-init.c \
          test/test-cwd-and-chdir.c \
          test/test-delayed-accept.c \
          test/test-dlerror.c \
          test/test-error.c \
          test/test-fail-always.c \
          test/test-fs.c \
          test/test-fs-event.c \
          test/test-fs-poll.c \
          test/test-getaddrinfo.c \
          test/test-get-currentexe.c \
          test/test-gethostbyname.c \
          test/test-get-loadavg.c \
          test/test-get-memory.c \
          test/test-getsockname.c \
          test/test-hrtime.c \
          test/test-idle.c \
          test/test-ipc.c \
          test/test-ipc-send-recv.c \
          test/test-loop-handles.c \
          test/test-multiple-listen.c \
          test/test-mutexes.c \
          test/test-pass-always.c \
          test/test-ping-pong.c \
          test/test-pipe-bind-error.c \
          test/test-pipe-connect-error.c \
          test/test-platform-output.c \
          test/test-poll.c \
          test/test-poll-close.c \
          test/test-process-title.c \
          test/test-ref.c \
          test/test-run-once.c \
          test/test-semaphore.c \
          test/test-shutdown-close.c \
          test/test-shutdown-eof.c \
          test/test-spawn.c \
          test/test-stdio-over-pipes.c \
          test/test-tcp-bind6-error.c \
          test/test-tcp-bind-error.c \
          test/test-tcp-close.c \
          test/test-tcp-close-while-connecting.c \
          test/test-tcp-connect6-error.c \
          test/test-tcp-connect-error-after-write.c \
          test/test-tcp-connect-error.c \
          test/test-tcp-connect-timeout.c \
          test/test-tcp-flags.c \
          test/test-tcp-shutdown-after-write.c \
          test/test-tcp-writealot.c \
          test/test-tcp-write-error.c \
          test/test-tcp-write-to-half-open-connection.c \
          test/test-thread.c \
          test/test-threadpool.c \
          test/test-timer-again.c \
          test/test-timer.c \
          test/test-tty.c \
          test/test-udp-dgram-too-big.c \
          test/test-udp-ipv6.c \
          test/test-udp-multicast-join.c \
          test/test-udp-multicast-ttl.c \
          test/test-udp-options.c \
          test/test-udp-send-and-recv.c \
          test/test-util.c \
          test/test-walk-handles.c

BENCHMARKS = test/blackhole-server.c \
             test/echo-server.c \
             test/dns-server.c \
             test/benchmark-ares.c \
             test/benchmark-async.c \
             test/benchmark-async-pummel.c \
             test/benchmark-fs-stat.c \
             test/benchmark-getaddrinfo.c \
             test/benchmark-loop-count.c \
             test/benchmark-million-timers.c \
             test/benchmark-ping-pongs.c \
             test/benchmark-pound.c \
             test/benchmark-pump.c \
             test/benchmark-sizes.c \
             test/benchmark-spawn.c \
             test/benchmark-tcp-write-batch.c \
             test/benchmark-thread.c \
             test/benchmark-udp-packet-storm.c 

RUNNER_SRC = test/runner.c
RUNNER_CFLAGS = -Itest $(CFLAGS)
RUNNER_LINKFLAGS = @LINKFLAGS@ $(LDFLAGS)
if MSVC
E = .exe
RUNNER_CFLAGS += @UV_CPPFLAGS@
RUNNER_LIBS = -lws2_32 -lpsapi -liphlpapi -luv
RUNNER_SRC += test/runner-win.c
else
RUNNER_CFLAGS += @UV_CPPFLAGS@
RUNNER_LIBS = -luv
if SunOS
RUNNER_LIBS += -pthreads
else
RUNNER_LIBS += -pthread
endif
RUNNER_SRC += test/runner-unix.c
endif

# Actually build the tests
noinst_PROGRAMS = runtest runbenchmark

runtest_SOURCES = test/run-tests.c $(RUNNER_SRC) $(UVTESTS)
runtest_CPPFLAGS = $(RUNNER_CFLAGS)
runtest_LDFLAGS = $(RUNNER_LINKFLAGS) $(RUNNER_LIBS)

runbenchmark_SOURCES = test/run-benchmarks.c $(RUNNER_SRC) $(BENCHMARKS)
runbenchmark_CPPFLAGS = $(RUNNER_CFLAGS)
runbenchmark_LDFLAGS = $(RUNNER_LINKFLAGS) $(RUNNER_LIBS)


test: all
	@./runtest$(E)

bench: all
	@./runbenchmark$(E)
