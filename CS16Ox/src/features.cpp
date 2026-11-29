#include "features.h"
#include "config.h"
#include "render.h"
#include "offsets.h"
#include "util.h"
#include "hooks.h"
#include "engine.h"
#include <windows.h>
#include <vector>
#include <cstdio>
#include <algorithm>
#include <cmath>

namespace features {
namespace {
    sdk::Vec3 g_punch{};
    int g_localTeam = 0;
    int g_localIndex = 1;
    sdk::Vec3 g_localOrigin{};
    int g_lastPlayerCount = 0;
    DWORD g_lastCreateMoveMs = 0;

    struct Resolved {
        bool ready = false;
        uintptr_t hw = 0;
        uintptr_t cl = 0;
        uintptr_t entList = 0;   // absolute
        uintptr_t entStride = 0;
        uintptr_t offOrigin = 0x38;
        uintptr_t offAngles = 0x44;
        uintptr_t offMsgNum = 0x08;
        uintptr_t offHealth = 0x1E0;
        uintptr_t offTeam = 0x1C8;
        uintptr_t offIndex = 0x0;
        uintptr_t localIndexAddr = 0; // absolute
        char note[128]{};
    } R;

    bool SaneOrigin(const sdk::Vec3& o) {
        return std::isfinite(o.x) && std::isfinite(o.y) && std::isfinite(o.z) &&
               std::fabs(o.x) < 131072.f && std::fabs(o.y) < 131072.f && std::fabs(o.z) < 131072.f &&
               !(o.x == 0.f && o.y == 0.f && o.z == 0.f);
    }

    int ScoreLayout(uintptr_t list, uintptr_t stride,
                     uintptr_t oOrigin, uintptr_t oMsg, uintptr_t oHealth, uintptr_t oTeam,
                     int& outLocal) {
        int score = 0;
        outLocal = -1;
        for (int i = 1; i <= 32; ++i) {
            uintptr_t ent = list + static_cast<uintptr_t>(i) * stride;
            sdk::Vec3 origin{}; int msg=0, hp=0, team=0;
            if (!util::Read(ent + oOrigin, origin)) continue;
            if (!util::Read(ent + oMsg, msg)) continue;
            util::Read(ent + oHealth, hp);
            util::Read(ent + oTeam, team);
            if (msg <= 0) continue;
            if (!SaneOrigin(origin)) continue;
            score += 2; // has valid msg+origin
            if (hp > 0 && hp <= 255) score += 2;
            if (team >= 0 && team <= 10) score += 1;
            // local player candidate: valid origin, hp reasonable
            if (outLocal < 0 && hp > 0 && hp <= 100) outLocal = i;
        }
        return score;
    }

    bool TryLayout(uintptr_t hw, uintptr_t list, uintptr_t stride,
                   uintptr_t oOrigin, uintptr_t oMsg, uintptr_t oHealth, uintptr_t oTeam,
                   int /*localIdxGuess*/) {
        int localCand = -1;
        int score = ScoreLayout(list, stride, oOrigin, oMsg, oHealth, oTeam, localCand);
        if (score < 6) return false; // need at least a couple plausible entities
        R.hw = hw; R.entList = list; R.entStride = stride;
        R.offOrigin = oOrigin; R.offMsgNum = oMsg; R.offHealth = oHealth; R.offTeam = oTeam;
        if (localCand > 0) g_localIndex = localCand;
        snprintf(R.note, sizeof(R.note), "layout score=%d li=%d s=0x%X", score, g_localIndex, (unsigned)stride);
        return true;
    }

