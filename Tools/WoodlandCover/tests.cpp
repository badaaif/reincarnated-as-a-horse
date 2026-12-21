// Offline checks for the woodland planner. Run with Tools/WoodlandCover/build.sh.
#include "Features/WoodlandCover/WoodlandCover.h"
#include <cstdio>
#include <set>

using namespace woods;

static int failures = 0;
#define CHECK(cond)                                                                       \
    do                                                                                    \
        if (!(cond))                                                                      \
        {                                                                                 \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                                   \
        }                                                                                 \
    while (0)

// The woodland fixture is two patches deep, so a grove fits beside the path: -FieldPatches=2x2.
static genfield::Field woodsField(uint64_t seed = 73)
{
    genfield::Field f;
    f.seed = seed;
    f.layout.patchesY = 2;
    return f;
}

static std::vector<Item> fixture(const genfield::Field& f, const Preset& p, bool reverse = false)
{
    std::vector<Item> all;
    const int n = f.layout.patchesX * f.layout.patchesY;
    for (int k = 0; k < n; ++k)
    {
        const int index = reverse ? n - 1 - k : k;
        const PatchWoods w = plan(f, p, {index % f.layout.patchesX, index / f.layout.patchesX});
        CHECK(w.ok());
        all.insert(all.end(), w.items.begin(), w.items.end());
    }
    return all;
}

static std::vector<Item> sortedById(std::vector<Item> v)
{
    std::sort(v.begin(), v.end(), [](const Item& a, const Item& b) { return a.id < b.id; });
    return v;
}

static void orderAndRevisit()
{
    const genfield::Field f = woodsField();
    for (const Preset& p : {showcase(), openPair(), grove()})
    {
        const auto forward = fixture(f, p), backward = fixture(f, p, true), again = fixture(f, p);
        CHECK(sortedById(forward) == sortedById(backward) && forward == again);
        std::set<uint64_t> ids;
        for (const Item& i : forward)
        {
            CHECK(ids.insert(i.id).second);
            CHECK(std::abs(i.z - genfield::surfaceHeight(f, i.x, i.y)) < 1e-3);
        }
    }
}

static void spacingAcrossTheJoin()
{
    // Over many seeds, no two trunks closer than the spacing, including pairs across the join.
    int pairsAcross = 0;
    for (uint64_t seed = 0; seed < 60; ++seed)
    {
        const genfield::Field f = woodsField(seed);
        const Preset p = grove();
        const auto all = fixture(f, p);
        for (size_t a = 0; a < all.size(); ++a)
            for (size_t b = a + 1; b < all.size(); ++b)
            {
                // Young firs grow as saplings beside their elders, so only grown trees are spaced.
                if (all[a].kind >= kTreeKinds || all[b].kind >= kTreeKinds || all[a].kind == YoungFir || all[b].kind == YoungFir)
                    continue;
                const double d = std::hypot(all[a].x - all[b].x, all[a].y - all[b].y);
                CHECK(d >= p.minSpacing - 1e-3);
                pairsAcross += d < p.minSpacing * 1.5 && (all[a].x < f.layout.originX + 1000) != (all[b].x < f.layout.originX + 1000);
            }
    }
    std::printf("close tree pairs across the join over 60 seeds: %d\n", pairsAcross);
    CHECK(pairsAcross > 10); // The join is actually populated, not a gap.
}

static void lookDoesNotMoveWood()
{
    const genfield::Field f = woodsField();
    Preset autumn = showcase(), snow = showcase();
    autumn.tint = Tint::Autumn;
    autumn.crownDetailDistance = 1500;
    snow.tint = Tint::Snow;
    snow.crownDetailDistance = 9000;
    const auto base = fixture(f, showcase());
    CHECK(base == fixture(f, autumn) && base == fixture(f, snow));
}

static void routesStayClear()
{
    const genfield::Field f = woodsField();
    const genfield::Layout& l = f.layout;
    for (uint64_t seed = 0; seed < 60; ++seed)
    {
        const genfield::Field g = woodsField(seed);
        for (const Item& i : fixture(g, grove()))
        {
            const genfield::Sample s = genfield::sample(g, i.x, i.y);
            CHECK(s.exclusion == 0);
            if (i.kind == FallenLog)
            {
                const double r = i.yaw * 3.14159265358979 / 180, half = i.footprint.halfLength;
                for (int k = -8; k <= 8; ++k)
                {
                    const double x = i.x + std::cos(r) * half * k / 8, y = i.y + std::sin(r) * half * k / 8;
                    const genfield::Sample at = genfield::sample(g, x, y);
                    CHECK(at.path == 0 && at.exclusion == 0);
                    for (const Circle& c : grove().protect)
                        CHECK(std::hypot(x - l.originX - c.u, y - l.originY - c.v) > c.radius);
                }
            }
            if (i.footprint.solid != Solid::None)
                CHECK(s.path == 0);
        }
    }
}

