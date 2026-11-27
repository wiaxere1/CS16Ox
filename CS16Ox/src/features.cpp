#include "features.h"
#include "config.h"
#include "render.h"
#include "offsets.h"
#include "util.h"
#include <vector>
#include <cstdio>
#include <algorithm>

namespace features {
namespace {
    sdk::Vec3 g_punch{};
    int g_localTeam = 0;
    int g_localIndex = 1;

    bool GetLocal(sdk::Vec3& origin) {
        uintptr_t hw = util::Mod(off::MOD_HW);
        if (!hw) return false;
        int idx = g_localIndex;
        int tmpIdx = 0;
        if (off::HW_LOCAL_INDEX && util::Read(hw + off::HW_LOCAL_INDEX, tmpIdx) && tmpIdx > 0 && tmpIdx <= off::MAX_PLAYERS)
            idx = tmpIdx;
        g_localIndex = idx;

        uintptr_t ent = hw + off::HW_ENTITY_LIST + static_cast<uintptr_t>(idx) * off::ENT_STRIDE;
        sdk::Vec3 o{};
        int team = 0;
        if (!util::Read(ent + off::ENT_ORIGIN, o)) return false;
        util::Read(ent + off::ENT_TEAM, team);
        origin = o;
        g_localTeam = team;
        return true;
    }

    std::vector<sdk::PlayerInfo> Collect() {
        std::vector<sdk::PlayerInfo> out;
        uintptr_t hw = util::Mod(off::MOD_HW);
        if (!hw) return out;
        sdk::Vec3 local{};
        GetLocal(local);

        for (int i = 1; i <= off::MAX_PLAYERS; ++i) {
            if (i == g_localIndex) continue;
            uintptr_t ent = hw + off::HW_ENTITY_LIST + static_cast<uintptr_t>(i) * off::ENT_STRIDE;
            int msgnum = 0, health = 0, team = 0;
            sdk::Vec3 origin{};
            if (!util::Read(ent + off::ENT_MSGNUM, msgnum)) continue;
            if (msgnum <= 0) continue;
            if (!util::Read(ent + off::ENT_ORIGIN, origin)) continue;
            if (origin.x == 0.f && origin.y == 0.f && origin.z == 0.f) continue;
            util::Read(ent + off::ENT_HEALTH, health);
            util::Read(ent + off::ENT_TEAM, team);

            sdk::PlayerInfo p{};
            p.index = i;
            p.alive = health > 0 && health <= 255;
            p.health = health;
            p.team = team;
            p.teammate = (g_localTeam != 0 && team == g_localTeam);
            p.origin = origin;
            p.head = origin; p.head.z += 25.f;
            p.distance = (origin - local).Len();
            snprintf(p.name, sizeof(p.name), "Player %d", i);
            if (p.alive) out.push_back(p);
        }
        return out;
    }

