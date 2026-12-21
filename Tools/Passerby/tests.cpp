// Offline checks for the passerby. Run with Tools/Passerby/build.sh.
#include "Kick.h"
#include "Respect.h"
#include "Tourist.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <map>

using namespace passerby;

static int failures = 0;
#define CHECK(cond)                                                                    \
    do                                                                                 \
        if (!(cond))                                                                   \
        {                                                                              \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                                \
        }                                                                              \
    while (0)

constexpr double kGaits[] = {153, 348, 486.67, 772}; // Speeds in Pasture.cpp

// One server with the tourist and some horses.
struct World
{
    Route route;
    Manners manners;
    Footing footing;
    double now = 100;
    std::vector<Horse> horses;
    int kicks = 0, hits = 0, misses = 0, pets = 0, greets = 0;
    double yaw = 0;
    View struck{}, landed{};
    std::function<void(World&, double)> ride = [](World&, double) {};

    explicit World(Route r, double along = 3000, int way = 1) : route(std::move(r))
    {
        manners.state.since = now;
        manners.state.along = along;
        manners.state.way = way;
        footing.step(route, manners.state, now, 0, horses);
    }
    void step(double dt)
    {
        now += dt;
        ride(*this, dt);
        for (Horse& h : horses)
            h.at = h.at + h.velocity * dt;
        const Mode before = manners.state.mode;
        footing.step(route, manners.state, now, dt, horses);
        for (const auto& n : manners.step(route, now, footing.at, horses))
        {
            if (n.what == Manners::News::Kicks)
                ++kicks, yaw = n.yaw;
            else if (n.what == Manners::News::Hit)
            {
                ++hits;
                for (const Horse& h : horses)
                    if (h.id == n.horse)
                        struck = view(h, footing.at);
            }
            else
                ++misses;
        }
        const Mode after = manners.state.mode;
        if (after == Mode::Lesson && now - manners.state.since < kLanded)
            for (const Horse& h : horses)
                if (h.id == manners.state.horse)
                    landed = view(h, manners.state.to);
        pets += after == Mode::Pet && before != Mode::Pet;
        greets += after == Mode::Greet && before != Mode::Greet;
    }
    void run(double seconds, double fps)
    {
        for (int i = 0, n = int(seconds * fps); i < n; ++i)
            step(1 / fps);
    }
};

// A horse on its way past the tourist, `side` to the tourist's right.
static Horse rider(const World& w, double speed, double side, double from, std::uint32_t id = 7)
{
    const Vec way = w.route.at(w.manners.state.along).way * w.manners.state.way;
    Horse h;
    h.id = id;
    h.forward = way * (from > 0 ? -1 : 1);
    h.velocity = h.forward * speed;
    h.at = w.footing.at + way * from + rightOf(way) * side;
    return h;
}

static void walksTheRoute()
{
    for (const Route& r : {pineTrail(), arena()})
    {
        CHECK(r.size() > 2500);
        double turns = 0;
        for (double s = 0; s + 10 < r.size(); s += 10)
        {
            CHECK(std::abs(length(r.at(s + 10).at - r.at(s).at) - 10) < .2);
            turns = std::max(turns, length(r.at(s + 10).way - r.at(s).way));
            CHECK(std::abs(r.nearest(r.at(s).at) - s) < .01);
        }
        CHECK(turns < .15);
        State s;
        double last = 0;
        for (double t = 0; t < 120; t += .1)
        {
            const Progress p = progress(r, s, t);
            CHECK(p.along >= r.first() && p.along <= r.last());
            CHECK(t == 0 || std::abs(p.along - last) < kStrollSpeed * .1 + 1e-6);
            last = p.along;
        }
        // Whoever is kicked lands on the verge.
        for (double x : {-900., 0., 900.})
            for (double y : {-900., 0., 900.})
            {
                const Vec p = r.landing(r.at(1500).at + Vec{x, y, 0});
                CHECK(length(p - r.at(r.nearest(p)).at) < kBesideTrail + 301);
            }
    }
    // The trail in Pine Valley: 1.4 m from its middle, never on the bridge or the grove's carpet,
    // and nobody strolls into the grove.
    const Route r = pineTrail();
    for (double s = 0; s < r.size(); s += 25)
    {
        const Vec p = r.at(s).at;
        double least = 1e9;
        for (double m = 0; m < 60; m += .05)
        {
            const double bend = std::sin((m - 4) * .095), y = m < 4 ? 0 : -600 * bend * bend;
            least = std::min(least, std::hypot(p.x - m * 100, p.y - y));
        }
        CHECK(std::abs(least - kBesideTrail) < 3);
        CHECK(p.x > 50 && std::hypot(p.x - 5650, p.y + 480) > 440);
        if (s >= r.first() && s <= r.last())
            CHECK(p.x > 550 && std::hypot(p.x - 5650, p.y + 480) > 850);
    }
}

