// Plays one encounter with the shipped rules and writes it as text for preview.py: a trotting
// horse is ignored, kicks, stops by the landing and gets its pat.
#include "Kick.h"
#include "Respect.h"
#include "Tourist.h"
#include <cstdio>
#include <fstream>

using namespace passerby;

int main(int argc, char** argv)
{
    const std::string folder = argc > 1 ? argv[1] : ".";
    std::ofstream mesh(folder + "/tourist.txt");
    for (int i = 0; i < kParts; ++i)
        for (const Corner& c : shape(Part(i)))
            mesh << i << ' ' << c.at.x << ' ' << c.at.y << ' ' << c.at.z << ' ' << int(c.colour.r) << ' ' << int(c.colour.g) << ' '
                 << int(c.colour.b) << '\n';

    std::vector<Joint> joints;
    std::ifstream in("Tools/DateGrove/rest-pose.txt");
    for (Joint j; in >> j.name >> j.parent >> j.at.x >> j.at.y >> j.at.z;)
        joints.push_back(j);
    Kicker kicker;
    if (!kicker.setup(joints))
        return std::fprintf(stderr, "the rest pose is missing a joint\n"), 1;

    // Positions are written from the middle of the trail where the tourist starts.
    const Route route({{-2500, kBesideTrail, 0}, {3500, kBesideTrail, 0}}, 600);
    Manners manners;
    Footing footing;
    manners.state.along = 2500;
    footing.step(route, manners.state, 0, 0, {});
    Horse horse{7, {900, 0, 0}, {-1, 0, 0}, {-348, 0, 0}, true};
    double kickedAt = -9, yaw = 0, trotted = 0, petted = 0;

    std::ofstream out(folder + "/scene.txt");
    constexpr int fps = 60, every = 5; // written at 12 frames a second
    for (int f = 0; f < fps * 15; ++f)
    {
        const double now = double(f) / fps, dt = 1. / fps;
        const State& s = manners.state;
        double speed = 348;
        if (s.lessons)
        {
            // Pull up beside the spot where the tourist will stand.
            const double left = dot(s.to - horse.at, horse.forward) - 40;
            speed = left < 1 ? 0 : std::min(speed, std::sqrt(2 * 200 * left));
        }
        horse.velocity = horse.forward * speed;
        horse.at = horse.at + horse.velocity * dt;
        trotted += std::min(1.25, speed / 348) * dt;
        footing.step(route, s, now, dt, {horse});
        for (const auto& n : manners.step(route, now, footing.at, {horse}))
            if (n.what == Manners::News::Kicks)
                kickedAt = now, yaw = n.yaw;
        petted = std::clamp(petted + (s.mode == Mode::Pet ? dt : -dt) * 3, 0., 1.);
        if (f % every)
            continue;
        out << "frame " << f / every << ' ' << now << '\n';
        out << "horse " << horse.at.x << ' ' << horse.at.y << ' ' << trotted << ' ' << std::min(1., speed / 150) << '\n';
        std::vector<BoneTurn> turns = kicker.kick(now - kickedAt, yaw);
        for (const BoneTurn& t : kicker.enjoy(petted, now))
            turns.push_back(t);
        for (const BoneTurn& t : turns)
            out << "turn " << joints[size_t(t.joint)].name << ' ' << t.turn.x << ' ' << t.turn.y << ' ' << t.turn.z << ' ' << t.turn.w << ' '
                << t.shift.x << ' ' << t.shift.y << ' ' << t.shift.z << ' ' << t.still << '\n';
        const Quat facing = about({0, 0, 1}, footing.yaw);
        const Body body = figure({s, now, footing.walked, footing.pace, facing.inverse().turn(s.from - footing.at)});
        for (int i = 0; i < kParts; ++i)
        {
            const Placed& p = body[size_t(i)];
            if (!p.shown)
                continue;
            const Vec at = footing.at + facing.turn(p.at);
            const Quat q = facing * p.turn;
            out << "part " << i << ' ' << at.x << ' ' << at.y << ' ' << at.z << ' ' << q.x << ' ' << q.y << ' ' << q.z << ' ' << q.w << ' '
                << p.size << '\n';
        }
        out << "at " << footing.at.x << ' ' << footing.at.y << ' ' << captionHeight(body) << ' ' << footing.yaw << '\n';
        if (const char* line = touristSays(s, now, length(horse.at - footing.at) < kNoticed))
            out << "tourist " << line << '\n';
        if (const char* line = horseSays(s, 7, now, now - kickedAt))
            out << "rider " << line << '\n';
    }
    return 0;
}
