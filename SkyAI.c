#define WIN32_LEAN_AND_MEAN
#include <stdint.h>
#include <windows.h>
typedef unsigned char U;
typedef unsigned int I;
static U *base, ids[131072];
static WCHAR path[1024];
static I root;
static WCHAR *file(const WCHAR *name) {
  I i = root;
  while (*name)
    path[i++] = *name++;
  path[i] = 0;
  return path;
}
static void logline(const char *msg) {
  HANDLE f = CreateFileW(file(L"SkyAI.log"), GENERIC_WRITE, FILE_SHARE_READ, 0,
                         CREATE_ALWAYS, 0, 0);
  if (f != INVALID_HANDLE_VALUE) {
    DWORD n = 0, w;
    while (msg[n])
      n++;
    WriteFile(f, msg, n, &w, 0);
    CloseHandle(f);
  }
}
static I rd(U *p) {
  I x;
  __builtin_memcpy(&x, p, 4);
  return x;
}
#include "lz4.h"
static int badgeReady;
static const U badge[] = {
#include "badge.inc"
};
static const WCHAR atlas[] = L"asset\\dx11\\image\\icons.dds";
// CRC32 fingerprints the exact compressed Steam asset and the verified output.
static I crc(const U *b, I size) {
  I v = ~0u;
  while (size--) {
    v ^= *b++;
    for (int k = 0; k < 8; k++)
      v = (v >> 1) ^ (0xedb88320u & -(v & 1));
  }
  return ~v;
}
static int readAt(const WCHAR *name, LONGLONG pos, U *b, DWORD size) {
  HANDLE h = CreateFileW(file(name), GENERIC_READ, FILE_SHARE_READ, 0,
                         OPEN_EXISTING, 0, 0);
  if (h == INVALID_HANDLE_VALUE)
    return 0;
  LARGE_INTEGER offset;
  offset.QuadPart = pos;
  DWORD n;
  int ok = (pos || GetFileSize(h, 0) == size) &&
           SetFilePointerEx(h, offset, 0, FILE_BEGIN) &&
           ReadFile(h, b, size, &n, 0) && n == size;
  CloseHandle(h);
  return ok;
}
static int prepare(U *buf) {
  enum { rawSize = 1048724, originalSize = 348592, packedSize = 349868 };
  if (GetFileAttributesW(file(atlas)) != INVALID_FILE_ATTRIBUTES)
    return readAt(atlas, 0, buf, packedSize) &&
           crc(buf, packedSize) == 0xbec40282;
  // Steam 1.5.0, image.pac entry asset/dx11/image/icons.dds, one LZ4 block.
  if (!readAt(L"pac\\steam\\image.pac", 5027529283LL, buf, originalSize) ||
      crc(buf, originalSize) != 0x9c412c59)
    return 0;
  U *raw = buf + packedSize;
  if (LZ4_decompress_safe((char *)buf + 19, (char *)raw, originalSize - 27,
                          rawSize) != rawSize)
    return 0;
  // BC7, 12 x 12 blocks at pixel (480,480). Preserve all other icons.
  for (I y = 0; y < 12; y++)
    __builtin_memcpy(raw + 148 + (120 + y) * 4096 + 120 * 16, badge + 192 * y,
                     192);
  int n = LZ4_compress_default((char *)raw, (char *)buf + 19, rawSize,
                               packedSize - 27);
  if (n != packedSize - 27)
    return 0;
  __builtin_memcpy(buf + 15, &n, 4);
  // End marker and XXH32 for this exact patched atlas.
  __builtin_memcpy(buf + 19 + n, "\0\0\0\0\x35\xcb\x35\x73", 8);
  if (crc(buf, packedSize) != 0xbec40282)
    return 0;
  CreateDirectoryW(file(L"asset"), 0);
  CreateDirectoryW(file(L"asset\\dx11"), 0);
  CreateDirectoryW(file(L"asset\\dx11\\image"), 0);
  WCHAR tmp[1024];
  lstrcpyW(tmp, file(L"asset\\dx11\\image\\SkyAI.tmp"));
  HANDLE h = CreateFileW(tmp, GENERIC_WRITE, 0, 0, CREATE_NEW, 0, 0);
  if (h == INVALID_HANDLE_VALUE)
    return 0;
  DWORD written;
  int ok = WriteFile(h, buf, packedSize, &written, 0) && written == packedSize;
  CloseHandle(h);
  if (ok && MoveFileW(tmp, file(atlas)))
    return 1;
  DeleteFileW(tmp);
  return 0;
}
static void prepareBadge(void) {
  U *buf = VirtualAlloc(0, 2 * 1024 * 1024, MEM_COMMIT | MEM_RESERVE,
                        PAGE_READWRITE);
  if (buf) {
    badgeReady = prepare(buf);
    VirtualFree(buf, 0, MEM_RELEASE);
  }
}

