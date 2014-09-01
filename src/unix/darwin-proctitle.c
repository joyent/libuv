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
#include "uv-common.h"

#include <dlfcn.h>
#include <errno.h>
#include <stdlib.h>

#include <TargetConditionals.h>

#if !TARGET_OS_IPHONE
# include <CoreFoundation/CoreFoundation.h>
# include <ApplicationServices/ApplicationServices.h>
# include <dispatch/dispatch.h>
# include <xpc/xpc.h>

#endif

static int uv__pthread_setname_np(const char* name) {
  int (*dynamic_pthread_setname_np)(const char* name);
  char namebuf[64];  /* MAXTHREADNAMESIZE */
  int err;

  /* pthread_setname_np() first appeared in OS X 10.6 and iOS 3.2. */
  dynamic_pthread_setname_np = dlsym(RTLD_DEFAULT, "pthread_setname_np");
  if (dynamic_pthread_setname_np == NULL)
    return -ENOSYS;

  strncpy(namebuf, name, sizeof(namebuf) - 1);
  namebuf[sizeof(namebuf) - 1] = '\0';

  err = dynamic_pthread_setname_np(namebuf);
  if (err)
    return -err;

  return 0;
}


#if !TARGET_OS_IPHONE && defined(MAC_OS_X_VERSION_10_9)
static uv_once_t xpc_once;
static dispatch_queue_t xpc_queue;
static xpc_connection_t xpc_conn;


/*
{
  "session": 186a4,
  "clientversion": u10900000,
  "command": 64
}
*/
static xpc_object_t uv__xpc_setup_msg() {
  static const char* keys[] = { "session", "clientversion", "command" };
  xpc_object_t values[ARRAY_SIZE(keys)];

  /* Session */
  values[0] = xpc_int64_create(0x186a4);
  /* Client version, NOTE: update it once new OSX version will be released */
  values[1] = xpc_uint64_create(0x10900000);
  /* Command */
  values[2] = xpc_int64_create(100);
  if (values[0] == NULL || values[1] == NULL || values[2] == NULL) {
    unsigned int i;

    for (i = 0; i < ARRAY_SIZE(values); i++)
      if (values[i] != NULL)
        xpc_release(values[i]);

    return NULL;
  }

  return xpc_dictionary_create(keys, values, ARRAY_SIZE(keys));
}


static void uv__xpc_init() {
  xpc_object_t msg;

  xpc_queue = dispatch_queue_create("com.libuv.proc-title",
                                    DISPATCH_QUEUE_SERIAL);
  if (xpc_queue == NULL)
    return;

  xpc_conn = xpc_connection_create_mach_service(
      "com.apple.coreservices.launchservicesd",
      xpc_queue,
      XPC_CONNECTION_MACH_SERVICE_PRIVILEGED);
  if (xpc_conn == NULL)
    return;

  // Just ignore all events
  xpc_connection_set_event_handler(xpc_conn, ^(xpc_object_t peer) {});
  xpc_connection_resume(xpc_conn);

  msg = uv__xpc_setup_msg();
  if (msg == NULL) {
    xpc_conn = NULL;
    return;
  }

  /* Setup connection */
  xpc_connection_send_message_with_reply(xpc_conn,
                                         msg,
                                         xpc_queue,
                                         ^(xpc_object_t reply) {
  });
  xpc_release(msg);
}


/*
{
  "deathport": <unknown>,
  "info": {
    "LSCheckInTime*": <date:138fde193afe2700>,
    "LSDisplayName": "node",
    "LSArchitecture": "x86_64",
    "CFBundleExecutablePath": "/usr/local/bin/node"
  },
  "command": 1f4,
  "apptaskport": <unknown>
}
*/
static xpc_object_t uv__xpc_checkin_msg(const char* title) {
  xpc_object_t msg;
  static const char* keys[] = { "command", "info" };
  xpc_object_t values[ARRAY_SIZE(keys)];
  xpc_object_t info;
  static const char* info_keys[] = {
    "LSCheckInTime*",
    "LSDisplayName",
    "LSArchitecture",
    "CFBundleExecutablePath"
  };
  xpc_object_t info_values[ARRAY_SIZE(info_keys)];
  char exepath[PATH_MAX];
  size_t exepath_len;

  exepath_len = sizeof(exepath);
  if (uv_exepath(exepath, &exepath_len) != 0)
    return NULL;

  /* Date */
  info_values[0] = xpc_date_create(uv_hrtime());
  /* Name */
  info_values[1] = xpc_string_create(title);
  /* Architecture */
#if defined(__x86_64__)
  info_values[2] = xpc_string_create("x86_64");
#else
  info_values[2] = xpc_string_create("i386");
#endif
  /* Executable path */
  info_values[3] = xpc_string_create(exepath);

  if (info_values[0] == NULL ||
      info_values[1] == NULL ||
      info_values[2] == NULL ||
      info_values[3] == NULL) {
    unsigned int i;

    for (i = 0; i < ARRAY_SIZE(info_values); i++)
      if (info_values[i] != NULL)
        xpc_release(info_values[i]);

    return NULL;
  }

  info = xpc_dictionary_create(info_keys, info_values, ARRAY_SIZE(info_keys));
  if (info == NULL) {
    xpc_release(info_values[0]);
    xpc_release(info_values[1]);
    xpc_release(info_values[2]);
    xpc_release(info_values[3]);
    return NULL;
  }

  values[0] = xpc_int64_create(500);
  values[1] = info;
  if (values[0] == NULL) {
    xpc_release(info);
    return NULL;
  }

  msg = xpc_dictionary_create(keys, values, ARRAY_SIZE(keys));
  if (msg == NULL) {
    xpc_release(values[0]);
    xpc_release(values[1]);
    return NULL;
  }

  return msg;
}


