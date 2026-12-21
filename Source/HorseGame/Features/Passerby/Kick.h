#pragma once
// Passerby: the horse's kick and its pleasure at a pat, as turns of Naqeeb's bones. Plain C++20
// with no Unreal types. Tools/Passerby/tests.cpp checks it on the real rest pose.
//
// Space  Unreal component space of the Naqeeb mesh: cm, the horse faces -X, +Y is lateral, +Z up.
// Gait   The forelegs keep the gait, so a horse can kick at any speed. The hind legs leave it for
//        the kick and return to it afterwards.
#include "Respect.h"
#include <array>
#include <initializer_list>

namespace passerby
{
// Eased steps between timed values.
inline double keyed(double t, std::initializer_list<std::pair<double, double>> keys)
{
    const std::pair<double, double>* last = keys.begin();
    for (const auto& key : keys)
    {
        if (t < key.first)
            return last == &key ? key.second : last->second + (key.second - last->second) * smooth((t - last->first) / (key.first - last->first));
        last = &key;
    }
    return last->second;
}

class Kicker
{
public:
    // Joints of the Naqeeb rig at rest, parents first. False when a needed joint is missing.
    bool setup(std::vector<Joint> rest)
    {
        joints = std::move(rest);
        bool ok = true;
        auto find = [&](const std::string& name) {
            for (size_t i = 0; i < joints.size(); ++i)
                if (joints[i].name == name)
                    return int(i);
            ok = false;
            return 0;
        };
        pelvis = find("Pelvis"), spine = find("Spine"), chest = find("Chest");
        neck = find("Neck"), poll = find("Poll"), head = find("Head");
        ears = {find("Ear_L"), find("Ear_R")};
        tail = {find("Tail1"), find("Tail2"), find("Tail3")};
        int side = 0;
        for (const char* hand : {"_L", "_R"})
        {
            int part = 0;
            for (const char* name : {"Thigh", "Gaskin", "Cannon_H", "Pastern_H", "Hoof_H"})
                legs[size_t(side)][size_t(part++)] = find(std::string(name) + hand);
            ++side;
        }
        ready = ok;
        return ok;
    }

