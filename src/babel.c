/*
 * babel - an infinite Library of Babel folder of images for Windows.
 *
 *   babel mount <folder>   project the library into <folder> (Ctrl+C to stop)
 *
 * Every folder holds 3364 two-character subfolders and one image.bmp, a
 * 1280x1720 bitmap whose pixels are generated from the folder's path.
 * docs/index.html generates the same images in the browser.
 *
 * The library is served through the Windows Projected File System (ProjFS).
 * ProjectedFSLib.dll is loaded at runtime, so this file needs no Windows SDK
 * headers beyond <windows.h> and builds with MSVC or MinGW.
 */

#define WIN32_LEAN_AND_MEAN
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00 /* Windows 10: ProjFS and SRW locks */
#endif
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* ------------------------------------------------------------------------ */
/* The library's layout                                                     */
/* ------------------------------------------------------------------------ */

/*
 * Folder names may only use characters that are distinct on a
 * case-insensitive file system, so there is one letter case, and no space
 * or dot, which Windows strips from the end of a name.
 */
static const wchar_t ALPHABET[] =
    L"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!#$%&'()+,-;=@[]^_`{}~";
#define ALPHABET_LENGTH ((int)(sizeof(ALPHABET) / sizeof(wchar_t) - 1))
#define NAME_LENGTH 2
#define DIR_COUNT (ALPHABET_LENGTH * ALPHABET_LENGTH) /* subfolders per folder */
#define ENTRY_COUNT (DIR_COUNT + 1)                   /* plus the image */
#define FILE_NAME L"image.bmp"

#define IMAGE_WIDTH 1280
#define IMAGE_HEIGHT 1720
#define HEADER_SIZE 54
#define PIXEL_BYTES (IMAGE_WIDTH * 3 * IMAGE_HEIGHT) /* rows are 4-byte aligned already */
#define IMAGE_SIZE (HEADER_SIZE + PIXEL_BYTES)

static int alphabet_index(wchar_t c) {
  c = towupper(c);
  for (int i = 0; i < ALPHABET_LENGTH; i++) {
    if (ALPHABET[i] == c) return i;
  }
  return -1;
}

static void dir_name(int index, wchar_t name[NAME_LENGTH + 1]) {
  for (int i = NAME_LENGTH - 1; i >= 0; i--) {
    name[i] = ALPHABET[index % ALPHABET_LENGTH];
    index /= ALPHABET_LENGTH;
  }
  name[NAME_LENGTH] = 0;
}

static void put32(uint8_t *p, uint32_t v) {
  p[0] = (uint8_t)v;
  p[1] = (uint8_t)(v >> 8);
  p[2] = (uint8_t)(v >> 16);
  p[3] = (uint8_t)(v >> 24);
}

/*
 * Writes the IMAGE_SIZE bytes of the image in the folder named by seed, such
 * as "AB\!X" ("" at the root). The seed is hashed to 128 bits (cyrb128),
 * which start an sfc32 generator; its 32-bit outputs, little-endian, are the
 * bitmap's pixel bytes: bottom row first, blue-green-red. docs/index.html
 * must stay in step with this.
 */
static void write_image(const wchar_t *seed, size_t seed_len, uint8_t *out) {
  uint32_t h1 = 1779033703u, h2 = 3144134277u, h3 = 1013904242u, h4 = 2773480762u;
  for (size_t i = 0; i < seed_len; i++) {
    uint32_t k = seed[i];
    h1 = h2 ^ (h1 ^ k) * 597399067u;
    h2 = h3 ^ (h2 ^ k) * 2869860233u;
    h3 = h4 ^ (h3 ^ k) * 951274213u;
    h4 = h1 ^ (h4 ^ k) * 2716044179u;
  }
  h1 = (h3 ^ (h1 >> 18)) * 597399067u;
  h2 = (h4 ^ (h2 >> 22)) * 2869860233u;
  h3 = (h1 ^ (h3 >> 17)) * 951274213u;
  h4 = (h2 ^ (h4 >> 19)) * 2716044179u;
  h1 ^= h2 ^ h3 ^ h4;
  h2 ^= h1;
  h3 ^= h1;
  h4 ^= h1;

  memset(out, 0, HEADER_SIZE);
  out[0] = 'B';
  out[1] = 'M';
  put32(out + 2, IMAGE_SIZE);
  put32(out + 10, HEADER_SIZE);
  put32(out + 14, 40); /* BITMAPINFOHEADER */
  put32(out + 18, IMAGE_WIDTH);
  put32(out + 22, IMAGE_HEIGHT);
  out[26] = 1;  /* planes */
  out[28] = 24; /* bits per pixel */
  put32(out + 34, PIXEL_BYTES);
  put32(out + 38, 2835); /* 72 dpi */
  put32(out + 42, 2835);

  uint32_t a = h1, b = h2, c = h3, d = h4;
  for (size_t i = HEADER_SIZE; i < IMAGE_SIZE; i += 4) {
    uint32_t t = a + b + d;
    d++;
    a = b ^ (b >> 9);
    b = c + (c << 3);
    c = ((c << 21) | (c >> 11)) + t;
    put32(out + i, t);
  }
}