static int uv__xpc_set_title(const char* title) {
  xpc_object_t msg;

  uv_once(&xpc_once, uv__xpc_init);
  if (xpc_conn == NULL)
    return -ENOMEM;

  /* CheckIn */
  msg = uv__xpc_checkin_msg(title);
  if (msg == NULL)
    return -ENOMEM;
  xpc_connection_send_message_with_reply(xpc_conn,
                                         msg,
                                         xpc_queue,
                                         ^(xpc_object_t reply) {
  });
  xpc_release(msg);

  return 0;
}
#endif


int uv__set_process_title(const char* title) {
#if TARGET_OS_IPHONE
  return uv__pthread_setname_np(title);
#else
  CFStringRef (*pCFStringCreateWithCString)(CFAllocatorRef,
                                            const char*,
                                            CFStringEncoding);
  CFBundleRef (*pCFBundleGetBundleWithIdentifier)(CFStringRef);
  void *(*pCFBundleGetFunctionPointerForName)(CFBundleRef, CFStringRef);
  void* application_services_handle;
  void* core_foundation_handle;
  CFDictionaryRef (*pCFBundleGetInfoDictionary)(CFBundleRef);
  CFBundleRef (*pCFBundleGetMainBundle)(void);
  CFBundleRef hi_services_bundle;
  OSStatus (*pSetApplicationIsDaemon)(int);
  int err;

  err = -ENOENT;
  application_services_handle = dlopen("/System/Library/Frameworks/"
                                       "ApplicationServices.framework/"
                                       "Versions/A/ApplicationServices",
                                       RTLD_LAZY | RTLD_LOCAL);
  core_foundation_handle = dlopen("/System/Library/Frameworks/"
                                  "CoreFoundation.framework/"
                                  "Versions/A/CoreFoundation",
                                  RTLD_LAZY | RTLD_LOCAL);

  if (application_services_handle == NULL || core_foundation_handle == NULL)
    goto out;

  pCFStringCreateWithCString =
      dlsym(core_foundation_handle, "CFStringCreateWithCString");
  pCFBundleGetBundleWithIdentifier =
      dlsym(core_foundation_handle, "CFBundleGetBundleWithIdentifier");
  pCFBundleGetFunctionPointerForName =
      dlsym(core_foundation_handle, "CFBundleGetFunctionPointerForName");

  if (pCFStringCreateWithCString == NULL ||
      pCFBundleGetBundleWithIdentifier == NULL ||
      pCFBundleGetFunctionPointerForName == NULL) {
    goto out;
  }

#define S(s) pCFStringCreateWithCString(NULL, (s), kCFStringEncodingUTF8)

  pCFBundleGetInfoDictionary = dlsym(core_foundation_handle,
                                     "CFBundleGetInfoDictionary");
  pCFBundleGetMainBundle = dlsym(core_foundation_handle,
                                 "CFBundleGetMainBundle");
  if (pCFBundleGetInfoDictionary == NULL || pCFBundleGetMainBundle == NULL)
    goto out;

  /* Black 10.9 magic, to remove (Not responding) mark in Activity Monitor */
  hi_services_bundle =
      pCFBundleGetBundleWithIdentifier(S("com.apple.HIServices"));
  err = -ENOENT;
  if (hi_services_bundle == NULL)
    goto out;

  pSetApplicationIsDaemon = pCFBundleGetFunctionPointerForName(
      hi_services_bundle,
      S("SetApplicationIsDaemon"));
  if (pSetApplicationIsDaemon == NULL)
    goto out;

  /*
  if (pSetApplicationIsDaemon(1) != noErr)
    goto out;
   */

#if defined(MAC_OS_X_VERSION_10_9)
  err = uv__xpc_set_title(title);
  if (err != 0)
    goto out;
#endif

  uv__pthread_setname_np(title);  /* Don't care if it fails. */
  err = 0;

out:
  if (core_foundation_handle != NULL)
    dlclose(core_foundation_handle);

  if (application_services_handle != NULL)
    dlclose(application_services_handle);

  return err;
#endif  /* !TARGET_OS_IPHONE */
}
