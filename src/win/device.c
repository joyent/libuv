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

#include <assert.h>
#include <stdlib.h>

#include "uv.h"
#include "internal.h"
#include "handle-inl.h"
#include "stream-inl.h"
#include "req-inl.h"

/* A zero-size buffer for use by uv_device_read */
static char uv_zero_[] = "";

int uv_device_open(uv_loop_t* loop, uv_device_t* handle, const char* path, int flags, int mode) {

  memset(handle, 0, sizeof(uv_device_t));
  uv_stream_init(loop, (uv_stream_t*) handle, UV_DEVICE);
  handle->handle = CreateFile(path,
    GENERIC_READ|GENERIC_WRITE,
    0,
    NULL,
    OPEN_EXISTING,
    FILE_ATTRIBUTE_SYSTEM|FILE_FLAG_OVERLAPPED,
    0);
  if (handle->handle==INVALID_HANDLE_VALUE) {
    return GetLastError();
  }
  if (CreateIoCompletionPort((HANDLE)socket,
    loop->iocp,
    (ULONG_PTR)socket,
    0) == NULL) { 
      handle->flags |= UV_HANDLE_EMULATE_IOCP;
  }
  handle->flags |= UV_HANDLE_READABLE | UV_HANDLE_READABLE;
  return 0;
}


int uv_device_init(uv_loop_t* loop, uv_device_t* handle) {
  uv_stream_init(loop, (uv_stream_t*) handle, UV_DEVICE);
  handle->handle = 0;

  return 0;
}


void uv_device_endgame(uv_loop_t* loop, uv_device_t* handle) {
  int err;
  unsigned int i;
  uv__handle_close(handle);
}

static void CALLBACK post_completion(void* context, BOOLEAN timed_out) {
  uv_req_t* req;
  uv_device_t* handle;

  req = (uv_req_t*) context;
  assert(req != NULL);
  handle = (uv_device_t*)req->data;
  assert(handle != NULL);
  assert(!timed_out);

  if (!PostQueuedCompletionStatus(handle->loop->iocp,
                                  req->overlapped.InternalHigh,
                                  0,
                                  &req->overlapped)) {
    uv_fatal_error(GetLastError(), "PostQueuedCompletionStatus");
  }
}


static void CALLBACK post_write_completion(void* context, BOOLEAN timed_out) {
  uv_write_t* req;
  uv_device_t* handle;

  req = (uv_write_t*) context;
  assert(req != NULL);
  handle = (uv_device_t*)req->handle;
  assert(handle != NULL);
  assert(!timed_out);

  if (!PostQueuedCompletionStatus(handle->loop->iocp,
                                  req->overlapped.InternalHigh,
                                  0,
                                  &req->overlapped)) {
    uv_fatal_error(GetLastError(), "PostQueuedCompletionStatus");
  }
}

static void uv_device_queue_read(uv_loop_t* loop, uv_device_t* handle) {
  uv_read_t* req;
  uv_buf_t buf;
  int result;
  DWORD bytes, flags;

  assert(handle->flags & UV_HANDLE_READING);
  assert(!(handle->flags & UV_HANDLE_READ_PENDING));

  req = &handle->read_req;
  memset(&req->overlapped, 0, sizeof(req->overlapped));

  handle->alloc_cb((uv_handle_t*)handle, 4096, &buf);

  flags = 0;
  result = ReadFile(handle->handle,
                    buf.base,
                    buf.len,
                    &bytes,
                    NULL);
  if (result) {
    handle->read_cb((uv_stream_t*)handle, bytes, &buf);
  }
#if 0
  /* Post another 0-read if still reading and not closing. */
  if ((handle->flags & UV_HANDLE_READING) &&
    !(handle->flags & UV_HANDLE_READ_PENDING)) {
      uv_device_queue_read(loop, handle);
  }
#endif
  DECREASE_PENDING_REQ_COUNT(handle);
};

int uv_device_read_start(uv_device_t* handle, uv_alloc_cb alloc_cb,
    uv_read_cb read_cb) {
  uv_loop_t* loop = handle->loop;

  handle->flags |= UV_HANDLE_READING;
  handle->read_cb = read_cb;
  handle->alloc_cb = alloc_cb;
  INCREASE_ACTIVE_COUNT(loop, handle);
  if (!(handle->flags & UV_HANDLE_READ_PENDING))
    uv_device_queue_read(loop, handle);

  return 0;
}


