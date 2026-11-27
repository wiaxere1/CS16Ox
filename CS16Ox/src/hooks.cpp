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
    // Signature: void CL_CreateMove(float frametime, usercmd_s *cmd, int active)
    using CL_CreateMoveFn = void(*)(float, sdk::UserCmd*, int);
    CL_CreateMoveFn oCL_CreateMove = nullptr;
    void* g_cmTarget = nullptr;
    JmpHook g_cmHook{};
    std::atomic<bool> g_cmInstalled{false};

    void HK_CL_CreateMove(float frametime, sdk::UserCmd* cmd, int active) {
        // call original first
        g_cmHook.Remove();
        if (oCL_CreateMove) oCL_CreateMove(frametime, cmd, active);
        g_cmHook.Install(g_cmTarget, reinterpret_cast<void*>(&HK_CL_CreateMove));

        if (!cmd || !active) return;
        bool sendPacket = true;
        features::OnCreateMove(cmd, sendPacket);

        // sendPacket handling for silent aim: write to bSendPacket if we can find it.
        // bSendPacket is commonly in hw.dll; many builds: hw.dll+offset varies.
        // We try a few known patterns/locations; safe no-op if not found.
        static bool tried = false;
        static bool* bSendPacket = nullptr;
        if (!tried) {
            tried = true;
            uintptr_t hw = util::Mod(off::MOD_HW);
            if (hw) {
                // Common Steam build candidates - FILL: adjust for your build
                // These are guesses; the scan below is safer if added later.
                const uintptr_t candidates[] = {
                    hw + 0x13B3FEC, hw + 0x131C520, hw + 0x11069F0, 0
                };
                for (uintptr_t c : candidates) {
                    if (c < 0x10000) continue;
                    // heuristic: bSendPacket is a bool-like byte in writable memory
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

    void* FindCreateMove() {
        HMODULE client = GetModuleHandleW(off::MOD_CLIENT);
        if (!client) return nullptr;
        // Try common export names
        const char* names[] = {"CL_CreateMove", "_CL_CreateMove", "CL_CreateMove@12"};
        for (auto n : names) {
            void* p = reinterpret_cast<void*>(GetProcAddress(client, n));
            if (p) return p;
        }
        // Fallback: some builds export via index or different name; user may need FILL.
        return nullptr;
    }

    bool InstallCreateMove() {
        if (g_cmInstalled.load()) return true;
        g_cmTarget = FindCreateMove();
        if (!g_cmTarget) return false;
        oCL_CreateMove = reinterpret_cast<CL_CreateMoveFn>(g_cmTarget);
        if (!g_cmHook.Install(g_cmTarget, reinterpret_cast<void*>(&HK_CL_CreateMove))) return false;
        g_cmInstalled.store(true);
        return true;
    }

    void RemoveCreateMove() {
        if (!g_cmInstalled.load()) return;
        g_cmHook.Remove();
        g_cmInstalled.store(false);
    }

    BOOL WINAPI HkSwapBuffers(HDC hdc) {
        if (!g_fontReady.load() && hdc) {
            render::Init(hdc);
            g_fontReady.store(true);
        }

        // Try install CreateMove lazily (client.dll may load late)
        static int cmTry = 0;
        if (!g_cmInstalled.load() && cmTry < 300) {
            cmTry++;
            if (cmTry % 30 == 0) InstallCreateMove();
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
    g_swapHook.Remove();
    render::Shutdown();
    g_installed.store(false);
}

bool CreateMoveInstalled() { return g_cmInstalled.load(); }
void* SwapBuffersTarget() { return g_swapTarget; }
} // namespace hooks
