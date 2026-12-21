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
inline constexpr double kSandRadius = 540;
inline constexpr double kVergeRadius = 630; // where the last worn grass ends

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

// A level ring, or a disc when inner is 0, facing up.
inline void ring(Shape& s, double inner, double outer, double z, int sides, Paint colour)
{
    for (int i = 0; i < sides; ++i)
    {
        const Vec a = rim({0, 0, z}, inner, 360. * i / sides), b = rim({0, 0, z}, inner, 360. * (i + 1) / sides);
        const Vec c = rim({0, 0, z}, outer, 360. * i / sides), d = rim({0, 0, z}, outer, 360. * (i + 1) / sides);
        outward(s, a, c, d, {0, 0, z - 50}, colour);
        if (inner > 0)
            outward(s, a, d, b, {0, 0, z - 50}, colour);
    }
}

// Sand that wears out into the meadow through the same bands as Pine Valley's trail. The outer
// bands stop where the trail comes in.
inline void clearing(Shape& s)
{
    constexpr int sides = 26;
    constexpr double z = 2.5;
    constexpr double radii[] = {kCarpetRadius - 30, kSandRadius, kSandRadius + 45, kVergeRadius}; // starts under the carpet
    constexpr uint32_t shades[] = {0xe6c58c, 0xc79751, 0xa59f47};
    auto edge = [&](int band, int k) {
        const double rough = band ? .045 * std::sin(2.4 * (k % sides) + 1) + .012 * std::sin(4.1 * (k % sides) + band) : 0;
        return rim({0, 0, z - .4 * band}, radii[band] * (1 + rough), 360. * k / sides);
    };
    for (int band = 0; band < 3; ++band)
        for (int i = 0; i < sides; ++i)
        {
            const double middle = 360. * (i + .5) / sides;
            if (band && middle > 170 && middle < 210)
                continue;
            const Vec a = edge(band, i), b = edge(band, i + 1), c = edge(band + 1, i), d = edge(band + 1, i + 1);
            outward(s, a, c, d, {0, 0, z - 50}, paint(shades[band]));
            outward(s, a, d, b, {0, 0, z - 50}, paint(shades[band]));
        }
}

// Blades of grass that lean away from each other, seen from both sides.
inline void tuft(Shape& s, Vec foot, double tall, double turn)
{
    constexpr uint32_t greens[] = {0x50852b, 0x95b52f, 0x50852b, 0x86aa38, 0x50852b, 0xbbc534, 0x86aa38};
    for (int i = 0; i < 7; ++i)
    {
        const double heading = turn + 137.5 * i, away = 3. * i;
        const Vec root = rim(foot, away, heading);
        const Vec a = rim(root, 6, heading + 85), b = rim(root, 6, heading - 85);
        const Vec tip = rim(root, 6 + 1.6 * i, heading) + Vec{0, 0, tall * (1 - .09 * i)};
        face(s, a, b, tip, paint(greens[i]));
        face(s, b, a, tip, paint(greens[i]));
    }
}

// One date: a long barrel with blunt ends, lying along any direction.
inline void date(Shape& s, Vec middle, Vec along, double radius, double half, int sides, Paint colour)
{
    const Vec way = unit(along);
    const Vec u = unit(cross(way, std::abs(way.z) < .9 ? Vec{0, 0, 1} : Vec{1, 0, 0})), v = cross(way, u);
    auto skin = [&](double at, int i) {
        const double a = 2 * 3.14159265358979 * i / sides;
        return middle + way * (half * at) + u * (radius * std::cos(a)) + v * (radius * std::sin(a));
    };
    for (int i = 0; i < sides; ++i)
    {
        const Vec a = skin(-.62, i), b = skin(-.62, i + 1), c = skin(.62, i), d = skin(.62, i + 1);
        outward(s, a, b, d, middle, colour);
        outward(s, a, d, c, middle, colour);
        outward(s, a, b, middle - way * half, middle, colour);
        outward(s, c, d, middle + way * half, middle, colour);
    }
}

inline Paint ripe(int i)
{
    constexpr uint32_t shades[] = {0xa84f1f, 0x7c3216, 0xc06a26, 0x8d3d18};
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
    // Ripe bunches hang on orange stalks under the leaves, small at the top and heavy below.
    for (int k = 0; k < 4; ++k)
    {
        const double heading = p.turn + 90 * k + 20;
        const Vec stem = rim(crown, 34, heading) - Vec{0, 0, 30};
        tube(s, stem - Vec{0, 0, 8}, 2.4, rim(crown, 14, heading) + Vec{0, 0, 2}, 3.4, 3, heading, paint(0xd98a2b));
        for (int i = 0; i < 8; ++i)
        {
            const double around = 120. * i + (i < 5 ? 0 : 60);
            const double out = i < 2 ? 4 : i < 5 ? 10 : 7.5, down = i < 2 ? 6 : i < 5 ? 18 : 31;
            date(s, rim(stem, out, around) - Vec{0, 0, down}, rim({0, 0, -1.6}, 1, around), 5.6, 11.5, 4, ripe(i + k));
        }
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
    clearing(s);
    // Grass creeps back in families, never across the way in.
    struct Tuft
    {
        double heading, radius, tall;
    };
    int count = 0;
    for (const Tuft& t : {Tuft{12, 590, 42}, Tuft{18, 626, 30}, Tuft{74, 604, 38}, Tuft{81, 572, 26}, Tuft{128, 600, 44},
                          Tuft{134, 634, 30}, Tuft{238, 608, 34}, Tuft{244, 572, 42}, Tuft{297, 596, 45}, Tuft{303, 628, 28}})
        tuft(s, rim({0, 0, 1}, t.radius, t.heading), t.tall, 47. * count++);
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
        // Six lie in a ring and three on top, tipped every which way.
        const Vec lie = shapes::rim(middle, i < 6 ? 8.5 : 4, (i < 6 ? 60. : 120.) * i + 25 * index) + Vec{0, 0, i < 6 ? 0. : 6.};
        const Vec along = shapes::rim({0, 0, .3 * std::sin(2.3 * i + index)}, 1, 60. * i + 25 * index + 70 + 25 * std::sin(1.9 * i));
        shapes::date(s, lie, along, 3.5, 8.6, 6, shapes::ripe(i + index));
    }
    return s;
}
} // namespace dategrove