static void kicksWhenIgnored()
{
    double nearest = 1e9, furthest = 0, widest = 0;
    int runs = 0, ahead = 0;
    for (double fps : {20., 60., 120.})
        for (double speed : kGaits)
            for (double from : {1400., -1400.})
                for (double side : {-170., -120., -30., 0., 45., 150.})
                {
                    World w(arena(), 2700);
                    // A walking horse barely overtakes, so it starts closer.
                    w.horses = {rider(w, speed, side, from < 0 && speed < 160 ? -350 : from)};
                    w.run(from < 0 && speed < 160 ? 20 : 14, fps);
                    ++runs;
                    if (w.kicks != 1 || w.hits != 1 || w.misses)
                        std::fprintf(stderr, "  speed %.0f from %.0f side %.0f at %.0f fps: %d kicks %d hits %d misses\n", speed, from, side,
                                     fps, w.kicks, w.hits, w.misses);
                    CHECK(w.kicks == 1 && w.hits == 1 && w.misses == 0);
                    CHECK(w.manners.state.lessons == 1);
                    // The tourist lands in front of the rider, or goes back where the route ends.
                    const Vec flown = w.manners.state.to - w.manners.state.from;
                    CHECK(length(flown) > 290 && length(flown) < 2200);
                    const View seen = w.landed;
                    ahead += seen.ahead > 350 && seen.ahead < 700 && std::abs(seen.beside) > 100;
                    nearest = std::min(nearest, -w.struck.ahead), furthest = std::max(furthest, -w.struck.ahead);
                    widest = std::max(widest, std::abs(w.struck.beside));
                    CHECK(w.struck.beside * w.yaw >= -1e-9 || std::abs(w.struck.beside) < 90 || std::abs(w.yaw) < 1 ||
                          (w.struck.beside > 0) == (w.yaw < 0));
                }
    std::printf("%d rides past: the tourist is %.0f-%.0f cm behind and up to %.0f cm to the side when the hooves land, and comes down ahead of %d riders\n",
                runs, nearest, furthest, widest, ahead);
    CHECK(ahead == runs);
}

// Riding along the bends of Pine Valley's trail at any gait, from either end.
static void kicksOnTheTrail()
{
    int runs = 0, ahead = 0;
    double highest = 0;
    for (double speed : kGaits)
        for (double way : {-1., 1.}) // along the route, which runs back towards the bridge
            for (double start = 700; start < 4600; start += 300)
            {
                World w(pineTrail(), start);
                double s = way > 0 ? 0 : w.route.size();
                w.horses = {Horse{7, {}, {1, 0, 0}, {}, true}};
                w.ride = [&](World& o, double dt) {
                    s = std::clamp(s + way * speed * dt, 0., o.route.size());
                    const Route::Spot p = o.route.at(s);
                    Horse& h = o.horses[0];
                    h.at = p.at - rightOf(p.way) * kBesideTrail; // the middle of the trail
                    h.forward = p.way * way;
                    h.velocity = h.forward * speed;
                    h.at = h.at - h.velocity * dt; // step() moves it back
                };
                while (!w.hits && w.now < 160 && s > 0 - 1 && !(way > 0 ? s >= w.route.size() : s <= 0))
                    w.step(1 / 60.);
                if (!w.hits)
                    continue; // the horse reached the end first
                ++runs;
                CHECK(w.kicks == 1);
                const Vec to = w.manners.state.to;
                CHECK(length(to - w.manners.state.from) > 290);
                const Route::Spot by = w.route.at(w.route.nearest(to));
                CHECK(length(to - by.at) < kBesideTrail + 301);
                highest = std::max(highest, length(to - w.manners.state.from));
                w.run(kLanded, 60);
                ahead += view(w.horses[0], to).ahead > 150;
            }
    std::printf("%d kicks along the valley's bends, %d of them with a landing ahead of the rider, up to %.0f cm away\n", runs, ahead, highest);
    CHECK(runs > 60 && ahead * 10 > runs * 7);
}