int uv_device_write(uv_loop_t* loop,
                 uv_write_t* req,
                 uv_device_t* handle,
                 const uv_buf_t bufs[],
                 unsigned int nbufs,
                 uv_write_cb cb) {
  int result;
  DWORD bytes;
  int i;

  uv_req_init(loop, (uv_req_t*) req);
  req->type = UV_WRITE;
  req->handle = (uv_stream_t*) handle;
  req->cb = cb;

  for(i=0; i<nbufs; i++) {
    result = WriteFile(handle->handle,
      bufs[i].base,
      bufs[i].len,
      &bytes,
      NULL);
    if(!result)
      break;
    req->cb(req, 0);
  }
  return 0;
}

void uv_process_device_read_req(uv_loop_t* loop, uv_device_t* handle,
    uv_req_t* req) {
  DWORD bytes, flags, err;
  uv_buf_t buf;
  BOOL result;

  assert(handle->type == UV_DEVICE);

  handle->flags &= ~UV_HANDLE_READ_PENDING;

  handle->alloc_cb((uv_handle_t*)handle,(handle->flags & UV_HANDLE_ZERO_READ) ? 0 : 4096,&buf);

  result = ReadFile(handle->handle,
    buf.base,
    buf.len,
    &bytes,
    NULL);
  if(handle) {
        handle->read_cb((uv_stream_t*)handle, bytes, &buf);
  }
    /* Post another read if still reading and not closing. */
    if ((handle->flags & UV_HANDLE_READING) &&
        !(handle->flags & UV_HANDLE_READ_PENDING)) {
      uv_device_queue_read(loop, handle);
    }

  DECREASE_PENDING_REQ_COUNT(handle);
}


void uv_process_device_write_req(uv_loop_t* loop, uv_device_t* handle,
    uv_write_t* req) {
  int err;

  assert(handle->type == UV_DEVICE);


  UNREGISTER_HANDLE_REQ(loop, handle, req);


  if (req->cb) {
    err = GetLastError();
    req->cb(req, err);
  }

  handle->write_reqs_pending--;
  if (handle->shutdown_req != NULL &&
      handle->write_reqs_pending == 0) {
    uv_want_endgame(loop, (uv_handle_t*)handle);
  }

  DECREASE_PENDING_REQ_COUNT(handle);
}


static int uv_device_try_cancel_io(uv_device_t* device) {

  if (!CancelIo(device->handle)) {
    return GetLastError();
  }

  /* It worked. */
  return 0;
}


void uv_device_close(uv_loop_t* loop, uv_device_t* device) {
  int close_socket = 1;


  if (device->flags & UV_HANDLE_READING) {
    device->flags &= ~UV_HANDLE_READING;
    DECREASE_ACTIVE_COUNT(loop, device);
  }

  CloseHandle(device->handle);
  device->handle = INVALID_HANDLE_VALUE;

  device->flags &= ~(UV_HANDLE_READABLE | UV_HANDLE_WRITABLE);
  uv__handle_closing(device);

  if (device->reqs_pending == 0) {
    uv_want_endgame(device->loop, (uv_handle_t*)device);
  }
}


/* This function is an egress point, i.e. it returns libuv errors rather than
 * system errors.
 */
int uv__device_bind(uv_device_t* handle,
                 const struct sockaddr* addr,
                 unsigned int addrlen,
                 unsigned int flags) {
  abort();
  return 0;
}


/* This function is an egress point, i.e. it returns libuv errors rather than
 * system errors.
 */
int uv__device_connect(uv_connect_t* req,
                    uv_device_t* handle,
                    const struct sockaddr* addr,
                    unsigned int addrlen,
                    uv_connect_cb cb) {
  abort();
  return 0;
}

/* TODO: remove me */
void uv_process_device_accept_req(uv_loop_t* loop, uv_device_t* handle,
  uv_req_t* raw_req) {
    abort();
}


/* TODO: remove me */
void uv_process_device_connect_req(uv_loop_t* loop, uv_device_t* handle,
  uv_connect_t* req) {
    abort();
}