    // The kick, t seconds after it began. Yaw aims the hooves, in degrees about Z from straight
    // behind. Empty before it starts and once the horse has finished being proud.
    std::vector<BoneTurn> kick(double t, double yaw) const
    {
        if (!ready || t <= 0 || t >= kBoastSeconds)
            return {};
        const double strike = kStrike;
        std::vector<BoneTurn> out;
        // The hindquarters rise about the shoulders, which stay over the planted forelegs.
        const double rise = keyed(t, {{0, 0}, {.24, -10}, {strike, -27}, {.52, -26}, {.9, 0}});
        const double swing = yaw * keyed(t, {{0, 0}, {.24, .15}, {strike, .32}, {.52, .32}, {.9, 0}});
        const Quat hips = about({0, 0, 1}, swing) * about({0, 1, 0}, rise);
        const Quat back = about({0, 0, 1}, swing * .5) * about({0, 1, 0}, rise * .55);
        const Vec moved = at(chest) - back.turn(at(chest) - at(spine)) - hips.turn(at(spine) - at(pelvis)) - at(pelvis);
        out.push_back({pelvis, hips, moved, 0});
        out.push_back({spine, back * hips.inverse(), {}, 0});
        out.push_back({chest, back.inverse(), {}, 0});

        // Ears flat back warn everyone who knows horses. A glance finds the target. Then up comes
        // the proudest head in the valley, with three slow nods.
        const double pinned = keyed(t, {{0, 0}, {.12, 1}, {1, 1}, {1.4, 0}});
        const double look = keyed(t, {{0, 0}, {.2, 1}, {.6, 1}, {1.1, 0}});
        const double proud = keyed(t, {{.7, 0}, {1.15, 1}, {2.2, 1}, {kBoastSeconds, 0}});
        const double low = keyed(t, {{0, 0}, {.24, -8}, {strike, -20}, {.55, -16}, {1, 0}});
        const double nod = 5 * std::sin((t - 1.15) * 2 * 3.14159265358979 / .42) * (t > 1.15 && t < 2.41 ? proud : 0);
        const double glance = (yaw > 0 ? -1 : 1) * 16 * look;
        out.push_back({neck, about({0, 0, 1}, glance) * about({0, 1, 0}, low + 15 * proud), {}, 0});
        out.push_back({poll, about({0, 0, 1}, glance * .6) * about({0, 1, 0}, -4 * proud), {}, 0});
        out.push_back({head, about({0, 1, 0}, -low * .5 + 9 * proud + nod), {}, 0});
        for (int ear : ears)
            out.push_back({ear, about({0, 1, 0}, 62 * pinned), {}, 0});
        const double flag = keyed(t, {{0, 0}, {strike, 1}, {.6, 1}, {1.2, .35}, {2.2, .35}, {kBoastSeconds, 0}});
        for (size_t i = 0; i < tail.size(); ++i)
            out.push_back({tail[i], about({0, 1, 0}, -(26. - 6. * double(i)) * flag), {}, 0});

        // Gather under the belly, snap out straight, hang for a moment, then step down.
        const double held = keyed(t, {{0, 0}, {.16, 1}, {.78, 1}, {kKickSeconds, 0}});
        if (held <= 0)
            return out;
        constexpr double gathered[] = {-46, 66, -22, 30, 30}; // from straight down, towards the tail
        constexpr double thrown[] = {54, 62, 63, 72, 72};
        const Quat aim = about({0, 0, 1}, yaw * keyed(t, {{0, 0}, {.24, .3}, {strike, 1}, {.52, 1}, {.8, 0}}));
        const double gather = keyed(t, {{0, 0}, {.24, 1}, {strike, 0}});
        const double regather = keyed(t, {{.5, 0}, {.72, .8}, {.9, .7}, {kKickSeconds, .2}});
        const double thrust = keyed(t, {{.24, 0}, {strike, 1}, {.5, 1}, {.68, 0}});
        for (const auto& leg : legs)
        {
            Quat above = hips;
            for (size_t i = 0; i < leg.size(); ++i)
            {
                const double rest = angle(leg, i);
                const double want = rest + (gathered[i] - rest) * std::max(gather, regather) * (1 - thrust) + (thrown[i] - rest) * thrust;
                const Quat whole = aim * about({0, 1, 0}, rest - want);
                const Quat turn = blend(above, whole, held); // eases out of the gait and back
                out.push_back({leg[i], turn * above.inverse(), {}, held});
                above = turn;
            }
        }
        return out;
    }

    // A petted horse lowers its head, leans it and flicks its tail.
    std::vector<BoneTurn> enjoy(double much, double t) const
    {
        if (!ready || much <= 0)
            return {};
        std::vector<BoneTurn> out;
        const double sway = std::sin(t * 2.6);
        out.push_back({neck, about({0, 1, 0}, -9 * much), {}, 0});
        out.push_back({poll, about({0, 1, 0}, -5 * much), {}, 0});
        out.push_back({head, about({1, 0, 0}, 9 * much * sway) * about({0, 1, 0}, 4 * much), {}, 0});
        for (int ear : ears)
            out.push_back({ear, about({1, 0, 0}, (ear == ears[0] ? 14 : -14) * much), {}, 0});
        for (size_t i = 0; i < tail.size(); ++i)
            out.push_back({tail[i], about({0, 0, 1}, 9 * much * std::sin(t * 4 - .6 * double(i))), {}, 0});
        return out;
    }

    const std::vector<Joint>& rest() const { return joints; }

private:
    Vec at(int j) const { return joints[size_t(j)].at; }

    // How a resting segment points: 0 straight down, 90 straight back.
    double angle(const std::array<int, 5>& leg, size_t i) const
    {
        const size_t from = std::min(i, leg.size() - 2); // the hoof goes with the pastern
        const Vec d = at(leg[from + 1]) - at(leg[from]);
        return std::atan2(d.x, -d.z) * 180 / 3.14159265358979;
    }

    std::vector<Joint> joints;
    int pelvis = 0, spine = 0, chest = 0, neck = 0, poll = 0, head = 0;
    std::array<int, 2> ears{};
    std::array<int, 3> tail{};
    std::array<std::array<int, 5>, 2> legs{};
    bool ready = false;
};
} // namespace passerby
