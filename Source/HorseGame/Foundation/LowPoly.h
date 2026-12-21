#pragma once
// Vectors, turns and flat-shaded triangles for slices that pose Naqeeb or build low-poly shapes.
// Plain C++20 with no Unreal types, so a slice can test its poses and shapes offline.
// LowPolyMesh.h carries the results into Unreal.
//
// Units  Centimetres and degrees in Unreal's axes.
// Faces  Wound for Unreal: the normal is cross(c - a, b - a).
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace lowpoly
{
struct Vec
{
    double x = 0, y = 0, z = 0;
    friend Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
    friend Vec operator-(Vec a, Vec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
    friend Vec operator*(Vec a, double k) { return {a.x * k, a.y * k, a.z * k}; }
};
inline double dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec cross(Vec a, Vec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double length(Vec a) { return std::sqrt(dot(a, a)); }
inline Vec unit(Vec a)
{
    const double l = length(a);
    return l > 1e-9 ? a * (1 / l) : Vec{0, 0, 1};
}

struct Quat
{
    double x = 0, y = 0, z = 0, w = 1;
    // a * b turns by b first, as FQuat does.
    friend Quat operator*(Quat a, Quat b)
    {
        return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
    }
    Quat inverse() const { return {-x, -y, -z, w}; }
    Vec turn(Vec v) const
    {
        const Vec q{x, y, z}, t = cross(q, v) * 2;
        return v + t * w + cross(q, t);
    }
};
inline Quat about(Vec axis, double degrees)
{
    const double half = degrees * 3.14159265358979 / 360;
    const Vec v = axis * std::sin(half);
    return {v.x, v.y, v.z, std::cos(half)};
}
// The smallest turn that carries one direction onto another.
inline Quat between(Vec from, Vec to)
{
    const Vec a = unit(from), b = unit(to), c = cross(a, b);
    const double w = 1 + dot(a, b);
    const double l = std::sqrt(dot(c, c) + w * w);
    return l < 1e-9 ? Quat{0, 0, 1, 0} : Quat{c.x / l, c.y / l, c.z / l, w / l};
}

// Part of the way from one turn to another, the short way round.
inline Quat blend(Quat a, Quat b, double t)
{
    const double side = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0 ? -t : t;
    const Quat q{a.x * (1 - t) + b.x * side, a.y * (1 - t) + b.y * side, a.z * (1 - t) + b.z * side, a.w * (1 - t) + b.w * side};
    const double l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return l < 1e-9 ? b : Quat{q.x / l, q.y / l, q.z / l, q.w / l};
}

struct Joint
{
    std::string name;
    int parent = -1; // earlier in the list
    Vec at; // rest position
};

struct BoneTurn
{
    int joint = 0;
    Quat turn; // about component axes, after the parents have moved
    Vec shift;
    double still = 0; // 1 replaces the gait under this bone with the rest pose, 0 keeps it
};

struct Paint
{
    uint8_t r = 0, g = 0, b = 0;
};

// Hex colours take the same grade as Tools/PineValley/model.py, whose material draws them.
inline Paint paint(uint32_t hex)
{
    auto grade = [](uint32_t v) { return uint8_t(std::lround(255 * std::pow(v / 255., 1.42))); };
    return {grade((hex >> 16) & 255), grade((hex >> 8) & 255), grade(hex & 255)};
}

struct Corner
{
    Vec at, normal;
    Paint colour;
};

using Shape = std::vector<Corner>; // three corners per triangle

inline void face(Shape& s, Vec a, Vec b, Vec c, Paint colour)
{
    const Vec n = unit(cross(c - a, b - a));
    for (Vec p : {a, b, c})
        s.push_back({p, n, colour});
}

// A triangle whose normal points away from `inside`.
inline void outward(Shape& s, Vec a, Vec b, Vec c, Vec inside, Paint colour)
{
    if (dot(cross(c - a, b - a), a - inside) < 0)
        std::swap(b, c);
    face(s, a, b, c, colour);
}

inline Vec rim(Vec middle, double radius, double degrees)
{
    const double a = degrees * 3.14159265358979 / 180;
    return middle + Vec{radius * std::cos(a), radius * std::sin(a), 0};
}

// A tapered tube between two level rings, with an optional lid.
inline void tube(Shape& s, Vec low, double wide, Vec high, double narrow, int sides, double turn, Paint colour, bool lid = false)
{
    const Vec inside = (low + high) * .5;
    for (int i = 0; i < sides; ++i)
    {
        const double a = turn + 360. * i / sides, b = turn + 360. * (i + 1) / sides;
        const Vec p = rim(low, wide, a), q = rim(low, wide, b), r = rim(high, narrow, a), t = rim(high, narrow, b);
        outward(s, p, q, t, inside, colour);
        outward(s, p, t, r, inside, colour);
        if (lid)
            outward(s, high, r, t, inside, colour);
    }
}
} // namespace lowpoly