/*
 * Checks a path relative to the library root, such as "AB\!x\image.bmp",
 * and writes it to canon (as long as path) with its names in their stored
 * case. Returns FALSE if no such entry exists.
 */
static BOOL parse_path(const wchar_t *path, BOOL *is_file, wchar_t *canon) {
  *is_file = FALSE;
  canon[0] = 0;
  for (const wchar_t *p = path; *path;) {
    const wchar_t *end = wcschr(p, L'\\');
    size_t n = end ? (size_t)(end - p) : wcslen(p);
    wchar_t *out = canon + (p - path);

    if (!end && n == wcslen(FILE_NAME) && _wcsnicmp(p, FILE_NAME, n) == 0) {
      wcscpy(out, FILE_NAME);
      *is_file = TRUE;
      return TRUE;
    }
    if (n != NAME_LENGTH) return FALSE;
    for (size_t i = 0; i < n; i++) {
      int c = alphabet_index(p[i]);
      if (c < 0) return FALSE;
      out[i] = ALPHABET[c];
    }
    out[n] = end ? L'\\' : 0;
    if (!end) break;
    p = end + 1;
  }
  return TRUE;
}

/* ------------------------------------------------------------------------ */
/* The parts of projectedfslib.h this program uses                          */
/* ------------------------------------------------------------------------ */

typedef void *PRJ_CONTEXT;
typedef void *PRJ_DIR_ENTRY_BUFFER_HANDLE;
#define PRJ_PLACEHOLDER_ID_LENGTH 128
#define PRJ_CB_DATA_FLAG_ENUM_RESTART_SCAN 0x1

typedef struct {
  BOOLEAN IsDirectory;
  INT64 FileSize;
  LARGE_INTEGER CreationTime, LastAccessTime, LastWriteTime, ChangeTime;
  UINT32 FileAttributes;
} PRJ_FILE_BASIC_INFO;

typedef struct {
  UINT8 ProviderID[PRJ_PLACEHOLDER_ID_LENGTH];
  UINT8 ContentID[PRJ_PLACEHOLDER_ID_LENGTH];
} PRJ_PLACEHOLDER_VERSION_INFO;

typedef struct {
  PRJ_FILE_BASIC_INFO FileBasicInfo;
  struct { UINT32 EaBufferSize, OffsetToFirstEa; } EaInformation;
  struct { UINT32 SecurityBufferSize, OffsetToSecurityDescriptor; } SecurityInformation;
  struct { UINT32 StreamsInfoBufferSize, OffsetToFirstStreamInfo; } StreamsInformation;
  PRJ_PLACEHOLDER_VERSION_INFO VersionInfo;
  UINT8 VariableData[1];
} PRJ_PLACEHOLDER_INFO;

typedef struct {
  UINT32 Size;
  INT32 Flags;
  PRJ_CONTEXT NamespaceVirtualizationContext;
  INT32 CommandId;
  GUID FileId;
  GUID DataStreamId;
  PCWSTR FilePathName;
  PRJ_PLACEHOLDER_VERSION_INFO *VersionInfo;
  UINT32 TriggeringProcessId;
  PCWSTR TriggeringProcessImageFileName;
  void *InstanceContext;
} PRJ_CALLBACK_DATA;

typedef HRESULT(CALLBACK *PRJ_ENUM_CB)(const PRJ_CALLBACK_DATA *, const GUID *);
typedef HRESULT(CALLBACK *PRJ_GET_ENUM_CB)(const PRJ_CALLBACK_DATA *, const GUID *,
                                           PCWSTR, PRJ_DIR_ENTRY_BUFFER_HANDLE);
