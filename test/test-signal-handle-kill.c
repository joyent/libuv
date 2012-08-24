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
#include <signal.h>

#ifdef _MSC_VER
#define getpid _getpid
#else
#include <sys/types.h>
#include <unistd.h>
#endif

static int sigint_cb_called = 0;
static int sighup_cb_called = 0;


static void sigint_cb(uv_signal_t* handle, int signum) {
  ASSERT(signum == SIGINT);
  ASSERT(handle != NULL);
  
  sigint_cb_called++;
  uv_close((uv_handle_t*) handle, NULL);
}


static void sighup_cb(uv_signal_t* handle, int signum) {
  ASSERT(signum == SIGHUP);
  ASSERT(handle != NULL);
  
  sighup_cb_called++;
  uv_close((uv_handle_t*) handle, NULL);
}


static void timer_cb(uv_timer_t* handle, int status) {
  ASSERT(status == 0);
  ASSERT(handle != NULL);
  
  uv_kill(getpid(), SIGINT);
  uv_kill(getpid(), SIGHUP);
  uv_close((uv_handle_t*) handle, NULL);
}


TEST_IMPL(signal_handle_kill) {
  int r;
  uv_signal_t sigint_handle;
  uv_signal_t sighup_handle;
  uv_timer_t timer_handle;
  uv_loop_t* loop;
  
  loop = uv_default_loop();
  
  uv_signal_init(loop, &sigint_handle);
  uv_signal_start(&sigint_handle, sigint_cb, SIGINT);
  
  uv_signal_init(loop, &sighup_handle);
  uv_signal_start(&sighup_handle, sighup_cb, SIGHUP);
  
  uv_timer_init(loop, &timer_handle);
  uv_timer_start(&timer_handle, timer_cb, 5, 0);
  r = uv_run(loop);
  
  ASSERT(r == 0);
  ASSERT(sigint_cb_called == 1);
  ASSERT(sighup_cb_called == 1);
  
  return 0;
}
