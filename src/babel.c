/*
 * babel - an infinite Library of Babel folder for Windows.
 *
 *   babel mount <folder>   project the library into <folder> (Ctrl+C to stop)
 *   babel path <file>      print where <file> lives inside the library
 *
 * Every folder holds 3364 two-character subfolders and one file named "file".
 * The path of folders leading to a "file" spells out its contents, and every
 * possible byte sequence appears at exactly one path.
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
#define ENTRY_COUNT (DIR_COUNT + 1)                   /* plus "file" */
#define FILE_NAME L"file"

static int alphabet_index(wchar_t c) {
  c = towupper(c);
  for (int i = 0; i < ALPHABET_LENGTH; i++) {
    if (ALPHABET[i] == c) return i;
  }
  return -1;
}

/* Unsigned big number, little-endian base 256. */
typedef struct {
  uint8_t *d;
  size_t len, cap;
} bignum;

static void bn_push(bignum *n, uint8_t v) {
  if (n->len == n->cap) {
    n->cap = n->cap ? n->cap * 2 : 16;
    n->d = realloc(n->d, n->cap);
    if (!n->d) abort();
  }
  n->d[n->len++] = v;
}

/* n = n * m + a */
static void bn_mul_add(bignum *n, uint32_t m, uint32_t a) {
  uint32_t carry = a;
  for (size_t i = 0; i < n->len; i++) {
    uint32_t v = n->d[i] * m + carry;
    n->d[i] = (uint8_t)v;
    carry = v >> 8;
  }
  for (; carry; carry >>= 8) bn_push(n, (uint8_t)carry);
}

static void bn_trim(bignum *n, size_t floor) {
  while (n->len > floor && n->d[n->len - 1] == 0) n->len--;
}

/*
 * A folder path is a number in bijective base DIR_COUNT (one digit per
 * folder, first folder most significant). The file's bytes are the same
 * number in bijective base 256, least significant byte first. Bijective
 * numerals have no zero digit, so leading zero bytes and empty files survive
 * the round trip.
 */
static void dirs_to_bytes(const int *dirs, size_t count, bignum *out) {
  bignum n = {0};
  for (size_t i = 0; i < count; i++) bn_mul_add(&n, DIR_COUNT, dirs[i] + 1);

  out->len = 0;
  size_t s = 0; /* n is n.d[s..len) */
  bn_trim(&n, s);
  while (s < n.len) {
    size_t i = s;
    while (n.d[i] == 0) n.d[i++] = 0xFF; /* n -= 1 */
    n.d[i]--;
    bn_push(out, n.d[s++]); /* emit n % 256, then n /= 256 */
    bn_trim(&n, s);
  }
  free(n.d);
}

/* The inverse: returns the folder indices, first folder first. */
static int *bytes_to_dirs(const uint8_t *bytes, size_t size, size_t *count) {
  bignum n = {0};
  uint32_t carry = 0;
  for (size_t i = 0; i < size; i++) {
    uint32_t v = bytes[i] + 1u + carry;
    bn_push(&n, (uint8_t)v);
    carry = v >> 8;
  }
  if (carry) bn_push(&n, (uint8_t)carry);
  bn_trim(&n, 0);

  int *dirs = NULL;
  size_t len = 0, cap = 0;
  while (n.len) {
    size_t i = 0;
    while (n.d[i] == 0) n.d[i++] = 0xFF; /* n -= 1 */
    n.d[i]--;
    uint32_t rem = 0; /* n /= DIR_COUNT, keeping the remainder */
    for (size_t j = n.len; j-- > 0;) {
      uint32_t v = (rem << 8) | n.d[j];
      n.d[j] = (uint8_t)(v / DIR_COUNT);
      rem = v % DIR_COUNT;
    }
    bn_trim(&n, 0);
    if (len == cap) {
      cap = cap ? cap * 2 : 16;
      dirs = realloc(dirs, cap * sizeof(int));
      if (!dirs) abort();
    }
    dirs[len++] = (int)rem; /* least significant folder comes out first */
  }
  free(n.d);
  for (size_t a = 0, b = len; a + 1 < b; a++, b--) {
    int t = dirs[a];
    dirs[a] = dirs[b - 1];
    dirs[b - 1] = t;
  }
  *count = len;
  return dirs;
}