typedef HRESULT(CALLBACK *PRJ_PLACEHOLDER_CB)(const PRJ_CALLBACK_DATA *);
typedef HRESULT(CALLBACK *PRJ_FILE_DATA_CB)(const PRJ_CALLBACK_DATA *, UINT64, UINT32);

typedef struct {
  PRJ_ENUM_CB StartDirectoryEnumerationCallback;
  PRJ_ENUM_CB EndDirectoryEnumerationCallback;
  PRJ_GET_ENUM_CB GetDirectoryEnumerationCallback;
  PRJ_PLACEHOLDER_CB GetPlaceholderInfoCallback;
  PRJ_FILE_DATA_CB GetFileDataCallback;
  void *QueryFileNameCallback;  /* optional, unused */
  void *NotificationCallback;   /* optional, unused */
  void *CancelCommandCallback;  /* optional, unused */
} PRJ_CALLBACKS;

static struct {
  HRESULT(WINAPI *StartVirtualizing)(PCWSTR, const PRJ_CALLBACKS *, const void *,
                                     const void *, PRJ_CONTEXT *);
  void(WINAPI *StopVirtualizing)(PRJ_CONTEXT);
  HRESULT(WINAPI *MarkDirectoryAsPlaceholder)(PCWSTR, PCWSTR,
                                              const PRJ_PLACEHOLDER_VERSION_INFO *,
                                              const GUID *);
  HRESULT(WINAPI *WritePlaceholderInfo)(PRJ_CONTEXT, PCWSTR, const PRJ_PLACEHOLDER_INFO *,
                                        UINT32);
  void *(WINAPI *AllocateAlignedBuffer)(PRJ_CONTEXT, size_t);
  void(WINAPI *FreeAlignedBuffer)(void *);
  HRESULT(WINAPI *WriteFileData)(PRJ_CONTEXT, const GUID *, void *, UINT64, UINT32);
  HRESULT(WINAPI *FillDirEntryBuffer)(PCWSTR, PRJ_FILE_BASIC_INFO *,
                                      PRJ_DIR_ENTRY_BUFFER_HANDLE);
  BOOLEAN(WINAPI *FileNameMatch)(PCWSTR, PCWSTR);
  int(WINAPI *FileNameCompare)(PCWSTR, PCWSTR);
} prj;

