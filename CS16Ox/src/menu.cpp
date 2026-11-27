#include "menu.h"
#include "config.h"
#include "render.h"
#include <windows.h>
#include <cstdio>
#include <algorithm>
#include <cstring>
#include <cmath>

namespace menu {
namespace {
    struct UI {
        sdk::Screen screen{};
        POINT mouse{};
        bool mouseDown = false;
        bool mouseClick = false;
        bool prevMouseDown = false;
        bool prevInsert = false;
        float x = 30.f, y = 30.f, w = 860.f, h = 520.f;
        float rowY = 0.f;
        float colX = 0.f;
        float colW = 0.f;
    } ui;

    bool InRect(float mx, float my, float x, float y, float w, float h) {
        return mx >= x && mx <= x + w && my >= y && my <= y + h;
    }

    void Input() {
        bool insert = (GetAsyncKeyState(VK_INSERT) & 0x8000) != 0;
        if (insert && !ui.prevInsert) g_cfg.menuOpen = !g_cfg.menuOpen;
        ui.prevInsert = insert;

        ui.prevMouseDown = ui.mouseDown;
        ui.mouseDown = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
        ui.mouseClick = ui.mouseDown && !ui.prevMouseDown;
        GetCursorPos(&ui.mouse);
        HWND hwnd = GetForegroundWindow();
        if (hwnd) ScreenToClient(hwnd, &ui.mouse);
    }

    // -- palette --
    sdk::Color Bg()      { return {0.086f, 0.094f, 0.114f, 0.985f}; } // #16181d
    sdk::Color Panel()   { return {0.110f, 0.118f, 0.141f, 1.f}; }
    sdk::Color Panel2()  { return {0.125f, 0.133f, 0.160f, 1.f}; }
    sdk::Color Stroke()  { return {0.180f, 0.190f, 0.220f, 1.f}; }
    sdk::Color Muted()   { return {0.62f, 0.65f, 0.70f, 1.f}; }
    sdk::Color Text()    { return {0.94f, 0.95f, 0.97f, 1.f}; }

    void DrawSidebar() {
        float sx = ui.x, sy = ui.y, sw = 64.f, sh = ui.h;
        render::Filled(sx, sy, sw, sh, Panel());
        render::Line(sx + sw, sy, sx + sw, sy + sh, Stroke(), 1.f);

        // logo mark
        render::Filled(sx + 14.f, sy + 14.f, 36.f, 36.f, {g_cfg.accent.r, g_cfg.accent.g, g_cfg.accent.b, 0.18f});
        render::Rect(sx + 14.f, sy + 14.f, 36.f, 36.f, g_cfg.accent, 1.5f);
        render::Text(sx + 24.f, sy + 37.f, Text(), "OX");

        const char* icons[] = {"AIM", "VIS", "WRL", "MSC", "CFG"};
        for (int i = 0; i < 5; ++i) {
            float bx = sx + 12.f;
            float by = sy + 76.f + i * 52.f;
            bool active = g_cfg.menuPage == i;
            bool hover = InRect((float)ui.mouse.x, (float)ui.mouse.y, bx, by, 40.f, 40.f);
            sdk::Color bg = active ? sdk::Color{g_cfg.accent.r, g_cfg.accent.g, g_cfg.accent.b, 0.20f}
                                   : (hover ? Panel2() : sdk::Color{0,0,0,0});
            render::Filled(bx, by, 40.f, 40.f, bg);
            if (active) {
                render::Filled(sx + 2.f, by + 8.f, 3.f, 24.f, g_cfg.accent);
                render::Rect(bx, by, 40.f, 40.f, g_cfg.accent, 1.2f);
            } else if (hover) {
                render::Rect(bx, by, 40.f, 40.f, Stroke(), 1.f);
            }
            render::Text(bx + 8.f, by + 25.f, active ? Text() : Muted(), "%s", icons[i]);
            if (hover && ui.mouseClick) g_cfg.menuPage = i;
        }

        render::Text(sx + 14.f, sy + sh - 16.f, Muted(), "v2");
    }

