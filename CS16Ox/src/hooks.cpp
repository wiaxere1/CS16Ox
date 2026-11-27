#include "hooks.h"
#include "menu.h"
#include "features.h"
#include "render.h"
#include "sdk.h"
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

    BOOL WINAPI HkSwapBuffers(HDC hdc) {
        if (!g_fontReady.load() && hdc) {
            render::Init(hdc);
            g_fontReady.store(true);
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
    g_installed.store(true);
    return true;
}

void Remove() {
    if (!g_installed.load()) return;
    g_swapHook.Remove();
    render::Shutdown();
    g_installed.store(false);
}
} // namespace hooks
