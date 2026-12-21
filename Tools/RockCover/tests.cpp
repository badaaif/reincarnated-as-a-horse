// Offline checks for the rock cover planner. Run with Tools/RockCover/build.sh.
#include "Features/RockCover/RockCover.h"
#include <cstdio>
#include <map>

using namespace rocks;

static int failures = 0;
#define CHECK(cond)                                                                       \
    do                                                                                    \
        if (!(cond))                                                                      \
        {                                                                                 \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                                   \
        }                                                                                 \
    while (0)

static bool sameBodies(const PatchStones& a, const PatchStones& b)
{
    if (a.stones.size() != b.stones.size())
        return false;
    for (size_t i = 0; i < a.stones.size(); ++i)
        if (!a.stones[i].sameBody(b.stones[i]))
            return false;
    return true;
}

static std::map<uint64_t, Stone> all(const genfield::Field& f, const Preset& p, std::initializer_list<genfield::PatchId> order)
{
    std::map<uint64_t, Stone> out;
    for (const genfield::PatchId& patch : order)
    {
        const PatchStones s = plan(f, p, patch);
        CHECK(s.ok());
        for (const Stone& t : s.stones)
        {
            CHECK(out.emplace(t.id, t).second); // Exactly one owner.
            CHECK(genfield::patchAt(f, t.x, t.y) == patch);
        }
    }
    return out;
}

static void orderAndRevisit()
{
    for (uint64_t seed : {73ull, 74ull, 9ull})
    {
        genfield::Field f;
        f.seed = seed;
        const auto forward = all(f, bank(), {{0, 0}, {1, 0}, {-1, 0}, {0, -1}});
        const auto backward = all(f, bank(), {{0, -1}, {-1, 0}, {1, 0}, {0, 0}});
        CHECK(forward.size() == backward.size());
        for (const auto& [id, s] : forward)
            CHECK(backward.count(id) && backward.at(id).sameBody(s) && backward.at(id).mineral == s.mineral);
        // Revisiting gives the same answer; another layer existing changes nothing.
        const PatchStones first = plan(f, bank(), {1, 0});
        (void)genfield::candidates(f, genfield::Layer{genfield::layerId("MeadowGrass"), 24}, {1, 0});
        CHECK(sameBodies(first, plan(f, bank(), {1, 0})));
    }
}

static void clustersCrossTheJoin()
{
    // Some cluster has stones on both sides of the join, and its stones are still owned once.
    const genfield::Field f;
    const PatchStones a = plan(f, bank(), {0, 0}), b = plan(f, bank(), {1, 0});
    std::map<uint64_t, int> sides;
    for (const Stone& s : a.stones) sides[s.cluster] |= 1;
    for (const Stone& s : b.stones) sides[s.cluster] |= 2;
    int crossing = 0;
    for (auto& [c, mask] : sides)
        crossing += mask == 3;
    CHECK(crossing > 0);
}

static void solidsKeepClear()
{
    const genfield::Field f;
    Preset p = bank();
    p.protect.push_back({f.layout.originX + 1700, f.layout.originY + 800, 150});
    int solids = 0;
    for (uint64_t seed = 0; seed < 60; ++seed)
    {
        genfield::Field g = f;
        g.seed = seed;
        std::vector<Stone> big;
        for (int px = 0; px < 2; ++px)
            for (const Stone& s : plan(g, p, {px, 0}).stones)
            {
                if (s.collision != Collision::Solid)
                {
                    CHECK(genfield::sample(g, s.x, s.y).exclusion == 0);
                    continue;
                }
                ++solids;
                // The whole footprint, not just the centre, keeps clear of track, keep-out and starts.
                for (const auto& [x, y] : detail::outline(s, p.clearance - 1))
                {
                    const genfield::Sample q = genfield::sample(g, x, y);
                    CHECK(q.path <= 0.02 && q.exclusion == 0);
                    CHECK(std::hypot(x - p.protect[0].x, y - p.protect[0].y) >= p.protect[0].radius);
                }
                for (const Stone& o : big)
                    CHECK(!detail::overlaps(s, o));
                big.push_back(s);
                // The base never floats: every footprint point is at or above the base.
                for (const auto& [x, y] : detail::outline(s, 0))
                    CHECK(genfield::surfaceHeight(g, x, y) >= s.z - 1e-6);
            }
    }
    CHECK(solids > 100);
    // A boulder whose centre is off the track but whose edge reaches it is refused.
    const double u = 600, v = genfield::detail::pathCentre(f.layout, u) + f.layout.pathHalfWidth + f.layout.pathFeather + 30;
    Stone probe;
    probe.shape = Boulder;
    probe.collision = Collision::Solid;
    probe.x = f.layout.originX + u, probe.y = f.layout.originY + v;
    probe.footprint = {false, 70, 0, 0, 0, 90};
    CHECK(genfield::sample(f, probe.x, probe.y).path == 0); // Centre is clear...
    bool touches = false;
    for (const auto& [x, y] : detail::outline(probe, p.clearance))
        touches |= genfield::sample(f, x, y).path > 0.02;
    CHECK(touches); // ...but the footprint is not, so plan() would reject it.
    genfield::Candidate c;
    c.id = 1, c.x = probe.x, c.y = probe.y, c.at = genfield::sample(f, probe.x, probe.y);
    for (uint64_t id = 1; id < 400; ++id)
    {
        c.id = id;
        const detail::Anchor a = detail::anchor(f, p, c);
        CHECK(!a.large || a.large->shape == Slab || a.large->footprint.radius + p.clearance < 30 + f.layout.pathFeather);
    }
}

