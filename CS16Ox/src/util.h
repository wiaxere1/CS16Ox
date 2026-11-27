#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdint>
#include <algorithm>
#include <cmath>
#include <string>
#include <fstream>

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
}