static void dir_name(int index, wchar_t name[NAME_LENGTH + 1]) {
  for (int i = NAME_LENGTH - 1; i >= 0; i--) {
    name[i] = ALPHABET[index % ALPHABET_LENGTH];
    index /= ALPHABET_LENGTH;
  }
  name[NAME_LENGTH] = 0;
}

/*
 * Parses a path relative to the library root, such as "AB\!x\file".
 * Fills in the folder indices and whether it ends at a "file", and, when
 * canon is given, writes the path with its names in their stored case.
 * Returns FALSE if no such entry exists.
 */
static BOOL parse_path(const wchar_t *path, int **dirs, size_t *count,
                       BOOL *is_file, wchar_t *canon) {
  size_t path_len = wcslen(path);
  *dirs = malloc((path_len / 2 + 1) * sizeof(int));
  if (!*dirs) abort();
  *count = 0;
  *is_file = FALSE;
  if (path_len == 0) return TRUE; /* the root */

  const wchar_t *p = path;
  for (;;) {
    const wchar_t *end = wcschr(p, L'\\');
    size_t n = end ? (size_t)(end - p) : wcslen(p);
    wchar_t *out = canon ? canon + (p - path) : NULL;

    if (!end && n == wcslen(FILE_NAME) && _wcsnicmp(p, FILE_NAME, n) == 0) {
      if (out) wcscpy(out, FILE_NAME);
      *is_file = TRUE;
      return TRUE;
    }
    if (n != NAME_LENGTH) goto invalid;
    int index = 0;
    for (size_t i = 0; i < n; i++) {
      int c = alphabet_index(p[i]);
      if (c < 0) goto invalid;
      index = index * ALPHABET_LENGTH + c;
      if (out) out[i] = ALPHABET[c];
    }
    (*dirs)[(*count)++] = index;
    if (!end) {
      if (out) out[n] = 0;
      return TRUE;
    }
    if (out) out[n] = L'\\';
    p = end + 1;
  }

invalid:
  free(*dirs);
  *dirs = NULL;
  return FALSE;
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
static wchar_t entry_names[ENTRY_COUNT][NAME_LENGTH + 3];
static LARGE_INTEGER mount_time;

static int compare_names(const void *a, const void *b) {
  return prj.FileNameCompare((PCWSTR)a, (PCWSTR)b);
}

static void basic_info(PRJ_FILE_BASIC_INFO *info, BOOL is_file, INT64 size) {
  memset(info, 0, sizeof(*info));
  info->IsDirectory = !is_file;
  info->FileSize = is_file ? size : 0;
  info->CreationTime = info->LastAccessTime = mount_time;
  info->LastWriteTime = info->ChangeTime = mount_time;
  info->FileAttributes = is_file ? FILE_ATTRIBUTE_READONLY : FILE_ATTRIBUTE_DIRECTORY;
}

typedef struct enumeration {
  GUID id;
  size_t next;       /* index into entry_names */
  wchar_t *pattern;  /* NULL until the first request */
  INT64 file_size;   /* size of this folder's "file" */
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
  int *dirs;
  size_t count;
  BOOL is_file;
  if (!parse_path(cb->FilePathName, &dirs, &count, &is_file, NULL) || is_file)
    return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
  bignum bytes = {0};
  dirs_to_bytes(dirs, count, &bytes);
  free(dirs);
  free(bytes.d);

  enumeration *e = calloc(1, sizeof(*e));
  if (!e) return E_OUTOFMEMORY;
  e->id = *id;
  e->file_size = (INT64)bytes.len;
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
    BOOL is_file = wcscmp(name, FILE_NAME) == 0;
    PRJ_FILE_BASIC_INFO info;
    basic_info(&info, is_file, e->file_size);
    HRESULT hr = prj.FillDirEntryBuffer(name, &info, buffer);
    if (hr == HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER)) break; /* resume here */
    if (FAILED(hr)) return hr;
  }
  return S_OK;
}

