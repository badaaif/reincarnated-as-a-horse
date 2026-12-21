#pragma once
// Passerby: where the tourist walks, and what happens when a horse goes by. Plain C++20 with no
// Unreal types, so Tools/Passerby/tests.cpp runs the same rules offline that the server runs.
//
// A tourist with a phone out ignores horses, and a horse that passes one kicks. The kick teaches
// respect for the next two encounters: a pat for a slow horse and a bow for a fast one. Then the
// phone comes out again.
//
// Units  Centimetres and seconds of server time, in Unreal's axes. The ground is level.
#include "Foundation/LowPoly.h"
#include <algorithm>
#include <cstdint>

namespace passerby
{
using namespace lowpoly;

inline constexpr double kStrollSpeed = 105;
inline constexpr double kBesideTrail = 140; // from the middle of the trail

// The kick, from the first flick of the ears.
inline constexpr double kStrike = .36; // the hooves land
inline constexpr double kKickSeconds = 1.1; // all four hooves are down again
inline constexpr double kBoastSeconds = 2.6; // the horse is done being proud

// Where the tourist is when the hooves land, measured from the horse's centre.
inline constexpr double kSweetSpot = 175; // behind
inline constexpr double kBeside = 185; // to either side
inline constexpr double kHitNear = 95, kHitFar = 330, kHitBeside = 215;

inline constexpr int kLessonLasts = 2; // encounters
inline constexpr double kEncounterEnds = 700; // a horse this far away may start a new one
inline constexpr double kNoticed = 900; // the tourist remarks on a horse this close

inline constexpr double kPetReach = 200; // from the line along the horse's body, wherever a kick may start
inline constexpr double kPetSpeed = 200; // a walk
inline constexpr double kPetSeconds = 3;
inline constexpr double kGreetSeconds = 6;

// The flight and what follows.
inline constexpr double kSquash = .12; // the tourist folds around the hooves
inline constexpr double kAir = 1.5;
inline constexpr double kPlanted = 1.5; // head in the ground, legs waving
inline constexpr double kTopple = .4;
inline constexpr double kLie = 1.1;
inline constexpr double kRise = .9;
inline constexpr double kSorry = 1.6; // two deep bows
inline constexpr double kLanded = kSquash + kAir;
inline constexpr double kToppled = kLanded + kPlanted + kTopple;
inline constexpr double kRisen = kToppled + kLie + kRise;
inline constexpr double kLessonSeconds = kRisen + kSorry;
// The hooves scoop the tourist up and over the horse, to land in front of the rider's camera. A
// kick straight back would end behind it, where the rider misses the best part.
inline constexpr double kLandAhead = 450; // of where the horse will be by then
inline constexpr double kLandBeside = 130; // or further
inline constexpr double kToppleOver = 70; // the feet come down this far past the head

inline double smooth(double x)
{
    x = std::clamp(x, 0., 1.);
    return x * x * (3 - 2 * x);
}
inline Vec flat(Vec v) { return {v.x, v.y, 0}; }
inline Vec rightOf(Vec forward) { return {-forward.y, forward.x, 0}; }
inline Vec toward(Vec from, Vec to, double most)
{
    const Vec gap = to - from;
    const double l = length(gap);
    return l <= most ? to : from + gap * (most / l);
}

// The line that the tourist walks up and down. Its right-hand side is the way off the trail. A
// margin at each end is only for landing.
class Route
{
public:
    Route() = default;
    Route(std::vector<Vec> through, double spare) : points(std::move(through)), margin(spare)
    {
        for (size_t i = 0; i < points.size(); ++i)
            travelled.push_back(i ? travelled.back() + length(points[i] - points[i - 1]) : 0);
    }

    double size() const { return travelled.empty() ? 0 : travelled.back(); }
    double first() const { return margin; }
    double last() const { return size() - margin; }