static void showcaseHasEveryKind()
{
    const genfield::Field f = woodsField();
    size_t counts[KindCount] = {};
    double canopy = 0;
    size_t solids = 0;
    for (int index = 0; index < 4; ++index)
    {
        const PatchWoods w = plan(f, showcase(), {index % 2, index / 2});
        for (const Item& i : w.items)
            ++counts[i.kind], solids += i.footprint.solid != Solid::None;
        canopy += w.canopy / 4;
        std::printf("patch %d,%d canopy %.0f%%\n", index % 2, index / 2, 100 * w.canopy);
    }
    const char* names[] = {"young fir", "mature fir", "old fir", "leaning fir", "round broadleaf", "tall broadleaf", "shrub", "reeds", "stump", "log"};
    for (int k = 0; k < KindCount; ++k)
    {
        std::printf("%s %zu%s", names[k], counts[k], k + 1 < KindCount ? ", " : "\n");
        CHECK(counts[k] > 0);
    }
    std::printf("solid footprints %zu, mean canopy %.0f%%\n", solids, 100 * canopy);
    CHECK(counts[OldFir] == 2);
    // The open pair stands either side of the path with room for two horses between.
    const auto items = fixture(f, showcase());
    std::vector<Item> firs;
    for (const Item& i : items)
        if (i.kind == OldFir)
            firs.push_back(i);
    CHECK(firs.size() == 2 && std::hypot(firs[0].x - firs[1].x, firs[0].y - firs[1].y) > 600);
}

static void gapAlongThePath()
{
    // Walk the path centre line: no crown overhangs it below head height, so riders see ahead.
    for (uint64_t seed = 0; seed < 60; ++seed)
    {
        const genfield::Field f = woodsField(seed);
        const auto items = fixture(f, grove());
        for (double u = 0; u <= 2000; u += 25)
        {
            const double x = f.layout.originX + u, y = f.layout.originY + genfield::detail::pathCentre(f.layout, u);
            for (const Item& i : items)
            {
                const double d = std::hypot(i.x - x, i.y - y);
                CHECK(d > f.layout.pathHalfWidth + i.footprint.radius);
                if (i.kind < kTreeKinds && i.kind != OldFir)
                    CHECK(d > i.crownRadius * 0.9 || shape(i.kind).crownBase * i.scale > 250);
            }
        }
    }
}

static size_t scatteredTrees(const genfield::Field& f, const Preset& p)
{
    size_t n = 0;
    for (const Item& i : fixture(f, p))
        n += i.kind < kTreeKinds && i.kind != OldFir && i.footprint.solid != Solid::None;
    return n;
}

static void presetsControlDensity()
{
    // A candidate yields only to trees that stand, so a denser preset grows a denser stand.
    size_t open = 0, show = 0, dense = 0;
    for (uint64_t seed = 0; seed < 12; ++seed)
    {
        const genfield::Field f = woodsField(seed);
        const size_t o = scatteredTrees(f, openPair()), g = scatteredTrees(f, grove());
        CHECK(g >= o); // A tiny suitable area can saturate both.
        open += o, dense += g, show += scatteredTrees(f, showcase());
    }
    std::printf("scattered trees over 12 seeds: open pair %zu, showcase %zu, grove %zu\n", open, show, dense);
    CHECK(dense > 2 * open);
}

static void invalidPreset()
{
    Preset bad = showcase();
    bad.treeCell = 10;
    const PatchWoods w = plan(genfield::Field{}, bad, {0, 0});
    CHECK(!w.ok() && w.items.empty());
    genfield::Field broken;
    broken.layout.cell = 0;
    CHECK(!plan(broken, showcase(), {0, 0}).ok());
}

int main()
{
    orderAndRevisit();
    spacingAcrossTheJoin();
    lookDoesNotMoveWood();
    routesStayClear();
    showcaseHasEveryKind();
    gapAlongThePath();
    presetsControlDensity();
    invalidPreset();
    if (failures)
        return std::fprintf(stderr, "%d checks failed\n", failures), 1;
    std::puts("woodland cover tests passed");
    return 0;
}
