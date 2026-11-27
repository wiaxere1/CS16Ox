#include "render.h"
#include <gl/GL.h>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cmath>
#include <cstdint>

namespace render {
namespace {
    float g_mvp[16]{};
    int g_vp[4]{};

    // 5x7 bitmap font, 96 chars 32..127, each 5 columns, bit 0 = top row.
    static const uint8_t kFont[96][5] = {
        {0x00,0x00,0x00,0x00,0x00}, // 32 space
        {0x00,0x00,0x5f,0x00,0x00}, // 33 !
        {0x00,0x07,0x00,0x07,0x00}, // 34 "
        {0x14,0x7f,0x14,0x7f,0x14}, // 35 #
        {0x24,0x2a,0x7f,0x2a,0x12}, // 36 $
        {0x23,0x13,0x08,0x64,0x62}, // 37 %
        {0x36,0x49,0x55,0x22,0x50}, // 38 &
        {0x00,0x05,0x03,0x00,0x00}, // 39 '
        {0x00,0x1c,0x22,0x41,0x00}, // 40 (
        {0x00,0x41,0x22,0x1c,0x00}, // 41 )
        {0x14,0x08,0x3e,0x08,0x14}, // 42 *
        {0x08,0x08,0x3e,0x08,0x08}, // 43 +
        {0x00,0x50,0x30,0x00,0x00}, // 44 ,
        {0x08,0x08,0x08,0x08,0x08}, // 45 -
        {0x00,0x60,0x60,0x00,0x00}, // 46 .
        {0x20,0x10,0x08,0x04,0x02}, // 47 /
        {0x3e,0x51,0x49,0x45,0x3e}, // 48 0
        {0x00,0x42,0x7f,0x40,0x00}, // 49 1
        {0x42,0x61,0x51,0x49,0x46}, // 50 2
        {0x21,0x41,0x45,0x4b,0x31}, // 51 3
        {0x18,0x14,0x12,0x7f,0x10}, // 52 4
        {0x27,0x45,0x45,0x45,0x39}, // 53 5
        {0x3c,0x4a,0x49,0x49,0x30}, // 54 6
        {0x01,0x71,0x09,0x05,0x03}, // 55 7
        {0x36,0x49,0x49,0x49,0x36}, // 56 8
        {0x06,0x49,0x49,0x29,0x1e}, // 57 9
        {0x00,0x36,0x36,0x00,0x00}, // 58 :
        {0x00,0x56,0x36,0x00,0x00}, // 59 ;
        {0x08,0x14,0x22,0x41,0x00}, // 60 <
        {0x14,0x14,0x14,0x14,0x14}, // 61 =
        {0x00,0x41,0x22,0x14,0x08}, // 62 >
        {0x02,0x01,0x51,0x09,0x06}, // 63 ?
        {0x32,0x49,0x79,0x41,0x3e}, // 64 @
        {0x7e,0x11,0x11,0x11,0x7e}, // 65 A
        {0x7f,0x49,0x49,0x49,0x36}, // 66 B
        {0x3e,0x41,0x41,0x41,0x22}, // 67 C
        {0x7f,0x41,0x41,0x22,0x1c}, // 68 D
        {0x7f,0x49,0x49,0x49,0x41}, // 69 E
        {0x7f,0x09,0x09,0x09,0x01}, // 70 F
        {0x3e,0x41,0x49,0x49,0x7a}, // 71 G
        {0x7f,0x08,0x08,0x08,0x7f}, // 72 H
        {0x00,0x41,0x7f,0x41,0x00}, // 73 I
        {0x20,0x40,0x41,0x3f,0x01}, // 74 J
        {0x7f,0x08,0x14,0x22,0x41}, // 75 K
        {0x7f,0x40,0x40,0x40,0x40}, // 76 L
        {0x7f,0x02,0x0c,0x02,0x7f}, // 77 M
        {0x7f,0x04,0x08,0x10,0x7f}, // 78 N
        {0x3e,0x41,0x41,0x41,0x3e}, // 79 O
        {0x7f,0x09,0x09,0x09,0x06}, // 80 P
        {0x3e,0x41,0x51,0x21,0x5e}, // 81 Q
        {0x7f,0x09,0x19,0x29,0x46}, // 82 R
        {0x46,0x49,0x49,0x49,0x31}, // 83 S
        {0x01,0x01,0x7f,0x01,0x01}, // 84 T
        {0x3f,0x40,0x40,0x40,0x3f}, // 85 U
        {0x1f,0x20,0x40,0x20,0x1f}, // 86 V
        {0x3f,0x40,0x38,0x40,0x3f}, // 87 W
        {0x63,0x14,0x08,0x14,0x63}, // 88 X
        {0x07,0x08,0x70,0x08,0x07}, // 89 Y
        {0x61,0x51,0x49,0x45,0x43}, // 90 Z
        {0x00,0x7f,0x41,0x41,0x00}, // 91 [
        {0x02,0x04,0x08,0x10,0x20}, // 92 backslash
        {0x00,0x41,0x41,0x7f,0x00}, // 93 ]
        {0x04,0x02,0x01,0x02,0x04}, // 94 ^
        {0x40,0x40,0x40,0x40,0x40}, // 95 _
        {0x00,0x01,0x02,0x04,0x00}, // 96 `
        {0x20,0x54,0x54,0x54,0x78}, // 97 a
        {0x7f,0x48,0x44,0x44,0x38}, // 98 b
        {0x38,0x44,0x44,0x44,0x20}, // 99 c
        {0x38,0x44,0x44,0x48,0x7f}, // 100 d
        {0x38,0x54,0x54,0x54,0x18}, // 101 e
        {0x08,0x7e,0x09,0x01,0x02}, // 102 f
        {0x0c,0x52,0x52,0x52,0x3e}, // 103 g
        {0x7f,0x08,0x04,0x04,0x78}, // 104 h
        {0x00,0x44,0x7d,0x40,0x00}, // 105 i
        {0x20,0x40,0x44,0x3d,0x00}, // 106 j
        {0x7f,0x10,0x28,0x44,0x00}, // 107 k
        {0x00,0x41,0x7f,0x40,0x00}, // 108 l
        {0x7c,0x04,0x18,0x04,0x78}, // 109 m
        {0x7c,0x08,0x04,0x04,0x78}, // 110 n
        {0x38,0x44,0x44,0x44,0x38}, // 111 o
        {0x7c,0x14,0x14,0x14,0x08}, // 112 p
        {0x08,0x14,0x14,0x18,0x7c}, // 113 q
        {0x7c,0x08,0x04,0x04,0x08}, // 114 r
        {0x48,0x54,0x54,0x54,0x20}, // 115 s
        {0x04,0x3f,0x44,0x40,0x20}, // 116 t
        {0x3c,0x40,0x40,0x20,0x7c}, // 117 u
        {0x1c,0x20,0x40,0x20,0x1c}, // 118 v
        {0x3c,0x40,0x30,0x40,0x3c}, // 119 w
        {0x44,0x28,0x10,0x28,0x44}, // 120 x
        {0x0c,0x50,0x50,0x50,0x3c}, // 121 y
        {0x44,0x64,0x54,0x4c,0x44}, // 122 z
        {0x00,0x08,0x36,0x41,0x00}, // 123 {
        {0x00,0x00,0x7f,0x00,0x00}, // 124 |
        {0x00,0x41,0x36,0x08,0x00}, // 125 }
        {0x10,0x08,0x08,0x10,0x08}, // 126 ~
        {0x00,0x00,0x00,0x00,0x00}, // 127
    };