static void sparesTheRest()
{
    { // Too far to the side.
        World w(arena(), 2700);
        w.horses = {rider(w, 348, 320, 1400)};
        w.run(12, 60);
        CHECK(w.kicks == 0);
    }
    { // Turns back before passing.
        World w(arena(), 2700);
        w.horses = {rider(w, 348, 120, 900)};
        w.ride = [](World& o, double) {
            Horse& h = o.horses[0];
            if (view(h, o.footing.at).ahead < 250)
                h.velocity = {}, h.forward = h.forward, h.at = h.at - h.forward * 6;
        };
        w.run(6, 60);
        CHECK(w.kicks == 0);
    }
    for (double speed : kGaits)
    { // Rides away without ever having the tourist in front.
        World w(arena(), 2700);
        Horse h = rider(w, speed, 100, 120);
        h.forward = h.forward * -1, h.velocity = h.velocity * -1;
        w.horses = {h};
        w.run(5, 60);
        CHECK(w.kicks == 0);
    }
    { // In the air.
        World w(arena(), 2700);
        w.horses = {rider(w, 772, 120, 900)};
        w.horses[0].grounded = false;
        w.run(5, 60);
        CHECK(w.kicks == 0);
    }
    { // A dodge at the last moment is a visible miss, and one ride earns one kick.
        World w(arena(), 2700);
        w.horses = {rider(w, 772, 120, 900)};
        w.ride = [](World& o, double) {
            if (o.kicks)
                o.horses[0].velocity = {};
        };
        w.run(5, 60);
        CHECK(w.kicks == 1 && w.hits == 0 && w.misses == 1);
        CHECK(w.manners.state.mode == Mode::Stroll && w.manners.state.lessons == 0);
    }
}

static void standingHorsesCount()
{
    // The tourist walks past a horse that waits beside the trail.
    World w(arena(), 1200);
    w.horses = {rider(w, 0, -130, 700)};
    w.run(12, 60);
    CHECK(w.kicks == 1 && w.hits == 1);
}

static void learnsAndForgets()
{
    World w(arena(), 2700);
    auto pass = [&](double speed, double seconds) {
        const double from = w.footing.at.x > 500 ? -1300 : 1300;
        const Vec way{from > 0 ? -1. : 1., 0, 0};
        Horse h;
        h.id = 7, h.forward = way, h.velocity = way * speed, h.at = w.footing.at + Vec{from, -140, 0};
        w.horses = {h};
        w.run(seconds, 60);
        w.horses.clear();
        w.run(.1, 60);
    };
    pass(772, 11);
    CHECK(w.hits == 1);
    CHECK(w.manners.state.respect == kLessonLasts && !w.manners.state.ignoring());
    pass(772, 6); // a bow for a galloping horse
    CHECK(w.kicks == 1 && w.greets == 1 && w.pets == 0);
    CHECK(w.manners.state.respect == 1 && w.manners.state.mode == Mode::Stroll);
    pass(153, 18); // a pat for a walking one
    CHECK(w.kicks == 1 && w.pets == 1);
    CHECK(w.manners.state.ignoring());
    pass(348, 12); // and the phone is out again
    CHECK(w.kicks == 2 && w.hits == 2 && w.manners.state.lessons == 2);
}

static void petsAHorseThatStops()
{
    World w(arena(), 2700);
    w.manners.state.respect = 2;
    w.horses = {rider(w, 348, -140, 1000)};
    double gap = 0;
    int petted = 0;
    w.ride = [](World& o, double) {
        Horse& h = o.horses[0];
        if (view(h, o.footing.at).ahead < 60)
            h.velocity = {};
    };
    for (int i = 0; i < 600; ++i)
    {
        w.step(1 / 60.);
        if (w.manners.state.mode == Mode::Pet && w.now - w.manners.state.since > 1)
        {
            gap = std::max(gap, std::abs(std::abs(view(w.horses[0], w.footing.at).beside) - 72));
            ++petted;
        }
    }
    CHECK(petted > 100);
    CHECK(gap < 1);
    CHECK(w.pets == 1 && w.kicks == 0); // once per visit
    CHECK(w.manners.state.respect == 1);
}