    void DrawTopBar() {
        float tx = ui.x + 64.f;
        float ty = ui.y;
        float tw = ui.w - 64.f;
        render::Filled(tx, ty, tw, 56.f, Bg());
        render::Line(tx, ty + 56.f, tx + tw, ty + 56.f, Stroke(), 1.f);
        render::Text(tx + 20.f, ty + 35.f, Text(), "CS16OX");
        render::Text(tx + 85.f, ty + 35.f, Muted(), "Counter-Strike 1.6");
    }

    bool PillTab(const char* label, int idx, int& current, float x, float y, float w, float h) {
        bool hover = InRect((float)ui.mouse.x, (float)ui.mouse.y, x, y, w, h);
        bool active = current == idx;
        sdk::Color bg = active ? sdk::Color{0.95f,0.95f,0.97f,1.f}
                               : (hover ? Panel2() : sdk::Color{0,0,0,0});
        sdk::Color fg = active ? sdk::Color{0.10f,0.10f,0.12f,1.f} : Muted();
        render::Filled(x, y, w, h, bg);
        if (!active) render::Rect(x, y, w, h, Stroke(), 1.f);
        float tx = x + (w - render::TextWidth(label)) * 0.5f;
        render::Text(tx, y + h * 0.68f, fg, "%s", label);
        if (hover && ui.mouseClick) { current = idx; return true; }
        return false;
    }

    void Section(const char* name) {
        render::Text(ui.colX, ui.rowY + 14.f, Text(), "%s", name);
        render::Line(ui.colX, ui.rowY + 20.f, ui.colX + ui.colW - 16.f, ui.rowY + 20.f, Stroke(), 1.f);
        ui.rowY += 30.f;
    }

    void Toggle(const char* label, bool& v) {
        float bx = ui.colX;
        float by = ui.rowY;
        float tw = 34.f, th = 18.f;
        float tx = ui.colX + ui.colW - tw - 16.f;
        bool hover = InRect((float)ui.mouse.x, (float)ui.mouse.y, bx, by, ui.colW - 16.f, 24.f);
        render::Text(bx, by + 16.f, hover ? Text() : Muted(), "%s", label);
        sdk::Color track = v ? sdk::Color{g_cfg.accent.r, g_cfg.accent.g, g_cfg.accent.b, 0.95f}
                             : sdk::Color{0.22f, 0.24f, 0.28f, 1.f};
        render::Filled(tx, by + 3.f, tw, th, track);
        float kx = v ? (tx + tw - th + 2.f) : (tx + 2.f);
        render::Filled(kx, by + 5.f, th - 4.f, th - 4.f, {1,1,1,1});
        if (hover && ui.mouseClick) v = !v;
        ui.rowY += 28.f;
    }

    void Checkbox(const char* label, bool& v) {
        float bx = ui.colX;
        float by = ui.rowY;
        float s = 14.f;
        bool hover = InRect((float)ui.mouse.x, (float)ui.mouse.y, bx, by, ui.colW - 16.f, 22.f);
        render::Filled(bx, by + 3.f, s, s, Panel2());
        render::Rect(bx, by + 3.f, s, s, hover || v ? g_cfg.accent : Stroke(), 1.f);
        if (v) render::Filled(bx + 3.f, by + 6.f, s - 6.f, s - 6.f, g_cfg.accent);
        render::Text(bx + 22.f, by + 14.f, hover ? Text() : Muted(), "%s", label);
        if (hover && ui.mouseClick) v = !v;
        ui.rowY += 26.f;
    }