static BOOL load_projfs(void) {
  HMODULE dll = LoadLibraryW(L"ProjectedFSLib.dll");
  if (!dll) return FALSE;
  FARPROC f;
#define LOAD(name)                                          \
  if (!(f = GetProcAddress(dll, "Prj" #name))) return FALSE; \
  memcpy(&prj.name, &f, sizeof(f))
  LOAD(StartVirtualizing);
  LOAD(StopVirtualizing);
  LOAD(MarkDirectoryAsPlaceholder);
  LOAD(WritePlaceholderInfo);
  LOAD(AllocateAlignedBuffer);
  LOAD(FreeAlignedBuffer);
  LOAD(WriteFileData);
  LOAD(FillDirEntryBuffer);
  LOAD(FileNameMatch);
  LOAD(FileNameCompare);
#undef LOAD
  return TRUE;
}

/* ------------------------------------------------------------------------ */
/* The ProjFS provider                                                      */
/* ------------------------------------------------------------------------ */

/* Fixed so that restarting on an existing folder reuses it. */
static const GUID INSTANCE_ID = {
    0xa02190bd, 0x114b, 0x437e, {0x89, 0x2a, 0x81, 0x84, 0x7c, 0xed, 0x77, 0xf4}};

/* Every folder lists the same names; ProjFS wants them in its sort order. */
static wchar_t entry_names[ENTRY_COUNT][NAME_LENGTH + 8];
static LARGE_INTEGER mount_time;

static int compare_names(const void *a, const void *b) {
  return prj.FileNameCompare((PCWSTR)a, (PCWSTR)b);
}

static void basic_info(PRJ_FILE_BASIC_INFO *info, BOOL is_file) {
  memset(info, 0, sizeof(*info));
  info->IsDirectory = !is_file;
  info->FileSize = is_file ? IMAGE_SIZE : 0;
  info->CreationTime = info->LastAccessTime = mount_time;
  info->LastWriteTime = info->ChangeTime = mount_time;
  info->FileAttributes = is_file ? FILE_ATTRIBUTE_READONLY : FILE_ATTRIBUTE_DIRECTORY;
}

/* parse_path on a callback's path; returns the canonical path or NULL. */
static wchar_t *callback_path(const PRJ_CALLBACK_DATA *cb, BOOL *is_file) {
  wchar_t *canon = malloc((wcslen(cb->FilePathName) + 1) * sizeof(wchar_t));
  if (canon && parse_path(cb->FilePathName, is_file, canon)) return canon;
  free(canon);
  return NULL;
}

typedef struct enumeration {
  GUID id;
  size_t next;       /* index into entry_names */
  wchar_t *pattern;  /* NULL until the first request */
  struct enumeration *link;
} enumeration;

static enumeration *enumerations;
static SRWLOCK enumerations_lock = SRWLOCK_INIT;

static enumeration *find_enumeration(const GUID *id) {
  AcquireSRWLockShared(&enumerations_lock);
  enumeration *e = enumerations;
  while (e && !IsEqualGUID(&e->id, id)) e = e->link;
  ReleaseSRWLockShared(&enumerations_lock);
  return e;
}

static HRESULT CALLBACK start_enumeration(const PRJ_CALLBACK_DATA *cb, const GUID *id) {
  BOOL is_file;
  wchar_t *canon = callback_path(cb, &is_file);
  free(canon);
  if (!canon || is_file) return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);

  enumeration *e = calloc(1, sizeof(*e));
  if (!e) return E_OUTOFMEMORY;
  e->id = *id;
  AcquireSRWLockExclusive(&enumerations_lock);
  e->link = enumerations;
  enumerations = e;
  ReleaseSRWLockExclusive(&enumerations_lock);
  return S_OK;
}

static HRESULT CALLBACK end_enumeration(const PRJ_CALLBACK_DATA *cb, const GUID *id) {
  (void)cb;
  AcquireSRWLockExclusive(&enumerations_lock);
  for (enumeration **p = &enumerations; *p; p = &(*p)->link) {
    if (IsEqualGUID(&(*p)->id, id)) {
      enumeration *e = *p;
      *p = e->link;
      free(e->pattern);
      free(e);
      break;
    }
  }
  ReleaseSRWLockExclusive(&enumerations_lock);
  return S_OK;
}

static HRESULT CALLBACK get_enumeration(const PRJ_CALLBACK_DATA *cb, const GUID *id,
                                        PCWSTR search, PRJ_DIR_ENTRY_BUFFER_HANDLE buffer) {
  enumeration *e = find_enumeration(id);
  if (!e) return E_INVALIDARG;

  if (cb->Flags & PRJ_CB_DATA_FLAG_ENUM_RESTART_SCAN) {
    e->next = 0;
    free(e->pattern);
    e->pattern = NULL;
  }
  if (!e->pattern) {
    e->pattern = _wcsdup(search ? search : L"");
    if (!e->pattern) return E_OUTOFMEMORY;
  }

  for (; e->next < ENTRY_COUNT; e->next++) {
    const wchar_t *name = entry_names[e->next];
    if (e->pattern[0] && !prj.FileNameMatch(name, e->pattern)) continue;
    PRJ_FILE_BASIC_INFO info;
    basic_info(&info, wcscmp(name, FILE_NAME) == 0);
    HRESULT hr = prj.FillDirEntryBuffer(name, &info, buffer);
    if (hr == HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER)) break; /* resume here */
    if (FAILED(hr)) return hr;
  }
  return S_OK;
}

static HRESULT CALLBACK get_placeholder_info(const PRJ_CALLBACK_DATA *cb) {
  BOOL is_file;
  wchar_t *canon = callback_path(cb, &is_file);
  if (!canon) return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
  PRJ_PLACEHOLDER_INFO info;
  memset(&info, 0, sizeof(info));
  basic_info(&info.FileBasicInfo, is_file);
  HRESULT hr = prj.WritePlaceholderInfo(cb->NamespaceVirtualizationContext, canon, &info,
                                        sizeof(info));
  free(canon);
  return hr;
}

static HRESULT CALLBACK get_file_data(const PRJ_CALLBACK_DATA *cb, UINT64 offset,
                                      UINT32 length) {
  BOOL is_file;
  wchar_t *canon = callback_path(cb, &is_file);
  if (!canon || !is_file || offset > IMAGE_SIZE || length > IMAGE_SIZE - offset) {
    free(canon);
    return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
  }
  /* The seed is the folder part: "AB\CD\image.bmp" -> "AB\CD", "image.bmp" -> "". */
  size_t len = wcslen(canon), file_len = wcslen(FILE_NAME);
  size_t seed_len = len > file_len ? len - file_len - 1 : 0;

  HRESULT hr = E_OUTOFMEMORY;
  uint8_t *image = malloc(IMAGE_SIZE);
  void *buffer = prj.AllocateAlignedBuffer(cb->NamespaceVirtualizationContext, length);
  if (image && buffer) {
    write_image(canon, seed_len, image);
    memcpy(buffer, image + offset, length);
    hr = prj.WriteFileData(cb->NamespaceVirtualizationContext, &cb->DataStreamId, buffer,
                           offset, length);
  }
  if (buffer) prj.FreeAlignedBuffer(buffer);
  free(image);
  free(canon);
  return hr;
}

static HANDLE stop_event;

static BOOL WINAPI on_console_event(DWORD type) {
  (void)type;
  SetEvent(stop_event);
  return TRUE;
}

static int mount(const wchar_t *folder) {
  wchar_t root[MAX_PATH];
  if (!GetFullPathNameW(folder, MAX_PATH, root, NULL)) {
    fwprintf(stderr, L"Invalid folder %ls.\n", folder);
    return 1;
  }
  if (!load_projfs()) {
    fwprintf(stderr,
             L"The Windows Projected File System (ProjFS) is not enabled.\n"
             L"Enable it from an administrator PowerShell, then try again:\n"
             L"  Enable-WindowsOptionalFeature -Online -FeatureName Client-ProjFS "
             L"-NoRestart\n");
    return 1;
  }

  for (int i = 0; i < DIR_COUNT; i++) dir_name(i, entry_names[i]);
  wcscpy(entry_names[DIR_COUNT], FILE_NAME);
  qsort(entry_names, ENTRY_COUNT, sizeof(entry_names[0]), compare_names);

  FILETIME now;
  GetSystemTimeAsFileTime(&now);
  mount_time.LowPart = now.dwLowDateTime;
  mount_time.HighPart = (LONG)now.dwHighDateTime;

  if (!CreateDirectoryW(root, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) {
    fwprintf(stderr, L"Could not create %ls (error %lu).\n", root, GetLastError());
    return 1;
  }
  /* Fails harmlessly if the folder is already our virtualization root. */
  HRESULT mark = prj.MarkDirectoryAsPlaceholder(root, NULL, NULL, &INSTANCE_ID);

  PRJ_CALLBACKS callbacks;
  memset(&callbacks, 0, sizeof(callbacks));
  callbacks.StartDirectoryEnumerationCallback = start_enumeration;
  callbacks.EndDirectoryEnumerationCallback = end_enumeration;
  callbacks.GetDirectoryEnumerationCallback = get_enumeration;
  callbacks.GetPlaceholderInfoCallback = get_placeholder_info;
  callbacks.GetFileDataCallback = get_file_data;

  PRJ_CONTEXT context;
  HRESULT hr = prj.StartVirtualizing(root, &callbacks, NULL, NULL, &context);
  if (FAILED(hr)) {
    fwprintf(stderr,
             L"Could not start the library in %ls (0x%08lx; marking the folder "
             L"returned 0x%08lx).\n"
             L"Use an empty folder, or one that babel created before.\n",
             root, (unsigned long)hr, (unsigned long)mark);
    return 1;
  }

  stop_event = CreateEventW(NULL, TRUE, FALSE, NULL);
  SetConsoleCtrlHandler(on_console_event, TRUE);
  wprintf(L"The library is open at %ls\nPress Ctrl+C to close it.\n", root);
  WaitForSingleObject(stop_event, INFINITE);
  prj.StopVirtualizing(context);
  wprintf(L"Closed.\n");
  return 0;
}

static int usage(void) {
  fwprintf(stderr, L"usage: babel mount <folder>   open the library in <folder> (Ctrl+C to close)\n");
  return 2;
}

int wmain(int argc, wchar_t **argv) {
  if (argc == 3 && wcscmp(argv[1], L"mount") == 0) return mount(argv[2]);
  return usage();
}
