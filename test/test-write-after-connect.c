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
  /* UV_ECONNREFUSED for tcp, UV_ENOENT for pipe */
  ASSERT(status == UV_ECONNREFUSED || status == UV_ENOENT);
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

static void tcp_client(uv_connect_cb callback) {
  ASSERT(0 == uv_tcp_init(&loop, &client.tcp));

  ASSERT(0 == uv_tcp_connect(&connection_request,
                             &client.tcp,
                             (const struct sockaddr*)
                             &addr,
                             callback));
}


static void tcp_server(uv_connection_cb callback) {
  ASSERT(0 == uv_tcp_init(&loop, &client.tcp));
  ASSERT(0 == uv_tcp_init(&loop, &server.tcp));
  ASSERT(0 == uv_tcp_bind(&server.tcp, (const struct sockaddr*) &addr, 0));
  ASSERT(0 == uv_listen((uv_stream_t*) &server.tcp, 128, callback));
}


static void pipe_client(uv_connect_cb callback) {
  ASSERT(0 == uv_pipe_init(&loop, &client.pipe, 0));
  uv_pipe_connect(&connection_request, &client.pipe, TEST_PIPENAME, callback);
}


static void pipe_server(uv_connection_cb callback) {
  ASSERT(0 == uv_pipe_init(&loop, &server.pipe, 0));
  ASSERT(0 == uv_pipe_bind(&server.pipe, TEST_PIPENAME));
  ASSERT(0 == uv_listen((uv_stream_t*) &server.pipe, 128, callback));
}


static void test(void (*client_init)(uv_connect_cb),
                 void (*server_init)(uv_connection_cb)) {
  uv_buf_t buf;

  write_callbacks = 0;
  buf = uv_buf_init("HELLO", 4);
  ASSERT(0 == uv_loop_init(&loop));

  /* queue write with fail connect */
  (*client_init)(connect_cb);
  ASSERT(0 == uv_write(&write_request,
                       (uv_stream_t*) &client,
                       &buf, 1,
                       write_cb));

  uv_run(&loop, UV_RUN_DEFAULT);

  ASSERT(write_callbacks == 1);

  write_callbacks = 0;

  /* queue write with successful connect */
  (*server_init)(listen_cb);
  (*client_init)(successful_connect_cb);
  ASSERT(0 == uv_write(&write_request,
                       (uv_stream_t*) &client,
                       &buf, 1,
                       successful_write_cb));

  uv_run(&loop, UV_RUN_DEFAULT);

  ASSERT(write_callbacks == 1);
}


TEST_IMPL(tcp_write_after_connect) {
  ASSERT(0 == uv_ip4_addr("127.0.0.1", TEST_PORT, &addr));

  test(tcp_client, tcp_server);

  MAKE_VALGRIND_HAPPY();
  return 0;
}

TEST_IMPL(pipe_write_after_connect) {
  test(pipe_client, pipe_server);

  MAKE_VALGRIND_HAPPY();
  return 0;
}