// The whole joke: ignored, kicked, apologised to and petted, without the horse leaving.
static void patsTheKicker()
{
    World w(arena(), 2700);
    CHECK(kPetReach > kBeside); // a rider who holds their line stops within reach
    w.horses = {rider(w, 348, -180, 900)};
    w.ride = [](World& o, double) {
        Horse& h = o.horses[0];
        const State& s = o.manners.state;
        const double left = dot(s.to - h.at, h.forward) - 40;
        if (s.lessons)
            h.velocity = h.forward * (left < 1 ? 0 : std::min(348., std::sqrt(400 * left)));
    };
    w.run(3 + kLessonSeconds, 60);
    CHECK(w.hits == 1 && w.pets == 1);
    w.run(kPetSeconds + 5, 60); // and then the tourist walks on
    CHECK(w.kicks == 1 && w.pets == 1 && w.manners.state.respect == 1);
}

static void twoHorses()
{
    World w(arena(), 2700);
    w.horses = {rider(w, 486, -120, 1200, 1), rider(w, 486, 130, 1240, 2)};
    w.run(5, 60);
    CHECK(w.hits == 1);
    CHECK(w.manners.state.lessons == 1);
    // The kicker leaves the game in the middle of a kick.
    World q(arena(), 2700);
    q.horses = {rider(q, 772, 120, 900)};
    while (!q.kicks)
        q.step(1 / 60.);
    q.horses.clear();
    q.run(4, 60);
    CHECK(q.hits == 0 && q.misses == 1 && q.manners.state.mode == Mode::Stroll);
}

// Two machines that hear the same news a moment apart agree on where the tourist is.
static void peersAgree()
{
    World w(pineTrail(), 2300);
    const Vec way = w.route.at(2300).way;
    Horse h;
    h.id = 7, h.forward = way * -1, h.velocity = h.forward * 486, h.at = w.footing.at + way * 1300 - rightOf(way) * 140;
    w.horses = {h};
    Footing peer, late;
    std::vector<State> wire;
    double worst = 0, jump = 0;
    Vec last;
    for (int i = 0; i < 60 * 14; ++i)
    {
        w.step(1 / 60.);
        wire.push_back(w.manners.state);
        const State& heard = wire[size_t(std::max(0, i - 4))];
        peer.step(w.route, heard, w.now - 4 / 60., 1 / 60., w.horses);
        if (i > 0)
            jump = std::max(jump, length(peer.at - last));
        last = peer.at;
        if (i == 60 * 13)
            late.step(w.route, heard, w.now - 4 / 60., 1 / 60., w.horses);
        const double t = w.now - w.manners.state.since;
        if (w.manners.state.mode == Mode::Lesson && ((t > kLanded + .2 && t < kLanded + kPlanted) || t > kToppled + .2))
            worst = std::max(worst, length(peer.at - w.footing.at));
    }
    CHECK(w.hits == 1);
    std::printf("a peer 67 ms behind lands the tourist within %.2f cm and never moves them more than %.1f cm in a frame\n", worst, jump);
    CHECK(worst < 1);
    CHECK(jump < 24); // 14 m/s in the air
    CHECK(length(late.at - w.footing.at) < 700);
}

static std::vector<Joint> restPose()
{
    std::vector<Joint> joints;
    std::ifstream in("Tools/DateGrove/rest-pose.txt");
    for (Joint j; in >> j.name >> j.parent >> j.at.x >> j.at.y >> j.at.z;)
        joints.push_back(j);
    return joints;
}

// Places every joint as NaqeebAnim.cpp does for a standing horse.
static std::map<std::string, Vec> placed(const std::vector<Joint>& rest, const std::vector<BoneTurn>& turns)
{
    std::vector<Quat> net(rest.size());
    std::vector<Vec> at(rest.size());
    std::map<std::string, Vec> out;
    size_t next = 0;
    for (size_t i = 0; i < rest.size(); ++i)
    {
        const int up = rest[i].parent;
        net[i] = up < 0 ? Quat{} : net[size_t(up)];
        at[i] = up < 0 ? rest[i].at : at[size_t(up)] + net[size_t(up)].turn(rest[i].at - rest[size_t(up)].at);
        for (const BoneTurn& t : turns)
            if (t.joint == int(i))
            {
                at[i] = at[i] + t.shift;
                net[i] = t.turn * net[i];
                ++next;
            }
        out[rest[i].name] = at[i];
    }
    CHECK(next == turns.size()); // each turn names its own joint
    return out;
}

