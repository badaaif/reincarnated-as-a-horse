#pragma once
// DateGrove: who may eat a date and what follows. Plain C++20 with no Unreal types, so
// Tools/DateGrove/tests.cpp runs the same rules offline that the server runs in the game.
// Times are seconds of server time. Distances are centimetres.
#include <algorithm>
#include <cmath>

namespace dategrove
{
inline constexpr int kFullTray = 5; // bunches
inline constexpr double kRegrowSeconds = 15; // for one bunch
inline constexpr double kEatSeconds = 1.6;
inline constexpr double kBeatSeconds = .5; // 120 beats a minute
inline constexpr int kDanceBeats = 16;

inline constexpr double kMuzzleAhead = 150; // from the horse's centre
inline constexpr double kReach = 55; // from the muzzle to the middle of the tray
inline constexpr double kStandingSpeed = 25;
// The server forgives this much more, because the rider's last steps may still be on their way.
inline constexpr double kSlackReach = 15, kSlackSpeed = 40;
inline constexpr double kLeavingSpeed = 80; // riding off ends the meal or dance

// The server's supply. One bunch goes to one horse, and the tray refills slowly.
struct Tray
{
    int bunches = kFullTray;
    double waited = 0;

    bool take()
    {
        if (bunches <= 0)
            return false;
        --bunches;
        return true;
    }
    void grow(double seconds)
    {
        if (bunches >= kFullTray)
        {
            waited = 0;
            return;
        }
        for (waited += seconds; waited >= kRegrowSeconds && bunches < kFullTray; waited -= kRegrowSeconds)
            ++bunches;
    }
};

struct Ask
{
    double muzzleToTray = 0;
    double speed = 0;
    bool grounded = true;
    bool busy = false; // eating or dancing
    int bunches = kFullTray;
};

inline constexpr const char* kTooFar = "No dates in reach";

// Why a horse may not eat now, or null when it may. The rider reads this text.
inline const char* refusal(const Ask& a)
{
    if (!(a.muzzleToTray <= kReach))
        return kTooFar;
    if (!a.grounded)
        return "Land first";
    if (!(a.speed <= kStandingSpeed))
        return "Stand still to eat";
    if (a.busy)
        return "Finish your dance first";
    if (a.bunches <= 0)
        return "The tray is empty. More dates soon";
    return nullptr;
}

// Every dance starts on a whole beat of server time, so horses that eat at different moments
// still move together.
inline double danceStart(double eatenAt)
{
    return std::ceil((eatenAt + kEatSeconds) / kBeatSeconds - 1e-9) * kBeatSeconds;
}

inline double danceEnd(double eatenAt)
{
    return danceStart(eatenAt) + kDanceBeats * kBeatSeconds;
}

inline double smooth(double x)
{
    x = std::clamp(x, 0., 1.);
    return x * x * (3 - 2 * x);
}

struct Moment
{
    double bite = 0; // 0 head up, 1 muzzle in the tray
    double dance = 0; // 0 standing, 1 full movement
    double beat = 0; // whole beats of server time, shared by every dancer
    bool busy = false;
};

// What a horse that ate at eatenAt is doing now. A negative eatenAt means it has not eaten.
inline Moment momentAt(double now, double eatenAt)
{
    Moment m;
    m.beat = now / kBeatSeconds;
    if (eatenAt < 0 || now < eatenAt || now >= danceEnd(eatenAt))
        return m;
    m.busy = true;
    const double t = now - eatenAt;
    if (t < kEatSeconds)
    {
        // Down quickly, two small chews in the tray, then up.
        const double chew = .06 * std::sin((t - .5) * 4 * 3.14159265358979) * (t > .5 && t < 1.0);
        m.bite = std::min(smooth(t / .5), smooth((kEatSeconds - t) / .6)) - std::abs(chew);
        return m;
    }
    m.dance = std::min(smooth((now - danceStart(eatenAt)) / kBeatSeconds), smooth((danceEnd(eatenAt) - now) / kBeatSeconds));
    return m;
}
} // namespace dategrove
