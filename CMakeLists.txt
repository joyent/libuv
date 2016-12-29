PROJECT(uv)
cmake_minimum_required(VERSION 2.8)

include_directories(include include/uv-private src)
add_definitions(-DHAVE_CONFIG_H)

set(UV_COMMON_SRCS
    include/ares.h
    include/ares_version.h
    include/uv.h
    src/uv-common.c
    src/uv-common.h
    src/ares/ares_cancel.c
    src/ares/ares__close_sockets.c
    src/ares/ares_data.c
    src/ares/ares_data.h
    src/ares/ares_destroy.c
    src/ares/ares_dns.h
    src/ares/ares_expand_name.c
    src/ares/ares_expand_string.c
    src/ares/ares_fds.c
    src/ares/ares_free_hostent.c
    src/ares/ares_free_string.c
    src/ares/ares_getenv.h
    src/ares/ares_gethostbyaddr.c
    src/ares/ares_gethostbyname.c
    src/ares/ares__get_hostent.c
    src/ares/ares_getnameinfo.c
    src/ares/ares_getopt.c
    src/ares/ares_getopt.h
    src/ares/ares_getsock.c
    src/ares/ares_init.c
    src/ares/ares_ipv6.h
    src/ares/ares_library_init.c
    src/ares/ares_library_init.h
    src/ares/ares_llist.c
    src/ares/ares_llist.h
    src/ares/ares_mkquery.c
    src/ares/ares_nowarn.c
    src/ares/ares_nowarn.h
    src/ares/ares_options.c
    src/ares/ares_parse_aaaa_reply.c
    src/ares/ares_parse_a_reply.c
    src/ares/ares_parse_mx_reply.c
    src/ares/ares_parse_ns_reply.c
    src/ares/ares_parse_ptr_reply.c
    src/ares/ares_parse_srv_reply.c
    src/ares/ares_parse_txt_reply.c
    src/ares/ares_platform.h
    src/ares/ares_private.h
    src/ares/ares_process.c
    src/ares/ares_query.c
    src/ares/ares__read_line.c
    src/ares/ares_rules.h
    src/ares/ares_search.c
    src/ares/ares_send.c
    src/ares/ares_setup.h
    src/ares/ares_strcasecmp.c
    src/ares/ares_strcasecmp.h
    src/ares/ares_strdup.c
    src/ares/ares_strdup.h
    src/ares/ares_strerror.c
    src/ares/ares_timeout.c
    src/ares/ares__timeval.c
    src/ares/ares_version.c
    src/ares/ares_writev.c
    src/ares/ares_writev.h
    src/ares/bitncmp.c
    src/ares/bitncmp.h
    src/ares/inet_net_pton.c
    src/ares/inet_net_pton.h
    src/ares/inet_ntop.c
    src/ares/inet_ntop.h
    src/ares/nameser.h
    src/ares/setup_once.h
    src/ares/windows_port.c
    )


set(UV_WIN32_SRCS
    include/uv-private/tree.h
    include/uv-private/uv-win.h
    src/ares/config_win32/ares_config.h
    src/ares/windows_port.c
    src/ares/ares_getenv.c
    src/ares/ares_iphlpapi.h
    src/ares/ares_platform.c
    src/win/async.c
    src/win/cares.c
    src/win/core.c
    src/win/error.c
    src/win/fs.c
    src/win/fs-event.c
    src/win/getaddrinfo.c
    src/win/handle.c
    src/win/internal.h
    src/win/loop-watcher.c
    src/win/pipe.c
    src/win/process.c
    src/win/req.c
    src/win/stdio.c
    src/win/stream.c
    src/win/tcp.c
    src/win/tty.c
    src/win/threadpool.c
    src/win/threads.c
    src/win/timer.c
    src/win/udp.c
    src/win/util.c
    src/win/winapi.c
    src/win/winapi.h
    src/win/winsock.c
    src/win/winsock.h
    )

set(UV_POSIX_SRCS
    include/uv-private/eio.h
    include/uv-private/ev.h
    include/uv-private/ngx-queue.h
    include/uv-private/uv-unix.h
    src/unix/core.c
    src/unix/uv-eio.c
    src/unix/uv-eio.h
    src/unix/fs.c
    src/unix/udp.c
    src/unix/tcp.c
    src/unix/pipe.c
    src/unix/tty.c
    src/unix/stream.c
    src/unix/cares.c
    src/unix/error.c
    src/unix/process.c
    src/unix/internal.h
    src/unix/eio/ecb.h
    src/unix/eio/eio.c
    src/unix/eio/xthread.h
    src/unix/ev/ev.c
    src/unix/ev/ev_vars.h
    src/unix/ev/ev_wrap.h
    src/unix/ev/event.h
    )