    void ResolveOffsets(bool force = false) {
        static DWORD lastTry = 0;
        DWORD now = GetTickCount();
        if (R.ready && !force) {
            if (g_lastPlayerCount == 0 && (now - lastTry) > 5000) { R.ready = false; } // retry
            else return;
        }
        lastTry = now;
        R.hw = util::Mod(off::MOD_HW);
        R.cl = util::Mod(off::MOD_CLIENT);
        if (!R.hw) { snprintf(R.note, sizeof(R.note), "no hw.dll"); R.ready = true; return; }

        int localGuess = 1;
        uintptr_t localIdxAddrs[] = {
            R.hw + off::HW_LOCAL_INDEX,
            R.hw + 0x005EC2F0, R.hw + 0x007C75B8, R.hw + 0x006E2C30, 0
        };
        for (uintptr_t a : localIdxAddrs) {
            int v = 0;
            if (a && util::Read(a, v) && v >= 1 && v <= 32) { localGuess = v; R.localIndexAddr = a; break; }
        }
        g_localIndex = localGuess;

        uintptr_t listCandidates[] = {
            R.hw + off::HW_ENTITY_LIST,
            R.hw + 0x005DBF28, R.hw + 0x00601A60, R.hw + 0x005EC2C0, R.hw + 0x0060A1C0,
            R.hw + 0x007C75C0, R.hw + 0x0083A000, R.hw + 0x007C7BC0, R.hw + 0x007C5BC0,
            R.hw + 0x00603A60, R.hw + 0x005E2F28, R.hw + 0x00842A28, R.hw + 0x009A3C80, 0
        };
        uintptr_t strides[]   = { 0x4F4, 0x4F8, 0x504, 0x508, 0x520, 0x3D4, 0x324, 0 };
        uintptr_t originOffs[]= { 0x38, 0x3C, 0x2C, 0x28, 0x5C, 0 };
        uintptr_t msgOffs[]   = { 0x08, 0x04, 0x0C, 0x10, 0 };
        uintptr_t hpOffs[]    = { 0x1E0, 0x1DC, 0x1D8, 0x17C, 0x180, 0x160, 0 };
        uintptr_t teamOffs[]  = { 0x1C8, 0x1C4, 0x1CC, 0x1D0, 0x19C, 0x9C, 0 };

        int bestScore = -1;
        Resolved best = R;
        int bestLocal = localGuess;

        for (int li = 0; listCandidates[li]; ++li) {
            uintptr_t list = listCandidates[li];
            int probe = 0;
            if (!util::Read(list + 0x4, probe)) continue;
            for (int si = 0; strides[si]; ++si)
            for (int oi = 0; originOffs[oi]; ++oi)
            for (int mi = 0; msgOffs[mi]; ++mi)
            for (int hi = 0; hpOffs[hi]; ++hi)
            for (int ti = 0; teamOffs[ti]; ++ti) {
                int candLocal = -1;
                int sc = ScoreLayout(list, strides[si], originOffs[oi], msgOffs[mi], hpOffs[hi], teamOffs[ti], candLocal);
                if (sc > bestScore) {
                    bestScore = sc;
                    best = R;
                    best.hw = R.hw; best.cl = R.cl; best.localIndexAddr = R.localIndexAddr;
                    best.entList = list; best.entStride = strides[si];
                    best.offOrigin = originOffs[oi]; best.offMsgNum = msgOffs[mi];
                    best.offHealth = hpOffs[hi]; best.offTeam = teamOffs[ti];
                    bestLocal = (candLocal > 0) ? candLocal : localGuess;
                    snprintf(best.note, sizeof(best.note), "best score=%d s=0x%X", sc, (unsigned)strides[si]);
                }
            }
        }

        if (bestScore >= 4) {
            R = best;
            g_localIndex = bestLocal;
            R.ready = true;
            return;
        }

        R.entList = R.hw + off::HW_ENTITY_LIST;
        R.entStride = off::ENT_STRIDE;
        R.offOrigin = off::ENT_ORIGIN;
        R.offMsgNum = off::ENT_MSGNUM;
        R.offHealth = off::ENT_HEALTH;
        R.offTeam = off::ENT_TEAM;
        snprintf(R.note, sizeof(R.note), "fallback score=%d", bestScore);
        R.ready = true;
    }

    bool GetLocal(sdk::Vec3& origin) {
        engine::Init();
        auto eng = engine::Eng();
        if (eng) {
            hl::cl_entity_t* le = engine::GetLocal();
            if (le && le->index > 0 && le->index <= 32) {
                g_localIndex = le->index;
                sdk::Vec3 o = le->curstate.origin;
                if (!SaneOrigin(o)) o = le->origin;
                if (SaneOrigin(o)) {
                    g_localOrigin = o;
                    origin = o;
                    int team = le->curstate.team;
                    if (team >= 0 && team <= 10) g_localTeam = team;
                    return true;
                }
            }
        }

        // fallback to old resolver if engine not ready
        ResolveOffsets();
        uintptr_t hw = R.hw;
        if (!hw || !R.entList || !R.entStride) return false;
        int idx = g_localIndex;
        int tmpIdx = 0;
        if (R.localIndexAddr && util::Read(R.localIndexAddr, tmpIdx) && tmpIdx > 0 && tmpIdx <= 32)
            idx = tmpIdx;
        g_localIndex = idx;
        uintptr_t ent = R.entList + static_cast<uintptr_t>(idx) * R.entStride;
        sdk::Vec3 o{}; int team = 0;
        if (!util::Read(ent + R.offOrigin, o)) return false;
        util::Read(ent + R.offTeam, team);
        origin = o; g_localOrigin = o; g_localTeam = team;
        return true;
    }

