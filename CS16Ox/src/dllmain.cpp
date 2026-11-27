#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "hooks.h"
#include "config.h"

namespace {
    DWORD WINAPI InitThread(LPVOID mod) {
        for (int i = 0; i < 120; ++i) {
            if (GetModuleHandleW(L"hw.dll") && GetModuleHandleW(L"client.dll") && GetModuleHandleW(L"opengl32.dll"))
                break;
            Sleep(100);
        }

        config::Load(config::DefaultPath());

        if (!hooks::Install()) {
            MessageBoxW(nullptr,
                L"CS16OX hook kurulamadı.\nOpenGL/hook hedefi veya süreç durumu kontrol et.",
                L"CS16OX", MB_OK | MB_ICONERROR);
            FreeLibraryAndExitThread(static_cast<HMODULE>(mod), 0);
            return 0;
        }

        while (!(GetAsyncKeyState(VK_END) & 0x8000)) {
            Sleep(30);
        }

        config::Save(config::DefaultPath());
        hooks::Remove();
        Sleep(250);
        FreeLibraryAndExitThread(static_cast<HMODULE>(mod), 0);
        return 0;
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        HANDLE t = CreateThread(nullptr, 0, InitThread, hModule, 0, nullptr);
        if (t) CloseHandle(t);
    }
    return TRUE;
}