static void visualsDoNotMoveBodies()
{
    const genfield::Field f;
    Preset mossy = bank(), granite = bank();
    mossy.mossWetness = 0.1;
    granite.mineralSize = 1e7;
    for (int px = 0; px < 2; ++px)
    {
        const PatchStones a = plan(f, bank(), {px, 0}), b = plan(f, mossy, {px, 0}), c = plan(f, granite, {px, 0});
        CHECK(sameBodies(a, b) && sameBodies(a, c));
        size_t moss = 0;
        for (const Stone& s : b.stones) moss += s.mossy;
        CHECK(moss > 0);
    }
}

static void fixtureHasEveryShape()
{
    const genfield::Field f;
    size_t counts[ShapeCount] = {};
    size_t onHill[ShapeCount] = {};
    double triangles = 0;
    const double faces[ShapeCount] = {14, 19, 20, 38, 20}; // Mean triangles per mesh in rocks.py.
    for (int px = 0; px < 2; ++px)
        for (const Stone& s : plan(f, bank(), {px, 0}).stones)
        {
            ++counts[s.shape];
            triangles += faces[s.shape];
            const double r = std::hypot(s.x - f.layout.originX - f.layout.hillX, s.y - f.layout.originY - f.layout.hillY);
            onHill[s.shape] += r < f.layout.hillRadius;
        }
    std::printf("seed 73 bank: pebbles %zu, cobbles %zu, slabs %zu, boulders %zu, ledges %zu (on the hill %zu %zu %zu %zu %zu), ~%.0f triangles\n",
                counts[0], counts[1], counts[2], counts[3], counts[4], onHill[0], onHill[1], onHill[2], onHill[3], onHill[4], triangles);
    for (int k = 0; k < ShapeCount; ++k)
        CHECK(counts[k] > 0);
    CHECK(onHill[Ledge] > 0);
    const auto target = probeBoulder(f, bank());
    CHECK(target.has_value());
    if (target)
        std::printf("probe boulder %016llx at field %.0f, %.0f radius %.0f\n", (unsigned long long)target->id, target->x - f.layout.originX,
                    target->y - f.layout.originY, target->footprint.radius);
    // Seed sweep.
    size_t total = 0, ledges = 0, boulders = 0, withTarget = 0;
    for (uint64_t seed = 0; seed < 200; ++seed)
    {
        genfield::Field g;
        g.seed = seed;
        for (int px = 0; px < 2; ++px)
        {
            const PatchStones s = plan(g, bank(), {px, 0});
            total += s.stones.size(), ledges += s.count(Ledge), boulders += s.count(Boulder);
        }
        withTarget += probeBoulder(g, bank()).has_value();
    }
    std::printf("seed sweep: 200 seeds, %.1f stones, %.2f boulders, %.2f ledges per fixture; probe boulder in %zu\n", double(total) / 200,
                double(boulders) / 200, double(ledges) / 200, withTarget);
    CHECK(withTarget > 150);
    Preset bad = bank();
    bad.anchorSpacing = 10;
    CHECK(!plan(f, bad, {0, 0}).ok() && plan(f, bad, {0, 0}).stones.empty());
    CHECK(plan(f, meadow(), {0, 0}).stones.size() < plan(f, bank(), {0, 0}).stones.size());
}

int main()
{
    orderAndRevisit();
    clustersCrossTheJoin();
    solidsKeepClear();
    visualsDoNotMoveBodies();
    fixtureHasEveryShape();
    if (failures)
        return std::fprintf(stderr, "%d checks failed\n", failures), 1;
    std::puts("rock cover tests passed");
    return 0;
}
