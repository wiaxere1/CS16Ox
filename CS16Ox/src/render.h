#pragma once
#include "sdk.h"
#include <windows.h>

namespace render {
    bool Init(HDC hdc);
    void Shutdown();
    void Begin(const sdk::Screen& s);
    void End();
    void SetClip(float x, float y, float w, float h);
    void ResetClip();
    void Line(float x1, float y1, float x2, float y2, const sdk::Color& c, float w = 1.f);
    void Rect(float x, float y, float w, float h, const sdk::Color& c, float t = 1.f);
    void Filled(float x, float y, float w, float h, const sdk::Color& c);
    void Circle(float x, float y, float r, const sdk::Color& c, int seg = 32, float t = 1.f);
    void FilledCircle(float x, float y, float r, const sdk::Color& c, int seg = 32);
    void Text(float x, float y, const sdk::Color& c, const char* fmt, ...);
    float TextWidth(const char* text);
    bool WorldToScreen(const sdk::Vec3& world, sdk::Vec2& out, const sdk::Screen& s);
}