static void kicksLikeAHorse()
{
    const std::vector<Joint> rest = restPose();
    Kicker k;
    CHECK(rest.size() == 36);
    CHECK(k.setup(rest));
    CHECK(!Kicker().setup({}));
    CHECK(k.kick(0, 0).empty() && k.kick(-1, 0).empty() && k.kick(kBoastSeconds, 0).empty());
    const auto still = placed(rest, {});
    double fastest = 0, lowest = 1e9, slide = 0, highest = 0, stretch = 0;
    std::string who;
    for (double yaw : {-50., -20., 0., 35., 50.})
    {
        auto last = still;
        for (double t = 0; t < kBoastSeconds + .05; t += 1 / 80.)
        {
            const auto now = placed(rest, k.kick(t, yaw));
            for (const auto& [name, p] : now)
            {
                if (const double v = length(p - last.at(name)); v > fastest)
                    fastest = v, who = name;
                CHECK(std::isfinite(p.x + p.y + p.z));
            }
            for (const char* fore : {"Hoof_F_L", "Hoof_F_R"})
                slide = std::max(slide, length(now.at(fore) - still.at(fore)));
            for (const char* hind : {"Hoof_H_L", "Hoof_H_R"})
                lowest = std::min(lowest, now.at(hind).z), highest = std::max(highest, now.at(hind).z);
            stretch = std::max(stretch, std::abs(length(now.at("Gaskin_L") - now.at("Cannon_H_L")) - length(still.at("Gaskin_L") - still.at("Cannon_H_L"))));
            last = now;
        }
        CHECK(length(last.at("Hoof_H_L") - still.at("Hoof_H_L")) < 1e-6);
        // The hooves meet a tourist who stands where the server expects one.
        const auto hit = placed(rest, k.kick(kStrike, yaw));
        for (const char* hind : {"Hoof_H_L", "Hoof_H_R"})
        {
            const Vec h = hit.at(hind);
            const double out = h.x - 70, wide = h.y;
            CHECK(h.z > 80 && h.z < 125);
            CHECK(std::abs(std::atan2(wide - (h.y > 0 ? 0 : 0), out) * 57.29578 - yaw) < 16);
            CHECK(std::hypot(h.x, h.y) > 150);
        }
    }
    std::printf("hind hooves reach %.0f cm up, forehooves slide %.2f cm, fastest joint %s at %.1f cm a frame\n", highest, slide, who.c_str(), fastest);
    CHECK(slide < .01);
    CHECK(lowest > 4);
    CHECK(stretch < 1e-6);
    CHECK(fastest < 26);
    for (double t = 0; t < 6; t += .1)
        for (const auto& [name, p] : placed(rest, k.enjoy(1, t)))
            if (name.find("Hoof") != std::string::npos)
                CHECK(length(p - still.at(name)) < 1e-9);
    CHECK(k.enjoy(0, 1).empty());
}

// The figure at a moment, with the points of its body in its own frame.
static std::vector<Vec> points(const Body& b, bool everything = false)
{
    static const std::vector<Shape> shapes = [] {
        std::vector<Shape> all;
        for (int i = 0; i < kParts; ++i)
            all.push_back(shape(Part(i)));
        return all;
    }();
    std::vector<Vec> out;
    for (int i = 0; i < kParts; ++i)
        if (b[size_t(i)].shown && (everything || i <= ShinR))
            for (const Corner& c : shapes[size_t(i)])
                out.push_back(b[size_t(i)].at + b[size_t(i)].turn.turn(c.at * b[size_t(i)].size));
    return out;
}

