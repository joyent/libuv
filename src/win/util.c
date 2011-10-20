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
#include <malloc.h>
#include <string.h>
#include <windows.h>

#include "uv.h"
#include "internal.h"
#include "Tlhelp32.h"


int uv_utf16_to_utf8(const wchar_t* utf16Buffer, size_t utf16Size,
    char* utf8Buffer, size_t utf8Size) {
  return WideCharToMultiByte(CP_UTF8,
                             0,
                             utf16Buffer,
                             utf16Size,
                             utf8Buffer,
                             utf8Size,
                             NULL,
                             NULL);
}


int uv_utf8_to_utf16(const char* utf8Buffer, wchar_t* utf16Buffer,
    size_t utf16Size) {
  return MultiByteToWideChar(CP_UTF8,
                             0,
                             utf8Buffer,
                             -1,
                             utf16Buffer,
                             utf16Size);
}


int uv_exepath(char* buffer, size_t* size) {
  int retVal;
  size_t utf16Size;
  wchar_t* utf16Buffer;

  if (!buffer || !size) {
    return -1;
  }

  utf16Buffer = (wchar_t*)malloc(sizeof(wchar_t) * *size);
  if (!utf16Buffer) {
    retVal = -1;
    goto done;
  }

  /* Get the path as UTF-16 */
  utf16Size = GetModuleFileNameW(NULL, utf16Buffer, *size - 1);
  if (utf16Size <= 0) {
    /* uv__set_sys_error(loop, GetLastError()); */
    retVal = -1;
    goto done;
  }

  utf16Buffer[utf16Size] = L'\0';

  /* Convert to UTF-8 */
  *size = uv_utf16_to_utf8(utf16Buffer, utf16Size, buffer, *size);
  if (!*size) {
    /* uv__set_sys_error(loop, GetLastError()); */
    retVal = -1;
    goto done;
  }

  buffer[*size] = '\0';
  retVal = 0;

done:
  if (utf16Buffer) {
    free(utf16Buffer);
  }

  return retVal;
}

void uv_loadavg(double avg[3]) {
  /* Can't be implemented */
  avg[0] = avg[1] = avg[2] = 0;
}


double uv_get_free_memory(void) {
  MEMORYSTATUSEX memory_status;
  memory_status.dwLength = sizeof(memory_status);

  if(!GlobalMemoryStatusEx(&memory_status))
  {
     return -1;
  }

  return (double)memory_status.ullAvailPhys;
}


double uv_get_total_memory(void) {
  MEMORYSTATUSEX memory_status;
  memory_status.dwLength = sizeof(memory_status);

  if(!GlobalMemoryStatusEx(&memory_status))
  {
    return -1;
  }

  return (double)memory_status.ullTotalPhys;
}


int uv_parent_pid() {
  int parent_pid = -1;
  HANDLE handle;
  PROCESSENTRY32 pe;
  int current_pid = GetCurrentProcessId();

  pe.dwSize = sizeof(PROCESSENTRY32);
  handle = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

  if (Process32First(handle, &pe)) {
    do {
      if (pe.th32ProcessID == current_pid) {
        parent_pid = pe.th32ParentProcessID;
        break;
      }
    } while( Process32Next(handle, &pe));
  }

  CloseHandle(handle);
  return parent_pid;
}

LPBYTE uv__query_reg_data(HKEY hKey, LPCTSTR lpValueName) {
  DWORD size = 4096;
  DWORD readSize = 0;
  LONG status = ERROR_MORE_DATA;
  LPBYTE data = NULL;

  do {
    if (readSize > size) {
      size = readSize;
    } else {
      size += 4096;
      readSize = size;
    }

    data = realloc(data, size);
    if (data == NULL) break;

    /* Handle realloc's fails */
    if (data == NULL) return NULL;

    status = RegQueryValueEx(hKey,
                             lpValueName,
                             NULL,
                             NULL,
                             data,
                             &readSize);
  } while (status == ERROR_MORE_DATA && size < 204800);

  if (status == ERROR_SUCCESS) {
    return data;
  } else {
    free(data);
    return NULL;
  }
}

DWORD uv__lookup_counter_title_index(char* table_, char* title) {
  char* table = table_;

  /* Skip first record and it's length */
  table += (strlen(table) + 1);
  table += (strlen(table) + 1);

  while (*table) {
    DWORD id = atoi(table);
    table += (strlen(table) + 1);

    /* If current string == title - return matching id */
    if (strcmp(table, title) == 0) return id;

    table += (strlen(table) + 1);
  }

  return -1;
}

uint64_t uv_uptime(void) {
  char * table;
  DWORD startupIndex;
  DWORD defCount;
  uint64_t uptime = -1;

  PPERF_DATA_BLOCK header;
  PPERF_OBJECT_TYPE object;
  PPERF_COUNTER_DEFINITION definition;

  /* Receive performance counters */
  header = (PPERF_DATA_BLOCK) uv__query_reg_data(HKEY_PERFORMANCE_DATA,
                                                 TEXT("2"));

  if (header == NULL) goto done;

  /* Receive performance counter's titles by ids */
  table = (char*) uv__query_reg_data(HKEY_PERFORMANCE_DATA,
                                           TEXT("Counter 009"));
  if (table == NULL) goto done;

  /* Find first object */
  object = (PPERF_OBJECT_TYPE) ((LPBYTE) header + header->HeaderLength);

  /* If we don't have any objects or object has no counters - return error */
  if (header->NumObjectTypes == 0 || object->NumCounters == 0) goto done;

  /* Find titleIndex of "System Up Time" */
  startupIndex = uv__lookup_counter_title_index(table, "System Up Time");

  /* Find first definition in object */
  definition = (PPERF_COUNTER_DEFINITION) ((LPBYTE) object +
                                           object->HeaderLength);

  /* Go through all object's definitions */
  defCount = object->NumCounters;

  while (defCount-- > 0) {

    /* And find "System Up Time" definition */
    if (definition->CounterNameTitleIndex == startupIndex) break;

    definition = (PPERF_COUNTER_DEFINITION) ((LPBYTE) definition +
                                             definition->ByteLength);
  }

  /* If left loop with `break` */
  if (defCount >= 0) {
    memcpy(&uptime,
           (LPBYTE) object + object->DefinitionLength +
           definition->CounterOffset,
           8);
    uptime = (object->PerfTime.QuadPart - uptime) / object->PerfFreq.QuadPart;
  }

done:
  if (header != NULL) free(header);
  if (table != NULL) free(table);
  return uptime;
}