    struct Spot
    {
        Vec at, way;
    };
    Spot at(double along) const
    {
        if (points.size() < 2)
            return {points.empty() ? Vec{} : points[0], {1, 0, 0}};
        const auto next = std::upper_bound(travelled.begin() + 1, travelled.end() - 1, along);
        const size_t i = size_t(next - travelled.begin());
        const double t = std::clamp((along - travelled[i - 1]) / (travelled[i] - travelled[i - 1]), 0., 1.);
        return {points[i - 1] + (points[i] - points[i - 1]) * t, unit(points[i] - points[i - 1])};
    }

    double nearest(Vec p) const
    {
        double best = 0, least = 1e30;
        for (size_t i = 1; i < points.size(); ++i)
        {
            const Vec side = points[i] - points[i - 1];
            const double t = std::clamp(dot(p - points[i - 1], side) / dot(side, side), 0., 1.);
            const double away = length(p - (points[i - 1] + side * t));
            if (away < least)
                least = away, best = travelled[i - 1] + t * length(side);
        }
        return best;
    }

    // The closest place to land that stays on the verge, clear of trees and walls.
    Vec landing(Vec p) const
    {
        const Spot s = at(nearest(p));
        const Vec out = rightOf(s.way);
        return s.at + out * std::clamp(dot(p - s.at, out), -kBesideTrail - 300, 180.);
    }

private:
    std::vector<Vec> points;
    std::vector<double> travelled;
    double margin = 0;
};

// Beside Pine Valley's trail, between the bridge and the date grove, on the side away from the
// mill. The bends come from path() in Tools/PineValley/model.py, whose Y axis Unreal mirrors.
inline Route pineTrail()
{
    auto middle = [](double metres) {
        const double bend = metres < 4 ? 0 : std::sin((metres - 4) * .095);
        return Vec{metres * 100, -600 * bend * bend, 0};
    };
    std::vector<Vec> through;
    for (double m = 52; m >= 1; m -= .5)
        through.push_back(middle(m) + rightOf(unit(middle(m - .01) - middle(m + .01))) * kBesideTrail);
    return Route(through, 500);
}
// To the riders' right in the arena, outside the lanes that its probes gallop along.
inline Route arena() { return Route({{-2500, 2700, 0}, {3500, 2700, 0}}, 600); }

struct Horse
{
    std::uint32_t id = 0;
    Vec at, forward, velocity;
    bool grounded = true;
};

enum class Mode : std::uint8_t
{
    Stroll,
    Greet, // stands aside and bows to a horse on its way
    Pet,
    Lesson, // kicked, from the moment the hooves land
};

// What the server tells everyone. All else follows from it and the time.
struct State
{
    Mode mode = Mode::Stroll;
    double since = 0;
    double along = 0; // of the route, when this mode began
    int way = 1; // along the route, or -1 for back
    Vec from, to; // of the flight. `to` is where the tourist stands up
    int respect = 0; // encounters left before the phone comes out
    int lessons = 0; // kicks so far
    std::uint32_t horse = 0; // the kicker, or the horse being greeted

    bool ignoring() const { return mode == Mode::Stroll && respect == 0; }
};

struct Progress
{
    double along;
    int way;
};
// The tourist turns round at each end of the route.
inline Progress progress(const Route& route, const State& s, double now)
{
    const double size = route.last() - route.first();
    if (s.mode != Mode::Stroll || size <= 0)
        return {s.along, s.way};
    const double from = std::clamp(s.along - route.first(), 0., size), there = s.way > 0 ? from : 2 * size - from;
    const double u = std::fmod(there + kStrollSpeed * std::max(0., now - s.since), 2 * size);
    return u < size ? Progress{route.first() + u, 1} : Progress{route.last() - (u - size), -1};
}

// The tourist seen from a horse.
struct View
{
    double ahead, beside; // of the horse's centre. Beside is positive on its right
};
inline View view(const Horse& h, Vec p)
{
    return {dot(flat(p - h.at), h.forward), dot(flat(p - h.at), rightOf(h.forward))};
}
// From the line along the horse's body.
inline double bodyGap(const Horse& h, Vec p)
{
    const View v = view(h, p);
    return std::hypot(v.ahead - std::clamp(v.ahead, -100., 130.), v.beside);
}

// Where the tourist is on this machine. Every peer derives it from the state and the horses it
// sees: the walk, a shuffle out of a horse's way without looking up, and the flight.
class Footing
{
public:
    Vec at;
    double yaw = 0; // degrees
    double walked = 0; // for the legs
    double pace = 0; // 0 standing, 1 strolling

