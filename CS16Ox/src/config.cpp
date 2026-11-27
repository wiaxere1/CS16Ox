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
    W(f, "menuPage", g_cfg.menuPage);
    W(f, "visualsTab", g_cfg.visualsTab);
    W(f, "espType", g_cfg.espType);
    W(f, "glowVisibility", g_cfg.glowVisibility);
    W(f, "glowStyle", g_cfg.glowStyle);
    W(f, "chamsVisibility", g_cfg.chamsVisibility);
    W(f, "chamsStyle", g_cfg.chamsStyle);

    W(f, "espEnabled", g_cfg.espEnabled);
    W(f, "espOutline", g_cfg.espOutline);
    W(f, "espBox", g_cfg.espBox);
    W(f, "espCorner", g_cfg.espCorner);
    W(f, "espFilled", g_cfg.espFilled);
    W(f, "espFillAlpha", g_cfg.espFillAlpha);
    W(f, "espSnaplines", g_cfg.espSnaplines);
    W(f, "espSnaplinePos", g_cfg.espSnaplinePos);
    W(f, "espHealthBar", g_cfg.espHealthBar);
    W(f, "espArmorBar", g_cfg.espArmorBar);
    W(f, "espName", g_cfg.espName);
    W(f, "espWeapon", g_cfg.espWeapon);
    W(f, "espDistance", g_cfg.espDistance);
    W(f, "espSkeleton", g_cfg.espSkeleton);
    W(f, "espHeadBox", g_cfg.espHeadBox);
    W(f, "espHitboxes", g_cfg.espHitboxes);
    W(f, "espFlags", g_cfg.espFlags);
    W(f, "espDormantFade", g_cfg.espDormantFade);
    W(f, "espMaxDist", g_cfg.espMaxDist);

    W(f, "glowEnabled", g_cfg.glowEnabled);
    W(f, "glowHealthBased", g_cfg.glowHealthBased);
    W(f, "glowDLight", g_cfg.glowDLight);

    W(f, "chamsEnabled", g_cfg.chamsEnabled);
    W(f, "chamsWallbangFade", g_cfg.chamsWallbangFade);
    W(f, "chamsHealthBased", g_cfg.chamsHealthBased);
    W(f, "chamsDead", g_cfg.chamsDead);

    W(f, "dropEnabled", g_cfg.dropEnabled);
    W(f, "dropWeapons", g_cfg.dropWeapons);
    W(f, "dropGrenades", g_cfg.dropGrenades);
    W(f, "dropC4", g_cfg.dropC4);
    W(f, "dropDefuseKit", g_cfg.dropDefuseKit);
    W(f, "dropDistance", g_cfg.dropDistance);
    W(f, "dropBox", g_cfg.dropBox);
    W(f, "dropMaxDist", g_cfg.dropMaxDist);

    W(f, "worldEnabled", g_cfg.worldEnabled);
    W(f, "worldBombTimer", g_cfg.worldBombTimer);
    W(f, "worldProjectiles", g_cfg.worldProjectiles);
    W(f, "worldSoundEsp", g_cfg.worldSoundEsp);
    W(f, "worldGrenadePredict", g_cfg.worldGrenadePredict);
    W(f, "worldRemoveSmoke", g_cfg.worldRemoveSmoke);
    W(f, "worldRemoveFlash", g_cfg.worldRemoveFlash);
    W(f, "worldNightMode", g_cfg.worldNightMode);
    W(f, "worldNightAmount", g_cfg.worldNightAmount);
    W(f, "worldFovEnabled", g_cfg.worldFovEnabled);
    W(f, "worldFov", g_cfg.worldFov);

    W(f, "crosshair", g_cfg.crosshair);
    W(f, "crosshairRecoil", g_cfg.crosshairRecoil);
    W(f, "crosshairStyle", g_cfg.crosshairStyle);
    W(f, "radarEnabled", g_cfg.radarEnabled);
    W(f, "radarSize", g_cfg.radarSize);
    W(f, "radarZoom", g_cfg.radarZoom);
    W(f, "hitMarker", g_cfg.hitMarker);
    W(f, "dmgIndicator", g_cfg.dmgIndicator);
    W(f, "watermark", g_cfg.watermark);
    W(f, "localInfo", g_cfg.localInfo);
    W(f, "spectatorList", g_cfg.spectatorList);
    W(f, "debugPanel", g_cfg.debugPanel);

    W(f, "aimEnabled", g_cfg.aimEnabled);
    W(f, "aimSilent", g_cfg.aimSilent);
    W(f, "aimTeamCheck", g_cfg.aimTeamCheck);
    W(f, "aimDrawFov", g_cfg.aimDrawFov);
    W(f, "aimAutoFire", g_cfg.aimAutoFire);
    W(f, "aimRcs", g_cfg.aimRcs);
    W(f, "aimFov", g_cfg.aimFov);
    W(f, "aimSmooth", g_cfg.aimSmooth);
    W(f, "aimRcsScale", g_cfg.aimRcsScale);
    W(f, "aimBone", g_cfg.aimBone);

    W(f, "bhop", g_cfg.bhop);
    W(f, "autoStrafe", g_cfg.autoStrafe);
    W(f, "fastStop", g_cfg.fastStop);
    W(f, "triggerbot", g_cfg.triggerbot);
    W(f, "triggerDelayMs", g_cfg.triggerDelayMs);
    W(f, "antiFlash", g_cfg.antiFlash);
    W(f, "antiFlashMax", g_cfg.antiFlashMax);
    W(f, "knifeBot", g_cfg.knifeBot);
    W(f, "chatSpam", g_cfg.chatSpam);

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
        auto I = [&](int& dst) { dst = atoi(v); };
        auto F = [&](float& dst) { dst = static_cast<float>(atof(v)); };

        if (!strcmp(k,"menuOpen")) B(g_cfg.menuOpen);
        else if (!strcmp(k,"menuPage")) I(g_cfg.menuPage);
        else if (!strcmp(k,"visualsTab")) I(g_cfg.visualsTab);
        else if (!strcmp(k,"espType")) I(g_cfg.espType);
        else if (!strcmp(k,"glowVisibility")) I(g_cfg.glowVisibility);
        else if (!strcmp(k,"glowStyle")) I(g_cfg.glowStyle);
        else if (!strcmp(k,"chamsVisibility")) I(g_cfg.chamsVisibility);
        else if (!strcmp(k,"chamsStyle")) I(g_cfg.chamsStyle);

        else if (!strcmp(k,"espEnabled")) B(g_cfg.espEnabled);
        else if (!strcmp(k,"espOutline")) B(g_cfg.espOutline);
        else if (!strcmp(k,"espBox")) B(g_cfg.espBox);
        else if (!strcmp(k,"espCorner")) B(g_cfg.espCorner);
        else if (!strcmp(k,"espFilled")) B(g_cfg.espFilled);
        else if (!strcmp(k,"espFillAlpha")) F(g_cfg.espFillAlpha);
        else if (!strcmp(k,"espSnaplines")) B(g_cfg.espSnaplines);
        else if (!strcmp(k,"espSnaplinePos")) I(g_cfg.espSnaplinePos);
        else if (!strcmp(k,"espHealthBar")) B(g_cfg.espHealthBar);
        else if (!strcmp(k,"espArmorBar")) B(g_cfg.espArmorBar);
        else if (!strcmp(k,"espName")) B(g_cfg.espName);
        else if (!strcmp(k,"espWeapon")) B(g_cfg.espWeapon);
        else if (!strcmp(k,"espDistance")) B(g_cfg.espDistance);
        else if (!strcmp(k,"espSkeleton")) B(g_cfg.espSkeleton);
        else if (!strcmp(k,"espHeadBox")) B(g_cfg.espHeadBox);
        else if (!strcmp(k,"espHitboxes")) B(g_cfg.espHitboxes);
        else if (!strcmp(k,"espFlags")) B(g_cfg.espFlags);
        else if (!strcmp(k,"espDormantFade")) B(g_cfg.espDormantFade);
        else if (!strcmp(k,"espMaxDist")) F(g_cfg.espMaxDist);

        else if (!strcmp(k,"glowEnabled")) B(g_cfg.glowEnabled);
        else if (!strcmp(k,"glowHealthBased")) B(g_cfg.glowHealthBased);
        else if (!strcmp(k,"glowDLight")) B(g_cfg.glowDLight);
        else if (!strcmp(k,"chamsEnabled")) B(g_cfg.chamsEnabled);
        else if (!strcmp(k,"chamsWallbangFade")) B(g_cfg.chamsWallbangFade);
        else if (!strcmp(k,"chamsHealthBased")) B(g_cfg.chamsHealthBased);
        else if (!strcmp(k,"chamsDead")) B(g_cfg.chamsDead);

        else if (!strcmp(k,"dropEnabled")) B(g_cfg.dropEnabled);
        else if (!strcmp(k,"dropWeapons")) B(g_cfg.dropWeapons);
        else if (!strcmp(k,"dropGrenades")) B(g_cfg.dropGrenades);
        else if (!strcmp(k,"dropC4")) B(g_cfg.dropC4);
        else if (!strcmp(k,"dropDefuseKit")) B(g_cfg.dropDefuseKit);
        else if (!strcmp(k,"dropDistance")) B(g_cfg.dropDistance);
        else if (!strcmp(k,"dropBox")) B(g_cfg.dropBox);
        else if (!strcmp(k,"dropMaxDist")) F(g_cfg.dropMaxDist);

        else if (!strcmp(k,"worldEnabled")) B(g_cfg.worldEnabled);
        else if (!strcmp(k,"worldBombTimer")) B(g_cfg.worldBombTimer);
        else if (!strcmp(k,"worldProjectiles")) B(g_cfg.worldProjectiles);
        else if (!strcmp(k,"worldSoundEsp")) B(g_cfg.worldSoundEsp);
        else if (!strcmp(k,"worldGrenadePredict")) B(g_cfg.worldGrenadePredict);
        else if (!strcmp(k,"worldRemoveSmoke")) B(g_cfg.worldRemoveSmoke);
        else if (!strcmp(k,"worldRemoveFlash")) B(g_cfg.worldRemoveFlash);
        else if (!strcmp(k,"worldNightMode")) B(g_cfg.worldNightMode);
        else if (!strcmp(k,"worldNightAmount")) F(g_cfg.worldNightAmount);
        else if (!strcmp(k,"worldFovEnabled")) B(g_cfg.worldFovEnabled);
        else if (!strcmp(k,"worldFov")) F(g_cfg.worldFov);

        else if (!strcmp(k,"crosshair")) B(g_cfg.crosshair);
        else if (!strcmp(k,"crosshairRecoil")) B(g_cfg.crosshairRecoil);
        else if (!strcmp(k,"crosshairStyle")) I(g_cfg.crosshairStyle);
        else if (!strcmp(k,"radarEnabled")) B(g_cfg.radarEnabled);
        else if (!strcmp(k,"radarSize")) F(g_cfg.radarSize);
        else if (!strcmp(k,"radarZoom")) F(g_cfg.radarZoom);
        else if (!strcmp(k,"hitMarker")) B(g_cfg.hitMarker);
        else if (!strcmp(k,"dmgIndicator")) B(g_cfg.dmgIndicator);
        else if (!strcmp(k,"watermark")) B(g_cfg.watermark);
        else if (!strcmp(k,"localInfo")) B(g_cfg.localInfo);
        else if (!strcmp(k,"spectatorList")) B(g_cfg.spectatorList);
        else if (!strcmp(k,"debugPanel")) B(g_cfg.debugPanel);

        else if (!strcmp(k,"aimEnabled")) B(g_cfg.aimEnabled);
        else if (!strcmp(k,"aimSilent")) B(g_cfg.aimSilent);
        else if (!strcmp(k,"aimTeamCheck")) B(g_cfg.aimTeamCheck);
        else if (!strcmp(k,"aimDrawFov")) B(g_cfg.aimDrawFov);
        else if (!strcmp(k,"aimAutoFire")) B(g_cfg.aimAutoFire);
        else if (!strcmp(k,"aimRcs")) B(g_cfg.aimRcs);
        else if (!strcmp(k,"aimFov")) F(g_cfg.aimFov);
        else if (!strcmp(k,"aimSmooth")) F(g_cfg.aimSmooth);
        else if (!strcmp(k,"aimRcsScale")) F(g_cfg.aimRcsScale);
        else if (!strcmp(k,"aimBone")) I(g_cfg.aimBone);

        else if (!strcmp(k,"bhop")) B(g_cfg.bhop);
        else if (!strcmp(k,"autoStrafe")) B(g_cfg.autoStrafe);
        else if (!strcmp(k,"fastStop")) B(g_cfg.fastStop);
        else if (!strcmp(k,"triggerbot")) B(g_cfg.triggerbot);
        else if (!strcmp(k,"triggerDelayMs")) F(g_cfg.triggerDelayMs);
        else if (!strcmp(k,"antiFlash")) B(g_cfg.antiFlash);
        else if (!strcmp(k,"antiFlashMax")) F(g_cfg.antiFlashMax);
        else if (!strcmp(k,"knifeBot")) B(g_cfg.knifeBot);
        else if (!strcmp(k,"chatSpam")) B(g_cfg.chatSpam);
    }
    fclose(f);
    return true;
}
} // namespace config