static HRESULT CALLBACK get_placeholder_info(const PRJ_CALLBACK_DATA *cb) {
  int *dirs;
  size_t count;
  BOOL is_file;
  wchar_t *canon = malloc((wcslen(cb->FilePathName) + 1) * sizeof(wchar_t));
  if (!canon) return E_OUTOFMEMORY;
  if (!parse_path(cb->FilePathName, &dirs, &count, &is_file, canon)) {
    free(canon);
    return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
  }
  bignum bytes = {0};
  if (is_file) dirs_to_bytes(dirs, count, &bytes);

  PRJ_PLACEHOLDER_INFO info;
  memset(&info, 0, sizeof(info));
  basic_info(&info.FileBasicInfo, is_file, (INT64)bytes.len);
  HRESULT hr = prj.WritePlaceholderInfo(cb->NamespaceVirtualizationContext, canon, &info,
                                        sizeof(info));
  free(bytes.d);
  free(dirs);
  free(canon);
  return hr;
}

static HRESULT CALLBACK get_file_data(const PRJ_CALLBACK_DATA *cb, UINT64 offset,
                                      UINT32 length) {
  int *dirs;
  size_t count;
  BOOL is_file;
  if (!parse_path(cb->FilePathName, &dirs, &count, &is_file, NULL) || !is_file) {
    free(dirs);
    return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
  }
  bignum bytes = {0};
  dirs_to_bytes(dirs, count, &bytes);
  free(dirs);

  HRESULT hr = E_INVALIDARG;
  if (offset <= bytes.len && length <= bytes.len - offset) {
    void *buffer = prj.AllocateAlignedBuffer(cb->NamespaceVirtualizationContext, length);
    if (!buffer) {
      hr = E_OUTOFMEMORY;
    } else {
      if (length) memcpy(buffer, bytes.d + offset, length);
      hr = prj.WriteFileData(cb->NamespaceVirtualizationContext, &cb->DataStreamId,
                             buffer, offset, length);
      prj.FreeAlignedBuffer(buffer);
    }
  }
  free(bytes.d);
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

/* ------------------------------------------------------------------------ */
/* Finding a file's path                                                    */
/* ------------------------------------------------------------------------ */

static int find_path(const wchar_t *file) {
  FILE *f = _wfopen(file, L"rb");
  if (!f) {
    fwprintf(stderr, L"Could not open %ls.\n", file);
    return 1;
  }
  uint8_t *data = NULL;
  size_t size = 0, cap = 0, got;
  do {
    if (size == cap) {
      cap = cap ? cap * 2 : 4096;
      data = realloc(data, cap);
      if (!data) abort();
    }
    got = fread(data + size, 1, cap - size, f);
    size += got;
  } while (got);
  fclose(f);

  size_t count;
  int *dirs = bytes_to_dirs(data, size, &count);
  for (size_t i = 0; i < count; i++) {
    wchar_t name[NAME_LENGTH + 1];
    dir_name(dirs[i], name);
    wprintf(L"%ls\\", name);
  }
  wprintf(L"%ls\n", FILE_NAME);
  free(dirs);
  free(data);
  return 0;
}

static int usage(void) {
  fwprintf(stderr,
           L"usage:\n"
           L"  babel mount <folder>   open the library in <folder> (Ctrl+C to close)\n"
           L"  babel path <file>      print where <file> is inside the library\n");
  return 2;
}

int wmain(int argc, wchar_t **argv) {
  if (argc != 3) return usage();
  if (wcscmp(argv[1], L"mount") == 0) return mount(argv[2]);
  if (wcscmp(argv[1], L"path") == 0) return find_path(argv[2]);
  return usage();
}
