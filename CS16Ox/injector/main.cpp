#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <cstdio>
#include <string>

namespace {

DWORD FindProcessId(const wchar_t* exe) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    DWORD pid = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, exe) == 0) {
                pid = pe.th32ProcessID;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

bool EnableDebugPrivilege() {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token))
        return false;
    TOKEN_PRIVILEGES tp{};
    tp.PrivilegeCount = 1;
    if (!LookupPrivilegeValueW(nullptr, SE_DEBUG_NAME, &tp.Privileges[0].Luid)) {
        CloseHandle(token);
        return false;
    }
    tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    BOOL ok = AdjustTokenPrivileges(token, FALSE, &tp, sizeof(tp), nullptr, nullptr);
    CloseHandle(token);
    return ok && GetLastError() == ERROR_SUCCESS;
}

std::wstring FullPath(const wchar_t* path) {
    wchar_t buf[MAX_PATH]{};
    DWORD n = GetFullPathNameW(path, MAX_PATH, buf, nullptr);
    if (n == 0 || n >= MAX_PATH) return {};
    return buf;
}

} // namespace

int wmain(int argc, wchar_t** argv) {
    const wchar_t* dllArg = (argc >= 2) ? argv[1] : L"cs16ox.dll";
    const wchar_t* procArg = (argc >= 3) ? argv[2] : L"hl.exe";

    std::wstring dll = FullPath(dllArg);
    if (dll.empty()) {
        fwprintf(stderr, L"[!] DLL yolu çözülemedi\n");
        return 1;
    }
    DWORD attr = GetFileAttributesW(dll.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES) {
        fwprintf(stderr, L"[!] DLL bulunamadı: %ls\n", dll.c_str());
        return 1;
    }

    EnableDebugPrivilege();
    DWORD pid = FindProcessId(procArg);
    if (!pid) {
        fwprintf(stderr, L"[!] Hedef süreç bulunamadı: %ls\n", procArg);
        return 1;
    }

    HANDLE proc = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
                              PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
                              FALSE, pid);
    if (!proc) {
        fwprintf(stderr, L"[!] OpenProcess başarısız: %lu\n", GetLastError());
        return 1;
    }

    SIZE_T bytes = (dll.size() + 1) * sizeof(wchar_t);
    void* remote = VirtualAllocEx(proc, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote) {
        fwprintf(stderr, L"[!] VirtualAllocEx başarısız: %lu\n", GetLastError());
        CloseHandle(proc);
        return 1;
    }

    if (!WriteProcessMemory(proc, remote, dll.c_str(), bytes, nullptr)) {
        fwprintf(stderr, L"[!] WriteProcessMemory başarısız: %lu\n", GetLastError());
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return 1;
    }

    HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
    auto loadLib = reinterpret_cast<LPTHREAD_START_ROUTINE>(
        GetProcAddress(k32, "LoadLibraryW"));
    if (!loadLib) {
        fwprintf(stderr, L"[!] LoadLibraryW bulunamadı\n");
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return 1;
    }

    HANDLE th = CreateRemoteThread(proc, nullptr, 0, loadLib, remote, 0, nullptr);
    if (!th) {
        fwprintf(stderr, L"[!] CreateRemoteThread başarısız: %lu\n", GetLastError());
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return 1;
    }

    WaitForSingleObject(th, 5000);
    DWORD exitCode = 0;
    GetExitCodeThread(th, &exitCode);
    CloseHandle(th);
    VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
    CloseHandle(proc);

    if (exitCode == 0) {
        fwprintf(stderr, L"[!] Uzaktan LoadLibrary başarısız oldu\n");
        return 1;
    }

    wprintf(L"[+] Enjekte edildi. PID=%lu modül=0x%p\n", pid, reinterpret_cast<void*>(static_cast<uintptr_t>(exitCode)));
    return 0;
}