    std::vector<sdk::PlayerInfo> Collect() {
        std::vector<sdk::PlayerInfo> out;
        sdk::Vec3 local{};
        bool hasLocal = GetLocal(local);

        auto eng = engine::Eng();
        if (eng) {
            int maxc = engine::MaxClients();
            for (int i = 1; i <= maxc; ++i) {
                hl::cl_entity_t* ent = engine::GetEntity(i);
                if (!ent) continue;
                if (i == g_localIndex) continue;
                const auto& cs = ent->curstate;
                if (cs.messagenum <= 0) continue;
                sdk::Vec3 origin = cs.origin;
                if (!SaneOrigin(origin)) origin = ent->origin;
                if (!SaneOrigin(origin)) continue;
                int health = cs.health;
                int team = cs.team;
                bool alive = health > 0 && health <= 255;
                if (!alive) continue;

                sdk::PlayerInfo p{};
                p.index = i;
                p.alive = true;
                p.health = (std::max)(0, (std::min)(health, 100));
                p.team = team;
                p.teammate = (g_localTeam >= 1 && g_localTeam <= 4 && team == g_localTeam);
                p.origin = origin;
                p.head = origin; p.head.z += 25.f;
                p.distance = hasLocal ? (origin - local).Len() : 0.f;
                snprintf(p.name, sizeof(p.name), "ID %d", i);
                out.push_back(p);
            }
            g_lastPlayerCount = static_cast<int>(out.size());
            return out;
        }

        // fallback to old resolver
        ResolveOffsets();
        uintptr_t hw = R.hw;
        if (!hw || !R.entList || !R.entStride) return out;
        for (int i = 1; i <= off::MAX_PLAYERS; ++i) {
            if (i == g_localIndex) continue;
            uintptr_t ent = R.entList + static_cast<uintptr_t>(i) * R.entStride;
            int msgnum = 0, health = 0, team = 0;
            sdk::Vec3 origin{};
            if (!util::Read(ent + R.offMsgNum, msgnum)) continue;
            if (msgnum <= 0) continue;
            if (!util::Read(ent + R.offOrigin, origin)) continue;
            if (!SaneOrigin(origin)) continue;
            util::Read(ent + R.offHealth, health);
            util::Read(ent + R.offTeam, team);
            sdk::PlayerInfo p{};
            p.index = i;
            p.alive = health > 0 && health <= 255;
            p.health = (std::max)(0, (std::min)(health, 100));
            p.team = team;
            p.teammate = (g_localTeam >= 1 && g_localTeam <= 4 && team == g_localTeam);
            p.origin = origin;
            p.head = origin; p.head.z += 25.f;
            p.distance = hasLocal ? (origin - local).Len() : 0.f;
            snprintf(p.name, sizeof(p.name), "ID %d", i);
            if (p.alive) out.push_back(p);
        }
        g_lastPlayerCount = static_cast<int>(out.size());
        return out;
    }

    bool ShouldShowPlayer(const sdk::PlayerInfo& p) {
        if (g_cfg.espType == 0 && p.teammate) return false;  // Enemy only
        if (g_cfg.espType == 1 && !p.teammate) return false; // Team only
        if (p.distance > g_cfg.espMaxDist) return false;
        return true;
    }

    sdk::Color HealthColor(int hp) {
        float t = util::Clamp(hp / 100.f, 0.f, 1.f);
        return {1.f - t, t, 0.15f, 0.95f};
    }