// The JP pack uses nv followed by a chapter number.
static int indexTable(void) {
  HANDLE f = CreateFileW(file(L"table\\t_voice.tbl"), GENERIC_READ,
                         FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
  if (f == INVALID_HANDLE_VALUE)
    return 0;
  DWORD len = GetFileSize(f, 0), n = 0;
  int count = 0;
  U *b = len >= 88 && len < 33554432
             ? VirtualAlloc(0, len, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)
             : 0;
  if (b && ReadFile(f, b, len, &n, 0) && n == len && rd(b) == 0x4c425423 &&
      rd(b + 76) == 88 && rd(b + 80) == 40 && rd(b + 84) <= (len - 88) / 40) {
    for (I j = 0; j < rd(b + 84); j++) {
      U *r = b + 88 + 40 * j;
      I id = rd(r), o = rd(r + 8);
      if (id && id < sizeof ids && o < len - 3 && b[o] == 'n' &&
          b[o + 1] == 'v' && b[o + 2] >= '0' && b[o + 2] <= '9') {
        ids[id] = 1;
        count++;
      }
    }
  }
  if (b)
    VirtualFree(b, 0, MEM_RELEASE);
  CloseHandle(f);
  return count;
}
typedef uintptr_t (*SetText)(void *, const char *);
static SetText original;
#include "scan.inc"
static uintptr_t display(void *ui, const char *name, I id, uintptr_t source) {
  char decorated[256];
  if (name && *name && id < sizeof ids && ids[id] &&
      (source == 0 || source == (uintptr_t)(base + layout.callers[0]) ||
       source == (uintptr_t)(base + layout.callers[1]))) {
    U *settings = *(U **)(base + layout.settings);
    if (settings && !settings[0x623a32]) {
      I i = 0;
      while (i < 248 && name[i]) {
        decorated[i] = name[i];
        i++;
      }
      if (i < 248) {
        U *mgr = *(U **)(base + layout.manager);
        U *tex = mgr ? *(U **)(mgr + 0x6d0) : 0;
        if (badgeReady && tex && rd(tex + 0x1c) == 1024 &&
            rd(tex + 0x20) == 1024)
          __builtin_memcpy(decorated + i, " <I220>", 8);
        else
          __builtin_memcpy(decorated + i, " [AI]", 6);
        name = decorated;
      }
    }
  }
  return original(ui, name);
}
// R8D = voice id, R9 = caller return address (history uses tab number).
// At the two name setters the caller's [rsp+30] lies 0xc8 / 0xb8 above the
// thunk entry.
static const U load[3][16] = {{0x44, 0x8b, 0x84, 0x24, 0xc8, 0, 0, 0, 0x4c,
                               0x8b, 0x8c, 0x24, 0x90, 0, 0, 0},
                              {0x44, 0x8b, 0x84, 0x24, 0xb8, 0, 0, 0, 0x4c,
                               0x8b, 0x8c, 0x24, 0x80, 0, 0, 0},
                              {0x45, 0x89, 0xf0, 0x45, 0x8b, 0x8c, 0x24, 0x88,
                               0, 0, 0, 0x90, 0x90, 0x90, 0x90, 0x90}};
static const char *install(void) {
  const char *error = resolve();
  if (error) {
    logline(error);
    return " - inactive: missing, ambiguous or incompatible signature\r\n";
  }
  const I *sites = layout.sites;
  original = (SetText)(base + layout.setter);
  for (int i = 0; i < 3; i++) {
    U *p = base + sites[i];
    if (*p != 0xe8 || sites[i] + 5 + rd(p + 1) != layout.setter)
      return "Inactive: changed text call site\r\n";
  }
  if (!indexTable())
    return "Inactive: missing or incompatible JP voice table\r\n";
  prepareBadge();
  U *code = 0;
  for (uintptr_t delta = 0x1000000; delta < 0x70000000 && !code; delta += 65536)
    code = VirtualAlloc((void *)((uintptr_t)base + delta), 4096,
                        MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
  if (!code)
    return "Inactive: hook memory setup failed\r\n";
  DWORD old[3], tmp;
  for (int i = 0; i < 3; i++) {
    U *t = code + i * 32;
    __builtin_memcpy(t, load[i], 16);
    t[16] = 0x48;
    t[17] = 0xb8;
    uintptr_t addr = (uintptr_t)display;
    __builtin_memcpy(t + 18, &addr, 8);
    t[26] = 0xff;
    t[27] = 0xe0;
  }
  if (!VirtualProtect(code, 4096, PAGE_EXECUTE_READ, &tmp))
    return "Inactive: hook memory setup failed\r\n";
  FlushInstructionCache(GetCurrentProcess(), code, 4096);
  for (int i = 0; i < 3; i++) {
    if (!VirtualProtect(base + sites[i], 5, PAGE_EXECUTE_READWRITE, old + i)) {
      while (i-- > 0)
        VirtualProtect(base + sites[i], 5, old[i], &tmp);
      return "Inactive: hook memory setup failed\r\n";
    }
  }
  for (int i = 0; i < 3; i++) {
    U *p = base + sites[i];
    I disp = (I)((uintptr_t)(code + i * 32) - (uintptr_t)(p + 5));
    __builtin_memcpy(p + 1, &disp, 4);
    VirtualProtect(p, 5, old[i], &tmp);
    FlushInstructionCache(GetCurrentProcess(), p, 5);
  }
  return badgeReady ? "Ready: badge 220 JP dialogue + history\r\n"
                    : "Ready: text only (check atlas or PAC)\r\n";
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID reserved) {
  if (why != DLL_PROCESS_ATTACH)
    return TRUE;
  base = (U *)GetModuleHandleW(0);
  root = GetModuleFileNameW(h, path, 960);
  if (!root || root >= 960)
    return TRUE;
  while (root && path[root - 1] != 92)
    root--;
  logline(install());
  return TRUE;
}
