#pragma once
#include <cstdint>

// ============================================================
// TEK OFFSET BLOĞU - CS 1.6 Steam/GoldSrc (32-bit)
// Sürüm değişince sadece burası. FILL = Cheat Engine/sig ile doğrula.
// ============================================================
namespace off {
    constexpr const wchar_t* MOD_HW     = L"hw.dll";
    constexpr const wchar_t* MOD_CLIENT = L"client.dll";
    constexpr const wchar_t* MOD_GAMEUI = L"gameui.dll";
    constexpr const wchar_t* MOD_OGL    = L"opengl32.dll";

    // hw.dll - cl_entity_t listesi ve local player
    // FILL: hw.dll içinde entity list referansı; yaygın Steam buildlerde değişir.
    constexpr uintptr_t HW_ENTITY_LIST  = 0x00601A60; // FILL
    constexpr uintptr_t HW_LOCAL_INDEX  = 0x005EC2F0; // FILL
    constexpr uintptr_t HW_VIEWANGLES   = 0x0;        // FILL, tercihen engine GetViewAngles

    // client.dll - gEngfuncs/cl_funcs
    constexpr uintptr_t CL_VIEWANGLES   = 0x0192B3A0; // FILL
    constexpr uintptr_t CL_PUNCHANGLE   = 0x0192B3AC; // FILL
    constexpr uintptr_t CL_TEAM         = 0x0100F8C4; // FILL

    // cl_entity_t stride/alanlar - FILL: sürümüne göre netleştir
    constexpr uintptr_t ENT_STRIDE      = 0x4F4;      // FILL
    constexpr uintptr_t ENT_CURSTATE    = 0x0;        // curstate genelde başta
    constexpr uintptr_t ENT_ORIGIN      = 0x38;       // curstate.origin - FILL
    constexpr uintptr_t ENT_ANGLES      = 0x44;       // curstate.angles - FILL
    constexpr uintptr_t ENT_HEALTH      = 0x1E0;      // curstate.health - FILL
    constexpr uintptr_t ENT_TEAM        = 0x1C8;      // curstate.team - FILL
    constexpr uintptr_t ENT_MSGNUM      = 0x8;        // curstate.messagenum - FILL
    constexpr uintptr_t ENT_ISPLAYER    = 0x4;        // player flag - FILL
    constexpr uintptr_t ENT_INDEX       = 0x0;        // index - FILL

    constexpr int MAX_EDICTS = 2048;
    constexpr int MAX_PLAYERS = 32;
}
