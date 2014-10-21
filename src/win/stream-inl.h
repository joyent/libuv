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

#ifndef UV_WIN_STREAM_INL_H_
#define UV_WIN_STREAM_INL_H_

#include <assert.h>

#include "uv.h"
#include "internal.h"
#include "handle-inl.h"
#include "req-inl.h"


INLINE static void uv_stream_init(uv_loop_t* loop,
                                  uv_stream_t* handle,
                                  uv_handle_type type) {
  uv__handle_init(loop, (uv_handle_t*) handle, type);
  handle->write_queue_size = 0;
  handle->activecnt = 0;
}


INLINE static void uv_connection_init(uv_stream_t* handle) {
  handle->flags |= UV_HANDLE_CONNECTION;
  handle->write_reqs_pending = 0;

  uv_req_init(handle->loop, (uv_req_t*) &(handle->read_req));
  handle->read_req.event_handle = NULL;
  handle->read_req.wait_handle = INVALID_HANDLE_VALUE;
  handle->read_req.type = UV_READ;
  handle->read_req.data = handle;

  handle->shutdown_req = NULL;
}

INLINE static int vu__queue_write_queue(uv_stream_t* handle,
                                        uv_write_t* req,
                                        const uv_buf_t* bufs,
                                        unsigned int nbufs) {
  int size;
  req->nbufs = nbufs;

  size = nbufs * sizeof(uv_buf_t);
  if (nbufs > ARRAY_SIZE(req->bufsml)) {
    req->bufs = malloc(size);
    if (req->bufs == NULL)
      return ERROR_OUTOFMEMORY;
  } else
    req->bufs = req->bufsml;

  memcpy(req->bufs, bufs, size);

  handle->reqs_pending++;
  handle->write_reqs_pending++;

  QUEUE_INIT(&req->queue);
  QUEUE_INSERT_TAIL(&handle->write_queue, &req->queue);

  return 0;
}


INLINE static void uv__flush_error_queue(uv_stream_t* handle,
                                         uv_write_t* req) {
  QUEUE *q;
  uv_write_t *queued_request;
  /* flush the outstanding error write request if its previous
     request succeeded (or failed, if we have a patch of failed
     requests in the queue) */
  while (!QUEUE_EMPTY(&handle->write_queue)) {
    queued_request = QUEUE_DATA(q, uv_write_t, queue);
    q = QUEUE_HEAD(&handle->write_queue);

    queued_request = QUEUE_DATA(q, uv_write_t, queue);

    if (queued_request->prev_write_req != req)
      break;

    req = queued_request;

    QUEUE_REMOVE(q);
    uv_insert_pending_req(handle->loop, (uv_req_t*) queued_request);
  }
}


INLINE static void uv__do_write(uv_stream_t* stream) {
  uv_write_t* req;
  int err;
  int success;
  QUEUE *q;

  success = 0;
  while (!QUEUE_EMPTY(&stream->write_queue)) {
    q = QUEUE_HEAD(&stream->write_queue);
    QUEUE_REMOVE(q);

    req = QUEUE_DATA(q, uv_write_t, queue);

    if (stream->type == UV_TCP)
      err = uv__tcp_write_req(req, req->bufs, req->nbufs);
    else if (stream->type == UV_NAMED_PIPE)
      err = uv__pipe_write_impl_req(req, req->bufs, req->nbufs);
    else
      assert(0);

    if (!err) {
      /* uv__tcp_write_req increments the pending count when there are no
         errors, decrement it for parity since we already incremented it
         during the initial call */
      success = 1;
      stream->reqs_pending--;
      stream->write_reqs_pending--;
      QUEUE_REMOVE(q);
    } else {
      SET_REQ_ERROR(req, err);
      /* if we had no succesful write before, we can can just queue the
         request immediately, otherwise we need it to keep in the write queue
         and put it the pending queue when the successful write gets handled */
      if (!success) {
        uv_insert_pending_req(stream->loop, (uv_req_t*)req);
        QUEUE_REMOVE(q);
      }
    }

    /* Free the memory, IOCP has either took over or the error conditions
       lets us just ignore it */
    if (req->bufs != req->bufsml)
      free(req->bufs);
  }
}


INLINE static void uv__stream_flush_write_queue(uv_stream_t* stream, int error) {
  uv_write_t* req;
  QUEUE *q;

  while (!QUEUE_EMPTY(&stream->write_queue)) {
    q = QUEUE_HEAD(&stream->write_queue);
    QUEUE_REMOVE(q);

    req = QUEUE_DATA(q, uv_write_t, queue);

    if (req->cb)
      req->cb(req, error);

    stream->reqs_pending--;
    stream->write_reqs_pending--;
  }
}


#endif /* UV_WIN_STREAM_INL_H_ */
