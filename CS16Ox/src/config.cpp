#include "config.h"
#include <windows.h>
#include <shlobj.h>
#include <cstdio>
#include <cstring>

Config g_cfg{};

namespace config {
namespace {
    template<typename T>
    void W(FILE* f, const char* k, const T& v);
    template<> void W<bool>(FILE* f, const char* k, const bool& v) { fprintf(f, "%s=%d\n", k, v ? 1 : 0); }
    template<> void W<int>(FILE* f, const char* k, const int& v) { fprintf(f, "%s=%d\n", k, v); }
    template<> void W<float>(FILE* f, const char* k, const float& v) { fprintf(f, "%s=%.6f\n", k, v); }

    bool ReadLineKV(const char* line, char* k, size_t ks, char* v, size_t vs) {
        const char* eq = strchr(line, '=');
        if (!eq) return false;
        size_t kl = static_cast<size_t>(eq - line);
        if (kl == 0 || kl >= ks) return false;
        memcpy(k, line, kl); k[kl] = 0;
        strncpy_s(v, vs, eq + 1, _TRUNCATE);
        for (char* p = v; *p; ++p) if (*p == '\r' || *p == '\n') { *p = 0; break; }
        return true;
    }
}

std::string DefaultPath() {
    char tmp[MAX_PATH]{};
    DWORD n = GetTempPathA(MAX_PATH, tmp);
    if (n == 0 || n >= MAX_PATH) return "cs16ox.cfg";
    std::string p(tmp);
    p += "cs16ox.cfg";
    return p;
}

bool Save(const std::string& path) {
    FILE* f = nullptr;
    fopen_s(&f, path.c_str(), "wt");
    if (!f) return false;
    W(f, "menuOpen", g_cfg.menuOpen);
    W(f, "espEnabled", g_cfg.espEnabled);
    W(f, "espBox", g_cfg.espBox);
    W(f, "espCorner", g_cfg.espCorner);
    W(f, "espFilled", g_cfg.espFilled);
    W(f, "espHealth", g_cfg.espHealth);
    W(f, "espArmor", g_cfg.espArmor);
    W(f, "espName", g_cfg.espName);
    W(f, "espWeapon", g_cfg.espWeapon);
    W(f, "espDistance", g_cfg.espDistance);
    W(f, "espSnapline", g_cfg.espSnapline);
    W(f, "espHeadDot", g_cfg.espHeadDot);
    W(f, "espFovCircle", g_cfg.espFovCircle);
    W(f, "espTeamCheck", g_cfg.espTeamCheck);
    W(f, "espMaxDist", g_cfg.espMaxDist);
    W(f, "aimEnabled", g_cfg.aimEnabled);
    W(f, "aimSilent", g_cfg.aimSilent);
    W(f, "aimTeamCheck", g_cfg.aimTeamCheck);
    W(f, "aimDrawFov", g_cfg.aimDrawFov);
    W(f, "aimFov", g_cfg.aimFov);
    W(f, "aimSmooth", g_cfg.aimSmooth);
    W(f, "aimRcs", g_cfg.aimRcs);
    W(f, "aimRcsScale", g_cfg.aimRcsScale);
    W(f, "bhop", g_cfg.bhop);
    W(f, "triggerbot", g_cfg.triggerbot);
    W(f, "crosshair", g_cfg.crosshair);
    W(f, "watermark", g_cfg.watermark);
    fclose(f);
    return true;
}

bool Load(const std::string& path) {
    FILE* f = nullptr;
    fopen_s(&f, path.c_str(), "rt");
    if (!f) return false;
    char line[256]{}, k[128]{}, v[128]{};
    while (fgets(line, sizeof(line), f)) {
        if (!ReadLineKV(line, k, sizeof(k), v, sizeof(v))) continue;
        auto B = [&](bool& dst) { dst = atoi(v) != 0; };
        auto F = [&](float& dst) { dst = static_cast<float>(atof(v)); };
        if      (!strcmp(k,"menuOpen")) B(g_cfg.menuOpen);
        else if (!strcmp(k,"espEnabled")) B(g_cfg.espEnabled);
        else if (!strcmp(k,"espBox")) B(g_cfg.espBox);
        else if (!strcmp(k,"espCorner")) B(g_cfg.espCorner);
        else if (!strcmp(k,"espFilled")) B(g_cfg.espFilled);
        else if (!strcmp(k,"espHealth")) B(g_cfg.espHealth);
        else if (!strcmp(k,"espArmor")) B(g_cfg.espArmor);
        else if (!strcmp(k,"espName")) B(g_cfg.espName);
        else if (!strcmp(k,"espWeapon")) B(g_cfg.espWeapon);
        else if (!strcmp(k,"espDistance")) B(g_cfg.espDistance);
        else if (!strcmp(k,"espSnapline")) B(g_cfg.espSnapline);
        else if (!strcmp(k,"espHeadDot")) B(g_cfg.espHeadDot);
        else if (!strcmp(k,"espFovCircle")) B(g_cfg.espFovCircle);
        else if (!strcmp(k,"espTeamCheck")) B(g_cfg.espTeamCheck);
        else if (!strcmp(k,"espMaxDist")) F(g_cfg.espMaxDist);
        else if (!strcmp(k,"aimEnabled")) B(g_cfg.aimEnabled);
        else if (!strcmp(k,"aimSilent")) B(g_cfg.aimSilent);
        else if (!strcmp(k,"aimTeamCheck")) B(g_cfg.aimTeamCheck);
        else if (!strcmp(k,"aimDrawFov")) B(g_cfg.aimDrawFov);
        else if (!strcmp(k,"aimFov")) F(g_cfg.aimFov);
        else if (!strcmp(k,"aimSmooth")) F(g_cfg.aimSmooth);
        else if (!strcmp(k,"aimRcs")) B(g_cfg.aimRcs);
        else if (!strcmp(k,"aimRcsScale")) F(g_cfg.aimRcsScale);
        else if (!strcmp(k,"bhop")) B(g_cfg.bhop);
        else if (!strcmp(k,"triggerbot")) B(g_cfg.triggerbot);
        else if (!strcmp(k,"crosshair")) B(g_cfg.crosshair);
        else if (!strcmp(k,"watermark")) B(g_cfg.watermark);
    }
    fclose(f);
    return true;
}
} // namespace config
