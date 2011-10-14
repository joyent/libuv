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

#include <assert.h>
#include <stdint.h>
#include <errno.h>

#include <pthread.h> /* Process title */

#include <CoreServices/CoreServices.h>
#include <CoreFoundation/CoreFoundation.h>
#include <Carbon/Carbon.h> /* Oh noes! See discussion blow at GetCurrentProcess */

#include <mach/mach.h>
#include <mach/mach_time.h>
#include <mach-o/dyld.h> /* _NSGetExecutablePath */
#include <sys/resource.h>
#include <sys/sysctl.h>
#include <unistd.h>  /* sysconf */


uint64_t uv_hrtime() {
  uint64_t time;
  Nanoseconds enano;
  time = mach_absolute_time(); 
  enano = AbsoluteToNanoseconds(*(AbsoluteTime *)&time);
  return (*(uint64_t *)&enano);
}


int uv_exepath(char* buffer, size_t* size) {
  uint32_t usize;
  int result;
  char* path;
  char* fullpath;

  if (!buffer || !size) {
    return -1;
  }

  usize = *size;
  result = _NSGetExecutablePath(buffer, &usize);
  if (result) return result;

  path = (char*)malloc(2 * PATH_MAX);
  fullpath = realpath(buffer, path);

  if (fullpath == NULL) {
    free(path);
    return -1;
  }

  strncpy(buffer, fullpath, *size);
  free(fullpath);
  *size = strlen(buffer);
  return 0;
}

double uv_get_free_memory(void) {
  vm_statistics_data_t info;
  mach_msg_type_number_t count = sizeof(info) / sizeof(integer_t);

  if (host_statistics(mach_host_self(), HOST_VM_INFO,
                      (host_info_t)&info, &count) != KERN_SUCCESS) {
    return -1;
  }

  return (double) info.free_count * sysconf(_SC_PAGESIZE);
}

double uv_get_total_memory(void) {
  uint64_t info;
  int which[] = {CTL_HW, HW_MEMSIZE};
  size_t size = sizeof(info);

  if (sysctl(which, 2, &info, &size, NULL, 0) < 0) {
    return -1;
  }

  return (double) info;
}

static pthread_mutex_t process_title_mutex_ = PTHREAD_MUTEX_INITIALIZER;
static char* process_title;
size_t uv_get_process_title(char* buffer, size_t size) {
  size_t result = 0;

  pthread_mutex_lock(&process_title_mutex_);

  if (process_title != NULL) result = uv__strlcpy(buffer, process_title, size);

  pthread_mutex_unlock(&process_title_mutex_);

  return result;
}

void uv_set_process_title(const char* title) {
  pthread_mutex_lock(&process_title_mutex_);

  static int symbol_lookup_status = 0; /* 1=ok, 2=unavailable */
  if (symbol_lookup_status == 2) {
    /* feature is unavailable */
    pthread_mutex_unlock(&process_title_mutex_);
    return;
  }

  if (process_title) free(process_title);
  process_title = strdup(title);

  /*
   * Warning: here be dragons! This is SPI reverse-engineered from WebKit's
   * plugin host, and could break at any time (although realistically it's only
   * likely to break in a new major release).
   * When 10.7 is available, check that this still works, and update this
   * comment for 10.8.
   */

  /* Private CFType used in these LaunchServices calls. */
  typedef CFTypeRef PrivateLSASN;
  typedef PrivateLSASN (*LSGetCurrentApplicationASNType)();
  typedef OSStatus (*LSSetApplicationInformationItemType)(int, PrivateLSASN,
                                                          CFStringRef,
                                                          CFStringRef,
                                                          CFDictionaryRef*);

  static LSGetCurrentApplicationASNType ls_get_current_application_asn_func =
      NULL;
  static LSSetApplicationInformationItemType
      ls_set_application_information_item_func = NULL;
  static CFStringRef ls_display_name_key = NULL;
  if (!symbol_lookup_status) {
    CFBundleRef launch_services_bundle =
        CFBundleGetBundleWithIdentifier(CFSTR("com.apple.LaunchServices"));
    if (!launch_services_bundle) {
      symbol_lookup_status = 2;
      pthread_mutex_unlock(&process_title_mutex_);
      return;
    }

    ls_get_current_application_asn_func =
        (LSGetCurrentApplicationASNType) (
            CFBundleGetFunctionPointerForName(
                launch_services_bundle, CFSTR("_LSGetCurrentApplicationASN")));
    if (!ls_get_current_application_asn_func) {
      symbol_lookup_status = 2;
      pthread_mutex_unlock(&process_title_mutex_);
      return;
    }

    ls_set_application_information_item_func =
        (LSSetApplicationInformationItemType) (
            CFBundleGetFunctionPointerForName(
                launch_services_bundle,
                CFSTR("_LSSetApplicationInformationItem")));
    if (!ls_set_application_information_item_func) {
      symbol_lookup_status = 2;
      pthread_mutex_unlock(&process_title_mutex_);
      return;
    }

    const CFStringRef* key_pointer = (const CFStringRef*) (
        CFBundleGetDataPointerForName(launch_services_bundle,
                                      CFSTR("_kLSDisplayNameKey")));
    ls_display_name_key = key_pointer ? *key_pointer : NULL;
    if (!ls_display_name_key) {
      symbol_lookup_status = 2;
      pthread_mutex_unlock(&process_title_mutex_);
      return;
    }

    /*
     * Internally, this call relies on the Mach ports that are started up by the
     * Carbon Process Manager.  In debug builds this usually happens due to how
     * the logging layers are started up; but in release, it isn't started in as
     * much of a defined order.  So if the symbols had to be loaded, go ahead
     * and force a call to make sure the manager has been initialized and hence
     * the ports are opened.
     */
    ProcessSerialNumber psn;
    GetCurrentProcess(&psn);
    symbol_lookup_status = 1; /* 1=ok */
  }

  PrivateLSASN asn = ls_get_current_application_asn_func();
  /* Constant used by WebKit; what exactly it means is unknown. */
  const int magic_session_constant = -2;
  CFStringRef process_name =
    CFStringCreateWithCString(NULL, title, kCFStringEncodingUTF8);
  OSErr err =
      ls_set_application_information_item_func(magic_session_constant, asn,
                                               ls_display_name_key,
                                               process_name,
                                               NULL /* optional out param */);

  pthread_mutex_unlock(&process_title_mutex_);
}

void uv_loadavg(double avg[3]) {
  struct loadavg info;
  size_t size = sizeof(info);
  int which[] = {CTL_VM, VM_LOADAVG};

  if (sysctl(which, 2, &info, &size, NULL, 0) < 0) return;

  avg[0] = (double) info.ldavg[0] / info.fscale;
  avg[1] = (double) info.ldavg[1] / info.fscale;
  avg[2] = (double) info.ldavg[2] / info.fscale;
}
