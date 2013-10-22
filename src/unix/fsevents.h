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

#ifndef UV_UNIX_FSEVENTS_H_
#define UV_UNIX_FSEVENTS_H_

#if !defined(__APPLE__)
# error "fsevents.h should be included only on OSX"
#endif

#include <CoreServices/CoreServices.h>

typedef struct uv__cf_loop_state_s uv__cf_loop_state_t;
typedef struct uv__fsevents_poller_s uv__fsevents_poller_t;
typedef struct uv__fsevents_poller_item_s uv__fsevents_poller_item_t;
typedef struct uv__fsevents_poller_file_s uv__fsevents_poller_file_t;
typedef void (*uv__fsevents_poller_destroy_cb)(uv__fsevents_poller_t*);

struct uv__fsevents_poller_s {
  uv_loop_t* loop;
  uv_async_t signal;

  /* Each poller item represents uv_fs_event_t handle and directory watcher */
  uv__fsevents_poller_item_t* items;

  /* 1 - if started, 0 - if not */
  int active;

  uv__fsevents_poller_destroy_cb destroy_cb;
};

struct uv__cf_loop_state_s {
  CFRunLoopRef loop;
  CFRunLoopSourceRef signal_source;
  int fsevent_need_reschedule;
  FSEventStreamRef fsevent_stream;
  uv_sem_t fsevent_sem;
  uv_mutex_t fsevent_mutex;
  void* fsevent_handles[2];
  int fsevent_handle_count;

  uv__fsevents_poller_t fsevent_poller;
};

struct uv__fsevents_poller_item_s {
  /* Singly-linked list of items */
  uv__fsevents_poller_item_t* next;

  uv_fs_event_t* handle;
  uv_fs_t* readdir_req;
  uv_fs_poll_t* poll;

  /* Current list of files */
  unsigned int count;
  uv__fsevents_poller_file_t** files;

  /* List of previously-observed files */
  unsigned int prev_count;
  uv__fsevents_poller_file_t** prev_files;

  /* Number of files, waiting for uv_fs_stat() completion */
  unsigned int stats_waiting;
};

struct uv__fsevents_poller_file_s {
  uv__fsevents_poller_item_t* item;

  /* Filename */
  char* name;

  /* Full path to file (including name) */
  char* path;

  /* Stat request */
  uv_fs_t stat_req;

  /* Stat data */
  uv_stat_t stat;

  /* 1 - if uv_fs_stat() isn't finished yet, 0 - otherwise */
  int stat_waiting;
};

int uv__fsevents_init(uv_fs_event_t* handle);
int uv__fsevents_close(uv_fs_event_t* handle);
void uv__fsevents_loop_delete(uv_loop_t* loop);

int uv__fsevents_poller_init(uv_loop_t* loop, uv__fsevents_poller_t* poller);
int uv__fsevents_poller_is_active(const uv__fsevents_poller_t* poller);
void uv__fsevents_poller_start(uv__fsevents_poller_t* poller);
int uv__fsevents_poller_signal(uv__fsevents_poller_t* poller);
void uv__fsevents_poller_destroy(uv__fsevents_poller_t* poller,
                                 uv__fsevents_poller_destroy_cb cb);

/* OSX < 10.7 has no file events, polyfill them */
#ifndef MAC_OS_X_VERSION_10_7

static const int kFSEventStreamCreateFlagFileEvents = 0x00000010;
static const int kFSEventStreamEventFlagItemCreated = 0x00000100;
static const int kFSEventStreamEventFlagItemRemoved = 0x00000200;
static const int kFSEventStreamEventFlagItemInodeMetaMod = 0x00000400;
static const int kFSEventStreamEventFlagItemRenamed = 0x00000800;
static const int kFSEventStreamEventFlagItemModified = 0x00001000;
static const int kFSEventStreamEventFlagItemFinderInfoMod = 0x00002000;
static const int kFSEventStreamEventFlagItemChangeOwner = 0x00004000;
static const int kFSEventStreamEventFlagItemXattrMod = 0x00008000;
static const int kFSEventStreamEventFlagItemIsFile = 0x00010000;
static const int kFSEventStreamEventFlagItemIsDir = 0x00020000;
static const int kFSEventStreamEventFlagItemIsSymlink = 0x00040000;

#endif /* __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ < 1070 */

#endif /* UV_UNIX_FSEVENTS_H_ */