    void step(const Route& route, const State& s, double now, double dt, const std::vector<Horse>& horses)
    {
        const Progress p = progress(route, s, now);
        const Route::Spot spot = route.at(p.along);
        const Vec before = at;
        const bool changed = s.mode != mode || s.since != since;
        const Horse* other = nullptr;
        for (const Horse& h : horses)
            if (h.id == s.horse)
                other = &h;
        if (!placed)
            at = spot.at;
        else if (changed)
            aside = at - spot.at; // carry on from here, wherever the last mode left off
        if (s.mode == Mode::Lesson)
        {
            const Vec path = flight(s, now - s.since);
            if (changed)
                slip = placed ? at - s.from : Vec{};
            at = path + slip * (1 - smooth((now - s.since) / kSquash));
        }
        else
        {
            Vec want = spot.at;
            double speed = 90;
            if (s.mode == Mode::Pet && other)
            {
                const View v = view(*other, at);
                want = other->at + other->forward * std::clamp(v.ahead, -50., 100.) +
                       rightOf(other->forward) * (v.beside < 0 ? -kPetGap : kPetGap);
                want.z = spot.at.z;
                speed = 220;
            }
            else
                for (const Horse& h : horses)
                {
                    const View v = view(h, want), here = view(h, at);
                    if (std::abs(v.beside) < kRoom && v.ahead > -150 && v.ahead < 190 + .5 * length(h.velocity))
                    {
                        want = want + rightOf(h.forward) * ((here.beside < 0 ? -kRoom : kRoom) - v.beside);
                        speed = 420;
                    }
                }
            aside = placed ? toward(aside, want - spot.at, speed * dt) : Vec{};
            at = spot.at + aside;
        }

        double face = heading(spot.way * p.way);
        if (s.mode == Mode::Lesson && now - s.since < kToppled + kLie)
            face = heading(s.to - s.from);
        else if (s.mode != Mode::Stroll && other)
            face = heading(other->at - at);
        const double turn = std::remainder(face - yaw, 360);
        const double most = (s.mode == Mode::Lesson ? 1500 : 400) * dt;
        yaw = placed ? std::remainder(yaw + std::clamp(turn, -most, most), 360) : face;
        const double moved = placed && s.mode != Mode::Lesson ? length(at - before) : 0;
        walked += moved;
        if (dt > 0)
            pace += (std::min(1., moved / dt / kStrollSpeed) - pace) * std::min(1., 10 * dt);
        placed = true;
        mode = s.mode;
        since = s.since;
    }

    // Along the ground. The figure adds the height.
    static Vec flight(const State& s, double t)
    {
        const Vec planted = s.to - unit(s.to - s.from) * kToppleOver;
        if (t < kLanded)
            return s.from + (planted - s.from) * std::clamp((t - kSquash) / kAir, 0., 1.);
        return planted + (s.to - planted) * smooth((t - kLanded - kPlanted) / kTopple);
    }

private:
    static constexpr double kRoom = 85; // kept from the middle of a horse
    static constexpr double kPetGap = 72;
    static double heading(Vec v) { return std::atan2(v.y, v.x) * 180 / 3.14159265358979; }

    bool placed = false;
    Vec aside, slip;
    Mode mode = Mode::Stroll;
    double since = 0;
};

// The server's decisions.
class Manners
{
public:
    State state;

