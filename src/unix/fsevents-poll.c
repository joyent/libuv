/* Copyright Joyent, Inc. and other Node contributors. All rights reserved.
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
#include "internal.h"
#include "fsevents.h"

#define POLL_INTERVAL 50  /* 50 ms */

static void uv__fsevents_poller_destroy_items(uv__fsevents_poller_t* poller);
static void uv__fsevents_poller_destroy_files(
    uv__fsevents_poller_file_t** files,
    unsigned int count);
static uv__fsevents_poller_item_t* uv__fsevents_poller_item_create(
    uv_fs_event_t* handle);
static void uv__fsevents_poller_item_destroy(uv__fsevents_poller_item_t* item);
static void uv__fsevents_poller_emit_err(uv_fs_event_t* handle, int err);
static void uv__fsevents_poller_emit_change(uv_fs_event_t* handle,
                                            const char* filename,
                                            int events);
static int uv__fsevents_poller_item_readdir(uv__fsevents_poller_item_t* item);
static void uv__fsevents_poller_signal_cb(uv_async_t* handle, int status);
static void uv__fsevents_poller_readdir_cb(uv_fs_t* req);
static void uv__fsevents_poller_stat_cb(uv_fs_t* req);
static void uv__fsevents_poller_stats_done(uv__fsevents_poller_item_t* item);
static void uv__fsevents_poller_fs_poll_cb(uv_fs_poll_t* handle,
                                           int status,
                                           const uv_stat_t* prev,
                                           const uv_stat_t* curr);
static void uv__fsevents_poller_nop(uv_fs_event_t* handle,
                                    const char* filename,
                                    int events,
                                    int status);


int uv__fsevents_poller_init(uv_loop_t* loop, uv__fsevents_poller_t* poller) {
  int err;

  poller->loop = loop;
  poller->items = NULL;
  poller->active = 0;
  err = -ENOMEM;

  err = uv_async_init(loop, &poller->signal, uv__fsevents_poller_signal_cb);
  if (err != 0)
    goto signal_init_failed;

  uv__handle_unref(&poller->signal);
  return 0;

signal_init_failed:
  return err;
}


void uv__fsevents_poller_start(uv__fsevents_poller_t* poller) {
  poller->active = 1;
}


int uv__fsevents_poller_is_active(const uv__fsevents_poller_t* poller) {
  return poller->active;
}


int uv__fsevents_poller_signal(uv__fsevents_poller_t* poller) {
  if (poller->active == 0)
    return -1;

  return uv_async_send(&poller->signal);
}


void uv__fsevents_poller_on_signal_close(uv_handle_t* handle) {
  uv__fsevents_poller_t* poller;

  poller = container_of(handle, uv__fsevents_poller_t, signal);
  poller->destroy_cb(poller);
}


void uv__fsevents_poller_destroy(uv__fsevents_poller_t* poller,
                                 uv__fsevents_poller_destroy_cb cb) {
  uv__fsevents_poller_destroy_items(poller);
  uv_close((uv_handle_t*) &poller->signal, uv__fsevents_poller_on_signal_close);
}


void uv__fsevents_poller_destroy_items(uv__fsevents_poller_t* poller) {
  uv__fsevents_poller_item_t* item;
  uv__fsevents_poller_item_t* next;

  item = poller->items;
  while (item != NULL) {
    next = item->next;
    uv__fsevents_poller_item_destroy(item);
    item = next;
  }
  poller->items = NULL;
}


void uv__fsevents_poller_destroy_files(uv__fsevents_poller_file_t** files,
                                       unsigned int count) {
  unsigned int i;
  uv__fsevents_poller_file_t* file;

  for (i = 0; i < count; i++) {
    file = files[i];
    if (file->stat_waiting) {
      uv_cancel((uv_req_t*) &file->stat_req);
    } else {
      free(file->path);
      free(file);
    }
  }
  free(files);
}


void uv__fsevents_poller_signal_cb(uv_async_t* handle, int status) {
  uv__cf_loop_state_t* state;
  uv__fsevents_poller_t* poller;
  uv__fsevents_poller_item_t* item;
  QUEUE* q;
  uv_fs_event_t* curr;

  state = handle->loop->cf_state;
  poller = &state->fsevent_poller;

  /* Destroy previous items */
  uv__fsevents_poller_destroy_items(poller);

  /* Initialize new ones */
  QUEUE_FOREACH(q, &state->fsevent_handles) {
    curr = QUEUE_DATA(q, uv_fs_event_t, cf_member);
    item = uv__fsevents_poller_item_create(curr);
    if (item == NULL)
      abort();
  }
}


