#include "hooks.h"
#include "menu.h"
#include "features.h"
#include "render.h"
#include "sdk.h"
#include "offsets.h"
#include "util.h"
#include <windows.h>
#include <gl/GL.h>
#include <atomic>
#include <cstring>

namespace hooks {
namespace {
    using WglSwapBuffersFn = BOOL(WINAPI*)(HDC);
    WglSwapBuffersFn oWglSwapBuffers = nullptr;
    void* g_swapTarget = nullptr;
    std::atomic<bool> g_installed{false};
    std::atomic<bool> g_fontReady{false};

    struct JmpHook {
        void* target = nullptr;
        unsigned char orig[5]{};
        bool active = false;

        bool Install(void* t, void* detour) {
            if (!t || !detour) return false;
            target = t;
            DWORD old{};
            if (!VirtualProtect(target, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
            memcpy(orig, target, 5);
            DWORD rel = reinterpret_cast<DWORD>(detour) - reinterpret_cast<DWORD>(target) - 5;
            unsigned char p[5] = {0xE9,0,0,0,0};
            memcpy(p + 1, &rel, 4);
            memcpy(target, p, 5);
            VirtualProtect(target, 5, old, &old);
            FlushInstructionCache(GetCurrentProcess(), target, 5);
            active = true;
            return true;
        }
        void Remove() {
            if (!active || !target) return;
            DWORD old{};
            if (VirtualProtect(target, 5, PAGE_EXECUTE_READWRITE, &old)) {
                memcpy(target, orig, 5);
                VirtualProtect(target, 5, old, &old);
                FlushInstructionCache(GetCurrentProcess(), target, 5);
            }
            active = false;
        }
    } g_swapHook;

    // --- CL_CreateMove hook ---
    using CL_CreateMoveFn = void(*)(float, sdk::UserCmd*, int);
    CL_CreateMoveFn oCL_CreateMove = nullptr;
    void* g_cmTarget = nullptr;
    JmpHook g_cmHook{};
    std::atomic<bool> g_cmInstalled{false};

    // --- HUD_PlayerMove hook (fallback movement/features) ---
    struct PlayMove { char pad[0xB8]; int flags; /* approx; real struct is large */ };
    using HUD_PlayerMoveFn = void(*)(void* ppmove, int server);
    HUD_PlayerMoveFn oHUD_PlayerMove = nullptr;
    void* g_pmTarget = nullptr;
    JmpHook g_pmHook{};
    std::atomic<bool> g_pmInstalled{false};

    void HK_CL_CreateMove(float frametime, sdk::UserCmd* cmd, int active) {
        g_cmHook.Remove();
        if (oCL_CreateMove) oCL_CreateMove(frametime, cmd, active);
        g_cmHook.Install(g_cmTarget, reinterpret_cast<void*>(&HK_CL_CreateMove));

        if (!cmd || !active) return;
        bool sendPacket = true;
        features::OnCreateMove(cmd, sendPacket);

        static bool tried = false;
        static bool* bSendPacket = nullptr;
        if (!tried) {
            tried = true;
            uintptr_t hw = util::Mod(off::MOD_HW);
            if (hw) {
                const uintptr_t candidates[] = { hw + 0x13B3FEC, hw + 0x131C520, hw + 0x11069F0, 0 };
                for (uintptr_t c : candidates) {
                    if (c < 0x10000) continue;
                    MEMORY_BASIC_INFORMATION mbi{};
                    if (VirtualQuery(reinterpret_cast<void*>(c), &mbi, sizeof(mbi)) && mbi.State == MEM_COMMIT) {
                        bSendPacket = reinterpret_cast<bool*>(c);
                        break;
                    }
                }
            }
        }
        if (bSendPacket) *bSendPacket = sendPacket;
    }

    void HK_HUD_PlayerMove(void* ppmove, int server) {
        g_pmHook.Remove();
        if (oHUD_PlayerMove) oHUD_PlayerMove(ppmove, server);
        g_pmHook.Install(g_pmTarget, reinterpret_cast<void*>(&HK_HUD_PlayerMove));
        features::OnPlayerMove(ppmove, server);
    }

    void* FindClientExport(const char* const* names) {
        HMODULE client = GetModuleHandleW(off::MOD_CLIENT);
        if (!client) return nullptr;
        for (int i = 0; names[i]; ++i) {
            void* p = reinterpret_cast<void*>(GetProcAddress(client, names[i]));
            if (p) return p;
        }
        return nullptr;
    }

    bool InstallCreateMove() {
        if (g_cmInstalled.load()) return true;
        const char* names[] = {"CL_CreateMove", "_CL_CreateMove", "CL_CreateMove@12", nullptr};
        g_cmTarget = FindClientExport(names);
        if (!g_cmTarget) return false;
        oCL_CreateMove = reinterpret_cast<CL_CreateMoveFn>(g_cmTarget);
        if (!g_cmHook.Install(g_cmTarget, reinterpret_cast<void*>(&HK_CL_CreateMove))) return false;
        g_cmInstalled.store(true);
        return true;
    }

    bool InstallPlayerMove() {
        if (g_pmInstalled.load()) return true;
        const char* names[] = {"HUD_PlayerMove", "_HUD_PlayerMove", "HUD_PlayerMove@8", nullptr};
        g_pmTarget = FindClientExport(names);
        if (!g_pmTarget) return false;
        oHUD_PlayerMove = reinterpret_cast<HUD_PlayerMoveFn>(g_pmTarget);
        if (!g_pmHook.Install(g_pmTarget, reinterpret_cast<void*>(&HK_HUD_PlayerMove))) return false;
        g_pmInstalled.store(true);
        return true;
    }

    void RemoveCreateMove() {
        if (!g_cmInstalled.load()) return;
        g_cmHook.Remove();
        g_cmInstalled.store(false);
    }

    void RemovePlayerMove() {
        if (!g_pmInstalled.load()) return;
        g_pmHook.Remove();
        g_pmInstalled.store(false);
    }

    BOOL WINAPI HkSwapBuffers(HDC hdc) {
        if (!g_fontReady.load() && hdc) {
            render::Init(hdc);
            g_fontReady.store(true);
        }

        static int cmTry = 0;
        if ((!g_cmInstalled.load() || !g_pmInstalled.load()) && cmTry < 600) {
            cmTry++;
            if (cmTry % 30 == 0) {
                if (!g_cmInstalled.load()) InstallCreateMove();
                if (!g_pmInstalled.load()) InstallPlayerMove();
            }
        }

        GLint vp[4]{};
        glGetIntegerv(GL_VIEWPORT, vp);
        sdk::Screen s{vp[2], vp[3]};
        if (s.w > 0 && s.h > 0) {
            render::Begin(s);
            features::OnDraw(s);
            menu::Draw(s);
            render::End();
        }

        g_swapHook.Remove();
        BOOL ret = oWglSwapBuffers(hdc);
        g_swapHook.Install(g_swapTarget, reinterpret_cast<void*>(&HkSwapBuffers));
        return ret;
    }
}

bool Install() {
    if (g_installed.load()) return true;
    HMODULE ogl = GetModuleHandleW(L"opengl32.dll");
    if (!ogl) ogl = LoadLibraryW(L"opengl32.dll");
    if (!ogl) return false;

    g_swapTarget = reinterpret_cast<void*>(GetProcAddress(ogl, "wglSwapBuffers"));
    if (!g_swapTarget) return false;
    oWglSwapBuffers = reinterpret_cast<WglSwapBuffersFn>(g_swapTarget);

    if (!g_swapHook.Install(g_swapTarget, reinterpret_cast<void*>(&HkSwapBuffers))) return false;

    // Best effort
    InstallCreateMove();

    g_installed.store(true);
    return true;
}

void Remove() {
    if (!g_installed.load()) return;
    RemoveCreateMove();
    RemovePlayerMove();
    g_swapHook.Remove();
    render::Shutdown();
    g_installed.store(false);
}

bool CreateMoveInstalled() { return g_cmInstalled.load(); }
bool PlayerMoveInstalled() { return g_pmInstalled.load(); }
void* SwapBuffersTarget() { return g_swapTarget; }
} // namespace hooks
