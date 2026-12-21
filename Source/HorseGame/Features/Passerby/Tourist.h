#pragma once
// Passerby: the tourist's low-poly body and how it moves. Plain C++20 with no Unreal types.
// Tools/Passerby/tests.cpp checks the poses offline and preview.py renders them.
//
// Space  Centimetres. The tourist stands on the origin, faces +X, +Y is the right hand, +Z up.
// Parts  Each part is modelled about its own joint with its limb hanging along -Z.
#include "Respect.h"
#include <array>
#include <cstring>

namespace passerby
{
enum Part
{
    Torso,
    Head,
    Hat,
    UpperArmL,
    ForearmL,
    UpperArmR,
    ForearmR,
    ThighL,
    ShinL,
    ThighR,
    ShinR,
    Phone,
    Eyes,
    DizzyEyes,
    Stars, // orbit a sore head
    Pow, // where the hooves land
    Dirt, // thrown up around a buried head
    Hearts,
    kParts,
};

inline constexpr double kThigh = 42, kShin = 46, kUpperArm = 27, kForearm = 32, kSpine = 50;
inline constexpr double kHipHalf = 9, kShoulderHalf = 21, kShoulderUp = 45;
inline constexpr double kStanding = kThigh + kShin; // hips above the ground

struct Placed
{
    bool shown = false;
    Vec at;
    Quat turn;
    double size = 1;
};
using Body = std::array<Placed, kParts>;

// Angles in degrees. Limbs hang straight down at zero and swing forward and out from there.
struct Stance
{
    double stand = 1; // 1 rests the lowest foot on the ground, 0 uses `height`
    double height = kStanding; // of the hips
    double solid = 0; // 1 keeps the feet out of the ground when `stand` is 0
    double pitch = 0, roll = 0; // the whole body. Forward is positive
    double bend = 0, twist = 0; // the back
    double nod = 0, shake = 0, tilt = 0; // the head
    double armL = 0, armOutL = 6, elbowL = 12;
    double armR = 0, armOutR = 6, elbowR = 12;
    double legL = 0, legOutL = 2, kneeL = 0;
    double legR = 0, legOutR = 2, kneeR = 0;
};
inline Stance mix(const Stance& a, const Stance& b, double t)
{
    constexpr size_t n = sizeof(Stance) / sizeof(double);
    std::array<double, n> x, y;
    std::memcpy(x.data(), &a, sizeof a), std::memcpy(y.data(), &b, sizeof b);
    for (size_t i = 0; i < n; ++i)
        x[i] += (y[i] - x[i]) * t;
    Stance s;
    std::memcpy(static_cast<void*>(&s), x.data(), sizeof s);
    return s;
}

// What the figure needs to know. Vectors are in the tourist's own frame.
struct Look
{
    State state;
    double now = 0;
    double walked = 0; // centimetres
    double pace = 0; // 0 standing, 1 strolling
    Vec strike; // the spot where the kick landed
};

namespace moves
{
inline constexpr double kTurn = 2 * 3.14159265358979;
inline double wave(double t, double hertz, double lag = 0) { return std::sin(kTurn * (t * hertz - lag)); }

inline Stance stroll(double walked, double pace, bool phone, double now)
{
    // Half of each cycle a foot stays on the ground while the body passes over it. Then it swings
    // forward again with a bent knee.
    const double reach = kStanding * std::sin(24 * kTurn / 360), phase = walked / (4 * reach);
    Stance s;
    auto leg = [&](double cycle, double& hip, double& knee) {
        const double p = cycle - std::floor(cycle);
        const double x = p < .5 ? 1 - 4 * p : std::sin(kTurn * (p - .75)); // forward 1 to back -1, and again
        hip = pace * std::asin(x * reach / kStanding) * 360 / kTurn;
        knee = pace * (p < .5 ? 0 : 46 * std::sin(kTurn * (p - .5)));
    };
    leg(phase + .25, s.legL, s.kneeL);
    leg(phase + .75, s.legR, s.kneeR);
    s.roll = pace * 2 * wave(phase, 1);
    s.twist = pace * 5 * wave(phase, 1);
    s.armL = pace * 26 * wave(phase, 1), s.elbowL = 18;
    s.armR = -s.armL, s.elbowR = 18;
    if (phone)
    {
        // Eyes on the screen, thumb scrolling.
        s.armR = 34, s.armOutR = -8, s.elbowR = 98 + 2 * wave(now, 1.7);
        s.nod = 34, s.bend = 5;
    }
    else
    {
        s.nod = -4, s.shake = 22 * wave(now, .16); // looks around at last
    }
    return s;
}

inline Stance bow(double depth)
{
    Stance s;
    s.bend = 62 * depth, s.nod = 18 * depth;
    s.armR = 45 * depth, s.armOutR = 6 - 22 * depth, s.elbowR = 12 + 90 * depth;
    s.armL = -50 * depth, s.armOutL = 6 + 20 * depth;
    s.legL = 12 * depth, s.legR = -8 * depth;
    return s;
}

inline Stance pet(double t)
{
    const double pat = wave(t, 1.8);
    Stance s;
    s.bend = 6, s.nod = -6, s.tilt = 9 * wave(t, .6);
    s.armR = 50 + 5 * pat, s.elbowR = 80 - 13 * pat, s.armOutR = 4 + 8 * wave(t, .45);
    s.armL = 20, s.elbowL = 95, s.armOutL = 10; // the other hand on the heart
    return s;
}

// Doubled up around the hooves, which come from the front.
inline Stance folded()
{
    Stance s;
    s.stand = 0, s.height = kStanding + 12;
    s.pitch = -14, s.bend = 58, s.nod = -30;
    s.armL = 105, s.armR = 95, s.armOutL = s.armOutR = 18, s.elbowL = s.elbowR = 5;
    s.legL = 70, s.legR = 58, s.kneeL = s.kneeR = 6;
    return s;
}

inline Stance flying(double u, double t)
{
    Stance s;
    s.stand = 0;
    s.height = kStanding + 12 + (60 - kStanding - 12) * u + 4 * 390 * u * (1 - u);
    s.pitch = 540 * u;
    s.bend = -8, s.nod = -12;
    s.armL = 110 + 60 * wave(t, 2.3), s.armR = 110 - 60 * wave(t, 2.3);
    s.armOutL = 55, s.armOutR = 55;
    s.elbowL = s.elbowR = 15;
    s.legL = 45 * wave(t, 2.1), s.legR = -s.legL;
    s.legOutL = s.legOutR = 22;
    s.kneeL = 35 + 30 * wave(t, 2.1, .2), s.kneeR = 35 - 30 * wave(t, 2.1, .2);
    return s;
}

// Upside down with the head in the ground, tugging to get it out.
inline Stance planted(double t)
{
    Stance s;
    const double tug = std::max(0., wave(t, 1.4, .1)) * std::min(1., t * 3);
    s.stand = 0;
    s.height = 60 + 5 * tug;
    s.pitch = 540 + 13 * std::exp(-4 * t) * wave(t, 3.2);
    s.roll = 4 * wave(t, 1.1) * std::min(1., t * 2);
    s.armL = s.armR = 150 - 12 * tug, s.armOutL = s.armOutR = 38, s.elbowL = s.elbowR = 28 - 20 * tug;
    s.legL = 8 + 38 * wave(t, 2.2), s.legR = 8 - 38 * wave(t, 2.2);
    s.legOutL = s.legOutR = 14;
    s.kneeL = 45 + 32 * wave(t, 2.2, .2), s.kneeR = 45 - 32 * wave(t, 2.2, .2);
    return s;
}

// Flat on the back, out cold.
inline Stance lying(double t)
{
    Stance s;
    s.stand = 0, s.solid = 1, s.height = 14 + .6 * wave(t, .7);
    s.pitch = 630;
    s.armL = s.armR = 20, s.armOutL = 78, s.armOutR = 70, s.elbowL = s.elbowR = 8;
    s.legL = 2, s.legR = 6, s.legOutL = 20, s.legOutR = 14, s.kneeL = 6, s.kneeR = 22;
    s.tilt = 6 * wave(t, .8);
    return s;
}

inline Stance sitting()
{
    Stance s;
    s.stand = 0, s.solid = 1, s.height = 15;
    s.pitch = 702, s.bend = 34, s.nod = 10;
    s.armL = s.armR = -28, s.armOutL = s.armOutR = 22, s.elbowL = s.elbowR = 5;
    s.legL = 104, s.legR = 112, s.kneeL = 96, s.kneeR = 106;
    return s;
}

// Everything between the hooves landing and the last bow.
inline Stance lesson(double t)
{
    if (t < kSquash)
        return mix(stroll(0, 0, true, 0), folded(), std::min(1., t / .05));
    if (t < kLanded)
    {
        const double u = (t - kSquash) / kAir;
        return mix(folded(), flying(u, t), smooth(u * 7));
    }
    const double p = t - kLanded;
    if (p < kPlanted)
        return mix(flying(1, t), planted(p), smooth(p * 7));
    if (t < kToppled)
        return mix(planted(p), lying(0), smooth((p - kPlanted) / kTopple));
    if (t < kToppled + kLie)
        return lying(t - kToppled);
    const double up = (t - kToppled - kLie) / kRise;
    Stance still = stroll(0, 0, false, 0);
    still.shake = 0;
    if (up < .45)
        return mix(lying(kLie), sitting(), smooth(up / .45));
    still.pitch = 720;
    if (up < 1)
        return mix(sitting(), still, smooth((up - .45) / .55));
    const double b = t - kRisen;
    Stance s = mix(still, bow(1), std::pow(std::sin(3.14159265358979 * std::clamp(b / (kSorry / 2), 0., 2.)), 2));
    s.pitch = 720;
    return s;
}
} // namespace moves

// The joints of one stance.
inline Body build(const Stance& s)
{
    const Vec X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
    Body b;
    const Quat hips = about(Y, s.pitch) * about(X, s.roll);
    const Quat back = hips * about(Z, s.twist) * about(Y, s.bend);
    auto put = [&](Part p, Vec at, Quat turn) { b[p] = {true, at, turn, 1}; };
    put(Torso, {}, back);
    const Quat face = back * about(Z, s.shake) * about(Y, s.nod) * about(X, s.tilt);
    const Vec neck = back.turn({0, 0, kSpine});
    for (Part p : {Head, Hat, Eyes, DizzyEyes})
        put(p, neck, face);
    double lowest = 1e30;
    for (int hand : {-1, 1})
    {
        const bool left = hand < 0;
        const Quat upper = back * about(X, hand * (left ? s.armOutL : s.armOutR)) * about(Y, -(left ? s.armL : s.armR));
        const Vec shoulder = back.turn({0, hand * kShoulderHalf, kShoulderUp});
        const Vec elbow = shoulder + upper.turn({0, 0, -kUpperArm});
        const Quat fore = upper * about(Y, -(left ? s.elbowL : s.elbowR));
        put(left ? UpperArmL : UpperArmR, shoulder, upper);
        put(left ? ForearmL : ForearmR, elbow, fore);
        const Quat thigh = hips * about(X, hand * (left ? s.legOutL : s.legOutR)) * about(Y, -(left ? s.legL : s.legR));
        const Vec hip = hips.turn({0, hand * kHipHalf, 0});
        const Vec knee = hip + thigh.turn({0, 0, -kThigh});
        const Quat shin = thigh * about(Y, left ? s.kneeL : s.kneeR);
        put(left ? ThighL : ThighR, hip, thigh);
        put(left ? ShinL : ShinR, knee, shin);
        for (double toe : {-6., 17.})
            lowest = std::min(lowest, (knee + shin.turn({toe, 0, -kShin})).z);
    }
    put(Phone, b[ForearmR].at + b[ForearmR].turn.turn({2, 0, -kForearm}), b[ForearmR].turn);
    const double free = s.height + s.solid * std::max(0., -lowest - s.height);
    const Vec up{0, 0, s.stand * -lowest + (1 - s.stand) * free};
    for (Placed& p : b)
        p.at = p.at + up;
    return b;
}

// Everything there is to draw at one moment.
inline Body figure(const Look& look)
{
    const State& s = look.state;
    const double t = std::max(0., look.now - s.since); // the news can beat the clock
    Stance stance;
    const Stance idle = moves::stroll(look.walked, look.pace, s.ignoring(), look.now);
    switch (s.mode)
    {
    case Mode::Stroll:
        stance = idle;
        break;
    case Mode::Greet:
        stance = mix(idle, moves::bow(1), smooth(t / .45) * (.75 + .25 * moves::wave(look.now, .5)));
        break;
    case Mode::Pet:
        stance = mix(idle, moves::pet(t), smooth(t / .35) * smooth((kPetSeconds - t) / .3));
        break;
    case Mode::Lesson:
        stance = moves::lesson(t);
        break;
    }
    Body b = build(stance);
    const bool lesson = s.mode == Mode::Lesson;
    b[Phone].shown = s.ignoring();
    const bool dizzy = lesson && t > kLanded && t < kToppled + kLie + kRise * .4;
    b[DizzyEyes].shown = dizzy;
    b[Eyes].shown = !dizzy;
    auto pop = [](double x) { return x < .5 ? 1.25 * smooth(x / .5) : 1.25 - .25 * smooth((x - .5) / .5); };
    if (lesson)
    {
        // The phone sails off on its own and stays lost. It comes back when manners run out.
        const Vec from = look.strike + Vec{10, 14, 118};
        const double u = (t - kSquash) / .95;
        if (u < 1.6)
        {
            const double fall = std::max(0., u);
            const Vec to{0, 130, 0};
            // Below the ground it is hidden, so the arc needs no bounce.
            b[Phone] = {true, from + to * fall + Vec{0, 0, 4 * 150 * fall * (1 - fall) - 118 * fall}, about(unit({1, 2, 0}), 900 * fall), 1};
            b[Phone].shown = b[Phone].at.z > 2;
        }
        // The hat shoots up, clear of what the horse has to say, and waits there. Then it takes its
        // time, settles on its owner's belly and is worn again on the way up.
        const Placed worn = b[Hat];
        const double h = t - .03, off = smooth(h / .12);
        const double settle = smooth((t - kLanded - kPlanted) / .9), home = smooth((t - kToppled - kLie) / (kRise * .45));
        const Vec start = look.strike + Vec{0, 0, kStanding + kSpine};
        const Vec air = flat(start) * (1 - smooth(h / 1.5)) + Vec{8 * moves::wave(t, .5), 26 * moves::wave(t, .62), 0} +
                        Vec{0, 0, start.z + (520 - start.z) * smooth(h / .55) - (520 - 230) * smooth((h - 2) / 1.1)};
        const Vec belly = b[Torso].at + b[Torso].turn.turn({14, 0, 18}) - Vec{0, 0, 21};
        const Quat lazy = about({0, 0, 1}, 200 * std::min(t, kToppled)) * about({1, 0, 0}, 16 * moves::wave(t, .62, .2) * (1 - settle));
        const Vec loose = air + (belly - air) * settle;
        b[Hat].at = worn.at + (loose - worn.at) * (off * (1 - home));
        b[Hat].turn = blend(worn.turn, lazy, off * (1 - home));
        const double boom = t / .3;
        if (boom < 1)
            b[Pow] = {true, look.strike + Vec{30, 0, 100}, about({1, 0, 0}, 40 * t), std::max(.05, pop(boom / .8) * smooth((1 - boom) / .25))};
        const double splash = (t - kLanded) / .3;
        if (splash > 0 && t < kToppled + kLie)
            b[Dirt] = {true, Footing::flight(s, kLanded) - Footing::flight(s, t), {}, pop(std::min(1., splash)) * smooth((kToppled + kLie - t) / .3)};
        if (dizzy && t > kLanded + kPlanted)
            b[Stars] = {true, b[Head].at + b[Head].turn.turn({0, 0, 14}) + Vec{0, 0, 26}, about({0, 0, 1}, 260 * t), smooth((t - kLanded - kPlanted) / .3)};
    }
    if (s.mode == Mode::Pet)
        // Above the caption, in a row that faces the rider behind the horse.
        b[Hearts] = {true, {20, 0, 254 + 6 * moves::wave(t, .8)}, about({0, 0, 1}, 90 + 25 * moves::wave(t, .5)), std::max(.05, smooth((t - .4) / .3) * smooth((kPetSeconds - t) / .3))};
    return b;
}

// How far above the ground a caption clears the figure, whichever way up it is.
inline double captionHeight(const Body& b)
{
    double top = b[Head].at.z + 40;
    for (Part shin : {ShinL, ShinR})
        top = std::max(top, (b[shin].at + b[shin].turn.turn({0, 0, -kShin})).z + 12);
    return std::max(top, 70.) + 14;
}

// The shapes.
namespace shapes
{
struct Oval
{
    Vec middle;
    double x, y; // radii
};
// A flat-shaded body through level ovals from the bottom up, closed at both ends.
inline void loft(Shape& s, const std::vector<Oval>& rings, int sides, Paint colour, double turn = 0)
{
    auto edge = [&](const Oval& o, int i) {
        const double a = (turn + 360. * i / sides) * 3.14159265358979 / 180;
        return o.middle + Vec{o.x * std::cos(a), o.y * std::sin(a), 0};
    };
    for (size_t k = 0; k + 1 < rings.size(); ++k)
    {
        const Oval &low = rings[k], &high = rings[k + 1];
        const Vec inside = (low.middle + high.middle) * .5;
        for (int i = 0; i < sides; ++i)
        {
            const Vec p = edge(low, i), q = edge(low, i + 1), r = edge(high, i), t = edge(high, i + 1);
            outward(s, p, q, t, inside, colour);
            outward(s, p, t, r, inside, colour);
            if (k == 0)
                outward(s, low.middle, p, q, inside, colour);
            if (k + 2 == rings.size())
                outward(s, high.middle, r, t, inside, colour);
        }
    }
}
inline void limb(Shape& s, Oval low, Oval high, int sides, Paint colour, double turn = 0) { loft(s, {low, high}, sides, colour, turn); }
// A five-petalled flower printed on the side of a loft with eight sides turned by 22.5 degrees.
// Side 7 faces forward and 3 faces back.
inline void flower(Shape& s, const Oval& low, const Oval& high, int side, double radius, Paint petal, Paint heart)
{
    const double a = (45. * side + 45) * 3.14159265358979 / 180, half = std::cos(3.14159265358979 / 8);
    auto edge = [&](const Oval& o) { return o.middle + Vec{o.x * std::cos(a) * half, o.y * std::sin(a) * half, 0}; };
    const Vec across{-low.x * std::sin(a), low.y * std::cos(a), 0};
    const Vec u = unit(across), up = unit(edge(high) - edge(low));
    Vec out = unit(cross(u, up));
    if (dot(out, Vec{std::cos(a), std::sin(a), 0}) < 0)
        out = out * -1;
    const Vec m = (edge(low) + edge(high)) * .5 + out * .35;
    auto at = [&](double r, double degrees, double lift) {
        const double b = degrees * 3.14159265358979 / 180;
        return m + u * (r * std::cos(b)) + cross(out, u) * (r * std::sin(b)) + out * lift;
    };
    for (int i = 0; i < 5; ++i)
    {
        const double b = 72. * i + 23 * side;
        outward(s, m, at(radius * .8, b - 27, 0), at(radius, b, 0), m - out * 9, petal);
        outward(s, m, at(radius, b, 0), at(radius * .8, b + 27, 0), m - out * 9, petal);
        outward(s, m + out * .5, at(radius * .34, b - 36, .4), at(radius * .34, b + 36, .4), m - out * 9, heart);
    }
}
inline void block(Shape& s, Vec middle, Vec half, Paint colour)
{
    // The radii reach the corners of a square turned half way.
    const double k = std::sqrt(2.);
    limb(s, {middle - Vec{0, 0, half.z}, half.x * k, half.y * k}, {middle + Vec{0, 0, half.z}, half.x * k, half.y * k}, 4, colour, 45);
}
// A spike with a triangular foot.
inline void spike(Shape& s, Vec foot, Vec tip, double wide, Paint colour)
{
    const Vec way = unit(tip - foot);
    const Vec a = unit(cross(way, std::abs(way.z) < .9 ? Vec{0, 0, 1} : Vec{1, 0, 0})), b = cross(way, a);
    Vec ring[3];
    for (int i = 0; i < 3; ++i)
        ring[i] = foot + a * (wide * std::cos(2.0943951 * i)) + b * (wide * std::sin(2.0943951 * i));
    for (int i = 0; i < 3; ++i)
        outward(s, ring[i], ring[(i + 1) % 3], tip, foot, colour);
}
// A gem with eight faces.
inline void gem(Shape& s, Vec middle, double wide, double tall, Paint colour)
{
    for (int i = 0; i < 4; ++i)
        for (double z : {-tall, tall})
            outward(s, rim(middle, wide, 90. * i), rim(middle, wide, 90. * (i + 1)), middle + Vec{0, 0, z}, middle, colour);
}
} // namespace shapes

inline Shape shape(Part part)
{
    using namespace shapes;
    const Paint skin = paint(0xf0b98a), burnt = paint(0xe08a68), shirt = paint(0xe8553f), petal = paint(0xffe9b8), shorts = paint(0xd9c08a);
    const Paint sock = paint(0xfaf6ea), sandal = paint(0x7a4527), hair = paint(0x5b3521), straw = paint(0xf0d48a), dark = paint(0x1d1a1c);
    Shape s;
    switch (part)
    {
    case Torso:
    {
        // Sloping shoulders over a well-fed middle, in a holiday shirt with a bumbag.
        const std::vector<Oval> cloth{{{.5, 0, 2}, 15, 18.5}, {{3, 0, 14}, 18.5, 20}, {{1.5, 0, 30}, 15, 19.5},
                                      {{0, 0, 42}, 11.5, 20.5}, {{-1, 0, 48}, 8.5, 15}, {{-1, 0, 51.5}, 6, 7}};
        limb(s, {{0, 0, -9}, 13, 17}, {{0, 0, 5}, 14.5, 18}, 8, shorts, 22.5);
        loft(s, cloth, 8, shirt, 22.5);
        limb(s, {{-.5, 0, 47}, 5.2, 5.2}, {{0, 0, 54}, 5, 5}, 6, skin);
        const Paint heart = paint(0xffc62e);
        flower(s, cloth[1], cloth[2], 0, 7, petal, heart);
        flower(s, cloth[2], cloth[3], 6, 5, petal, heart);
        flower(s, cloth[0], cloth[1], 6, 5.6, petal, heart);
        flower(s, cloth[1], cloth[2], 3, 7.2, petal, heart);
        flower(s, cloth[2], cloth[3], 4, 5, petal, heart);
        flower(s, cloth[0], cloth[1], 2, 5.6, petal, heart);
        limb(s, {{.5, 0, 0}, 16.4, 19.6}, {{.8, 0, 4}, 17, 19.8}, 8, dark, 22.5);
        block(s, {19.5, 0, 1}, {4, 8.5, 5}, paint(0x1f8f95));
        block(s, {23.8, 0, 3}, {.4, 6.5, .7}, petal);
        break;
    }
    case Head:
        loft(s, {{{3, 0, -1}, 6, 5.5}, {{1.8, 0, 5}, 10.5, 9.8}, {{1, 0, 14}, 12.3, 11.6}, {{0, 0, 27}, 10.5, 10}}, 8, skin, 22.5);
        limb(s, {{-3, 0, 10}, 11.2, 12.3}, {{-2, 0, 25}, 11.5, 12}, 8, hair, 22.5);
        for (double y : {-12.4, 12.4})
            block(s, {0, y, 13}, {1.8, 1.5, 2.8}, skin); // ears
        limb(s, {{14.5, 0, 9.5}, 3.2, 3}, {{12.4, 0, 17}, 1.4, 1.6}, 6, burnt); // a nose that has caught the sun
        block(s, {13.6, 0, 8.2}, {1.3, 3.4, 1.7}, hair); // a proud moustache
        for (double y : {-1., 1.})
            spike(s, {13, 3 * y, 8.2}, {11.4, 11.5 * y, 4.6}, 2.7, hair);
        break;
    case Hat:
        limb(s, {{0, 0, 22}, 23, 22}, {{0, 0, 23.5}, 21, 20}, 10, straw);
        limb(s, {{0, 0, 23}, 13, 12.5}, {{0, 0, 26}, 12.8, 12.3}, 10, paint(0x2f6fb0));
        limb(s, {{0, 0, 26}, 12.6, 12.1}, {{0, 0, 34}, 8.5, 8}, 10, straw);
        break;
    case UpperArmL:
    case UpperArmR:
    {
        // The sleeve rounds over the shoulder and into the shirt.
        const double in = part == UpperArmL ? 1 : -1;
        limb(s, {{0, 0, -kUpperArm - 2}, 4, 4}, {{0, 0, -14}, 4.4, 4.4}, 6, skin);
        loft(s, {{{0, 0, -16}, 7.2, 7}, {{0, 1 * in, -4}, 6.8, 6.6}, {{0, 3 * in, 1.5}, 5.6, 5.2}, {{0, 5 * in, 3.5}, 2.4, 2.4}}, 6, shirt);
        break;
    }
    case ForearmL:
    case ForearmR:
    {
        const double thumb = part == ForearmL ? 1 : -1; // towards the other hand
        constexpr double w = -kForearm; // the wrist is a little above
        loft(s, {{{0, 0, w + 5}, 2.9, 2.9}, {{0, 0, -10}, 4.1, 4.1}, {{0, 0, 2}, 3.9, 3.9}}, 6, skin);
        loft(s, {{{1.8, 0, w - 8.5}, 1.3, 2.8}, {{1.4, 0, w - 5}, 2.2, 4.3}, {{1, 0, w}, 2.8, 4.7}, {{.4, 0, w + 6}, 2.5, 3}}, 6, skin);
        limb(s, {{6.4, 2.6 * thumb, w - 4}, 1.2, 1.3}, {{2.4, 3.6 * thumb, w + 3}, 1.7, 1.6}, 5, skin);
        break;
    }
    case ThighL:
    case ThighR:
        limb(s, {{0, 0, -30}, 9.5, 9.2}, {{0, 0, 4}, 9.5, 8.8}, 6, shorts);
        limb(s, {{0, 0, -kThigh - 2}, 5.4, 5.4}, {{0, 0, -29}, 6, 6}, 6, skin);
        break;
    case ShinL:
    case ShinR:
        limb(s, {{0, 0, -14}, 5.6, 5.6}, {{0, 0, 2}, 5.2, 5.2}, 6, skin);
        limb(s, {{0, 0, -kShin + 4}, 4.2, 4.2}, {{0, 0, -13}, 6, 6}, 6, sock); // pulled right up
        block(s, {6, 0, -kShin + 4}, {10, 4.2, 2.4}, sock);
        block(s, {6, 0, -kShin + .8}, {12, 5.2, .8}, sandal);
        block(s, {9, 0, -kShin + 4.4}, {2, 4.7, 2.6}, sandal);
        break;
    case Phone:
        // Held between the fingers and the thumb.
        block(s, {2.8, 0, -6}, {.8, 4.4, 8}, dark);
        block(s, {3.7, 0, -6}, {.3, 3.8, 7}, paint(0x9fe8ff)); // the screen faces its owner
        break;
    case Eyes:
        for (double y : {-4.8, 4.8})
        {
            block(s, {11.8, y, 17}, {.8, 2.3, 2.3}, sock);
            block(s, {12.6, y * .9, 16.6}, {.4, 1.2, 1.6}, dark);
            block(s, {12.5, y, 18.7}, {.6, 2.5, .8}, burnt); // unimpressed
            block(s, {12, y, 21}, {.9, 3, .8}, hair);
        }
        break;
    case DizzyEyes:
        for (double y : {-4.8, 4.8})
        {
            for (double k : {-1., 1.})
                for (int i = -2; i <= 2; ++i)
                    block(s, {12.6, y + i * 1.5, 16.5 + k * i * 1.5}, {.8, .9, .9}, dark);
            block(s, {12, y, 22.5}, {.9, 3, .8}, hair);
        }
        break;
    case Stars:
        for (int i = 0; i < 4; ++i)
            gem(s, rim({}, 25, 90. * i), 5, 7, paint(i % 2 ? 0xfff2a8 : 0xffc62e));
        break;
    case Pow:
        for (int i = 0; i < 26; ++i)
        {
            // Spikes spread evenly over a ball, long and short by turns.
            const double z = 1 - 2 * (i + .5) / 26, a = 2.39996323 * i, r = std::sqrt(1 - z * z);
            const Vec way{r * std::cos(a), r * std::sin(a), z};
            spike(s, way * 6, way * (i % 2 ? 50 : 32), 11, paint(i % 2 ? 0xffd23a : 0xff7a2b));
        }
        break;
    case Dirt:
        for (int i = 0; i < 14; ++i)
        {
            const double r = 17 + 9 * std::sin(5. * i) + (i % 2 ? 7 : 0);
            gem(s, rim({0, 0, 2}, r, 360. * i / 14), 8 + 2 * std::sin(3. * i), 9 + 3 * std::cos(4. * i), paint(i % 3 ? 0x9a6a3c : 0x7c5230));
        }
        break;
    case Hearts:
        for (int i = 0; i < 3; ++i)
        {
            const Vec m{0, 26. * (i - 1), i == 1 ? 14. : 0.};
            const double k = i == 1 ? 1.25 : .9;
            for (double y : {-1., 1.})
                limb(s, {m + Vec{0, y * 3.6 * k, 0}, 2.6 * k, 3.9 * k}, {m + Vec{0, y * 3.8 * k, 5 * k}, 1.6 * k, 2.2 * k}, 6, paint(0xff4f6d));
            limb(s, {m - Vec{0, 0, 9 * k}, .6 * k, .6 * k}, {m, 2.6 * k, 7.4 * k}, 6, paint(0xff4f6d));
        }
        break;
    case kParts:
        break;
    }
    return s;
}
} // namespace passerby