    struct News
    {
        enum What
        {
            Kicks, // starts now and lands after kStrike
            Hit,
            Miss,
        } what;
        std::uint32_t horse;
        double yaw = 0; // of the kick, about Z in the horse's component space
    };

    std::vector<News> step(const Route& route, double now, Vec at, const std::vector<Horse>& horses)
    {
        std::vector<News> news;
        const double t = now - state.since;
        const Progress here = progress(route, state, now);
        // The tourist's own pace counts when a standing horse is passed.
        const Vec pace = state.mode == Mode::Stroll ? route.at(here.along).way * (here.way * kStrollSpeed) : Vec{};
        meet(at, horses);

        if (kicking && now >= kickedAt + kStrike)
        {
            kicking = false;
            const Horse* h = find(horses, kicker);
            const View v = h ? view(*h, at) : View{};
            if (h && state.mode == Mode::Stroll && v.ahead < -kHitNear && v.ahead > -kHitFar && std::abs(v.beside) < kHitBeside)
            {
                const double pacing = std::max(0., dot(h->velocity, h->forward));
                const double beside = std::max(kLandBeside, std::abs(v.beside)) * (v.beside < 0 ? -1 : 1);
                Vec to = route.landing(h->at + h->forward * (pacing * kLanded + kLandAhead) + rightOf(h->forward) * beside);
                if (dot(to - at, h->forward) < 300) // the end of the route, so back the way they came
                    to = route.landing(at - h->forward * kLandAhead);
                to.z = at.z;
                begin(Mode::Lesson, now, here);
                state.from = at;
                state.to = to;
                state.horse = kicker;
                state.respect = 0;
                ++state.lessons;
                news.push_back({News::Hit, kicker});
            }
            else
                news.push_back({News::Miss, kicker});
            return news;
        }

        switch (state.mode)
        {
        case Mode::Lesson:
            if (t >= kLessonSeconds)
            {
                begin(Mode::Stroll, now, {route.nearest(at), here.way});
                state.respect = kLessonLasts;
                encounters.clear(); // a horse that waited for its apology gets a pat as well
            }
            break;
        case Mode::Stroll:
            for (const Horse& h : horses)
            {
                Encounter& e = met(h.id);
                if (e.settled)
                    continue;
                const View v = view(h, at);
                const Vec closing = pace - h.velocity;
                if (state.respect > 0)
                {
                    const double speed = length(flat(h.velocity));
                    const bool coming = speed > 100 && v.ahead > 0 && v.ahead < 300 + speed && std::abs(v.beside) < 300;
                    if (mayPet(h, at) || coming)
                    {
                        begin(mayPet(h, at) ? Mode::Pet : Mode::Greet, now, here);
                        state.horse = h.id;
                        break;
                    }
                }
                else if (!kicking && h.grounded && e.wasAhead)
                {
                    // Start early, so the hooves land as the tourist reaches the sweet spot.
                    const double back = dot(closing, h.forward), across = dot(closing, rightOf(h.forward));
                    const View then{v.ahead + back * kStrike, v.beside + across * kStrike};
                    if (back < -40 && then.ahead < -kSweetSpot && then.ahead > -kHitFar + 20 && std::abs(then.beside) < kBeside)
                    {
                        kicking = true;
                        kickedAt = now;
                        kicker = h.id;
                        e.settled = true;
                        // The model faces -X, so its axes run opposite to the horse's.
                        const double yaw = std::atan2(-then.beside, -then.ahead - 70) * 180 / 3.14159265358979;
                        news.push_back({News::Kicks, h.id, std::clamp(yaw, -50., 50.)});
                    }
                }
            }
            break;
        case Mode::Greet:
        {
            const Horse* h = find(horses, state.horse);
            const bool gone = !h || t > kGreetSeconds || view(*h, at).ahead < -250 || length(flat(at - h->at)) > 1300;
            if (!gone && mayPet(*h, at))
                begin(Mode::Pet, now, here);
            else if (gone)
                moveOn(now, here);
            break;
        }
        case Mode::Pet:
        {
            const Horse* h = find(horses, state.horse);
            if (!h || t > kPetSeconds || bodyGap(*h, at) > kPetReach + 60 || length(flat(h->velocity)) > kPetSpeed + 60)
                moveOn(now, here);
            break;
        }
        }
        return news;
    }

private:
    struct Encounter
    {
        std::uint32_t id;
        bool wasAhead = false; // the horse has had the tourist in front of it
        bool settled = false; // kicked, petted or greeted already
    };

