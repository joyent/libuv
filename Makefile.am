ACLOCAL_AMFLAGS = -I m4
EXTRA_DIST = src m4 test LICENSE README.md AUTHORS

VERSION_INFO = 1:0:0
CFLAGS = -Iinclude -Iinclude/uv-private -Isrc

include_HEADERS = include/uv.h
privateincludedir = $(includedir)/uv-private
privateinclude_HEADERS = include/uv-private/uv-unix.h include/uv-private/uv-win.h

lib_LTLIBRARIES = libuv.la

libuv_la_SOURCES = src/unix/async.c src/unix/core.c src/unix/dl.c \
	src/unix/error.c src/unix/fs.c src/unix/loop.c src/unix/loop-watcher.c \
	src/unix/pipe.c src/unix/poll.c src/unix/process.c src/unix/stream.c \
	src/unix/tcp.c src/unix/thread.c src/unix/timer.c src/unix/tty.c \
	src/unix/udp.c
libuv_la_LDFLAGS = -lm -version-info $(VERSION_INFO) $(LDFLAGS)