    void DrawCrosshair(const sdk::Screen& s) {
        float cx = s.w * 0.5f;
        float cy = s.h * 0.5f;
        if (g_cfg.crosshairRecoil) {
            cx -= g_punch.y * 2.f;
            cy += g_punch.x * 2.f;
        }
        sdk::Color c = g_cfg.accent;
        c.a = 0.95f;
        if (g_cfg.crosshairStyle == 0) { // cross
            render::Line(cx - 8, cy, cx - 2, cy, c, 1.5f);
            render::Line(cx + 2, cy, cx + 8, cy, c, 1.5f);
            render::Line(cx, cy - 8, cx, cy - 2, c, 1.5f);
            render::Line(cx, cy + 2, cx, cy + 8, c, 1.5f);
        } else if (g_cfg.crosshairStyle == 1) { // dot
            render::FilledCircle(cx, cy, 2.5f, c, 10);
        } else { // circle
            render::Circle(cx, cy, 8.f, c, 24, 1.5f);
            render::FilledCircle(cx, cy, 1.5f, c, 8);
        }
    }

    void DrawSkeletonApprox(const sdk::Vec2& head, const sdk::Vec2& foot, const sdk::Color& col) {
        float h = foot.y - head.y;
        float cx = (head.x + foot.x) * 0.5f;
        float top = head.y;
        sdk::Vec2 neck{cx, top + h * 0.12f};
        sdk::Vec2 chest{cx, top + h * 0.28f};
        sdk::Vec2 pelvis{cx, top + h * 0.52f};
        sdk::Vec2 lsh{cx - h*0.12f, top + h*0.20f};
        sdk::Vec2 rsh{cx + h*0.12f, top + h*0.20f};
        sdk::Vec2 lel{cx - h*0.18f, top + h*0.36f};
        sdk::Vec2 rel{cx + h*0.18f, top + h*0.36f};
        sdk::Vec2 lha{cx - h*0.20f, top + h*0.50f};
        sdk::Vec2 rha{cx + h*0.20f, top + h*0.50f};
        sdk::Vec2 lkn{cx - h*0.10f, top + h*0.72f};
        sdk::Vec2 rkn{cx + h*0.10f, top + h*0.72f};
        sdk::Vec2 lfo{cx - h*0.12f, top + h*0.96f};
        sdk::Vec2 rfo{cx + h*0.12f, top + h*0.96f};
        sdk::Color sk = g_cfg.colSkeleton;
        sk.a = col.a;
        auto B = [&](sdk::Vec2 a, sdk::Vec2 b){ render::Line(a.x,a.y,b.x,b.y,sk,1.2f); };
        B({cx, top + h*0.06f}, neck); B(neck, chest); B(chest, pelvis);
        B(neck,lsh); B(lsh,lel); B(lel,lha);
        B(neck,rsh); B(rsh,rel); B(rel,rha);
        B(pelvis,lkn); B(lkn,lfo);
        B(pelvis,rkn); B(rkn,rfo);
    }