    void SliderFloat(const char* label, float& v, float mn, float mx, const char* fmt = "%.0f") {
        float bx = ui.colX;
        float by = ui.rowY;
        float bw = ui.colW - 16.f;
        float bh = 6.f;
        bool hover = InRect((float)ui.mouse.x, (float)ui.mouse.y, bx, by + 16.f, bw, 12.f);
        float t = (v - mn) / (mx - mn);
        t = (std::max)(0.f, (std::min)(1.f, t));
        render::Text(bx, by + 13.f, Muted(), "%s", label);
        char val[64]{};
        snprintf(val, sizeof(val), fmt, v);
        render::Text(bx + bw - render::TextWidth(val), by + 13.f, Text(), "%s", val);
        render::Filled(bx, by + 20.f, bw, bh, {0.20f,0.21f,0.25f,1.f});
        render::Filled(bx, by + 20.f, bw * t, bh, g_cfg.accent);
        render::Filled(bx + bw * t - 4.f, by + 17.f, 8.f, 12.f, {1,1,1,1});
        if (hover && ui.mouseDown) {
            float nt = ((float)ui.mouse.x - bx) / bw;
            nt = (std::max)(0.f, (std::min)(1.f, nt));
            v = mn + nt * (mx - mn);
        }
        ui.rowY += 36.f;
    }

    int Combo(const char* label, int current, const char* const* items, int count) {
        float bx = ui.colX;
        float by = ui.rowY;
        float bw = ui.colW - 16.f;
        float bh = 24.f;
        bool hover = InRect((float)ui.mouse.x, (float)ui.mouse.y, bx, by + 14.f, bw, bh);
        render::Text(bx, by + 12.f, Muted(), "%s", label);
        render::Filled(bx, by + 16.f, bw, bh, hover ? Panel2() : sdk::Color{0.13f,0.14f,0.17f,1.f});
        render::Rect(bx, by + 16.f, bw, bh, hover ? g_cfg.accent : Stroke(), 1.f);
        const char* cur = (current >= 0 && current < count) ? items[current] : "-";
        render::Text(bx + 8.f, by + 32.f, Text(), "%s", cur);
        render::Text(bx + bw - 18.f, by + 32.f, Muted(), "v");
        if (hover && ui.mouseClick) current = (current + 1) % count;
        ui.rowY += 46.f;
        return current;
    }

    void Button(const char* label, bool& clicked) {
        clicked = false;
        float bx = ui.colX, by = ui.rowY, bw = ui.colW - 16.f, bh = 28.f;
        bool hover = InRect((float)ui.mouse.x, (float)ui.mouse.y, bx, by, bw, bh);
        render::Filled(bx, by, bw, bh, hover ? sdk::Color{g_cfg.accent.r,g_cfg.accent.g,g_cfg.accent.b,0.25f} : Panel2());
        render::Rect(bx, by, bw, bh, hover ? g_cfg.accent : Stroke(), 1.f);
        render::Text(bx + 10.f, by + 19.f, Text(), "%s", label);
        if (hover && ui.mouseClick) clicked = true;
        ui.rowY += 34.f;
    }

    void ColorTag(const char* label, const sdk::Color& c) {
        float bx = ui.colX + ui.colW - 40.f;
        float by = ui.rowY - 24.f;
        render::Filled(bx, by, 22.f, 14.f, c);
        render::Rect(bx, by, 22.f, 14.f, Stroke(), 1.f);
        (void)label;
    }

    void BeginColumn(float x, float y, float w) { ui.colX = x; ui.rowY = y; ui.colW = w; }

