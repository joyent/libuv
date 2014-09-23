/* Copyright Joyent, Inc. and other Node contributors. All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "uv.h"
#include "task.h"

uv_loop_t loop;

struct sockaddr_in addr;

union {
  uv_tcp_t tcp;
  uv_pipe_t pipe;
} client;

union {
  uv_tcp_t tcp;
  uv_pipe_t pipe;
} server;

uv_connect_t connection_request;
uv_write_t write_request;
int write_callbacks;


static void write_cb(uv_write_t* req, int status) {
  ASSERT(status == UV_ECANCELED);
  uv_close((uv_handle_t*) req->handle, NULL);
  write_callbacks++;
}


static void connect_cb(uv_connect_t* req, int status) {
  ASSERT(status == UV_ECONNREFUSED);
}

static void listen_cb(uv_stream_t* server, int status) {
  ASSERT(status == 0);
}

static void successful_connect_cb(uv_connect_t* req, int status) {
  ASSERT(status == 0);
}

static void successful_write_cb(uv_write_t* req, int status) {
  ASSERT(status == 0);
  write_callbacks++;

  uv_close((uv_handle_t*) &client, NULL);
  uv_close((uv_handle_t*) &server, NULL);
}

static uv_stream_t* tcp_init() {
  ASSERT(0 == uv_ip4_addr("127.0.0.1", TEST_PORT, &addr));

  ASSERT(0 == uv_tcp_init(&loop, &client.tcp));

  ASSERT(0 == uv_tcp_connect(&connection_request,
                             &client.tcp,
                             (const struct sockaddr*)
                             &addr,
                             connect_cb));

  return (uv_stream_t*) &client;
}


static uv_stream_t* tcp_init2() {
  ASSERT(0 == uv_ip4_addr("127.0.0.1", TEST_PORT, &addr));

  ASSERT(0 == uv_tcp_init(&loop, &client.tcp));
  ASSERT(0 == uv_tcp_init(&loop, &server.tcp));
  ASSERT(0 == uv_tcp_bind(&server.tcp, (const struct sockaddr*) &addr, 0));
  ASSERT(0 == uv_listen((uv_stream_t*) &server.tcp, 128, listen_cb));

  ASSERT(0 == uv_tcp_connect(&connection_request,
                             &client.tcp,
                             (const struct sockaddr*)
                             &addr,
                             successful_connect_cb));

  return (uv_stream_t*) &client;
}


static uv_stream_t* pipe_init() {
  ASSERT(0 == uv_pipe_init(&loop, &client.pipe, 0));

  uv_pipe_connect(&connection_request, &client.pipe, TEST_PIPENAME, connect_cb);

  return (uv_stream_t*) &client;
}


static uv_stream_t* pipe_init2() {
  ASSERT(0 == uv_pipe_init(&loop, &client.pipe, 0));
  ASSERT(0 == uv_pipe_init(&loop, &server.pipe, 0));
  ASSERT(0 == uv_pipe_bind(&server.pipe, TEST_PIPENAME));
  ASSERT(0 == uv_listen((uv_stream_t*) &server.pipe, 128, listen_cb));

  uv_pipe_connect(&connection_request, &client.pipe, TEST_PIPENAME, successful_connect_cb);

  return (uv_stream_t*) &client;
}


static void test(uv_stream_t* (*first)(), uv_stream_t* (*second)()) {
  uv_buf_t buf;

  buf = uv_buf_init("HELLO", 4);
  ASSERT(0 == uv_loop_init(&loop));

  ASSERT(0 == uv_write(&write_request,
                       (*first)(),
                       &buf, 1,
                       write_cb));

  uv_run(&loop, UV_RUN_DEFAULT);

  ASSERT(write_callbacks == 1);

  write_callbacks = 0;

  ASSERT(0 == uv_write(&write_request,
                       (*second)(),
                       &buf, 1,
                       successful_write_cb));

  uv_run(&loop, UV_RUN_DEFAULT);

  ASSERT(write_callbacks == 1);
}


TEST_IMPL(tcp_write_after_connect) {
  test(tcp_init, tcp_init2);
  //test(pipe_init, pipe_init2);

  MAKE_VALGRIND_HAPPY();
  return 0;
}