    void DrawPlayer(const sdk::PlayerInfo& p, const sdk::Screen& s) {
        sdk::Vec2 foot{}, head{};
        sdk::Vec3 head3 = p.origin; head3.z += 25.f;
        if (!render::WorldToScreen(p.origin, foot, s)) return;
        if (!render::WorldToScreen(head3, head, s)) { head = foot; head.y -= 30.f; }

        float h = foot.y - head.y;
        if (h < 5.f) h = 5.f;
        float w = h * 0.45f;
        float x = head.x - w * 0.5f;
        float y = head.y;

        sdk::Color col = p.teammate ? g_cfg.colTeam : g_cfg.colEnemy;
        sdk::Color fill = g_cfg.colFill;
        fill.a = g_cfg.espFillAlpha;

        if (g_cfg.glowEnabled) {
            sdk::Color gc = g_cfg.glowHealthBased ? HealthColor(p.health) : g_cfg.colGlow;
            gc.a = 0.25f;
            render::Rect(x - 3.f, y - 3.f, w + 6.f, h + 6.f, gc, 2.f);
        }

        if (g_cfg.espFilled) render::Filled(x, y, w, h, fill);
        if (g_cfg.espBox) {
            if (g_cfg.espOutline) {
                render::Rect(x - 1.f, y - 1.f, w + 2.f, h + 2.f, {0,0,0,0.8f}, 1.f);
                render::Rect(x + 1.f, y + 1.f, w - 2.f, h - 2.f, {0,0,0,0.8f}, 1.f);
            }
            render::Rect(x, y, w, h, col, 1.2f);
        }
        if (g_cfg.espCorner) {
            float cLen = w * 0.25f;
            sdk::Color bk{0,0,0,0.85f};
            auto corner = [&](float x1,float y1,float x2,float y2,float x3,float y3){
                render::Line(x1,y1,x2,y2,bk,3.f); render::Line(x2,y2,x3,y3,bk,3.f);
                render::Line(x1,y1,x2,y2,col,1.2f); render::Line(x2,y2,x3,y3,col,1.2f);
            };
            corner(x, y+cLen, x, y, x+cLen, y);
            corner(x+w-cLen, y, x+w, y, x+w, y+cLen);
            corner(x, y+h-cLen, x, y+h, x+cLen, y+h);
            corner(x+w-cLen, y+h, x+w, y+h, x+w, y+h-cLen);
        }

        if (g_cfg.espHealthBar) {
            float hp = util::Clamp(static_cast<float>(p.health), 0.f, 100.f);
            float hh = h * (hp / 100.f);
            render::Filled(x - 6.f, y, 3.f, h, {0.12f,0.12f,0.12f,0.9f});
            render::Filled(x - 6.f, y + h - hh, 3.f, hh, HealthColor(p.health));
            render::Text(x - 22.f, y + h - hh + 4.f, {1,1,1,0.9f}, "%d", p.health);
        }
        if (g_cfg.espArmorBar && p.armor > 0) {
            float ap = util::Clamp(static_cast<float>(p.armor), 0.f, 100.f);
            float ah = h * (ap / 100.f);
            render::Filled(x + w + 3.f, y, 3.f, h, {0.12f,0.12f,0.12f,0.9f});
            render::Filled(x + w + 3.f, y + h - ah, 3.f, ah, {0.2f,0.5f,1.f,0.95f});
        }

        if (g_cfg.espSkeleton) DrawSkeletonApprox(head, foot, col);
        if (g_cfg.espHeadBox) render::Rect(head.x - h*0.08f, head.y, h*0.16f, h*0.12f, col, 1.f);
        if (g_cfg.espHitboxes) {
            render::Rect(head.x - h*0.08f, head.y, h*0.16f, h*0.12f, {1,0.3f,0.3f,0.8f}, 1.f);
            render::Rect(x + w*0.2f, y + h*0.18f, w*0.6f, h*0.28f, {0.95f,0.8f,0.2f,0.7f}, 1.f);
        }

        float textY = y - 4.f;
        if (g_cfg.espName) { render::Text(x, textY, {1,1,1,1}, "%s", p.name); textY -= 12.f; }

        float bottomY = y + h + 12.f;
        if (g_cfg.espDistance) { render::Text(x, bottomY, {0.85f,0.85f,0.85f,1}, "%.0fm", p.distance / 32.f); bottomY += 12.f; }
        if (g_cfg.espWeapon) { render::Text(x, bottomY, {0.9f,0.9f,0.7f,1}, "weapon"); }

        if (g_cfg.espFlags) {
            float fx = x + w + 8.f;
            float fy = y + 2.f;
            if (p.health < 30) { render::Text(fx, fy, {1,0.4f,0.4f,1}, "LOW"); fy += 12.f; }
            if (p.distance < 300.f) { render::Text(fx, fy, {1,0.9f,0.4f,1}, "NEAR"); fy += 12.f; }
        }

        if (g_cfg.espSnaplines) {
            float sx = s.w * 0.5f;
            float sy = static_cast<float>(s.h);
            if (g_cfg.espSnaplinePos == 0) sy = 0.f;
            else if (g_cfg.espSnaplinePos == 2) sy = s.h * 0.5f;
            sdk::Color sc = col; sc.a = 0.45f;
            render::Line(sx, sy, foot.x, foot.y, sc, 1.f);
        }
    }

