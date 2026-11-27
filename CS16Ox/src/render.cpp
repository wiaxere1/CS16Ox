#include "render.h"
#include <gl/GL.h>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cmath>

namespace render {
namespace {
    GLuint g_fontBase = 0;
    HDC g_hdc = nullptr;
    float g_mvp[16]{};
    int g_vp[4]{};

    void BuildFont(HDC hdc) {
        if (g_fontBase != 0) return;
        g_hdc = hdc;
        g_fontBase = glGenLists(96);
        HFONT font = CreateFontA(-14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                 ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 ANTIALIASED_QUALITY, FF_DONTCARE | DEFAULT_PITCH, "Verdana");
        HFONT old = static_cast<HFONT>(SelectObject(hdc, font));
        wglUseFontBitmapsA(hdc, 32, 96, g_fontBase);
        SelectObject(hdc, old);
        DeleteObject(font);
    }
}

bool Init(HDC hdc) {
    if (!hdc) return false;
    BuildFont(hdc);
    return g_fontBase != 0;
}

void Shutdown() {
    if (g_fontBase && g_hdc) {
        glDeleteLists(g_fontBase, 96);
        g_fontBase = 0;
    }
}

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
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, s.w, s.h, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
}

void End() {
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glPopAttrib();
}

void Line(float x1, float y1, float x2, float y2, const sdk::Color& c, float w) {
    glLineWidth(w);
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_LINES); glVertex2f(x1,y1); glVertex2f(x2,y2); glEnd();
}

void Rect(float x, float y, float w, float h, const sdk::Color& c, float t) {
    glLineWidth(t);
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x,y); glVertex2f(x+w,y); glVertex2f(x+w,y+h); glVertex2f(x,y+h);
    glEnd();
}

void Filled(float x, float y, float w, float h, const sdk::Color& c) {
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_QUADS);
    glVertex2f(x,y); glVertex2f(x+w,y); glVertex2f(x+w,y+h); glVertex2f(x,y+h);
    glEnd();
}

void Circle(float x, float y, float r, const sdk::Color& c, int seg, float t) {
    glLineWidth(t);
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < seg; ++i) {
        float a = i * 2.f * 3.14159265358979323846f / static_cast<float>(seg);
        glVertex2f(x + std::cos(a)*r, y + std::sin(a)*r);
    }
    glEnd();
}

void FilledCircle(float x, float y, float r, const sdk::Color& c, int seg) {
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);
    for (int i = 0; i <= seg; ++i) {
        float a = i * 2.f * 3.14159265358979323846f / static_cast<float>(seg);
        glVertex2f(x + std::cos(a)*r, y + std::sin(a)*r);
    }
    glEnd();
}

void Text(float x, float y, const sdk::Color& c, const char* fmt, ...) {
    if (!fmt || g_fontBase == 0) return;
    char buf[512]{};
    va_list va;
    va_start(va, fmt);
    vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, va);
    va_end(va);
    glColor4f(c.r, c.g, c.b, c.a);
    glRasterPos2f(x, y);
    glPushAttrib(GL_LIST_BIT);
    glListBase(g_fontBase - 32);
    glCallLists(static_cast<GLsizei>(strlen(buf)), GL_UNSIGNED_BYTE, buf);
    glPopAttrib();
}

float TextWidth(const char* text) {
    if (!text) return 0.f;
    return static_cast<float>(strlen(text)) * 7.2f;
}

bool WorldToScreen(const sdk::Vec3& world, sdk::Vec2& out, const sdk::Screen& s) {
    float c[4] = {
        world.x*g_mvp[0] + world.y*g_mvp[4] + world.z*g_mvp[8]  + g_mvp[12],
        world.x*g_mvp[1] + world.y*g_mvp[5] + world.z*g_mvp[9]  + g_mvp[13],
        world.x*g_mvp[2] + world.y*g_mvp[6] + world.z*g_mvp[10] + g_mvp[14],
        world.x*g_mvp[3] + world.y*g_mvp[7] + world.z*g_mvp[11] + g_mvp[15]
    };
    if (c[3] <= 0.1f) return false;
    float ndcX = c[0] / c[3];
    float ndcY = c[1] / c[3];
    out.x = (s.w * 0.5f) * (ndcX + 1.f);
    out.y = (s.h * 0.5f) * (1.f - ndcY);
    return out.x >= -50.f && out.x <= s.w + 50.f && out.y >= -50.f && out.y <= s.h + 50.f;
}
} // namespace render