set(UV_TEST_SRCS
    test/echo-server.c
    test/run-tests.c
    test/runner.c
    test/runner.h
    test/test-get-loadavg.c
    test/task.h
    test/test-async.c
    test/test-callback-stack.c
    test/test-connection-fail.c
    test/test-delayed-accept.c
    test/test-fail-always.c
    test/test-fs.c
    test/test-fs-event.c
    test/test-get-currentexe.c
    test/test-get-memory.c
    test/test-getaddrinfo.c
    test/test-gethostbyname.c
    test/test-getsockname.c
    test/test-hrtime.c
    test/test-idle.c
    test/test-list.h
    test/test-loop-handles.c
    test/test-pass-always.c
    test/test-ping-pong.c
    test/test-pipe-bind-error.c
    test/test-ref.c
    test/test-shutdown-eof.c
    test/test-spawn.c
    test/test-tcp-bind-error.c
    test/test-tcp-bind6-error.c
    test/test-tcp-close.c
    test/test-tcp-connect-error.c
    test/test-tcp-connect6-error.c
    test/test-tcp-write-error.c
    test/test-tcp-writealot.c
    test/test-threadpool.c
    test/test-timer-again.c
    test/test-timer.c
    test/test-tty.c
    test/test-udp-dgram-too-big.c
    test/test-udp-ipv6.c
    test/test-udp-send-and-recv.c
    )

set(UV_BENCHMARK_SRCS
    test/benchmark-ares.c
    test/benchmark-getaddrinfo.c
    test/benchmark-list.h
    test/benchmark-ping-pongs.c
    test/benchmark-pound.c
    test/benchmark-pump.c
    test/benchmark-sizes.c
    test/benchmark-spawn.c
    test/benchmark-udp-packet-storm.c
    test/dns-server.c
    test/echo-server.c
    test/run-benchmarks.c
    test/runner.c
    test/runner.h
    test/task.h
    )

# set UV_SRCS and UV_LIBS

if(WIN32)
    include_directories(src/ares/config_win32)
    add_definitions(-D_WIN32_WINNT=0x0502 -DEIO_STACKSIZE=262144 -D_GNU_SOURCE)
    set(UV_SRCS ${UV_WIN32_SRCS} ${UV_COMMON_SRCS})
    set(UV_TESTRUNNER_SRCS test/runner-win.c test/runner-win.h)
    set(UV_LIBS ws2_32)
else()
    # POSIX common
    include_directories(src/unix/ev)
    add_definitions(-D_LARGEFILE_SOURCE -D_FILE_OFFSET_BITS=64 -D_GNU_SOURCE -DEIO_STACKSIZE=262144)
    set(UV_TESTRUNNER_SRCS test/runner-unix.c test/runner-unix.h)

    # OS specific thingy
    # FIXME: solaris here
    if(APPLE)
        add_definitions(-DEV_CONFIG_H=\"config_darwin.h\" -DEIO_CONFIG_H=\"config_darwin.h\")
        include_directories(src/ares/config_darwin)
        set(UV_SRCS
            ${UV_POSIX_SRCS}
            ${UV_COMMON_SRCS}
            src/unix/darwin.c
            src/unix/kqueue.c)
        set(UV_LIBS m)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_definitions(-DEV_CONFIG_H=\"config_linux.h\" -DEIO_CONFIG_H=\"config_linux.h\")
        include_directories(src/ares/config_linux)
        set(UV_SRCS
            ${UV_POSIX_SRCS}
            ${UV_COMMON_SRCS}
            src/unix/linux.c)
        set(UV_LIBS rt m)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
        add_definitions(-DEV_CONFIG_H=\"config_freebsd.h\" -DEIO_CONFIG_H=\"config_freebsd.h\")
        include_directories(src/ares/config_freebsd)
        set(UV_SRCS
            ${UV_POSIX_SRCS}
            ${UV_COMMON_SRCS}
            src/unix/freebsd.c
            src/unix/kqueue.c)
        set(UV_LIBS m pthread)
    endif()
endif()

add_library(uv ${UV_SRCS})


# Tests

option(UV_BUILD_TESTS "Build libuv tests" OFF)
option(UV_BUILD_BENCHMARKS "Build libuv benchmarks" OFF)

if(UV_BUILD_TESTS)
    add_executable(uv-tests ${UV_TEST_SRCS} ${UV_TESTRUNNER_SRCS})
    target_link_libraries(uv-tests uv ${UV_LIBS})
endif()

if(UV_BUILD_BENCHMARKS)
    add_executable(uv-benchmarks 
        ${UV_BENCHMARK_SRCS}
        ${UV_TESTRUNNER_SRCS} test/${nam})
    target_link_libraries(uv-benchmarks uv ${UV_LIBS})
endif()

