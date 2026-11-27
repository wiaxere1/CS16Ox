#pragma once
#include "sdk.h"
#include <string>

struct Config {
    // Menu / UI
    bool menuOpen = true;
    int  menuPage = 1;          // 0 aim, 1 visuals, 2 world, 3 misc, 4 config
    int  visualsTab = 0;        // 0 Player, 1 Dropped items, 2 World, 3 Other
    int  espType = 0;           // 0 Enemy, 1 Team, 2 All
    int  glowVisibility = 0;    // 0 Always, 1 Only Visible
    int  glowStyle = 0;         // 0 Outline, 1 Pulse, 2 Solid
    int  chamsVisibility = 1;   // 0 Always, 1 Only Visible
    int  chamsStyle = 0;        // 0 Flat, 1 Textured, 2 Animated
    sdk::Color accent{0.55f, 0.35f, 0.95f, 1.0f}; // purple/blue neon

    // Player Visuals
    bool espEnabled = true;
    bool espOutline = true;
    bool espBox = true;
    bool espCorner = false;
    bool espFilled = true;
    float espFillAlpha = 0.20f;
    bool espSnaplines = false;
    int  espSnaplinePos = 1;    // 0 top,1 bottom,2 center
    bool espHealthBar = true;
    bool espArmorBar = false;
    bool espName = true;
    bool espWeapon = false;
    bool espDistance = true;
    bool espSkeleton = true;
    bool espHeadBox = true;
    bool espHitboxes = false;
    bool espFlags = true;
    bool espDormantFade = true;
    float espMaxDist = 3000.f;

    bool glowEnabled = false;
    bool glowHealthBased = true;
    bool glowDLight = false;

    bool chamsEnabled = false;
    bool chamsWallbangFade = true;
    bool chamsHealthBased = false;
    bool chamsDead = false;

    // Dropped Items
    bool dropEnabled = false;
    bool dropWeapons = true;
    bool dropGrenades = true;
    bool dropC4 = true;
    bool dropDefuseKit = true;
    bool dropDistance = true;
    bool dropBox = false;
    float dropMaxDist = 1500.f;

    // World
    bool worldEnabled = true;
    bool worldBombTimer = true;
    bool worldProjectiles = true;
    bool worldSoundEsp = false;
    bool worldGrenadePredict = false;
    bool worldRemoveSmoke = false;
    bool worldRemoveFlash = false;
    bool worldNightMode = false;
    float worldNightAmount = 0.35f;
    bool worldFovEnabled = false;
    float worldFov = 100.f;

    // Other visuals / overlay
    bool crosshair = true;
    bool crosshairRecoil = false;
    int  crosshairStyle = 0; // 0 cross,1 dot,2 circle
    bool radarEnabled = false;
    float radarSize = 140.f;
    float radarZoom = 20.f;
    bool hitMarker = true;
    bool dmgIndicator = true;
    bool watermark = true;
    bool localInfo = true;
    bool spectatorList = false;
    bool debugPanel = true;

    // Aimbot
    bool aimEnabled = false;
    bool aimSilent = true;
    bool aimTeamCheck = true;
    bool aimDrawFov = true;
    bool aimAutoFire = false;
    bool aimRcs = true;
    float aimFov = 35.f;
    float aimSmooth = 5.f;
    float aimRcsScale = 1.0f;
    int   aimBone = 1; // 0 head,1 chest,2 stomach

    // Misc
    bool bhop = true;
    bool autoStrafe = false;
    bool fastStop = false;
    bool triggerbot = false;
    float triggerDelayMs = 30.f;
    bool antiFlash = false;
    float antiFlashMax = 120.f;
    bool knifeBot = false;
    bool chatSpam = false;

    // Colors
    sdk::Color colEnemy{1.00f, 0.32f, 0.32f, 1.f};
    sdk::Color colTeam{0.35f, 0.65f, 1.00f, 1.f};
    sdk::Color colFill{0.00f, 0.00f, 0.00f, 0.20f};
    sdk::Color colSkeleton{1.f, 1.f, 1.f, 0.95f};
    sdk::Color colGlow{0.55f, 0.35f, 0.95f, 0.85f};
    sdk::Color colChamsVis{0.95f, 0.45f, 0.20f, 1.f};
    sdk::Color colChamsHid{0.45f, 0.35f, 0.95f, 1.f};
    sdk::Color colDrop{1.f, 0.85f, 0.25f, 1.f};
    sdk::Color colWorld{0.5f, 1.f, 0.6f, 1.f};
};

extern Config g_cfg;

namespace config {
    bool Save(const std::string& path);
    bool Load(const std::string& path);
    std::string DefaultPath();
}