    void DrawBox(const sdk::Vec2& head, const sdk::Vec2& foot, const sdk::PlayerInfo& p) {
        float h = foot.y - head.y;
        if (h < 5.f) h = 5.f;
        float w = h * 0.45f;
        float x = head.x - w * 0.5f;
        float y = head.y;
        sdk::Color col = p.teammate ? g_cfg.colTeam : g_cfg.colEnemy;

        if (g_cfg.espFilled) render::Filled(x, y, w, h, g_cfg.colFill);
        if (g_cfg.espBox) {
            render::Rect(x - 1, y - 1, w + 2, h + 2, {0,0,0,0.75f}, 1.f);
            render::Rect(x, y, w, h, col, 1.f);
        }
        if (g_cfg.espCorner) {
            float c = w * 0.25f;
            sdk::Color bk{0,0,0,0.8f};
            auto corner = [&](float x1,float y1,float x2,float y2,float x3,float y3){
                render::Line(x1,y1,x2,y2,bk,3.f); render::Line(x2,y2,x3,y3,bk,3.f);
                render::Line(x1,y1,x2,y2,col,1.f); render::Line(x2,y2,x3,y3,col,1.f);
            };
            corner(x, y+c, x, y, x+c, y);
            corner(x+w-c, y, x+w, y, x+w, y+c);
            corner(x, y+h-c, x, y+h, x+c, y+h);
            corner(x+w-c, y+h, x+w, y+h, x+w, y+h-c);
        }
        if (g_cfg.espHealth) {
            float hp = util::Clamp(static_cast<float>(p.health), 0.f, 100.f);
            float hh = h * (hp / 100.f);
            render::Filled(x - 5.f, y, 3.f, h, {0.15f,0.15f,0.15f,0.9f});
            sdk::Color hc{1.f - hp/100.f, hp/100.f, 0.f, 0.95f};
            render::Filled(x - 5.f, y + h - hh, 3.f, hh, hc);
        }
        if (g_cfg.espArmor && p.armor > 0) {
            float ap = util::Clamp(static_cast<float>(p.armor), 0.f, 100.f);
            float ah = h * (ap / 100.f);
            render::Filled(x + w + 2.f, y, 3.f, h, {0.15f,0.15f,0.15f,0.9f});
            render::Filled(x + w + 2.f, y + h - ah, 3.f, ah, {0.2f,0.5f,1.f,0.95f});
        }
        if (g_cfg.espName) render::Text(x, y - 2.f, {1,1,1,1}, "%s", p.name);
        if (g_cfg.espDistance) render::Text(x, y + h + 12.f, {0.85f,0.85f,0.85f,1.f}, "%.0fu", p.distance);
        if (g_cfg.espHeadDot) render::FilledCircle(head.x, head.y, 2.5f, col, 12);
    }
}

void OnCreateMove(sdk::UserCmd* cmd, bool& sendPacket) {
    if (!cmd) return;

    uintptr_t cl = util::Mod(off::MOD_CLIENT);
    if (cl && off::CL_PUNCHANGLE) util::Read(cl + off::CL_PUNCHANGLE, g_punch);

    if (g_cfg.aimRcs) {
        cmd->viewangles.x -= g_punch.x * g_cfg.aimRcsScale;
        cmd->viewangles.y -= g_punch.y * g_cfg.aimRcsScale;
    }

    if (!g_cfg.aimEnabled && !g_cfg.aimSilent) {
        cmd->viewangles.z = 0.f;
        return;
    }

    sdk::Vec3 local{};
    if (!GetLocal(local)) return;
    auto players = Collect();

    sdk::Vec3 view = cmd->viewangles;
    if (cl && off::CL_VIEWANGLES) util::Read(cl + off::CL_VIEWANGLES, view);

    float best = g_cfg.aimFov;
    bool found = false;
    sdk::Vec3 bestAng{};
    for (const auto& p : players) {
        if (!p.alive) continue;
        if (g_cfg.aimTeamCheck && p.teammate) continue;
        if (p.distance > g_cfg.espMaxDist) continue;
        float f = sdk::FovBetween(view, local, p.head);
        if (f < best) {
            best = f;
            bestAng = sdk::CalcAngle(local, p.head);
            if (g_cfg.aimRcs) {
                bestAng.x -= g_punch.x * g_cfg.aimRcsScale;
                bestAng.y -= g_punch.y * g_cfg.aimRcsScale;
            }
            found = true;
        }
    }

    if (found) {
        if (g_cfg.aimSilent) {
            cmd->viewangles = bestAng;
            sendPacket = false;
        } else {
            sdk::Vec3 d;
            d.x = sdk::NormalizeYaw(bestAng.x - cmd->viewangles.x);
            d.y = sdk::NormalizeYaw(bestAng.y - cmd->viewangles.y);
            float s = (std::max)(1.f, g_cfg.aimSmooth);
            cmd->viewangles.x += d.x / s;
            cmd->viewangles.y += d.y / s;
        }
    }

    cmd->viewangles.x = util::Clamp(cmd->viewangles.x, -89.f, 89.f);
    cmd->viewangles.y = sdk::NormalizeYaw(cmd->viewangles.y);
    cmd->viewangles.z = 0.f;
}

void OnDraw(const sdk::Screen& s) {
    if (g_cfg.watermark) {
        render::Filled(10.f, 10.f, 260.f, 22.f, {0.08f,0.08f,0.10f,0.75f});
        render::Rect(10.f, 10.f, 260.f, 22.f, g_cfg.accent, 1.f);
        render::Text(18.f, 25.f, {1,1,1,1}, "CS16OX | oxware+ | absolute olliE");
    }

    if (g_cfg.crosshair) {
        float cx = s.w * 0.5f, cy = s.h * 0.5f;
        render::Line(cx - 7, cy, cx + 7, cy, g_cfg.accent, 1.5f);
        render::Line(cx, cy - 7, cx, cy + 7, g_cfg.accent, 1.5f);
    }

    if (g_cfg.aimDrawFov && g_cfg.aimEnabled) {
        render::Circle(s.w * 0.5f, s.h * 0.5f, g_cfg.aimFov * 4.f, {1,1,1,0.35f}, 48, 1.f);
    }

    if (!g_cfg.espEnabled) return;
    auto players = Collect();
    for (const auto& p : players) {
        if (g_cfg.espTeamCheck && p.teammate) continue;
        if (p.distance > g_cfg.espMaxDist) continue;

        sdk::Vec2 foot{}, head{};
        sdk::Vec3 head3 = p.origin; head3.z += 25.f;
        if (!render::WorldToScreen(p.origin, foot, s)) continue;
        if (!render::WorldToScreen(head3, head, s)) { head = foot; head.y -= 30.f; }

        if (g_cfg.espSnapline) {
            sdk::Color col = p.teammate ? g_cfg.colTeam : g_cfg.colEnemy;
            col.a = 0.45f;
            render::Line(s.w * 0.5f, static_cast<float>(s.h), foot.x, foot.y, col, 1.f);
        }
        DrawBox(head, foot, p);
    }
}
} // namespace features
