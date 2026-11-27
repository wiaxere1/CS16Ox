#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <Psapi.h>
#include <cstdint>
#include <algorithm>
#include <cmath>
#include <string>
#include <fstream>
#include <vector>

#pragma comment(lib, "psapi.lib")

namespace util {
    inline uintptr_t Mod(const wchar_t* name) {
        return reinterpret_cast<uintptr_t>(GetModuleHandleW(name));
    }

    template<typename T>
    inline bool Read(uintptr_t addr, T& out) {
        if (addr < 0x10000) return false;
        __try { out = *reinterpret_cast<T*>(addr); return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    template<typename T>
    inline bool Write(uintptr_t addr, const T& v) {
        if (addr < 0x10000) return false;
        __try { *reinterpret_cast<T*>(addr) = v; return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    inline float Clamp(float v, float lo, float hi) { return (std::max)(lo, (std::min)(v, hi)); }

    inline MODULEINFO ModInfo(const wchar_t* name) {
        MODULEINFO mi{};
        HMODULE m = GetModuleHandleW(name);
        if (m) GetModuleInformation(GetCurrentProcess(), m, &mi, sizeof(mi));
        return mi;
    }

    inline uintptr_t FindPattern(const wchar_t* mod, const char* pattern) {
        MODULEINFO mi = ModInfo(mod);
        if (!mi.lpBaseOfDll || !mi.SizeOfImage) return 0;
        auto base = reinterpret_cast<const unsigned char*>(mi.lpBaseOfDll);
        size_t size = mi.SizeOfImage;

        std::vector<int> bytes;
        for (const char* p = pattern; *p; ) {
            while (*p == ' ') ++p;
            if (!*p) break;
            if (*p == '?') { bytes.push_back(-1); ++p; if (*p == '?') ++p; }
            else {
                char* e = nullptr;
                long v = strtol(p, &e, 16);
                bytes.push_back(static_cast<int>(v & 0xFF));
                p = e;
            }
        }
        if (bytes.empty()) return 0;
        for (size_t i = 0; i + bytes.size() <= size; ++i) {
            bool ok = true;
            for (size_t j = 0; j < bytes.size(); ++j) {
                if (bytes[j] != -1 && base[i + j] != static_cast<unsigned char>(bytes[j])) { ok = false; break; }
            }
            if (ok) return reinterpret_cast<uintptr_t>(base + i);
        }
        return 0;
    }

    inline uintptr_t FollowRel32(uintptr_t instr, size_t offset) {
        // instr points to instruction; rel32 at instr+offset, next = instr+offset+4
        int32_t rel = 0;
        if (!Read(instr + offset, rel)) return 0;
        return instr + offset + 4 + rel;
    }
}
