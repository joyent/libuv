AM_CFLAGS = "--std=c89 -pedantic -Wall -Wextra -Wno-unused-parameter"
ACLOCAL_AMFLAGS = -I m4 -I .

lib_LTLIBRARIES = libuv.la

dist_noinst_DATA = \
    README.md \
    README.autotools

dist_include_HEADERS = \
    include/uv.h
dist_noinst_HEADERS = \
    include/uv-private/ngx-queue.h \
    include/uv-private/tree.h \
    include/uv-private/uv-bsd.h \
    include/uv-private/uv-darwin.h \
    include/uv-private/uv-linux.h \
    include/uv-private/uv-sunos.h \
    include/uv-private/uv-unix.h \
    include/uv-private/uv-win.h \
    src/unix/internal.h \
    src/unix/linux/syscalls.h \
    src/uv-common.h \
    src/win/atomicops-inl.h \
    src/win/handle-inl.h \
    src/win/internal.h \
    src/win/req-inl.h \
    src/win/stream-inl.h \
    src/win/winapi.h \
    src/win/winsock.h \
    test/benchmark-list.h \
    test/runner.h \
    test/runner-unix.h \
    test/runner-win.h \
    test/task.h \
    test/test-list.h

UV_OBJS = \
    src/unix/async.c \
    src/unix/core.c \
    src/unix/dl.c \
    src/unix/error.c \
    src/unix/fs.c \
    src/unix/getaddrinfo.c \
    src/unix/loop.c \
    src/unix/loop-watcher.c \
    src/unix/pipe.c \
    src/unix/poll.c \
    src/unix/process.c \
    src/unix/signal.c \
    src/unix/stream.c \
    src/unix/tcp.c \
    src/unix/thread.c \
    src/unix/threadpool.c \
    src/unix/timer.c \
    src/unix/tty.c \
    src/unix/udp.c \
    src/fs-poll.c \
    src/inet.c \
    src/uv-common.c

UV_LINUX_OBJS = \
    src/unix/linux/linux-core.c \
    src/unix/linux/inotify.c \
    src/unix/linux/syscalls.c

#TODO conditionalize this in automake
UV_OBJS += $(UV_LINUX_OBJS)

libuv_la_SOURCES = $(UV_OBJS)

AM_CPPFLAGS = \
    -I $(srcdir)/include \
    -I $(srcdir)/include/uv-private \
    -I $(srcdir)/src

libuv_la_CFLAGS = $(LIBEV_CFLAGS)
libuv_la_LIBADD = $(LIBEV_LIBS)
libuv_la_LDFLAGS = \
    -version-info 0:0:0 \
    $(LIBEV_LDFLAGS)
