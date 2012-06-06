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
#include <stdio.h>
#include <stdlib.h>


static uv_loop_t* loop;
static uv_tcp_t tcp_client;
static uv_connect_t connect_req;
static uv_timer_t timer1;
static uv_timer_t timer2;

static struct timeval tv_connect_cb, tv_tcp_close;

static void connect_cb(uv_connect_t* req, int status);
static void timer1_cb(uv_timer_t* handle, int status);
static void timer2_cb(uv_timer_t* handle, int status);

static void close_cb(uv_handle_t* handle) { }


static void connect_cb(uv_connect_t* req, int status) {
  // Connection to 1.2.3.4 MUST fail.
  ASSERT(status != 0);

  // It must be EINTR errno.
  ASSERT(uv_last_error(loop).code == 17);

  // Store second time now once connect_cb() has been called.
  gettimeofday(&tv_connect_cb, NULL);
}


/* timer 1 calls to uv_close() for the TCP handle, which SHOULD provoke the
 * connect_cb() with error status right now.
 */
static void timer1_cb(uv_timer_t* handle, int status) {
  uv_close((uv_handle_t *)handle, close_cb);
  uv_close((uv_handle_t *)&tcp_client, close_cb);

  // Store first time now once uv_close(tcp handle) has been called.
  gettimeofday(&tv_tcp_close, NULL);
}


static void timer2_cb(uv_timer_t* handle, int status) {
  uv_close((uv_handle_t *)handle, close_cb);
}


/*
 * Test unit for bug https://github.com/joyent/libuv/issues/448.
 * 
 * While connecting to 1.2.3.4:9999, fire a timer1 in 50ms which closes the TCP handle
 * (so its connect_cb() shhould be called, but it's not).
 * A second timer2 fires after 200ms and does nothing but, when it fires, connect_cb()
 * gets finally called, which is wrong.
 */
TEST_IMPL(tcp_close_while_connecting) {
  int r;
  long diff_usec;

  loop = uv_default_loop();
  ASSERT(loop != NULL);

  r = uv_tcp_init(loop, &tcp_client);
  ASSERT(r == 0);

  r = uv_tcp_connect(&connect_req,
                     &tcp_client,
                     uv_ip4_addr("1.2.3.4", 9999),
                     connect_cb);
  ASSERT(r == 0);

  r = uv_timer_init(loop, &timer1);
  ASSERT(r == 0);

  // Timer 1 will close the TCP handle after 50 ms (or it should do it...).
  r = uv_timer_start(&timer1, timer1_cb, 50, 0);
  ASSERT(r == 0);

  r = uv_timer_init(loop, &timer2);
  ASSERT(r == 0);

  // Timer 2 is useless, just valid for showing the bug. It makes the tcp_close_cb()
  // to be finally called too late, when timer2 (next event) fires.
  r = uv_timer_start(&timer2, timer2_cb, 200, 0);
  ASSERT(r == 0);

  r = uv_run(loop);
  ASSERT(r == 0);

  if (tv_connect_cb.tv_sec == tv_tcp_close.tv_sec)
    diff_usec = tv_connect_cb.tv_usec - tv_tcp_close.tv_usec;
  else
    diff_usec = 1000000 - (tv_tcp_close.tv_usec - tv_connect_cb.tv_usec);

  // Time elapsed (usec) between uv_close(tcp_handle) and connect_cb() should be minimun.
  // Let's assume < 10 ms. But due to the bug, it's ~150 ms (diff_usec = ~150000).
  ASSERT(diff_usec < 10000);

  return 0;
}