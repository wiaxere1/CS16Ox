#include "engine.h"
#include "offsets.h"
#include <windows.h>
#include <Psapi.h>
#include <cstring>
#include <cstdio>

#pragma comment(lib, "psapi.lib")

namespace engine {
namespace {
    hl::cl_enginefunc_t* g_eng = nullptr;
    using InitializeFn = void(__cdecl*)(hl::cl_enginefunc_t*, int);
    using HUDInitFn = int(__cdecl*)(void);
    InitializeFn oInitialize = nullptr;
    HUDInitFn oHUDInit = nullptr;
    void* g_initTarget = nullptr;
    void* g_hudInitTarget = nullptr;
    unsigned char g_initOrig[5]{};
    unsigned char g_hudOrig[5]{};
    bool g_initHooked = false;
    bool g_hudHooked = false;
    char g_note[96] = "engine: waiting";

    bool WriteJmp(void* target, void* detour, unsigned char orig[5]) {
        DWORD old{};
        if (!VirtualProtect(target, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
        memcpy(orig, target, 5);
        DWORD rel = (DWORD)((uintptr_t)detour - (uintptr_t)target - 5);
        unsigned char patch[5] = {0xE9, 0, 0, 0, 0};
        memcpy(patch + 1, &rel, 4);
        memcpy(target, patch, 5);
        VirtualProtect(target, 5, old, &old);
        FlushInstructionCache(GetCurrentProcess(), target, 5);
        return true;
    }

    void Restore(void* target, unsigned char orig[5], bool& hooked) {
        if (!hooked || !target) return;
        DWORD old{};
        if (VirtualProtect(target, 5, PAGE_EXECUTE_READWRITE, &old)) {
            memcpy(target, orig, 5);
            VirtualProtect(target, 5, old, &old);
            FlushInstructionCache(GetCurrentProcess(), target, 5);
        }
        hooked = false;
    }

    void Capture(hl::cl_enginefunc_t* p, const char* src) {
        if (g_eng || !p) return;
        MEMORY_BASIC_INFORMATION mbi{};
        auto ok = [&](void* fn) -> bool {
            return fn && VirtualQuery(fn, &mbi, sizeof(mbi)) && mbi.State == MEM_COMMIT;
        };
        if (!ok((void*)p->GetEntityByIndex) || !ok((void*)p->GetLocalPlayer) || !ok((void*)p->GetMaxClients)) return;
        g_eng = p;
        snprintf(g_note, sizeof(g_note), "engine: %s 0x%08X", src, (unsigned)(uintptr_t)g_eng);
    }

    void __cdecl HK_Initialize(hl::cl_enginefunc_t* peng, int ver) {
        Capture(peng, "Initialize");
        Restore(g_initTarget, g_initOrig, g_initHooked);
        if (oInitialize) oInitialize(peng, ver);
    }

    int __cdecl HK_HUD_Init(void) {
        Restore(g_hudInitTarget, g_hudOrig, g_hudHooked);
        int r = oHUDInit ? oHUDInit() : 0;
        return r;
    }
}

bool Init() {
    if (g_eng) return true;
    HMODULE cl = GetModuleHandleW(off::MOD_CLIENT);
    if (!cl) { snprintf(g_note, sizeof(g_note), "engine: no client.dll"); return false; }

    if (!g_initHooked) {
        const char* inames[] = {
            "Initialize", "_Initialize",
            "?Initialize@@YAXPAUcl_enginefuncs_s@@H@Z",
            "?Initialize@@YAXPAUcl_enginefunc_t@@H@Z",
            "HUD_Initialize", "VClientVGUI001_Initialize", nullptr
        };
        for (int i = 0; inames[i]; ++i) {
            void* p = (void*)GetProcAddress(cl, inames[i]);
            if (!p) continue;
            g_initTarget = p;
            oInitialize = (InitializeFn)p;
            g_initHooked = WriteJmp(p, (void*)&HK_Initialize, g_initOrig);
            if (g_initHooked) { snprintf(g_note, sizeof(g_note), "engine: hook %s", inames[i]); break; }
        }
    }

    if (!g_eng && !g_hudHooked) {
        void* p = (void*)GetProcAddress(cl, "HUD_Init");
        if (p) {
            g_hudInitTarget = p;
            oHUDInit = (HUDInitFn)p;
            g_hudHooked = WriteJmp(p, (void*)&HK_HUD_Init, g_hudOrig);
        }
    }

    // Late inject fallback: scan client.dll data for cl_enginefunc_t pointer table.
    if (!g_eng) {
        auto inHwText = [&](void* fn) -> bool {
            if (!fn) return false;
            static uintptr_t hwBase = 0, hwEnd = 0;
            if (!hwBase) {
                HMODULE hw = GetModuleHandleW(off::MOD_HW);
                if (!hw) return false;
                auto* dos = (IMAGE_DOS_HEADER*)hw;
                auto* nt = (IMAGE_NT_HEADERS*)((uintptr_t)hw + dos->e_lfanew);
                auto& sec = IMAGE_FIRST_SECTION(nt)[0]; // .text usually first; better scan all executable
                hwBase = (uintptr_t)hw;
                hwEnd = hwBase + nt->OptionalHeader.SizeOfImage;
                (void)sec;
            }
            uintptr_t v = (uintptr_t)fn;
            return v >= hwBase && v < hwEnd;
        };

        MODULEINFO mi{};
        HMODULE hCl = GetModuleHandleW(off::MOD_CLIENT);
        if (hCl && GetModuleInformation(GetCurrentProcess(), hCl, &mi, sizeof(mi))) {
            auto* base = (uintptr_t*)mi.lpBaseOfDll;
            size_t count = mi.SizeOfImage / sizeof(uintptr_t);
            for (size_t i = 0; i + 56 < count; ++i) {
                auto* t = (hl::cl_enginefunc_t*)(base + i);
                void* gebi = (void*)base[i + 53];
                void* glp  = (void*)base[i + 51];
                void* gmc  = (void*)base[i + 36];
                void* gva  = (void*)base[i + 34];
                void* sva  = (void*)base[i + 35];
                if (!inHwText(gebi) || !inHwText(glp) || !inHwText(gmc)) continue;
                if (!inHwText(gva) || !inHwText(sva)) continue;
                // sanity call GetMaxClients through pointer
                int m = 0;
                __try { m = ((int(__cdecl*)(void))gmc)(); } __except (EXCEPTION_EXECUTE_HANDLER) { m = 0; }
                if (m < 1 || m > 64) continue;
                g_eng = t;
                snprintf(g_note, sizeof(g_note), "engine: scan 0x%08X mc=%d", (unsigned)(uintptr_t)t, m);
                break;
            }
        }
    }

    if (!g_eng && !g_initHooked) snprintf(g_note, sizeof(g_note), "engine: not captured");
    return g_eng != nullptr;
}

hl::cl_enginefunc_t* Eng() { if (!g_eng) Init(); return g_eng; }

hl::cl_entity_t* GetEntity(int idx) {
    auto e = Eng();
    if (!e || !e->GetEntityByIndex) return nullptr;
    __try { return e->GetEntityByIndex(idx); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}

hl::cl_entity_t* GetLocal() {
    auto e = Eng();
    if (!e || !e->GetLocalPlayer) return nullptr;
    __try { return e->GetLocalPlayer(); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}

int MaxClients() {
    auto e = Eng();
    if (!e || !e->GetMaxClients) return 32;
    int m = 32;
    __try { m = e->GetMaxClients(); } __except (EXCEPTION_EXECUTE_HANDLER) { m = 32; }
    if (m < 1 || m > 32) m = 32;
    return m;
}

const char* StatusNote() { return g_note; }
} // namespace engine