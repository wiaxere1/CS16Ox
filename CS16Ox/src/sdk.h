#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace sdk {
struct Vec2 { float x{}, y{}; };
struct Vec3 {
    float x{}, y{}, z{};
    Vec3() = default;
    Vec3(float X, float Y, float Z) : x(X), y(Y), z(Z) {}
    Vec3 operator+(const Vec3& o) const { return {x+o.x, y+o.y, z+o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x-o.x, y-o.y, z-o.z}; }
    Vec3 operator*(float s) const { return {x*s, y*s, z*s}; }
    Vec3& operator+=(const Vec3& o) { x+=o.x; y+=o.y; z+=o.z; return *this; }
    float Len() const { return std::sqrt(x*x + y*y + z*z); }
    float Len2D() const { return std::sqrt(x*x + y*y); }
};

struct Color { float r{}, g{}, b{}, a{1.f}; };

struct UserCmd {
    short lerp_msec;
    unsigned char msec;
    Vec3 viewangles;
    float forwardmove;
    float sidemove;
    float upmove;
    unsigned char lightlevel;
    unsigned short buttons;
    unsigned char impulse;
    unsigned char weaponselect;
    int impact_index;
    Vec3 impact_position;
};

inline constexpr float PI = 3.14159265358979323846f;
inline float Deg2Rad(float d) { return d * PI / 180.f; }
inline float Rad2Deg(float r) { return r * 180.f / PI; }

inline float NormalizeYaw(float y) {
    while (y > 180.f) y -= 360.f;
    while (y < -180.f) y += 360.f;
    return y;
}

inline Vec3 CalcAngle(const Vec3& src, const Vec3& dst) {
    Vec3 d = dst - src;
    float hyp = d.Len2D();
    Vec3 a{};
    a.x = Rad2Deg(std::atan2(-d.z, hyp));
    a.y = Rad2Deg(std::atan2(d.y, d.x));
    a.z = 0.f;
    return a;
}

inline float FovBetween(const Vec3& view, const Vec3& src, const Vec3& dst) {
    Vec3 a = CalcAngle(src, dst);
    float dx = NormalizeYaw(a.y - view.y);
    float dy = NormalizeYaw(a.x - view.x);
    return std::sqrt(dx*dx + dy*dy);
}

struct Screen { int w{}, h{}; };
struct PlayerInfo {
    int index{};
    bool alive{};
    bool teammate{};
    int team{0};
    int health{100};
    int armor{0};
    Vec3 origin{};
    Vec3 head{};
    char name[32]{"player"};
    float distance{};
};
} // namespace sdk