    // -- right panel preview --
    void DrawPreview(float px, float py, float pw, float ph) {
        render::Filled(px, py, pw, ph, Panel());
        render::Rect(px, py, pw, ph, Stroke(), 1.f);
        render::Text(px + 14.f, py + 22.f, Text(), "Interactive Preview");
        render::Text(px + 14.f, py + 38.f, Muted(), "live config reflection");

        float cx = px + pw * 0.45f;
        float top = py + 80.f;
        float scale = 95.f;

        // shadow
        render::FilledCircle(cx, top + scale * 2.15f, 50.f, {0,0,0,0.25f}, 24);

        // model silhouette
        auto J = [&](float x, float y) -> sdk::Vec2 { return {cx + x * scale, top + y * scale}; };
        sdk::Vec2 head = J(0.f, 0.f);
        sdk::Vec2 neck = J(0.f, 0.22f);
        sdk::Vec2 chest = J(0.f, 0.45f);
        sdk::Vec2 pelvis = J(0.f, 0.85f);
        sdk::Vec2 lsh = J(-0.22f, 0.35f), rsh = J(0.22f, 0.35f);
        sdk::Vec2 lel = J(-0.35f, 0.62f), rel = J(0.35f, 0.62f);
        sdk::Vec2 lha = J(-0.42f, 0.88f), rha = J(0.42f, 0.88f);
        sdk::Vec2 lhi = J(-0.14f, 0.85f), rhi = J(0.14f, 0.85f);
        sdk::Vec2 lkn = J(-0.18f, 1.35f), rkn = J(0.18f, 1.35f);
        sdk::Vec2 lfo = J(-0.22f, 1.85f), rfo = J(0.22f, 1.85f);

        // hitboxes
        if (g_cfg.espHitboxes || g_cfg.espEnabled) {
            sdk::Color hb{1.f, 0.25f, 0.25f, 0.20f};
            sdk::Color hbo{1.f, 0.25f, 0.25f, 0.85f};
            render::Filled(head.x - 18.f, head.y - 18.f, 36.f, 36.f, hb);
            render::Rect(head.x - 18.f, head.y - 18.f, 36.f, 36.f, hbo, 1.f);
            render::Filled(chest.x - 28.f, chest.y - 18.f, 56.f, 52.f, {0.95f,0.8f,0.2f,0.18f});
            render::Rect(chest.x - 28.f, chest.y - 18.f, 56.f, 52.f, {0.95f,0.8f,0.2f,0.85f}, 1.f);
            render::Filled(pelvis.x - 24.f, pelvis.y - 6.f, 48.f, 44.f, {0.2f,0.7f,1.f,0.14f});
            render::Rect(pelvis.x - 24.f, pelvis.y - 6.f, 48.f, 44.f, {0.2f,0.7f,1.f,0.8f}, 1.f);
        }

        // skeleton
        if (g_cfg.espSkeleton) {
            sdk::Color sk = g_cfg.colSkeleton;
            auto bone = [&](sdk::Vec2 a, sdk::Vec2 b) { render::Line(a.x,a.y,b.x,b.y,sk,1.8f); };
            bone(head, neck); bone(neck, chest); bone(chest, pelvis);
            bone(neck, lsh); bone(lsh, lel); bone(lel, lha);
            bone(neck, rsh); bone(rsh, rel); bone(rel, rha);
            bone(pelvis, lhi); bone(lhi, lkn); bone(lkn, lfo);
            bone(pelvis, rhi); bone(rhi, rkn); bone(rkn, rfo);
            render::FilledCircle(head.x, head.y, 4.f, sk, 12);
        }

        // ESP box overlay in preview
        if (g_cfg.espBox) {
            float bx = cx - 58.f, by = top - 28.f, bw = 116.f, bh = 220.f;
            sdk::Color ec = g_cfg.colEnemy;
            if (g_cfg.espFilled) render::Filled(bx, by, bw, bh, {g_cfg.colFill.r,g_cfg.colFill.g,g_cfg.colFill.b,g_cfg.espFillAlpha});
            render::Rect(bx, by, bw, bh, ec, 1.5f);
            if (g_cfg.espOutline) { render::Rect(bx-1,by-1,bw+2,bh+2,{0,0,0,0.8f},1.f); render::Rect(bx+1,by+1,bw-2,bh-2,{0,0,0,0.8f},1.f); }
            if (g_cfg.espHealthBar) {
                render::Filled(bx - 6.f, by, 4.f, bh, {0.15f,0.15f,0.15f,1.f});
                render::Filled(bx - 6.f, by + bh * 0.25f, 4.f, bh * 0.75f, {0.2f,0.95f,0.35f,1.f});
            }
            if (g_cfg.espName) render::Text(bx, by - 6.f, Text(), "Enemy");
            if (g_cfg.espDistance) render::Text(bx, by + bh + 14.f, Muted(), "24m");
            if (g_cfg.espFlags) {
                render::Text(bx + bw + 8.f, by + 12.f, Muted(), "HK");
                render::Text(bx + bw + 8.f, by + 26.f, Muted(), "C4");
            }
        }

        if (g_cfg.glowEnabled) {
            render::Circle(cx, top + 90.f, 70.f, {g_cfg.colGlow.r,g_cfg.colGlow.g,g_cfg.colGlow.b,0.35f}, 36, 2.f);
        }

        // HUD info panel
        float ix = px + pw - 150.f;
        float iy = py + 74.f;
        render::Filled(ix, iy, 132.f, 108.f, Panel2());
        render::Rect(ix, iy, 132.f, 108.f, Stroke(), 1.f);
        render::Text(ix + 10.f, iy + 20.f, Muted(), "id: 1");
        render::Text(ix + 10.f, iy + 38.f, Muted(), "Hit counter: 3");
        render::Text(ix + 10.f, iy + 56.f, Muted(), "Reloading: No");
        render::Text(ix + 10.f, iy + 74.f, {0.35f,1.f,0.5f,1.f}, "Admin: True");
        render::Text(ix + 10.f, iy + 92.f, Muted(), "Scoped: False");
    }