    constexpr float kTextScale = 1.5f; // 5x7 -> 7.5x10.5, spacing ~9px
    constexpr float kGlyphW = 5.f;
    constexpr float kGlyphH = 7.f;
    constexpr float kGlyphSpacing = 1.f;
}

bool Init(HDC) { return true; }
void Shutdown() {}

void Begin(const sdk::Screen& s) {
    glGetIntegerv(GL_VIEWPORT, g_vp);
    float mm[16]{}, pm[16]{};
    glGetFloatv(GL_MODELVIEW_MATRIX, mm);
    glGetFloatv(GL_PROJECTION_MATRIX, pm);
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            g_mvp[i*4+j] = pm[i*4+0]*mm[0*4+j] + pm[i*4+1]*mm[1*4+j] +
                           pm[i*4+2]*mm[2*4+j] + pm[i*4+3]*mm[3*4+j];

    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);
    glDisable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, s.w, s.h, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
}

void End() {
    glDisable(GL_SCISSOR_TEST);
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glPopAttrib();
}

void SetClip(float x, float y, float w, float h) {
    if (w <= 0.f || h <= 0.f) { glDisable(GL_SCISSOR_TEST); return; }
    // GL scissor uses bottom-left origin
    GLint vy = g_vp[3] - static_cast<GLint>(y + h);
    glEnable(GL_SCISSOR_TEST);
    glScissor(static_cast<GLint>(x), vy, static_cast<GLint>(w), static_cast<GLint>(h));
}