void uv__fsevents_on_poll_close(uv_handle_t* handle) {
  uv__fsevents_poller_item_t* item;

  item = container_of(handle, uv__fsevents_poller_item_t, poll);
  free(item);
}


uv__fsevents_poller_item_t* uv__fsevents_poller_item_create(
    uv_fs_event_t* handle) {
  int err;
  uv__fsevents_poller_item_t* item;

  item = calloc(1, sizeof(*item));
  if (item == NULL) {
    err = -ENOMEM;
    goto item_alloc_failed;
  }

  item->handle = handle;

  err = uv_fs_poll_init(handle->loop, &item->poll);
  if (err != 0)
    goto poll_init_failed;

  uv_unref((uv_handle_t*) &item->poll);

  err = uv__fsevents_poller_item_readdir(item);
  if (err != 0)
    goto readdir_failed;

  return item;

readdir_failed:
  uv_close((uv_handle_t*) &item->poll, uv__fsevents_on_poll_close);
  item = NULL;

poll_init_failed:
  free(item);

item_alloc_failed:
  uv__fsevents_poller_emit_err(handle, err);
  return NULL;
}


void uv__fsevents_poller_item_destroy(uv__fsevents_poller_item_t* item) {
  size_t i;
  uv__fsevents_poller_file_t** files[2];
  int count[2];

  uv_close((uv_handle_t*) &item->poll, uv__fsevents_on_poll_close);
  if (item->readdir_req != NULL) {
    item->readdir_req->data = NULL;
    uv_cancel((uv_req_t*) item->readdir_req);
  }

  files[0] = item->files;
  files[1] = item->prev_files;
  count[0] = item->count;
  count[1] = item->prev_count;

  for (i = 0; i < ARRAY_SIZE(files); i++) {
    if (files[i] == NULL)
      continue;

    uv__fsevents_poller_destroy_files(files[i], count[i]);
  }

  item->next = NULL;
  item->files = NULL;
  item->prev_files = NULL;
  item->count = 0;
  item->prev_count = 0;
  item->stats_waiting = 0;
}


void uv__fsevents_poller_emit_err(uv_fs_event_t* handle, int code) {
  if (handle->event_watcher.fd != -1) {
    handle->cb(handle, NULL, 0, code);
    handle->cb = uv__fsevents_poller_nop;
  }
}


void uv__fsevents_poller_emit_change(uv_fs_event_t* handle,
                                     const char* filename,
                                     int events) {
  if (handle->event_watcher.fd != -1)
    handle->cb(handle, filename, events, 0);
}


int uv__fsevents_poller_item_readdir(uv__fsevents_poller_item_t* item) {
  int err;
  uv_fs_t* req;

  assert(item->readdir_req == NULL);
  req = malloc(sizeof(*req));
  if (req == NULL)
    return -ENOMEM;

  err = uv_fs_readdir(item->handle->loop,
                      req,
                      item->handle->filename,
                      0,
                      uv__fsevents_poller_readdir_cb);
  if (err != 0) {
    free(req);
    return err;
  }

  req->data = item;
  item->readdir_req = req;
  return 0;
}


void uv__fsevents_poller_readdir_cb(uv_fs_t* req) {
  int err;
  uv__fsevents_poller_item_t* item;
  const char* dirname;
  char* name;
  char* path;
  char* names;
  unsigned int i;
  int dirlen;
  int len;

  item = req->data;
  if (req->result < 0 || item == NULL)
    goto fatal;

  /* Stop poller until all stats will be loaded */
  err = uv_fs_poll_stop(&item->poll);
  if (err != 0) {
    req->result = err;
    goto fatal;
  }

  assert(item->files == NULL);

  item->count = req->result;
  item->stats_waiting = item->count;
  item->files = calloc(item->count, sizeof(*item->files));

  if (item->files == NULL) {
    req->result = -ENOMEM;
    goto fatal;
  }

  /* Copy all file names */
  names = req->ptr;
  dirname = req->path;
  dirlen = strlen(dirname);
  for (i = 0; i < item->count; i++) {
    item->files[i] = calloc(1, sizeof(*item->files[i]));
    len = strlen(names);
    path = malloc(len + 1 + dirlen + 1);
    if (item->files[i] == NULL || path == NULL) {
      free(path);
      req->result = -ENOMEM;
      goto fatal;
    }
    name = path + dirlen + 1;

    /* Concatenate dirname + '/' + name */
    memcpy(path, dirname, dirlen);
    path[dirlen] = '/';
    memcpy(path + dirlen + 1, names, len + 1);

    item->files[i]->item = item;
    item->files[i]->name = name;
    item->files[i]->path = path;
    names += len + 1;
  }

  /* Request file stats */
  for (i = 0; i < item->count; i++) {
    item->files[i]->stat_req.data = item->files[i];
    err = uv_fs_stat(item->handle->loop,
                     &item->files[i]->stat_req,
                     item->files[i]->path,
                     uv__fsevents_poller_stat_cb);
    if (err != 0) {
      req->result = err;
      goto fatal;
    }
    item->files[i]->stat_waiting = 1;
  }

  if (item->stats_waiting == 0)
    uv__fsevents_poller_stats_done(item);

fatal:
  if (item != NULL)
    item->readdir_req = NULL;

  /* Emit error */
  if (req->result != UV_ECANCELED && req->result < 0)
    uv__fsevents_poller_emit_err(item->handle, req->result);

  free(req);
}