    void DrawRadar(const sdk::Screen& s) {
        if (!g_cfg.radarEnabled) return;
        float size = g_cfg.radarSize;
        float rx = s.w - size - 20.f;
        float ry = 20.f;
        render::Filled(rx, ry, size, size, {0.08f,0.09f,0.11f,0.75f});
        render::Rect(rx, ry, size, size, g_cfg.accent, 1.f);
        render::Line(rx + size*0.5f, ry, rx + size*0.5f, ry + size, {1,1,1,0.12f}, 1.f);
        render::Line(rx, ry + size*0.5f, rx + size, ry + size*0.5f, {1,1,1,0.12f}, 1.f);
        render::FilledCircle(rx + size*0.5f, ry + size*0.5f, 3.f, {1,1,1,1}, 10);

        auto players = Collect();
        for (const auto& p : players) {
            if (g_cfg.espType == 0 && p.teammate) continue;
            if (g_cfg.espType == 1 && !p.teammate) continue;
            float dx = (p.origin.x - g_localOrigin.x) / (g_cfg.radarZoom * 10.f);
            float dy = (p.origin.y - g_localOrigin.y) / (g_cfg.radarZoom * 10.f);
            float px = rx + size*0.5f + dx;
            float py = ry + size*0.5f - dy;
            if (px < rx+2 || px > rx+size-2 || py < ry+2 || py > ry+size-2) continue;
            sdk::Color c = p.teammate ? g_cfg.colTeam : g_cfg.colEnemy;
            render::FilledCircle(px, py, 3.f, c, 8);
        }
        render::Text(rx + 6.f, ry + size - 6.f, {0.7f,0.7f,0.7f,1}, "RADAR");
    }
}

void OnCreateMove(sdk::UserCmd* cmd, bool& sendPacket) {
    if (!cmd) return;
    g_lastCreateMoveMs = GetTickCount();

    const int IN_ATTACK = (1 << 0);
    const int IN_JUMP   = (1 << 1);

    uintptr_t cl = util::Mod(off::MOD_CLIENT);
    if (cl && off::CL_PUNCHANGLE) util::Read(cl + off::CL_PUNCHANGLE, g_punch);

    // RCS always applies when enabled
    if (g_cfg.aimRcs) {
        cmd->viewangles.x -= g_punch.x * g_cfg.aimRcsScale;
        cmd->viewangles.y -= g_punch.y * g_cfg.aimRcsScale;
    }

    // Bunnyhop: simple hold; onground read is build-dependent, keep safe default
    if (g_cfg.bhop && (GetAsyncKeyState(VK_SPACE) & 0x8000)) {
        static bool flip = false;
        cmd->buttons |= flip ? IN_JUMP : 0;
        flip = !flip;
    }

    bool wantAim = g_cfg.aimEnabled || g_cfg.aimSilent;
    if (wantAim) {
        sdk::Vec3 local{};
        if (GetLocal(local)) {
            auto players = Collect();
            sdk::Vec3 view = cmd->viewangles;
            if (cl && off::CL_VIEWANGLES) util::Read(cl + off::CL_VIEWANGLES, view);

            float best = g_cfg.aimFov;
            bool found = false;
            sdk::Vec3 bestAng{};
            for (const auto& p : players) {
                if (!p.alive) continue;
                if (g_cfg.aimTeamCheck && p.teammate) continue;
                if (g_cfg.espType == 0 && p.teammate) continue;
                if (p.distance > g_cfg.espMaxDist) continue;
                sdk::Vec3 target = p.head;
                if (g_cfg.aimBone == 1) { target = p.origin; target.z += 18.f; }
                else if (g_cfg.aimBone == 2) { target = p.origin; target.z += 10.f; }
                float f = sdk::FovBetween(view, local, target);
                if (f < best) {
                    best = f;
                    bestAng = sdk::CalcAngle(local, target);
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
                    float sm = (std::max)(1.f, g_cfg.aimSmooth);
                    cmd->viewangles.x += d.x / sm;
                    cmd->viewangles.y += d.y / sm;
                }
                if (g_cfg.aimAutoFire) cmd->buttons |= IN_ATTACK;
            }
        }
    }

    // Simple triggerbot fallback when aim off: fire key emulation not done here; keep safe no-op
    (void)sendPacket;

    cmd->viewangles.x = util::Clamp(cmd->viewangles.x, -89.f, 89.f);
    cmd->viewangles.y = sdk::NormalizeYaw(cmd->viewangles.y);
    cmd->viewangles.z = 0.f;
}

void OnPlayerMove(void* /*ppmove*/, int /*server*/) {
    // Fallback hook: marks activity; useful for builds where we hook PlayerMove.
    g_lastCreateMoveMs = GetTickCount();
}

void OnDraw(const sdk::Screen& s) {
    if (g_cfg.watermark) {
        const char* text = "CS16OX  |  oxware+  |  INSERT menu  |  END unload";
        float tw = render::TextWidth(text) + 20.f;
        render::Filled(12.f, 10.f, tw, 26.f, {0.086f,0.094f,0.114f,0.85f});
        render::Rect(12.f, 10.f, tw, 26.f, g_cfg.accent, 1.f);
        render::Filled(12.f, 10.f, 3.f, 26.f, g_cfg.accent);
        render::Text(22.f, 28.f, {0.95f,0.95f,0.97f,1.f}, "%s", text);
    }

    if (g_cfg.crosshair) DrawCrosshair(s);

    if (g_cfg.aimDrawFov && (g_cfg.aimEnabled || g_cfg.aimSilent)) {
        float r = g_cfg.aimFov * (s.w / 180.f) * 1.5f;
        render::Circle(s.w * 0.5f, s.h * 0.5f, r, {1,1,1,0.22f}, 64, 1.f);
    }

    if (g_cfg.localInfo) {
        char buf[128]{};
        snprintf(buf, sizeof(buf), "team: %d  idx: %d  punch: %.1f %.1f", g_localTeam, g_localIndex, g_punch.x, g_punch.y);
        render::Text(14.f, s.h - 18.f, {0.75f,0.75f,0.78f,0.9f}, "%s", buf);
    }

    if (g_cfg.espEnabled) {
        auto players = Collect();
        for (const auto& p : players) {
            if (!ShouldShowPlayer(p)) continue;
            DrawPlayer(p, s);
        }
    }

    DrawRadar(s);

    if (g_cfg.spectatorList) {
        render::Filled(s.w - 190.f, 80.f, 170.f, 24.f, {0.086f,0.094f,0.114f,0.75f});
        render::Rect(s.w - 190.f, 80.f, 170.f, 24.f, g_cfg.accent, 1.f);
        render::Text(s.w - 182.f, 97.f, {1,1,1,1}, "Spectators");
        render::Text(s.w - 182.f, 116.f, {0.65f,0.65f,0.68f,1}, "engine hook required");
    }

    if (g_cfg.debugPanel) {
        float pw = 320.f;
        float ph = 156.f;
        float px = 12.f;
        float py = 44.f;
        if (px + pw > s.w - 8.f) px = (std::max)(8.f, s.w - pw - 8.f);
        if (py + ph > s.h - 8.f) py = (std::max)(8.f, s.h - ph - 8.f);

        render::Filled(px, py, pw, ph, {0.086f,0.094f,0.114f,0.84f});
        render::Rect(px, py, pw, ph, g_cfg.accent, 1.f);
        render::Filled(px, py, pw, 22.f, {g_cfg.accent.r, g_cfg.accent.g, g_cfg.accent.b, 0.25f});
        render::Text(px + 8.f, py + 15.f, {1,1,1,1}, "DEBUG / HOOK STATUS");

        uintptr_t hw = util::Mod(off::MOD_HW);
        uintptr_t cl = util::Mod(off::MOD_CLIENT);
        bool cm = hooks::CreateMoveInstalled();
        bool pm = hooks::PlayerMoveInstalled();
        bool engReady = engine::Eng() != nullptr;
        render::Text(px + 8.f, py + 36.f, (cm||pm) ? sdk::Color{0.3f,1.f,0.4f,1} : sdk::Color{1.f,0.35f,0.35f,1},
                     "CM:%s PM:%s ENG:%s", cm ? "ON" : "NO", pm ? "ON" : "NO", engReady ? "ON" : "NO");
        render::Text(px + 8.f, py + 52.f, {0.9f,0.9f,0.9f,1}, "hw: 0x%08X cl: 0x%08X", static_cast<unsigned>(hw), static_cast<unsigned>(cl));
        render::Text(px + 8.f, py + 68.f, {0.9f,0.9f,0.9f,1}, "Local idx=%d team=%d max=%d", g_localIndex, g_localTeam, engine::MaxClients());
        render::Text(px + 8.f, py + 84.f, {0.9f,0.9f,0.9f,1}, "Players=%d  CM=%s  Origin %.0f %.0f %.0f", g_lastPlayerCount, CreateMoveActive() ? "yes" : "no", g_localOrigin.x, g_localOrigin.y, g_localOrigin.z);
        render::Text(px + 8.f, py + 100.f, {0.9f,0.9f,0.9f,1}, "Punch %.2f %.2f", g_punch.x, g_punch.y);
        render::Text(px + 8.f, py + 116.f, {0.75f,0.75f,0.78f,1}, "%s", engine::StatusNote());
        render::Text(px + 8.f, py + 132.f, {0.75f,0.75f,0.78f,1}, "List 0x%08X S0x%X %s", (unsigned)R.entList, (unsigned)R.entStride, R.note[0]?R.note:"");

        static DWORD lastDump = 0;
        DWORD now = GetTickCount();
        if (now - lastDump > 1000) {
            lastDump = now;
            char path[MAX_PATH]{};
            DWORD n = GetTempPathA(MAX_PATH, path);
            if (n > 0 && n < MAX_PATH) {
                strcat_s(path, "cs16ox_debug.txt");
                FILE* df = nullptr;
                fopen_s(&df, path, "wt");
                if (df) {
                    auto eng = engine::Eng();
                    fprintf(df, "CreateMove: %s\n", cm ? "HOOKED" : "NOT FOUND");
                    fprintf(df, "PM hooked: %s\n", pm ? "yes" : "no");
                    fprintf(df, "CM active: %s\n", CreateMoveActive() ? "yes" : "no");
                    fprintf(df, "SwapBuffers: 0x%p\n", hooks::SwapBuffersTarget());
                    fprintf(df, "hw.dll: 0x%08X\n", static_cast<unsigned>(hw));
                    fprintf(df, "client.dll: 0x%08X\n", static_cast<unsigned>(cl));
                    fprintf(df, "Engine: 0x%08X\n", static_cast<unsigned>((uintptr_t)eng));
                    fprintf(df, "EngineNote: %s\n", engine::StatusNote());
                    fprintf(df, "MaxClients: %d\n", engine::MaxClients());
                    fprintf(df, "Local: idx=%d team=%d origin=(%.1f %.1f %.1f)\n", g_localIndex, g_localTeam, g_localOrigin.x, g_localOrigin.y, g_localOrigin.z);
                    fprintf(df, "Players: %d\n", g_lastPlayerCount);
                    fprintf(df, "Punch: %.2f %.2f\n", g_punch.x, g_punch.y);

                    if (eng) {
                        hl::cl_entity_t* le = engine::GetLocal();
                        if (le) {
                            fprintf(df, "LocalEnt: idx=%d cur.origin=(%.1f %.1f %.1f) msg=%d hp=%d team=%d\n",
                                    le->index, le->curstate.origin.x, le->curstate.origin.y, le->curstate.origin.z,
                                    le->curstate.messagenum, le->curstate.health, le->curstate.team);
                        }
                        fprintf(df, "--- engine slots 1..32 ---\n");
                        int maxc = engine::MaxClients();
                        for (int i = 1; i <= 32; ++i) {
                            hl::cl_entity_t* ent = (i <= maxc) ? engine::GetEntity(i) : nullptr;
                            if (!ent) { if (i <= maxc) fprintf(df, "[%02d] null\n", i); continue; }
                            const auto& cs = ent->curstate;
                            bool any = cs.messagenum != 0 || cs.health != 0 || SaneOrigin(cs.origin) || SaneOrigin(ent->origin);
                            if (any || i == g_localIndex) {
                                fprintf(df, "[%02d]%s msg=%d hp=%d tm=%d org=(%.0f,%.0f,%.0f) entorg=(%.0f,%.0f,%.0f) ply=%d\n",
                                        i, (i==g_localIndex)?"*":" ", cs.messagenum, cs.health, cs.team,
                                        cs.origin.x, cs.origin.y, cs.origin.z,
                                        ent->origin.x, ent->origin.y, ent->origin.z, ent->player);
                            }
                        }
                    } else {
                        fprintf(df, "EntList: 0x%08X Stride: 0x%X\n", static_cast<unsigned>(R.entList), static_cast<unsigned>(R.entStride));
                        fprintf(df, "OriginOff: 0x%X MsgOff: 0x%X HpOff: 0x%X TeamOff: 0x%X\n",
                                (unsigned)R.offOrigin,(unsigned)R.offMsgNum,(unsigned)R.offHealth,(unsigned)R.offTeam);
                        fprintf(df, "Note: %s\n", R.note);
                    }
                    fclose(df);
                }
            }
        }
    }

    if (g_cfg.hitMarker) {
        // hitmarker is event-driven; placeholder dot when enabled to show it's wired
        // real implementation needs damage event hook
    }
}
} // namespace features

int features::LastPlayerCount() { return g_lastPlayerCount; }
int features::LocalIndex() { return g_localIndex; }
int features::LocalTeam() { return g_localTeam; }
bool features::CreateMoveActive() { return g_lastCreateMoveMs != 0 && (GetTickCount() - g_lastCreateMoveMs) < 2000; }
float features::LastPunchX() { return g_punch.x; }
float features::LastPunchY() { return g_punch.y; }