    void DrawVisualsPage(float contentX, float contentY, float contentW, float contentH) {
        const char* tabs[] = {"Player", "Dropped items", "World", "Other"};
        float tabW = 120.f, tabH = 30.f;
        float tabX = contentX;
        for (int i = 0; i < 4; ++i) {
            PillTab(tabs[i], i, g_cfg.visualsTab, tabX + i * (tabW + 8.f), contentY, tabW, tabH);
        }

        float panelY = contentY + 46.f;
        float panelH = contentH - 46.f;
        float leftW = contentW * 0.52f - 10.f;
        float rightX = contentX + leftW + 16.f;
        float rightW = contentW - leftW - 16.f;

        render::Filled(contentX, panelY, leftW, panelH, Panel());
        render::Rect(contentX, panelY, leftW, panelH, Stroke(), 1.f);

        render::SetClip(contentX + 1.f, panelY + 1.f, leftW - 2.f, panelH - 2.f);
        BeginColumn(contentX + 14.f, panelY + 8.f, leftW - 10.f);

        if (g_cfg.visualsTab == 0) {
            Section("Shared Visuals");
            static const char* types[] = {"Enemy", "Team", "All"};
            g_cfg.espType = Combo("Type", g_cfg.espType, types, 3);
            Toggle("Enable ESP", g_cfg.espEnabled);
            Checkbox("Outline", g_cfg.espOutline);
            Checkbox("Box", g_cfg.espBox);
            Checkbox("Corner Box", g_cfg.espCorner);
            Checkbox("Filled", g_cfg.espFilled);
            SliderFloat("Fill Alpha", g_cfg.espFillAlpha, 0.f, 1.f, "%.2f");
            Checkbox("Snaplines", g_cfg.espSnaplines);
            static const char* snapPos[] = {"Top", "Bottom", "Center"};
            g_cfg.espSnaplinePos = Combo("Snapline Pos", g_cfg.espSnaplinePos, snapPos, 3);
            Checkbox("Health Bar", g_cfg.espHealthBar);
            Checkbox("Armor Bar", g_cfg.espArmorBar);
            Checkbox("Name", g_cfg.espName);
            Checkbox("Weapon", g_cfg.espWeapon);
            Checkbox("Distance", g_cfg.espDistance);
            Checkbox("Skeleton", g_cfg.espSkeleton);
            Checkbox("Head Box", g_cfg.espHeadBox);
            Checkbox("Hitboxes", g_cfg.espHitboxes);
            Checkbox("Flags", g_cfg.espFlags);
            SliderFloat("Max Distance", g_cfg.espMaxDist, 200.f, 5000.f, "%.0f");

            Section("Glow");
            Toggle("Enable Glow", g_cfg.glowEnabled);
            static const char* vis[] = {"Always", "Only Visible"};
            static const char* gstyle[] = {"Outline", "Pulse", "Solid"};
            g_cfg.glowVisibility = Combo("Visibility", g_cfg.glowVisibility, vis, 2);
            g_cfg.glowStyle = Combo("Style", g_cfg.glowStyle, gstyle, 3);
            Checkbox("Based on Health", g_cfg.glowHealthBased);
            Checkbox("DLight", g_cfg.glowDLight);

            Section("Chams");
            Toggle("Enable Chams", g_cfg.chamsEnabled);
            static const char* cstyle[] = {"Flat", "Textured", "Animated"};
            g_cfg.chamsVisibility = Combo("Visibility", g_cfg.chamsVisibility, vis, 2);
            g_cfg.chamsStyle = Combo("Style", g_cfg.chamsStyle, cstyle, 3);
            Checkbox("Wallbang Fade", g_cfg.chamsWallbangFade);
            Checkbox("Based on Health", g_cfg.chamsHealthBased);
            Checkbox("Dead Player Chams", g_cfg.chamsDead);
        } else if (g_cfg.visualsTab == 1) {
            Section("Dropped Items");
            Toggle("Enable Dropped ESP", g_cfg.dropEnabled);
            Checkbox("Weapons", g_cfg.dropWeapons);
            Checkbox("Grenades", g_cfg.dropGrenades);
            Checkbox("C4", g_cfg.dropC4);
            Checkbox("Defuse Kit", g_cfg.dropDefuseKit);
            Checkbox("Distance", g_cfg.dropDistance);
            Checkbox("Box", g_cfg.dropBox);
            SliderFloat("Max Distance", g_cfg.dropMaxDist, 200.f, 4000.f, "%.0f");
        } else if (g_cfg.visualsTab == 2) {
            Section("World");
            Toggle("Enable World", g_cfg.worldEnabled);
            Checkbox("Bomb Timer", g_cfg.worldBombTimer);
            Checkbox("Projectiles", g_cfg.worldProjectiles);
            Checkbox("Sound ESP", g_cfg.worldSoundEsp);
            Checkbox("Grenade Prediction", g_cfg.worldGrenadePredict);
            Checkbox("Remove Smoke", g_cfg.worldRemoveSmoke);
            Checkbox("Remove Flash", g_cfg.worldRemoveFlash);
            Checkbox("Night Mode", g_cfg.worldNightMode);
            SliderFloat("Night Amount", g_cfg.worldNightAmount, 0.05f, 1.f, "%.2f");
            Checkbox("Custom FOV", g_cfg.worldFovEnabled);
            SliderFloat("FOV", g_cfg.worldFov, 70.f, 140.f, "%.0f");
        } else {
            Section("Other Visuals");
            Checkbox("Crosshair", g_cfg.crosshair);
            Checkbox("Recoil Crosshair", g_cfg.crosshairRecoil);
            static const char* cstyles[] = {"Cross", "Dot", "Circle"};
            g_cfg.crosshairStyle = Combo("Crosshair Style", g_cfg.crosshairStyle, cstyles, 3);
            Checkbox("Radar", g_cfg.radarEnabled);
            SliderFloat("Radar Size", g_cfg.radarSize, 80.f, 220.f, "%.0f");
            SliderFloat("Radar Zoom", g_cfg.radarZoom, 5.f, 50.f, "%.0f");
            Checkbox("Hit Marker", g_cfg.hitMarker);
            Checkbox("Damage Indicator", g_cfg.dmgIndicator);
            Checkbox("Watermark", g_cfg.watermark);
            Checkbox("Local Info", g_cfg.localInfo);
            Checkbox("Spectator List", g_cfg.spectatorList);
        Checkbox("Debug Panel", g_cfg.debugPanel);
        }

        render::ResetClip();
        DrawPreview(rightX, panelY, rightW, panelH);
    }

