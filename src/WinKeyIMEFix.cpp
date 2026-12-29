// WinKeyIMEFix - Dual-mode Kenshi x64 plugin (Standalone Ogre3D + RE_Kenshi)
// Strips DISCL_NOWINKEY (0x10) from OIS64.dll's fallback keyboard cooperative
// level (0x16 -> 0x06) in memory so Win+Space / IME switching works normally
// inside Kenshi without modifying OIS64.dll on disk.
//
// Zero C++ runtime dependencies: pure Win32 + C runtime headers only.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static volatile LONG g_initState = 0; // 0=uninit, 1=init, 2=ready, 3=stopped
static FILE* g_logFile = NULL;
static uint8_t* g_patchAddr = NULL;
static int g_patched = 0;

// Unique 23-byte AOB in OIS64.dll .text (RVA 0xb5f3):
//   mov eax, [rcx+0xe0]
//   mov edx, 0x16          <-- byte +7: 0x16 -> 0x06 (remove DISCL_NOWINKEY)
//   cmp eax, 0
//   cmove eax, edx
//   mov [rcx+0xe0], eax
static const uint8_t kOisAob[23] = {
    0x8B, 0x81, 0xE0, 0x00, 0x00, 0x00,
    0xBA, 0x16, 0x00, 0x00, 0x00,
    0x83, 0xF8, 0x00,
    0x0F, 0x44, 0xC2,
    0x89, 0x81, 0xE0, 0x00, 0x00, 0x00
};

static void GetExeDir(char* outBuf, size_t outCap) {
    char path[MAX_PATH] = {0};
    DWORD len = GetModuleFileNameA(NULL, path, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        outBuf[0] = '\0';
        return;
    }
    char* lastSlash = strrchr(path, '\\');
    char* lastFwd   = strrchr(path, '/');
    if (lastFwd > lastSlash) lastSlash = lastFwd;
    if (lastSlash) *lastSlash = '\0';
    strncpy(outBuf, path, outCap - 1);
    outBuf[outCap - 1] = '\0';
}

static void LogMsg(const char* fmt, ...) {
    if (!g_logFile) return;
    SYSTEMTIME st;
    GetLocalTime(&st);
    fprintf(g_logFile, "[%02d:%02d:%02d.%03d] ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_logFile, fmt, ap);
    va_end(ap);
    fprintf(g_logFile, "\n");
    fflush(g_logFile);
}

static uint8_t* FindUniquePattern(HMODULE mod, const uint8_t* pat, size_t patLen, int* outCount) {
    *outCount = 0;
    if (!mod) return NULL;

    uint8_t* base = (uint8_t*)mod;
    IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return NULL;
    IMAGE_NT_HEADERS64* nt = (IMAGE_NT_HEADERS64*)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return NULL;

    IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    uint8_t* firstMatch = NULL;
    int count = 0;

    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if (!(sec[i].Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        if (!(sec[i].Characteristics & IMAGE_SCN_CNT_CODE)) continue;

        uint8_t* start = base + sec[i].VirtualAddress;
        size_t size = sec[i].Misc.VirtualSize;
        if (sec[i].SizeOfRawData && sec[i].SizeOfRawData < size) {
            size = sec[i].SizeOfRawData;
        }
        if (size < patLen) continue;

        size_t limit = size - patLen;
        for (size_t off = 0; off <= limit; ++off) {
            if (start[off] == pat[0] && memcmp(start + off, pat, patLen) == 0) {
                if (!firstMatch) firstMatch = start + off;
                ++count;
            }
        }
    }

    *outCount = count;
    return (count == 1) ? firstMatch : NULL;
}

static void InitializePlugin(const char* entrySource) {
    if (InterlockedCompareExchange(&g_initState, 1, 0) != 0) return;

    char exeDir[MAX_PATH] = {0};
    GetExeDir(exeDir, sizeof(exeDir));
    char logPath[MAX_PATH * 2];
    if (exeDir[0]) snprintf(logPath, sizeof(logPath), "%s\\WinKeyIMEFix.log", exeDir);
    else snprintf(logPath, sizeof(logPath), "WinKeyIMEFix.log");
    g_logFile = fopen(logPath, "w");

    LogMsg("WinKeyIMEFix v1.0 loaded via %s", entrySource);

    HMODULE hOis = GetModuleHandleA("OIS64.dll");
    if (!hOis) {
        LogMsg("ERROR: OIS64.dll not loaded in process; aborting safely.");
        InterlockedExchange(&g_initState, 2);
        return;
    }

    int matches = 0;
    uint8_t* hit = FindUniquePattern(hOis, kOisAob, sizeof(kOisAob), &matches);
    if (!hit) {
        LogMsg("ERROR: OIS64.dll AOB scan found %d matches (expected 1); aborting safely.", matches);
        InterlockedExchange(&g_initState, 2);
        return;
    }

    uint8_t* immByte = hit + 7;
    if (*immByte != 0x16) {
        LogMsg("INFO: Immediate byte at 0x%p is already 0x%02X (expected 0x16); skipping.", immByte, *immByte);
        InterlockedExchange(&g_initState, 2);
        return;
    }

    DWORD oldProt = 0;
    if (!VirtualProtect(immByte, 1, PAGE_EXECUTE_READWRITE, &oldProt)) {
        LogMsg("ERROR: VirtualProtect failed (err=%lu).", GetLastError());
        InterlockedExchange(&g_initState, 2);
        return;
    }

    *immByte = 0x06; // DISCL_NONEXCLUSIVE (0x02) | DISCL_FOREGROUND (0x04), without DISCL_NOWINKEY (0x10)
    DWORD dummy = 0;
    VirtualProtect(immByte, 1, oldProt, &dummy);
    FlushInstructionCache(GetCurrentProcess(), immByte, 1);

    g_patchAddr = immByte;
    g_patched = 1;
    LogMsg("Patched OIS64.dll default kbSettings at 0x%p (RVA=0x%llX): 0x16 -> 0x06 (removed DISCL_NOWINKEY).",
           immByte, (unsigned long long)(immByte - (uint8_t*)hOis));

    InterlockedExchange(&g_initState, 2);
}

static void ShutdownPlugin(void) {
    LONG state = InterlockedExchange(&g_initState, 3);
    if (state != 2) return;

    if (g_patched && g_patchAddr) {
        DWORD oldProt = 0;
        if (VirtualProtect(g_patchAddr, 1, PAGE_EXECUTE_READWRITE, &oldProt)) {
            *g_patchAddr = 0x16;
            DWORD dummy = 0;
            VirtualProtect(g_patchAddr, 1, oldProt, &dummy);
            FlushInstructionCache(GetCurrentProcess(), g_patchAddr, 1);
        }
        g_patched = 0;
        g_patchAddr = NULL;
    }

    LogMsg("WinKeyIMEFix unloaded cleanly.");
    if (g_logFile) {
        fclose(g_logFile);
        g_logFile = NULL;
    }
}

extern "C" __declspec(dllexport) void dllStartPlugin(void) {
    InitializePlugin("Ogre:dllStartPlugin");
}

extern "C" __declspec(dllexport) void dllStopPlugin(void) {
    ShutdownPlugin();
}

extern "C" void re_kenshi_start_plugin(void) {
    InitializePlugin("RE_Kenshi:startPlugin");
}

BOOL WINAPI DllMain(HINSTANCE hInst, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hInst);
    }
    return TRUE;
}