static void figureHoldsTogether()
{
    const Route r = arena();
    State s;
    s.mode = Mode::Lesson, s.since = 10, s.from = {1000, 2700, 0}, s.to = {160, 2700, 0}, s.lessons = 1, s.horse = 1;
    double top = 0, fastest = 0, deepest = 0, lyingTop = 0;
    int worst = 0;
    double when = 0;
    Body last = figure({s, 10, 0, 0, {}});
    for (double t = 1 / 80.; t < kLessonSeconds; t += 1 / 80.)
    {
        const Vec ground = Footing::flight(s, t), before = Footing::flight(s, t - 1 / 80.);
        const Vec along = unit(s.to - s.from);
        const auto local = [&](Vec v) { return Vec{dot(v, along), dot(v, rightOf(along)), v.z}; };
        const Body b = figure({s, 10 + t, 0, 0, local(s.from - ground)});
        for (int i = 0; i <= Hat; ++i)
            if (i != Phone)
                if (const double v = length(b[size_t(i)].at + local(ground) - last[size_t(i)].at - local(before)); v > fastest)
                    fastest = v, worst = i, when = t;
        last = b;
        double high = -1e9, low = 1e9;
        for (Vec p : points(b))
        {
            CHECK(std::isfinite(p.x + p.y + p.z));
            high = std::max(high, p.z), low = std::min(low, p.z);
        }
        top = std::max(top, high);
        const bool buried = t > kLanded - .12 && t < kToppled;
        if (buried)
            deepest = std::min(deepest, low);
        else if (low < -9)
        {
            std::fprintf(stderr, "  t %.2f: %.1f cm below the ground\n", t, low);
            CHECK(low > -9);
        }
        if (t > kToppled + .2 && t < kToppled + kLie)
        {
            double h = -1e9;
            Body flatOut = b;
            flatOut[Hat].shown = false;
            for (Vec p : points(flatOut))
                h = std::max(h, p.z);
            lyingTop = std::max(lyingTop, h);
        }
    }
    std::printf("the flight tops out at %.0f cm, the head goes %.0f cm into the ground, fastest part %d at %.1f cm a frame (t %.2f)\n", top, -deepest,
                worst, fastest, when);
    CHECK(top > 480 && top < 640);
    CHECK(deepest < -15 && deepest > -45);
    CHECK(lyingTop < 45);
    CHECK(fastest < 30);

    // Head first into the ground, then flat on the back with the face up.
    for (double t : {kLanded - .03, kLanded + .03, kLanded + 1})
    {
        const Body b = figure({s, 10 + t, 0, 0, {}});
        CHECK(b[Head].at.z < b[Torso].at.z - 40);
        CHECK(b[ShinL].at.z > b[Torso].at.z && b[ShinR].at.z > b[Torso].at.z);
        CHECK(b[DizzyEyes].shown == (t > kLanded) && b[Eyes].shown != b[DizzyEyes].shown);
    }
    CHECK(figure({s, 10 + kToppled + .5, 0, 0, {}})[Head].turn.turn({1, 0, 0}).z > .9);

    // The lesson ends in the pose that the stroll begins with.
    State after;
    after.mode = Mode::Stroll, after.since = 10 + kLessonSeconds, after.respect = 2, after.lessons = 1;
    const Body end = figure({s, 10 + kLessonSeconds - 1e-6, 0, 0, {}}), start = figure({after, 10 + kLessonSeconds, 0, 0, {}});
    for (int i = 0; i <= ShinR; ++i)
        CHECK(length(end[size_t(i)].at - start[size_t(i)].at) < 9);
    CHECK(!start[Phone].shown); // manners put the phone away
    after.respect = 0;
    CHECK(figure({after, 20, 0, 0, {}})[Phone].shown);
}