    void DrawAimPage(float contentX, float contentY, float contentW, float contentH) {
        render::Filled(contentX, contentY, contentW, contentH, Panel());
        render::Rect(contentX, contentY, contentW, contentH, Stroke(), 1.f);
        BeginColumn(contentX + 14.f, contentY + 8.f, contentW * 0.5f - 20.f);
        Section("Aimbot");
        Toggle("Enable Aimbot", g_cfg.aimEnabled);
        Toggle("Silent Aim", g_cfg.aimSilent);
        Checkbox("Team Check", g_cfg.aimTeamCheck);
        Checkbox("Auto Fire", g_cfg.aimAutoFire);
        Checkbox("Draw FOV", g_cfg.aimDrawFov);
        SliderFloat("FOV", g_cfg.aimFov, 1.f, 180.f, "%.0f");
        SliderFloat("Smooth", g_cfg.aimSmooth, 1.f, 30.f, "%.1f");
        static const char* bones[] = {"Head", "Chest", "Stomach"};
        g_cfg.aimBone = Combo("Target Bone", g_cfg.aimBone, bones, 3);

        BeginColumn(contentX + contentW * 0.5f + 10.f, contentY + 8.f, contentW * 0.5f - 24.f);
        Section("Recoil Control");
        Checkbox("RCS Enabled", g_cfg.aimRcs);
        SliderFloat("RCS Scale", g_cfg.aimRcsScale, 0.f, 2.f, "%.2f");
        Section("Triggerbot");
        Checkbox("Triggerbot", g_cfg.triggerbot);
        SliderFloat("Delay (ms)", g_cfg.triggerDelayMs, 0.f, 250.f, "%.0f");
    }