void uv__fsevents_poller_stat_cb(uv_fs_t* req) {
  uv__fsevents_poller_file_t* file;
  uv__fsevents_poller_item_t* item;

  file = req->data;
  file->stat_waiting = 0;
  item = file->item;

  /* Was cancelled - dealloc */
  if (req->result == UV_ECANCELED) {
    free(file->path);
    free(file);
    return;
  }

  /* Emit errors */
  if (req->result != 0)
    return uv__fsevents_poller_emit_err(item->handle, req->result);

  /* Save stats */
  memcpy(&file->stat, &req->statbuf, sizeof(file->stat));

  assert(item->stats_waiting > 0);
  if (--item->stats_waiting == 0)
    uv__fsevents_poller_stats_done(item);
}


void uv__fsevents_poller_stats_done(uv__fsevents_poller_item_t* item) {
  unsigned int i;
  unsigned int j;
  int cmp;
  int err;
  uv__fsevents_poller_file_t* prev;
  uv__fsevents_poller_file_t* next;

  err = uv_fs_poll_start(&item->poll,
                         uv__fsevents_poller_fs_poll_cb,
                         item->handle->filename,
                         POLL_INTERVAL);
  if (err != 0)
    goto fatal;

  /* Compare new files list to old one */
  if (item->prev_files != NULL) {
    i = 0;
    j = 0;
    while (i < item->prev_count && j < item->count) {
      prev = item->prev_files[i];
      next = item->files[j];
      cmp = strcmp(prev->path, next->path);

      if (cmp < 0) {
        /* File was removed */
        i++;
        uv__fsevents_poller_emit_change(item->handle, prev->name, UV_RENAME);
      } else if (cmp > 0) {
        /* File was created */
        j++;
        uv__fsevents_poller_emit_change(item->handle, next->name, UV_RENAME);
      } else {
        if (prev->stat.st_mtim.tv_sec != next->stat.st_mtim.tv_sec ||
            prev->stat.st_mtim.tv_nsec != next->stat.st_mtim.tv_nsec) {
          /* File was changed */
          uv__fsevents_poller_emit_change(item->handle, prev->name, UV_CHANGE);
        }
        i++;
        j++;
      }
    }

    /* Process rest */
    for (; i < item->prev_count; i++) {
      uv__fsevents_poller_emit_change(item->handle,
                                      item->prev_files[i]->name,
                                      UV_RENAME);
    }
    for (; j < item->count; j++) {
      uv__fsevents_poller_emit_change(item->handle,
                                      item->files[j]->name,
                                      UV_RENAME);
    }

    err = 0;

    /* Free previous entities and move next to them */
    uv__fsevents_poller_destroy_files(item->prev_files, item->prev_count);
  }

  item->prev_count = item->count;
  item->prev_files = item->files;
  item->files = NULL;
  item->count = 0;

fatal:
  /* Emit errors */
  if (err != 0)
    uv__fsevents_poller_emit_err(item->handle, err);
}


void uv__fsevents_poller_fs_poll_cb(uv_fs_poll_t* handle,
                                    int status,
                                    const uv_stat_t* prev,
                                    const uv_stat_t* curr) {
  int err;
  uv__fsevents_poller_item_t* item;

  item = container_of(handle, uv__fsevents_poller_item_t, poll);

  /* Emit errors */
  if (status != 0)
    return uv__fsevents_poller_emit_err(item->handle, status);

  /* Read it again, and for every file change - invoke callback */
  err = uv__fsevents_poller_item_readdir(item);
  if (err != 0)
    uv__fsevents_poller_emit_err(item->handle, err);
}


void uv__fsevents_poller_nop(uv_fs_event_t* handle,
                             const char* filename,
                             int events,
                             int status) {
  /* No-op */
}