static void walksOnTheGround()
{
    State s;
    double slide = 0, low = 1e9, high = 0;
    Vec last;
    int standing = -1;
    for (double d = 0; d < 600; d += kStrollSpeed / 80)
    {
        const Body b = figure({s, d / kStrollSpeed, d, 1, {}});
        Vec foot[2];
        for (int i : {0, 1})
        {
            const Placed& shin = b[i ? ShinR : ShinL];
            foot[i] = shin.at + shin.turn.turn({4, 0, -kShin}) + Vec{d, 0, 0};
            low = std::min(low, foot[i].z);
        }
        const int down = foot[0].z < foot[1].z ? 0 : 1;
        if (down == standing)
            slide = std::max(slide, std::abs(foot[down].x - last.x));
        standing = down, last = foot[down];
        high = std::max(high, b[Head].at.z);
    }
    std::printf("a planted foot slides at most %.2f cm a frame while the body moves %.2f\n", slide, kStrollSpeed / 80);
    CHECK(slide < .75);
    CHECK(low > -1);
    CHECK(high > 125 && high < 145);
    // Both hands reach where they should: the phone near the face, and a hand on the horse.
    const Body b = figure({s, 5, 0, 0, {}});
    CHECK(length(b[Phone].at - (b[Head].at + Vec{0, 0, 12})) < 62 && b[Phone].at.x > 18);
    s.mode = Mode::Pet, s.since = 0;
    double least = 1e9, most = 0;
    for (double t = .6; t < 2.5; t += .05)
    {
        const Body p = figure({s, t, 0, 0, {}});
        const Vec hand = p[ForearmR].at + p[ForearmR].turn.turn({0, 0, -kForearm});
        least = std::min(least, hand.x), most = std::max(most, hand.x);
        CHECK(hand.z > 110 && hand.z < 160);
        CHECK(p[Hearts].shown);
        // Clear of the 28 cm caption below, and facing along the horse rather than across it.
        CHECK(p[Hearts].at.z - 10 > captionHeight(p) + 28);
        CHECK(std::abs(p[Hearts].turn.turn({0, 1, 0}).x) > .85);
    }
    std::printf("the petting hand reaches %.0f-%.0f cm, and the horse's side is about 42 cm away\n", least, most);
    CHECK(least > 30 && most < 62);
}

static void shapesAreSound()
{
    size_t body = 0, all = 0;
    for (int i = 0; i < kParts; ++i)
    {
        const Shape s = shape(Part(i));
        CHECK(!s.empty() && s.size() % 3 == 0);
        for (size_t c = 0; c < s.size(); c += 3)
        {
            const Vec n = cross(s[c + 2].at - s[c].at, s[c + 1].at - s[c].at);
            CHECK(length(n) > 1e-6);
            CHECK(dot(unit(n), s[c].normal) > .999);
        }
        all += s.size() / 3;
        if (i <= Eyes)
            body += s.size() / 3;
    }
    std::printf("%zu triangles for the tourist, %zu with every effect\n", body, all);
    CHECK(body < 1100 && all < 1900);
}

static void speaksUp()
{
    State s;
    CHECK(!touristSays(s, 5, false));
    CHECK(!touristSays({Mode::Lesson, 5, 0, 1, {}, {}, 0, 1, 7}, 4.9, true)); // the news can beat the clock
    CHECK(std::strstr(touristSays(s, 5, true), "texting"));
    CHECK(!horseSays(s, 7, 5, -1) && !horseSays(s, 7, 5, .1));
    CHECK(std::strstr(horseSays(s, 7, 5, .5), "SHOW RESPECT, STUPID HUMAN!"));
    CHECK(std::strstr(horseSays(s, 7, 5, 1.2), "Missed"));
    s.mode = Mode::Lesson, s.since = 4, s.horse = 7, s.lessons = 1;
    CHECK(std::strstr(horseSays(s, 7, 5, 1.36), "SHOW RESPECT, STUPID HUMAN!"));
    CHECK(std::strstr(horseSays(s, 8, 5, 1.36), "Missed")); // someone else's kick
    CHECK(!horseSays(s, 7, 8, 4.3));
    CHECK(std::strstr(touristSays(s, 4.6, false), "AAAA"));
    CHECK(std::strstr(touristSays(s, 4 + kLanded + .5, false), "Mmmf"));
    CHECK(std::strstr(touristSays(s, 4 + kRisen + .5, false), "Sorry"));
    for (int i = 0; i < 9; ++i)
        for (Mode m : {Mode::Stroll, Mode::Greet, Mode::Pet, Mode::Lesson})
        {
            s.lessons = i + 1, s.mode = m, s.since = 0;
            CHECK(touristSays(s, m == Mode::Lesson ? kRisen : 1, true) || (m == Mode::Stroll && s.respect));
        }
}

int main()
{
    walksTheRoute();
    kicksWhenIgnored();
    kicksOnTheTrail();
    sparesTheRest();
    standingHorsesCount();
    learnsAndForgets();
    petsAHorseThatStops();
    patsTheKicker();
    twoHorses();
    peersAgree();
    kicksLikeAHorse();
    figureHoldsTogether();
    walksOnTheGround();
    shapesAreSound();
    speaksUp();
    if (failures)
        return std::fprintf(stderr, "%d checks failed\n", failures), 1;
    std::puts("all passerby checks passed");
}
