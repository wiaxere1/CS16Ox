#include "menu.h"
#include "config.h"
#include "render.h"
#include <windows.h>
#include <cstdio>
#include <algorithm>
#include <cstring>

namespace menu {
namespace {
    struct UI {
        sdk::Screen screen{};
        POINT mouse{};
        bool mouseDown = false;
        bool mouseClick = false;
        bool prevMouseDown = false;
        bool prevInsert = false;
        float x = 40.f, y = 40.f, w = 560.f, h = 420.f;
        float rowY = 0.f;
        float colX = 0.f;
        float colW = 0.f;
    } ui;

    bool InRect(float mx, float my, float x, float y, float w, float h) {
        return mx >= x && mx <= x+w && my >= y && my <= y+h;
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

    void DrawWindow() {
        sdk::Color bg{0.10f, 0.10f, 0.12f, 0.96f};
        sdk::Color bg2{0.13f, 0.13f, 0.15f, 1.f};
        sdk::Color border{0.22f, 0.22f, 0.25f, 1.f};
        render::Filled(ui.x, ui.y, ui.w, ui.h, bg);
        render::Filled(ui.x, ui.y, ui.w, 28.f, bg2);
        render::Rect(ui.x, ui.y, ui.w, ui.h, border, 1.f);
        render::Filled(ui.x, ui.y + 28.f, ui.w, 2.f, g_cfg.accent);
        render::Text(ui.x + 10.f, ui.y + 19.f, {1,1,1,1}, "CS16OX  |  oxware-style internal  |  INSERT gizle");
    }

    bool TabButton(const char* label, int idx, float tx, float ty, float tw, float th) {
        bool hover = InRect((float)ui.mouse.x, (float)ui.mouse.y, tx, ty, tw, th);
        bool active = g_cfg.menuTab == idx;
        sdk::Color c = active ? g_cfg.accent : (hover ? sdk::Color{0.20f,0.20f,0.24f,1.f} : sdk::Color{0.14f,0.14f,0.17f,1.f});
        render::Filled(tx, ty, tw, th, c);
        render::Rect(tx, ty, tw, th, {0.25f,0.25f,0.28f,1.f}, 1.f);
        render::Text(tx + 10.f, ty + 18.f, {1,1,1,1}, "%s", label);
        if (hover && ui.mouseClick) { g_cfg.menuTab = idx; return true; }
        return false;
    }

    void Checkbox(const char* label, bool& v) {
        float bx = ui.colX;
        float by = ui.rowY;
        float s = 14.f;
        bool hover = InRect((float)ui.mouse.x, (float)ui.mouse.y, bx, by, ui.colW - 10.f, 20.f);
        render::Filled(bx, by + 2.f, s, s, {0.16f,0.16f,0.19f,1.f});
        render::Rect(bx, by + 2.f, s, s, hover ? g_cfg.accent : sdk::Color{0.35f,0.35f,0.40f,1.f}, 1.f);
        if (v) render::Filled(bx + 3.f, by + 5.f, s - 6.f, s - 6.f, g_cfg.accent);
        render::Text(bx + 22.f, by + 13.f, {0.92f,0.92f,0.92f,1.f}, "%s", label);
        if (hover && ui.mouseClick) v = !v;
        ui.rowY += 24.f;
    }

    void SliderFloat(const char* label, float& v, float mn, float mx, const char* fmt = "%.1f") {
        float bx = ui.colX;
        float by = ui.rowY;
        float bw = ui.colW - 20.f;
        float bh = 8.f;
        bool hover = InRect((float)ui.mouse.x, (float)ui.mouse.y, bx, by + 14.f, bw, 12.f);
        float t = (v - mn) / (mx - mn);
        if (t < 0.f) t = 0.f; if (t > 1.f) t = 1.f;
        render::Text(bx, by + 11.f, {0.85f,0.85f,0.85f,1.f}, "%s", label);
        char val[64]{};
        snprintf(val, sizeof(val), fmt, v);
        render::Text(bx + bw - render::TextWidth(val), by + 11.f, g_cfg.accent, "%s", val);
        render::Filled(bx, by + 18.f, bw, bh, {0.18f,0.18f,0.22f,1.f});
        render::Filled(bx, by + 18.f, bw * t, bh, g_cfg.accent);
        render::Rect(bx, by + 18.f, bw, bh, {0.30f,0.30f,0.34f,1.f}, 1.f);
        if (hover && ui.mouseDown) {
            float nt = ((float)ui.mouse.x - bx) / bw;
            if (nt < 0.f) nt = 0.f; if (nt > 1.f) nt = 1.f;
            v = mn + nt * (mx - mn);
        }
        ui.rowY += 34.f;
    }

    void Section(const char* name) {
        render::Text(ui.colX, ui.rowY + 12.f, g_cfg.accent, "%s", name);
        render::Line(ui.colX, ui.rowY + 16.f, ui.colX + ui.colW - 20.f, ui.rowY + 16.f, {0.28f,0.28f,0.32f,1.f}, 1.f);
        ui.rowY += 24.f;
    }

    void Button(const char* label, bool& clicked) {
        clicked = false;
        float bx = ui.colX, by = ui.rowY, bw = ui.colW - 20.f, bh = 24.f;
        bool hover = InRect((float)ui.mouse.x, (float)ui.mouse.y, bx, by, bw, bh);
        render::Filled(bx, by, bw, bh, hover ? sdk::Color{0.22f,0.22f,0.26f,1.f} : sdk::Color{0.16f,0.16f,0.19f,1.f});
        render::Rect(bx, by, bw, bh, hover ? g_cfg.accent : sdk::Color{0.30f,0.30f,0.34f,1.f}, 1.f);
        render::Text(bx + 8.f, by + 16.f, {1,1,1,1}, "%s", label);
        if (hover && ui.mouseClick) clicked = true;
        ui.rowY += 30.f;
    }

    void BeginColumn(float x, float y, float w) { ui.colX = x; ui.rowY = y; ui.colW = w; }
}

void Init() {}

bool WantsInput() { return g_cfg.menuOpen; }

void Draw(const sdk::Screen& s) {
    ui.screen = s;
    Input();
    if (!g_cfg.menuOpen) return;
    DrawWindow();

    const char* tabs[] = {"Aimbot", "Visuals", "Misc", "Config"};
    float tabW = (ui.w - 20.f) / 4.f;
    for (int i = 0; i < 4; ++i) {
        TabButton(tabs[i], i, ui.x + 10.f + i * tabW, ui.y + 36.f, tabW - 4.f, 24.f);
    }

    float leftX = ui.x + 16.f;
    float rightX = ui.x + ui.w * 0.5f + 8.f;
    float topY = ui.y + 72.f;
    float colW = ui.w * 0.5f - 24.f;

    if (g_cfg.menuTab == 0) {
        BeginColumn(leftX, topY, colW);
        Section("Aimbot");
        Checkbox("Aimbot Enabled", g_cfg.aimEnabled);
        Checkbox("Silent Aim", g_cfg.aimSilent);
        Checkbox("Team Check", g_cfg.aimTeamCheck);
        Checkbox("Draw FOV", g_cfg.aimDrawFov);
        SliderFloat("FOV", g_cfg.aimFov, 1.f, 180.f, "%.0f");
        SliderFloat("Smooth", g_cfg.aimSmooth, 1.f, 30.f, "%.1f");

        BeginColumn(rightX, topY, colW);
        Section("Recoil / Trigger");
        Checkbox("RCS", g_cfg.aimRcs);
        SliderFloat("RCS Scale", g_cfg.aimRcsScale, 0.f, 2.f, "%.2f");
        Checkbox("Triggerbot", g_cfg.triggerbot);
    } else if (g_cfg.menuTab == 1) {
        BeginColumn(leftX, topY, colW);
        Section("ESP");
        Checkbox("ESP Enabled", g_cfg.espEnabled);
        Checkbox("Team Check", g_cfg.espTeamCheck);
        Checkbox("Box", g_cfg.espBox);
        Checkbox("Corner Box", g_cfg.espCorner);
        Checkbox("Filled", g_cfg.espFilled);
        Checkbox("Health Bar", g_cfg.espHealth);
        Checkbox("Armor Bar", g_cfg.espArmor);
        Checkbox("Name", g_cfg.espName);

        BeginColumn(rightX, topY, colW);
        Section("Visual Extras");
        Checkbox("Distance", g_cfg.espDistance);
        Checkbox("Snapline", g_cfg.espSnapline);
        Checkbox("Head Dot", g_cfg.espHeadDot);
        Checkbox("Aim FOV Circle", g_cfg.espFovCircle);
        SliderFloat("Max Distance", g_cfg.espMaxDist, 100.f, 5000.f, "%.0f");
    } else if (g_cfg.menuTab == 2) {
        BeginColumn(leftX, topY, colW);
        Section("Movement");
        Checkbox("Bunnyhop", g_cfg.bhop);

        BeginColumn(rightX, topY, colW);
        Section("Overlay");
        Checkbox("Crosshair", g_cfg.crosshair);
        Checkbox("Watermark", g_cfg.watermark);
    } else if (g_cfg.menuTab == 3) {
        BeginColumn(leftX, topY, colW);
        Section("Config");
        bool save = false, load = false, defaults = false;
        Button("Save Config", save);
        Button("Load Config", load);
        Button("Reset Defaults", defaults);
        if (save) config::Save(config::DefaultPath());
        if (load) config::Load(config::DefaultPath());
        if (defaults) { Config d{}; d.menuOpen = true; g_cfg = d; }
        render::Text(leftX, ui.rowY + 8.f, {0.6f,0.6f,0.6f,1.f}, "%s", config::DefaultPath().c_str());

        BeginColumn(rightX, topY, colW);
        Section("Info");
        render::Text(rightX, ui.rowY + 12.f, {0.8f,0.8f,0.8f,1.f}, "Unload: END");
        ui.rowY += 20.f;
        render::Text(rightX, ui.rowY + 12.f, {0.8f,0.8f,0.8f,1.f}, "Menu: INSERT");
        ui.rowY += 20.f;
        render::Text(rightX, ui.rowY + 12.f, {0.8f,0.8f,0.8f,1.f}, "Build: Win32 / C++17 / OpenGL");
        ui.rowY += 20.f;
        render::Text(rightX, ui.rowY + 12.f, {0.65f,0.65f,0.65f,1.f}, "Offsets: src/offsets.h");
    }

    render::Text(ui.x + 10.f, ui.y + ui.h - 10.f, {0.55f,0.55f,0.55f,1.f},
                 "absolute olliE | menu acikken oyun inputu ayri ele alinmali");
}
} // namespace menu