void ResetClip() {
    glDisable(GL_SCISSOR_TEST);
}

void Line(float x1, float y1, float x2, float y2, const sdk::Color& c, float w) {
    glLineWidth(w);
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_LINES);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glEnd();
}

void Rect(float x, float y, float w, float h, const sdk::Color& c, float t) {
    glLineWidth(t);
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void Filled(float x, float y, float w, float h, const sdk::Color& c) {
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void Circle(float x, float y, float r, const sdk::Color& c, int seg, float t) {
    glLineWidth(t);
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < seg; ++i) {
        float a = i * 6.28318530718f / static_cast<float>(seg);
        glVertex2f(x + std::cos(a) * r, y + std::sin(a) * r);
    }
    glEnd();
}

void FilledCircle(float x, float y, float r, const sdk::Color& c, int seg) {
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);
    for (int i = 0; i <= seg; ++i) {
        float a = i * 6.28318530718f / static_cast<float>(seg);
        glVertex2f(x + std::cos(a) * r, y + std::sin(a) * r);
    }
    glEnd();
}

void Text(float x, float y, const sdk::Color& c, const char* fmt, ...) {
    if (!fmt) return;
    char buf[512]{};
    va_list va;
    va_start(va, fmt);
    vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, va);
    va_end(va);

    glColor4f(c.r, c.g, c.b, c.a);
    float cx = x;
    float cy = y;
    const float s = kTextScale;

    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(buf); *p; ++p) {
        unsigned char ch = *p;
        if (ch == '\n') {
            cx = x;
            cy += (kGlyphH + 2.f) * s;
            continue;
        }
        if (ch < 32 || ch > 127) ch = '?';
        const uint8_t* glyph = kFont[ch - 32];

        // y is baseline; glyph rows are bit0(top)..bit6(bottom)
        for (int col = 0; col < 5; ++col) {
            uint8_t bits = glyph[col];
            for (int row = 0; row < 7; ++row) {
                if (bits & (1u << row)) {
                    float px = cx + col * s;
                    float py = cy - (kGlyphH - row) * s;
                    glBegin(GL_QUADS);
                    glVertex2f(px, py);
                    glVertex2f(px + s, py);
                    glVertex2f(px + s, py + s);
                    glVertex2f(px, py + s);
                    glEnd();
                }
            }
        }
        cx += (kGlyphW + kGlyphSpacing) * s;
    }
}

float TextWidth(const char* text) {
    if (!text) return 0.f;
    return static_cast<float>(strlen(text)) * (kGlyphW + kGlyphSpacing) * kTextScale;
}

bool WorldToScreen(const sdk::Vec3& world, sdk::Vec2& out, const sdk::Screen& s) {
    float clip[4] = {
        world.x * g_mvp[0] + world.y * g_mvp[4] + world.z * g_mvp[8]  + g_mvp[12],
        world.x * g_mvp[1] + world.y * g_mvp[5] + world.z * g_mvp[9]  + g_mvp[13],
        world.x * g_mvp[2] + world.y * g_mvp[6] + world.z * g_mvp[10] + g_mvp[14],
        world.x * g_mvp[3] + world.y * g_mvp[7] + world.z * g_mvp[11] + g_mvp[15]
    };
    if (clip[3] <= 0.1f) return false;
    float ndcX = clip[0] / clip[3];
    float ndcY = clip[1] / clip[3];
    out.x = (s.w * 0.5f) * (ndcX + 1.f);
    out.y = (s.h * 0.5f) * (1.f - ndcY);
    return out.x >= -50.f && out.x <= s.w + 50.f && out.y >= -50.f && out.y <= s.h + 50.f;
}
} // namespace render
