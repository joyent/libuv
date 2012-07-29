ACLOCAL_AMFLAGS = -I ../m4

UVTESTS = blackhole-server.c \
          echo-server.c \
          test-async.c \
          test-callback-order.c \
          test-callback-stack.c \
          test-connection-fail.c \
          test-counters-init.c \
          test-cwd-and-chdir.c \
          test-delayed-accept.c \
          test-dlerror.c \
          test-error.c \
          test-fail-always.c \
          test-fs.c \
          test-fs-event.c \
          test-fs-poll.c \
          test-getaddrinfo.c \
          test-get-currentexe.c \
          test-gethostbyname.c \
          test-get-loadavg.c \
          test-get-memory.c \
          test-getsockname.c \
          test-hrtime.c \
          test-idle.c \
          test-ipc.c \
          test-ipc-send-recv.c \
          test-loop-handles.c \
          test-multiple-listen.c \
          test-mutexes.c \
          test-pass-always.c \
          test-ping-pong.c \
          test-pipe-bind-error.c \
          test-pipe-connect-error.c \
          test-platform-output.c \
          test-poll.c \
          test-poll-close.c \
          test-process-title.c \
          test-ref.c \
          test-run-once.c \
          test-semaphore.c \
          test-shutdown-close.c \
          test-shutdown-eof.c \
          test-spawn.c \
          test-stdio-over-pipes.c \
          test-tcp-bind6-error.c \
          test-tcp-bind-error.c \
          test-tcp-close.c \
          test-tcp-close-while-connecting.c \
          test-tcp-connect6-error.c \
          test-tcp-connect-error-after-write.c \
          test-tcp-connect-error.c \
          test-tcp-connect-timeout.c \
          test-tcp-flags.c \
          test-tcp-shutdown-after-write.c \
          test-tcp-unexpected-read.c \
          test-tcp-writealot.c \
          test-tcp-write-error.c \
          test-tcp-write-to-half-open-connection.c \
          test-thread.c \
          test-threadpool.c \
          test-timer-again.c \
          test-timer.c \
          test-tty.c \
          test-udp-dgram-too-big.c \
          test-udp-ipv6.c \
          test-udp-multicast-join.c \
          test-udp-multicast-ttl.c \
          test-udp-options.c \
          test-udp-send-and-recv.c \
          test-util.c \
          test-walk-handles.c

BENCHMARKS = blackhole-server.c \
             echo-server.c \
             dns-server.c \
             benchmark-ares.c \
             benchmark-async.c \
             benchmark-async-pummel.c \
             benchmark-fs-stat.c \
             benchmark-getaddrinfo.c \
             benchmark-loop-count.c \
             benchmark-million-timers.c \
             benchmark-ping-pongs.c \
             benchmark-pound.c \
             benchmark-pump.c \
             benchmark-sizes.c \
             benchmark-spawn.c \
             benchmark-tcp-write-batch.c \
             benchmark-thread.c \
             benchmark-udp-packet-storm.c 

RUNNER_SRC = runner.c
RUNNER_FLAGS = -I. -I../include $(CFLAGS) @UV_CPPFLAGS@
#RUNNER_LINKFLAGS = @LINKFLAGS@ $(LDFLAGS)
RUNNER_LINKFLAGS = $(LDFLAGS)
if Cygwin
RUNNER_LIBS = -lws2_32 -lpsapi -liphlpapi -L../src/win -luv 
RUNNER_SRC += runner-win.c
else #unix
RUNNER_LIBS = -L../src/unix -luv
if SunOS
RUNNER_LIBS += @SUN_RUNNER_LIBS@
else
RUNNER_LIBS += -pthread
endif #/sunos
RUNNER_SRC += runner-unix.c
endif

# Actually build the tests
noinst_PROGRAMS = runtest runbenchmark

runtest_SOURCES = run-tests.c $(RUNNER_SRC) $(UVTESTS)
runtest_CPPFLAGS = $(RUNNER_FLAGS)
runtest_LDFLAGS = $(RUNNER_LINKFLAGS) $(RUNNER_LIBS)

runbenchmark_SOURCES = run-benchmarks.c $(RUNNER_SRC) $(BENCHMARKS)
runbenchmark_CPPFLAGS = $(RUNNER_FLAGS)
runbenchmark_LDFLAGS = $(RUNNER_LINKFLAGS) $(RUNNER_LIBS)
