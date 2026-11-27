#pragma once
#include "sdk.h"
#include <string>

struct Config {
    // Menu
    bool menuOpen = true;
    int menuTab = 0;
    sdk::Color accent{1.0f, 0.45f, 0.15f, 1.0f};

    // Visuals
    bool espEnabled = true;
    bool espBox = true;
    bool espCorner = false;
    bool espFilled = true;
    bool espHealth = true;
    bool espArmor = false;
    bool espName = true;
    bool espWeapon = false;
    bool espDistance = true;
    bool espSnapline = false;
    bool espHeadDot = true;
    bool espFovCircle = false;
    bool espTeamCheck = true;
    float espMaxDist = 2500.f;
    sdk::Color colEnemy{1.f, 0.25f, 0.25f, 1.f};
    sdk::Color colTeam{0.2f, 0.6f, 1.f, 1.f};
    sdk::Color colFill{0.f, 0.f, 0.f, 0.35f};

    // Aim
    bool aimEnabled = false;
    bool aimSilent = true;
    bool aimTeamCheck = true;
    bool aimDrawFov = true;
    float aimFov = 35.f;
    float aimSmooth = 5.f;
    bool aimRcs = true;
    float aimRcsScale = 1.0f;

    // Misc
    bool bhop = true;
    bool triggerbot = false;
    bool crosshair = true;
    bool watermark = true;
};

extern Config g_cfg;

namespace config {
    bool Save(const std::string& path);
    bool Load(const std::string& path);
    std::string DefaultPath();
}