    void DrawWorldPage(float contentX, float contentY, float contentW, float contentH) {
        render::Filled(contentX, contentY, contentW, contentH, Panel());
        render::Rect(contentX, contentY, contentW, contentH, Stroke(), 1.f);
        BeginColumn(contentX + 14.f, contentY + 8.f, contentW * 0.5f - 20.f);
        Section("World");
        Toggle("World Features", g_cfg.worldEnabled);
        Checkbox("Bomb Timer", g_cfg.worldBombTimer);
        Checkbox("Projectiles", g_cfg.worldProjectiles);
        Checkbox("Sound ESP", g_cfg.worldSoundEsp);
        Checkbox("Grenade Prediction", g_cfg.worldGrenadePredict);
        BeginColumn(contentX + contentW * 0.5f + 10.f, contentY + 8.f, contentW * 0.5f - 24.f);
        Section("Removals / View");
        Checkbox("Remove Smoke", g_cfg.worldRemoveSmoke);
        Checkbox("Remove Flash", g_cfg.worldRemoveFlash);
        Checkbox("Night Mode", g_cfg.worldNightMode);
        SliderFloat("Night Amount", g_cfg.worldNightAmount, 0.05f, 1.f, "%.2f");
        Checkbox("Custom FOV", g_cfg.worldFovEnabled);
        SliderFloat("World FOV", g_cfg.worldFov, 70.f, 140.f, "%.0f");
    }

    void DrawMiscPage(float contentX, float contentY, float contentW, float contentH) {
        render::Filled(contentX, contentY, contentW, contentH, Panel());
        render::Rect(contentX, contentY, contentW, contentH, Stroke(), 1.f);
        BeginColumn(contentX + 14.f, contentY + 8.f, contentW * 0.5f - 20.f);
        Section("Movement");
        Checkbox("Bunnyhop", g_cfg.bhop);
        Checkbox("Auto Strafe", g_cfg.autoStrafe);
        Checkbox("Fast Stop", g_cfg.fastStop);
        Checkbox("Knife Bot", g_cfg.knifeBot);
        BeginColumn(contentX + contentW * 0.5f + 10.f, contentY + 8.f, contentW * 0.5f - 24.f);
        Section("Misc / Overlay");
        Checkbox("Anti Flash", g_cfg.antiFlash);
        SliderFloat("Max Flash Alpha", g_cfg.antiFlashMax, 0.f, 255.f, "%.0f");
        Checkbox("Chat Spam", g_cfg.chatSpam);
        Checkbox("Watermark", g_cfg.watermark);
        Checkbox("Local Info", g_cfg.localInfo);
        Checkbox("Spectator List", g_cfg.spectatorList);
    }

