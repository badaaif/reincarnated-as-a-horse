#pragma once
// DateGrove: the grove's low-poly shapes. Plain C++20 with no Unreal types. The Unreal actor
// uploads these triangles, and Tools/DateGrove renders and checks the same ones offline.
//
// Space  Centimetres. The tray stands at the origin, riders arrive from -X and +Z is up.
// Faces  Flat shaded, wound for Unreal: the normal is cross(c - a, b - a).
#include "BellyDance.h"
#include "Dates.h"
#include <cstdint>
#include <vector>

namespace dategrove
{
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

struct Palm
{
    Vec foot;
    double height, leanX, leanY; // the crown's offset from the foot
    double turn; // of the crown, in degrees
};

// The way in from -X stays open, and so does the way out past the tray.
inline constexpr Palm kPalms[] = {
    {{210, -400, 0}, 560, 45, 70, 10},
    {{250, 390, 0}, 640, 30, -75, 35},
    {{-170, 480, 0}, 520, -45, 40, 60},
    {{-150, -510, 0}, 600, -30, -55, 85},
};
inline constexpr double kTrunkRadius = 15;
inline constexpr double kTrayRadius = 34;
inline constexpr double kTrayHeight = 116; // where the dates lie
inline constexpr double kCarpetRadius = 330;
inline constexpr double kSandRadius = 600;

// Where the lips go, in the horse's component space, when the tray's middle is at `middle` there.
inline Vec nearRim(Vec middle)
{
    const Vec flat{middle.x, middle.y, 0};
    const double away = length(flat);
    const Vec rim = away > 1 ? flat * (std::max(0., away - 30) / away) : flat;
    return {rim.x, rim.y, kTrayHeight + 8};
}

namespace shapes
{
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

// A level ring, or a disc when inner is 0, facing up. Wobble roughens the outer edge.
inline void ring(Shape& s, double inner, double outer, double z, int sides, Paint colour, double wobble = 0)
{
    for (int i = 0; i < sides; ++i)
    {
        auto edge = [&](int k) {
            const double rough = 1 + wobble * std::sin(2.4 * (k % sides) + 1);
            return rim({0, 0, z}, outer * rough, 360. * k / sides);
        };
        const Vec a = rim({0, 0, z}, inner, 360. * i / sides), b = rim({0, 0, z}, inner, 360. * (i + 1) / sides);
        outward(s, a, edge(i), edge(i + 1), {0, 0, z - 50}, colour);
        if (inner > 0)
            outward(s, a, edge(i + 1), b, {0, 0, z - 50}, colour);
    }
}

// One date: a stretched octahedron.
inline void date(Shape& s, Vec middle, double radius, double tall, double turn, Paint colour)
{
    const Vec top = middle + Vec{0, 0, tall}, bottom = middle - Vec{0, 0, tall};
    for (int i = 0; i < 4; ++i)
    {
        const Vec a = rim(middle, radius, turn + 90 * i), b = rim(middle, radius, turn + 90 * (i + 1));
        outward(s, a, b, top, middle, colour);
        outward(s, a, b, bottom, middle, colour);
    }
}

inline Paint ripe(int i)
{
    constexpr uint32_t shades[] = {0xb4571d, 0x7c3216, 0xd98a2b, 0x964219};
    return paint(shades[i % 4]);
}

inline void palm(Shape& s, const Palm& p)
{
    // The trunk curves into its lean. Each ring flares over the one below, like old leaf bases.
    constexpr int rings = 8;
    auto along = [&](double t) { return p.foot + Vec{p.leanX * t * t, p.leanY * t * t, p.height * t}; };
    for (int i = 0; i < rings; ++i)
    {
        const double t = double(i) / rings, next = double(i + 1) / rings;
        const double wide = (i == 0 ? 24 : kTrunkRadius + 1 - 4 * t), top = wide * (i == 0 ? .75 : 1.22);
        tube(s, along(t), wide, along(next), top, 6, 30. * i + p.turn, paint(i % 2 ? 0x8a5f3a : 0x74492b));
    }
    const Vec crown = along(1);
    // Ripe bunches hang under the leaves.
    for (int k = 0; k < 4; ++k)
    {
        const Vec stem = rim(crown, 30, p.turn + 90 * k + 20) - Vec{0, 0, 24};
        for (int i = 0; i < 7; ++i)
            date(s, rim(stem, i < 6 ? 9 - i * .6 : 0, 137. * i) - Vec{0, 0, 9. * i}, 8, 9, 40. * i, ripe(i + k));
    }
    // Feathered leaves arch out and droop. Every leaflet is one triangle seen from both sides.
    constexpr int leaves = 11, leaflets = 7;
    constexpr uint32_t greens[] = {0x4f8f3a, 0x3b7a3c, 0x6aa443, 0x2f6a3a};
    for (int k = 0; k < leaves; ++k)
    {
        const double heading = p.turn + 360. * k / leaves;
        const double rise = k % 2 ? 78 : 34, span = k % 2 ? 205 : 235, fall = k % 2 ? 130 : 165;
        auto spine = [&](double t) { return rim(crown, span * t, heading) + Vec{0, 0, rise * std::sin(2.2 * t) - fall * t * t * t}; };
        const Vec side = rim({}, 1, heading + 90);
        const Paint colour = paint(greens[k % 4]);
        for (int i = 0; i < leaflets; ++i)
        {
            const double t = .04 + .96 * i / leaflets, next = .04 + .96 * (i + 1) / leaflets;
            const double wide = 58 * std::sin(3.14159265358979 * std::min(1., .22 + .78 * next)) + 8;
            for (double hand : {-1., 1.})
            {
                const Vec tip = spine(std::min(1.08, next + .1)) + side * (hand * wide) - Vec{0, 0, wide * .45};
                face(s, spine(t), spine(next), tip, colour);
                face(s, spine(next), spine(t), tip, colour);
            }
        }
    }
}
} // namespace shapes

// Sand, carpet, palms and the tray's stone stand.
inline Shape scenery()
{
    using namespace shapes;
    Shape s;
    ring(s, kCarpetRadius, kSandRadius, 2.5, 22, paint(0xe6c58c), .05);
    // Woven bands around the tray, with a ring of diamonds.
    struct Band
    {
        double inner, outer;
        uint32_t hex;
    };
    for (const Band& b : {Band{305, kCarpetRadius, 0x1f5a63}, Band{290, 305, 0xf0dcae}, Band{150, 290, 0xa32c2c},
                          Band{135, 150, 0xf0dcae}, Band{0, 135, 0x1f5a63}})
        ring(s, b.inner, b.outer, 3, 24, paint(b.hex));
    for (int i = 0; i < 12; ++i)
    {
        const Vec m = rim({0, 0, 3.6}, 220, 30. * i + 15);
        const Vec out = rim({}, 34, 30. * i + 15), across = rim({}, 24, 30. * i + 105);
        const Paint gold = paint(0xe3a53a);
        outward(s, m - out, m + across, m + out, m - Vec{0, 0, 9}, gold);
        outward(s, m - out, m + out, m - across, m - Vec{0, 0, 9}, gold);
    }
    for (const Palm& p : kPalms)
        palm(s, p);
    tube(s, {0, 0, 0}, 30, {0, 0, 14}, 25, 8, 0, paint(0xa99a80), true);
    constexpr double top = kTrayHeight;
    tube(s, {0, 0, 14}, 17, {0, 0, top - 14}, 15, 8, 22, paint(0xcbbb9b));
    tube(s, {0, 0, top - 14}, 18, {0, 0, top - 6}, kTrayRadius, 12, 0, paint(0xb98a4a));
    tube(s, {0, 0, top - 6}, kTrayRadius, {0, 0, top}, kTrayRadius + 2, 12, 0, paint(0xd9b06a));
    ring(s, 0, kTrayRadius, top - 4, 12, paint(0x8c6230));
    return s;
}

// One bunch on the tray. The tray shows as many as are left.
inline Shape bunch(int index)
{
    Shape s;
    const Vec middle = shapes::rim({0, 0, kTrayHeight}, 19, 72. * index + 180);
    for (int i = 0; i < 9; ++i)
    {
        const Vec lie = shapes::rim(middle, i < 6 ? 8.5 : 3.5, 60. * i + 25 * index) + Vec{0, 0, i < 6 ? 0. : 7.};
        shapes::date(s, lie, 4.6, 6, 35. * i, shapes::ripe(i + index));
    }
    return s;
}
} // namespace dategrove
