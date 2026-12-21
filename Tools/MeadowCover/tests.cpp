// Offline checks for the meadow cover planner. Run with Tools/MeadowCover/build.sh.
#include "Features/MeadowCover/MeadowCover.h"
#include <cstdio>
#include <map>
#include <set>

using namespace meadow;

static int failures = 0;
#define CHECK(cond)                                                                       \
    do                                                                                    \
        if (!(cond))                                                                      \
        {                                                                                 \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                                   \
        }                                                                                 \
    while (0)

static bool same(const PatchCover& a, const PatchCover& b)
{
    for (int k = 0; k < ClumpCount; ++k)
        if (a.clumps[k] != b.clumps[k])
            return false;
    return true;
}

static void reverseOrderMatches()
{
    const genfield::Field f;
    for (const Preset& p : {lush(), dry()})
    {
        const PatchCover a1 = plan(f, p, {0, 0}), b1 = plan(f, p, {1, 0});
        const PatchCover b2 = plan(f, p, {1, 0}), a2 = plan(f, p, {0, 0});
        CHECK(a1.ok() && b1.ok() && same(a1, a2) && same(b1, b2));
        std::set<uint64_t> ids;
        for (const PatchCover* c : {&a1, &b1})
            for (const auto& batch : c->clumps)
                for (const Instance& i : batch)
                {
                    CHECK(ids.insert(i.id ^ (uint64_t(&batch - c->clumps) >= kGrassClumps)).second);
                    CHECK(genfield::patchAt(f, i.x, i.y) == c->patch);
                }
    }
}

static void flowersDoNotMoveGrass()
{
    const genfield::Field f;
    Preset with = lush(), without = lush(), sparse = lush();
    without.flowers = false;
    sparse.flowerDensity = 0.1;
    sparse.driftSize = 400;
    for (int px = 0; px < 2; ++px)
    {
        const PatchCover a = plan(f, with, {px, 0}), b = plan(f, without, {px, 0}), c = plan(f, sparse, {px, 0});
        for (int k = 0; k < kGrassClumps; ++k)
            CHECK(a.clumps[k] == b.clumps[k] && a.clumps[k] == c.clumps[k]);
        CHECK(b.clumps[WhiteFlowers].empty() && b.clumps[YellowFlowers].empty());
        CHECK(a.clumps[WhiteFlowers].size() + a.clumps[YellowFlowers].size() > 20);
    }
}

static void respectsExclusionAndTrack()
{
    const genfield::Field f;
    const genfield::Layout& l = f.layout;
    for (const Preset& p : {lush(), dry()})
        for (int px = 0; px < 2; ++px)
        {
            const PatchCover c = plan(f, p, {px, 0});
            for (int k = 0; k < ClumpCount; ++k)
                for (const Instance& i : c.clumps[k])
                {
                    const genfield::Sample s = genfield::sample(f, i.x, i.y);
                    CHECK(std::hypot(i.x - l.originX - l.keepOutX, i.y - l.originY - l.keepOutY) >= l.keepOutRadius - 1e-3);
                    CHECK(s.exclusion == 0);
                    CHECK(s.path <= (k < kGrassClumps ? 0.55 : 0.3) + 1e-9);
                    CHECK(std::abs(i.z - genfield::surfaceHeight(f, i.x, i.y)) < 1e-3);
                }
        }
}

static void noSeamAtTheJoin()
{
    // Grass density in 60 cm strips beside the join matches the patch interiors, over many seeds.
    double seam = 0, interior = 0;
    for (uint64_t seed = 0; seed < 40; ++seed)
    {
        genfield::Field f;
        f.seed = seed;
        f.preset = genfield::Preset::Flat; // No hill, so density depends on noise alone.
        for (int px = 0; px < 2; ++px)
        {
            const PatchCover c = plan(f, lush(), {px, 0});
            for (int k = 0; k < kGrassClumps; ++k)
                for (const Instance& i : c.clumps[k])
                {
                    const double u = i.x - f.layout.originX, v = i.y - f.layout.originY;
                    if (v < 800 || v > 940)
                        continue; // Away from the path, keep-out and outer edge.
                    if (std::abs(u - 1000) < 60)
                        seam += 1;
                    else if (std::abs(u - 500) < 60 || std::abs(u - 1500) < 60)
                        interior += 0.5;
                }
        }
    }
    std::printf("join strip %.0f instances, interior strip %.0f (40 seeds)\n", seam, interior);
    CHECK(std::abs(seam / interior - 1) < 0.15);
    // Candidates never stack: jitter keeps every pair of grass instances apart.
    const genfield::Field f;
    std::vector<Instance> all;
    for (int px = 0; px < 2; ++px)
        for (int k = 0; k < kGrassClumps; ++k)
            for (const Instance& i : plan(f, lush(), {px, 0}).clumps[k])
                all.push_back(i);
    std::map<std::pair<int, int>, std::vector<Instance>> grid;
    for (const Instance& i : all)
        grid[{int(std::floor(i.x / 50)), int(std::floor(i.y / 50))}].push_back(i);
    double closest = 1e9;
    for (const Instance& i : all)
        for (int dx = -1; dx <= 1; ++dx)
            for (int dy = -1; dy <= 1; ++dy)
                for (const Instance& j : grid[{int(std::floor(i.x / 50)) + dx, int(std::floor(i.y / 50)) + dy}])
                    if (j.id != i.id)
                        closest = std::min(closest, double(std::hypot(i.x - j.x, i.y - j.y)));
    CHECK(closest >= 0.2 * lush().grassSpacing - 1e-3);
}

static void presetsDiffer()
{
    const genfield::Field f;
    size_t counts[2][ClumpCount] = {};
    size_t totals[2] = {};
    int n = 0;
    for (const Preset& p : {lush(), dry()})
    {
        for (int px = 0; px < 2; ++px)
        {
            const PatchCover c = plan(f, p, {px, 0});
            for (int k = 0; k < ClumpCount; ++k)
                counts[n][k] += c.clumps[k].size();
            totals[n] += c.count();
        }
        std::printf("%s: %zu instances (fine %zu, arched %zu, broad %zu, seed %zu, white %zu, yellow %zu)\n", p.name, totals[n],
                    counts[n][0], counts[n][1], counts[n][2], counts[n][3], counts[n][4], counts[n][5]);
        ++n;
    }
    CHECK(totals[1] < totals[0] / 2);
    CHECK(double(counts[1][SeedGrass]) / double(totals[1]) > 2.0 * double(counts[0][SeedGrass]) / double(totals[0]));
    CHECK(counts[0][WhiteFlowers] > 0 && counts[0][YellowFlowers] > 0);
    genfield::Field other;
    other.seed = 74;
    CHECK(!same(plan(f, lush(), {0, 0}), plan(other, lush(), {0, 0})));
    Preset broken = lush();
    broken.grassSpacing = 2;
    CHECK(!plan(f, broken, {0, 0}).ok() && plan(f, broken, {0, 0}).count() == 0);
}

int main()
{
    reverseOrderMatches();
    flowersDoNotMoveGrass();
    respectsExclusionAndTrack();
    noSeamAtTheJoin();
    presetsDiffer();
    if (failures)
        return std::fprintf(stderr, "%d checks failed\n", failures), 1;
    std::puts("meadow cover tests passed");
    return 0;
}