    void DrawConfigPage(float contentX, float contentY, float contentW, float contentH) {
        render::Filled(contentX, contentY, contentW, contentH, Panel());
        render::Rect(contentX, contentY, contentW, contentH, Stroke(), 1.f);
        BeginColumn(contentX + 14.f, contentY + 8.f, contentW * 0.5f - 20.f);
        Section("Config");
        bool save=false, load=false, def=false;
        Button("Save Config", save);
        Button("Load Config", load);
        Button("Reset Defaults", def);
        if (save) config::Save(config::DefaultPath());
        if (load) config::Load(config::DefaultPath());
        if (def) { bool open = g_cfg.menuOpen; g_cfg = Config{}; g_cfg.menuOpen = open; }
        render::Text(ui.colX, ui.rowY + 8.f, Muted(), "%s", config::DefaultPath().c_str());

        BeginColumn(contentX + contentW * 0.5f + 10.f, contentY + 8.f, contentW * 0.5f - 24.f);
        Section("Status");
        render::Text(ui.colX, ui.rowY + 14.f, Muted(), "Renderer: OpenGL overlay"); ui.rowY += 22.f;
        render::Text(ui.colX, ui.rowY + 14.f, Muted(), "Menu: INSERT"); ui.rowY += 22.f;
        render::Text(ui.colX, ui.rowY + 14.f, Muted(), "Unload: END"); ui.rowY += 22.f;
        render::Text(ui.colX, ui.rowY + 14.f, Muted(), "Offsets: src/offsets.h (FILL)"); ui.rowY += 22.f;
        render::Text(ui.colX, ui.rowY + 14.f, g_cfg.accent, "absolute olliE build"); ui.rowY += 22.f;
    }
}

void Init() {}

bool WantsInput() { return g_cfg.menuOpen; }

void Draw(const sdk::Screen& s) {
    ui.screen = s;
    Input();
    if (!g_cfg.menuOpen) return;

    // Responsive menu size to avoid overflow
    ui.w = (std::min)(860.f, (float)s.w - 40.f);
    ui.h = (std::min)(560.f, (float)s.h - 40.f);
    ui.x = (std::max)(20.f, (s.w - ui.w) * 0.5f);
    ui.y = (std::max)(20.f, (s.h - ui.h) * 0.5f);

    // root
    render::Filled(ui.x, ui.y, ui.w, ui.h, Bg());
    render::Rect(ui.x, ui.y, ui.w, ui.h, Stroke(), 1.f);
    DrawSidebar();
    DrawTopBar();

    float contentX = ui.x + 64.f + 16.f;
    float contentY = ui.y + 72.f;
    float contentW = ui.w - 64.f - 32.f;
    float contentH = ui.h - 88.f;

    render::SetClip(contentX, contentY, contentW, contentH);
    switch (g_cfg.menuPage) {
        case 0: DrawAimPage(contentX, contentY, contentW, contentH); break;
        case 1: DrawVisualsPage(contentX, contentY, contentW, contentH); break;
        case 2: DrawWorldPage(contentX, contentY, contentW, contentH); break;
        case 3: DrawMiscPage(contentX, contentY, contentW, contentH); break;
        case 4: DrawConfigPage(contentX, contentY, contentW, contentH); break;
        default: DrawVisualsPage(contentX, contentY, contentW, contentH); break;
    }
    render::ResetClip();
}
} // namespace menu