    static const Horse* find(const std::vector<Horse>& horses, std::uint32_t id)
    {
        for (const Horse& h : horses)
            if (h.id == id)
                return &h;
        return nullptr;
    }
    static bool mayPet(const Horse& h, Vec at)
    {
        return h.grounded && bodyGap(h, at) < kPetReach && length(flat(h.velocity)) < kPetSpeed;
    }

    Encounter& met(std::uint32_t id)
    {
        for (Encounter& e : encounters)
            if (e.id == id)
                return e;
        encounters.push_back({id});
        return encounters.back();
    }
    // One outcome for each time that a horse comes near.
    void meet(Vec at, const std::vector<Horse>& horses)
    {
        std::erase_if(encounters, [&](const Encounter& e) {
            const Horse* h = find(horses, e.id);
            return !h || length(flat(h->at - at)) > kEncounterEnds;
        });
        for (const Horse& h : horses)
            if (length(flat(h.at - at)) <= kEncounterEnds && view(h, at).ahead > 0)
                met(h.id).wasAhead = true;
    }

    void begin(Mode mode, double now, Progress here)
    {
        state.mode = mode;
        state.since = now;
        state.along = here.along;
        state.way = here.way;
    }
    void moveOn(double now, Progress here)
    {
        met(state.horse).settled = true;
        state.respect = std::max(0, state.respect - 1);
        begin(Mode::Stroll, now, here);
    }

    std::vector<Encounter> encounters;
    bool kicking = false;
    double kickedAt = 0;
    std::uint32_t kicker = 0;
};

// What they say. Null for nothing.
inline const char* touristSays(const State& s, double now, bool horseNear)
{
    constexpr const char* ignores[] = {"Not now, horse. I'm texting.", "Nice dog.", "Do you mind? I'm walking here.", "Shoo. No carrots."};
    constexpr const char* sorry[] = {"Sorry, your horseness!", "Yes, sir! Very good horse!", "Respect! So much respect!"};
    constexpr const char* pets[] = {"Who's a noble steed?", "Such a fine mane, sir."};
    const double t = now - s.since;
    switch (s.mode)
    {
    case Mode::Stroll:
        return s.respect == 0 && horseNear ? ignores[s.lessons % 4] : nullptr;
    case Mode::Greet:
        return "Good day, your horseness!";
    case Mode::Pet:
        return pets[s.respect % 2];
    case Mode::Lesson:
        break;
    }
    if (t < kLanded)
        return t > kSquash ? "AAAAAAAAH!" : nullptr;
    if (t < kLanded + kPlanted)
        return "Mmmf! Mmmf!";
    return t > kRisen - .2 ? sorry[(s.lessons - 1) % 3] : nullptr;
}

// t is the time since this horse's last kick began, or negative.
inline const char* horseSays(const State& s, std::uint32_t id, double now, double t)
{
    const bool mine = s.horse == id;
    if (t > kStrike - .06 && t < kBoastSeconds)
    {
        const bool hit = mine && s.mode == Mode::Lesson && s.since > now - t;
        if (hit || t < kStrike + .25) // a peer may hear of the hit a little later
            return "SHOW RESPECT, STUPID HUMAN!";
        return "Hmph. Missed.";
    }
    return mine && s.mode == Mode::Pet && now - s.since > .8 ? "Good human." : nullptr;
}
} // namespace passerby
