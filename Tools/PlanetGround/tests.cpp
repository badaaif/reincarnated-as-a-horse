// Offline checks for planet ground. Run with Tools/PlanetGround/build.sh.
#include "Features/PlanetGround/PlanetGround.h"
#include "Features/BiomeRecipes/BiomeRecipes.h"
#include <cstdio>
#include <map>
#include <set>

using namespace planetground;

static int failures = 0;
#define CHECK(cond)                                                                       \
    do                                                                                    \
        if (!(cond))                                                                      \
        {                                                                                 \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                                   \
        }                                                                                 \
    while (0)

static const genfield::Layer kMarkers{genfield::layerId("Markers"), 70};

// Every layer of a biome plan over the whole field, plus its solids by id.
struct Biome
{
    size_t counts[biome::LayerCount] = {};
    std::map<uint64_t, biome::Solid> solids;
    std::vector<biome::Batch> batches;
    std::string error;
};

static Biome planBiome(const genfield::Field& f, const biome::Recipe& recipe, bool reversed = false)
{
    Biome out;
    std::vector<biome::PatchPlan> plans;
    if (reversed)
        for (int py = f.layout.patchesY - 1; py >= 0; --py)
            for (int px = f.layout.patchesX - 1; px >= 0; --px)
                plans.push_back(biome::plan(f, recipe, {px, py}));
    else
        plans = biome::planArea(f, recipe, {0, 0}, {f.layout.patchesX - 1, f.layout.patchesY - 1});
    for (const auto& p : plans)
    {
        if (!p.ok())
            return out.error = p.error, out;
        for (int l = 0; l < biome::LayerCount; ++l)
            out.counts[l] += p.count(biome::Layer(l));
        for (const auto& solid : p.solids)
            out.solids.emplace(solid.id, solid);
        for (const auto& batch : p.batches)
        {
            auto it = std::find_if(out.batches.begin(), out.batches.end(), [&](const biome::Batch& have) { return have.name == batch.name; });
            if (it == out.batches.end())
                out.batches.push_back(batch);
            else
                it->items.insert(it->items.end(), batch.items.begin(), batch.items.end());
        }
    }
    // One batch per name with items by id, so patch order cannot change the comparison.
    std::sort(out.batches.begin(), out.batches.end(), [](const biome::Batch& x, const biome::Batch& y) { return x.name < y.name; });
    for (auto& batch : out.batches)
        std::sort(batch.items.begin(), batch.items.end(), [](const biome::Placed& x, const biome::Placed& y) { return x.id < y.id; });
    return out;
}

static void printCounts(const char* label, const Biome& b)
{
    std::printf("  %-22s", label);
    for (int l = 0; l < biome::LayerCount; ++l)
        std::printf(" %s %zu", biome::layerName(biome::Layer(l)), b.counts[l]);
    std::printf("\n");
}

// Planet heights with fixed soil and wetness: isolates what the planet's weights do.
struct FixedWeights final : genfield::Ground
{
    std::shared_ptr<const genfield::Ground> inner;
    double soil = 0.6, wetness = 0.6;
    double height(double x, double y) const override { return inner->height(x, y); }
    void weights(double x, double y, genfield::Sample& out) const override
    {
        inner->weights(x, y, out);
        out.soil = soil, out.wetness = wetness;
    }
};

static genfield::Field withWeights(const genfield::Field& f, double soil, double wetness)
{
    auto g = std::make_shared<FixedWeights>();
    g->inner = f.ground, g->soil = soil, g->wetness = wetness;
    genfield::Field out = f;
    out.ground = g;
    return out;
}

static std::map<uint64_t, genfield::Candidate> markers(const genfield::Field& f)
{
    std::map<uint64_t, genfield::Candidate> out;
    for (int py = 0; py < f.layout.patchesY; ++py)
        for (int px = 0; px < f.layout.patchesX; ++px)
            for (const auto& c : genfield::candidates(f, kMarkers, {px, py}).items)
                out.emplace(c.id, c);
    return out;
}

int main()
{
    const Snapshot snap = simulate(73, 4, 240);
    const double hBefore = snap.world->cells[100].h;
    const Anchor home = temperate(snap);
    const Placed placed = place(snap, home);
    CHECK(placed.ok());
    const genfield::Field& f = placed.field;
    const auto* ground = static_cast<const Ground*>(f.ground.get());
    const Readout r = ground->readout(f.layout.originX + 1000, f.layout.originY + 500);
    std::printf("temperate anchor: face %d u %.5f v %.5f, cell %d, %.0f m, %.1f C, mean rain %.2f, soil %.2f\n", home.face, home.u, home.v, r.cell,
                r.elevation, r.temperature, r.meanRain, r.soil);
    CHECK(r.temperature > 6 && r.temperature < 18 && r.elevation > 20);

    // A shared patch edge: one region against its halves in both orders.
    const genfield::Surface whole = genfield::build(f, genfield::fixtureRegion(f));
    const genfield::Surface right = genfield::build(f, genfield::patchRegion(f, 1, 0)), left = genfield::build(f, genfield::patchRegion(f, 0, 0));
    CHECK(whole.ok() && left.ok() && right.ok());
    int differing = 0;
    for (int64_t j = 0; j <= 20; ++j)
        for (int64_t i = 0; i <= 40; ++i)
            differing += whole.corner(i, j) != (i <= 20 ? left.corner(i, j) : right.corner(i, j));
    CHECK(differing == 0);
    double lo = 1e18, hi = -1e18, steep = 1;
    for (double h : whole.heights)
        lo = std::min(lo, h), hi = std::max(hi, h);
    for (const auto& v : whole.vertices)
        steep = std::min(steep, double(v.nz));
    std::printf("patches: relief %.1f cm over 20 m, steepest facet %.1f deg\n", hi - lo, std::acos(steep) * 180 / 3.14159265358979);
    CHECK(hi - lo > 5 && hi - lo < 200 && steep > 0.85);

    // Two resolutions share their common points exactly.
    genfield::Field fine = f;
    fine.layout.cell = 25;
    const genfield::Surface dense = genfield::build(fine, genfield::fixtureRegion(fine));
    differing = 0;
    for (int64_t j = 0; j <= 20; ++j)
        for (int64_t i = 0; i <= 40; ++i)
            differing += dense.corner(2 * i, 2 * j) != whole.corner(i, j);
    CHECK(dense.ok() && differing == 0);

    // A cube-face edge: face 0 at u = 1 meets face 1 at v = 1. Anchors share the coordinate
    // along the edge, so the lattices meet point for point.
    // The edge point must be on land, because place() refuses a region that is mostly sea. Seed 73
    // has none on this edge; seed 75 has a long coast across it.
    const Snapshot coast = simulate(75, 4, 240);
    double along = -2;
    for (int t = -900; t < 900 && along < -1; t += 10)
        if (place(coast, {0, 1, t / 1000.0}, {}, 2, 1).ok() && place(coast, {1, t / 1000.0, 1}, {}, 1, 2).ok())
            along = t / 1000.0;
    const Placed a = place(coast, {0, 1, along}, {}, 2, 1), b = place(coast, {1, along, 1}, {}, 1, 2);
    CHECK(a.ok() && b.ok());
    const genfield::Surface sa = genfield::build(a.field, genfield::fixtureRegion(a.field));
    const genfield::Surface sb = genfield::build(b.field, genfield::fixtureRegion(b.field));
    const double S = cmPerFaceUnit({});
    CHECK(a.field.layout.originX + 40 * 50 == S && b.field.layout.originY + 40 * 50 == S);
    CHECK(a.field.layout.originY == b.field.layout.originX);
    // Compare the 3D surface gradient: the faces' flat frames meet skewed at the edge, so local
    // normal components differ even where the ground is identical.
    auto gradient = [](const Placed& p, double x, double y) {
        const auto& g = static_cast<const Ground&>(*p.field.ground);
        const genfield::Sample s = genfield::sample(p.field, x, y);
        const double hx = -s.nx / s.nz, hy = -s.ny / s.nz, R = cmPerFaceUnit({});
        const planet::V tx = (g.direction(x + 10, y) - g.direction(x - 10, y)) * (R / 20);
        const planet::V ty = (g.direction(x, y + 10) - g.direction(x, y - 10)) * (R / 20);
        // Solve gradient . tx = hx and gradient . ty = hy within the tangent plane.
        const double ga = tx.dot(tx), gb = tx.dot(ty), gc = ty.dot(ty), det = ga * gc - gb * gb;
        const double k = (hx * gc - hy * gb) / det, l = (hy * ga - hx * gb) / det;
        return tx * k + ty * l;
    };
    double gap = 0, tilt = 0, weight = 0;
    for (int64_t j = 0; j <= 20; ++j)
    {
        gap = std::max(gap, std::abs(sa.corner(40, j) - sb.corner(j, 40)));
        const double y = a.field.layout.originY + double(j) * 50;
        const genfield::Sample pa = genfield::sample(a.field, S, y), pb = genfield::sample(b.field, y, S);
        tilt = std::max(tilt, (gradient(a, S, y) - gradient(b, y, S)).length());
        weight = std::max({weight, std::abs(pa.soil - pb.soil), std::abs(pa.wetness - pb.wetness), std::abs(pa.exclusion - pb.exclusion)});
    }
    std::printf("cube-face edge at %.3f: height gap %.2e cm, normal gap %.2e, weight gap %.2e\n", along, gap, tilt, weight);
    CHECK(gap < 1e-6 && tilt < 5e-4 && weight < 1e-9);
    // The same edge at two resolutions: face 0 at 25 cm against face 1 at 50 cm, at their common
    // points. Tolerance 1e-6 cm: both sides evaluate the same direction on the sphere.
    genfield::Field fineA = a.field;
    fineA.layout.cell = 25;
    const genfield::Surface sfa = genfield::build(fineA, genfield::fixtureRegion(fineA));
    double gapFine = 0;
    for (int64_t j = 0; j <= 20; ++j)
        gapFine = std::max(gapFine, std::abs(sfa.corner(80, 2 * j) - sb.corner(j, 40)));
    std::printf("cube-face edge at two resolutions: height gap %.2e cm\n", gapFine);
    CHECK(sfa.ok() && gapFine < 1e-6);
    // An anchor on the very edge with a wide request stays on its own face.
    const Placed wide = place(coast, {0, 0.99999, along}, {}, 3, 3);
    CHECK(wide.ok() && wide.field.layout.originX + 3000 <= S && wide.field.layout.originY + 3000 <= S);

    // Reverse order, no mutation, stable identity.
    const auto first = markers(f);
    genfield::Field reversed = f;
    std::map<uint64_t, genfield::Candidate> second;
    for (int px = 1; px >= 0; --px)
        for (const auto& c : genfield::candidates(reversed, kMarkers, {px, 0}).items)
            second.emplace(c.id, c);
    CHECK(first == second && first.size() > 100);
    CHECK(snap.world->step == 240 && snap.world->cells[100].h == hBefore);
    // Any anchor inside the same patch gives the same field.
    const Placed nearby = place(snap, {home.face, home.u + 300 / S, home.v + 200 / S});
    const bool samePatch = nearby.field.layout.originX == f.layout.originX && nearby.field.layout.originY == f.layout.originY;
    CHECK(nearby.ok() && samePatch == (markers(nearby.field) == first));

    // Another seed or location changes the ground and the markers.
    const Placed elsewhere = place(snap, {home.face, home.u * 0.5, home.v * 0.5});
    CHECK(genfield::checksum(genfield::build(elsewhere.field, genfield::fixtureRegion(elsewhere.field))) != genfield::checksum(whole));
    const Snapshot other = simulate(74, 4, 240);
    const Placed otherSeed = place(other, home);
    CHECK(otherSeed.ok() && genfield::checksum(genfield::build(otherSeed.field, genfield::fixtureRegion(otherSeed.field))) != genfield::checksum(whole));

    // A later snapshot keeps positions and ids, so an edit record keyed by id still applies.
    const Snapshot later = simulate(73, 4, 300);
    const Placed again = place(later, home);
    const auto after = markers(again.field);
    const uint64_t removed = first.begin()->first; // An in-memory edit: this marker was removed.
    size_t shared = 0, moved = 0;
    for (const auto& [id, c] : first)
        if (auto it = after.find(id); it != after.end())
            ++shared, moved += it->second.x != c.x || it->second.y != c.y;
    std::printf("later snapshot: %zu of %zu markers kept their id, %zu moved sideways\n", shared, first.size(), moved);
    CHECK(moved == 0 && shared * 10 >= first.size() * 9 && after.count(removed) == 1);

    // The same biome preset on the fixed field and on the planet.
    std::puts("alpine meadow, seed 73, 2 x 1 patches:");
    const biome::Recipe meadowRecipe = biome::single(biome::alpineMeadow());
    const Biome onFixed = planBiome(genfield::Field{}, meadowRecipe);
    const Biome onPlanet = planBiome(f, meadowRecipe);
    printCounts("fixed field", onFixed);
    printCounts("planet, temperate site", onPlanet);
    CHECK(onFixed.error.empty() && onPlanet.error.empty());
    CHECK(onPlanet.counts[biome::Grass] > 500 && onFixed.counts[biome::Grass] > 500);
    // Identical inputs in reverse patch order give the same plan.
    const Biome backwards = planBiome(f, meadowRecipe, true);
    CHECK(backwards.batches == onPlanet.batches && backwards.solids == onPlanet.solids);
    // Another location or seed changes the plan.
    CHECK(planBiome(elsewhere.field, meadowRecipe).batches != onPlanet.batches);
    CHECK(planBiome(otherSeed.field, meadowRecipe).batches != onPlanet.batches);
    // The planet's soil and wetness steer the vegetation: the same heights with fixed weights, and
    // with dry or wet weights, change grass and flowers by a measurable amount.
    const Biome neutral = planBiome(withWeights(f, 0.6, 0.6), meadowRecipe);
    const Biome dry = planBiome(withWeights(f, 0.6, 0.1), meadowRecipe), wet = planBiome(withWeights(f, 0.6, 0.95), meadowRecipe);
    const Biome thin = planBiome(withWeights(f, 0.1, 0.6), meadowRecipe);
    printCounts("planet, fixed weights", neutral);
    printCounts("planet, dry", dry);
    printCounts("planet, wet", wet);
    printCounts("planet, thin soil", thin);
    const double wetShift = double(wet.counts[biome::Grass]) / double(std::max<size_t>(1, dry.counts[biome::Grass]));
    const double soilShift = double(thin.counts[biome::Grass]) / double(std::max<size_t>(1, neutral.counts[biome::Grass]));
    std::printf("  grass wet/dry %.2f, thin/neutral soil %.2f, planet/neutral %.2f\n", wetShift, soilShift,
                double(onPlanet.counts[biome::Grass]) / double(std::max<size_t>(1, neutral.counts[biome::Grass])));
    CHECK(wetShift > 1.5 && soilShift < 0.9 && onPlanet.counts[biome::Grass] != neutral.counts[biome::Grass]);
    // Weights never move a solid that both plans keep: positions come from the surface lattice.
    size_t keptSolids = 0;
    for (const auto& [id, solid] : neutral.solids)
        if (auto it = onPlanet.solids.find(id); it != onPlanet.solids.end())
        {
            ++keptSolids;
            CHECK(it->second.footprint.x == solid.footprint.x && it->second.footprint.y == solid.footprint.y);
        }
    // Nothing stands in the sea.
    for (const auto& [id, solid] : onPlanet.solids)
        CHECK(genfield::sample(f, solid.footprint.x, solid.footprint.y).exclusion < 0.5);

    // A later snapshot changes the climate but keeps placements and an edit keyed by id.
    const Biome laterPlan = planBiome(again.field, meadowRecipe);
    size_t sharedSolids = 0, movedSolids = 0;
    uint64_t removedRock = 0;
    for (const auto& [id, solid] : onPlanet.solids)
        if (auto it = laterPlan.solids.find(id); it != laterPlan.solids.end())
        {
            ++sharedSolids;
            movedSolids += it->second.footprint.x != solid.footprint.x || it->second.footprint.y != solid.footprint.y;
            if (!removedRock && solid.layer == biome::Rocks)
                removedRock = id;
        }
    const genfield::Sample s240 = genfield::sample(f, f.layout.originX + 1000, f.layout.originY + 500);
    const genfield::Sample s300 = genfield::sample(again.field, f.layout.originX + 1000, f.layout.originY + 500);
    std::printf("  step 300: wetness %.3f -> %.3f, %zu of %zu solids kept their id, %zu moved\n", s240.wetness, s300.wetness, sharedSolids,
                onPlanet.solids.size(), movedSolids);
    CHECK(s240.wetness != s300.wetness && movedSolids == 0 && sharedSolids > 0);
    // An in-memory edit: a rock removed at step 240 is still removed when step 300 replans.
    const std::set<uint64_t> edits{removedRock};
    auto applied = [&](const Biome& plan) {
        size_t hits = 0;
        for (const auto& [id, solid] : plan.solids)
            hits += edits.count(id);
        return hits;
    };
    CHECK(removedRock != 0 && applied(onPlanet) == 1 && applied(laterPlan) == 1);
    std::printf("  fixed weights against planet weights: %zu solids in both, none moved\n", keptSolids);

    // The arena framing for the Unreal preview.
    const genfield::Field arena = toArena(f);
    const auto& framed = static_cast<const ArenaGround&>(*arena.ground);
    CHECK(genfield::validate(arena).empty() && arena.layout.originX == genfield::Layout{}.originX);
    const genfield::Surface arenaSurface = genfield::build(arena, genfield::fixtureRegion(arena));
    double arenaLow = 1e18, arenaHigh = -1e18, rim = 0;
    for (double h : arenaSurface.heights)
        arenaLow = std::min(arenaLow, h), arenaHigh = std::max(arenaHigh, h);
    for (int64_t i = 0; i <= 40; ++i)
        rim = std::max({rim, std::abs(arenaSurface.corner(i, 0) - arena.layout.baseZ), std::abs(arenaSurface.corner(i, 20) - arena.layout.baseZ)});
    const double mx = arena.layout.originX + 1230, my = arena.layout.originY + 770;
    genfield::Sample direct;
    framed.planet().weights(framed.planetX(mx), framed.planetY(my), direct);
    const genfield::Sample viaArena = genfield::sample(arena, mx, my);
    std::printf("arena preview: seed %llu, relief %.1f cm, rim gap %.2e cm, checksum %016llx\n", (unsigned long long)arena.seed,
                arenaHigh - arenaLow, rim, (unsigned long long)genfield::checksum(arenaSurface));
    CHECK(arenaLow >= arena.layout.baseZ - 1e-9 && arenaHigh - arenaLow > 2 && rim < 1e-9);
    CHECK(direct.soil == viaArena.soil && direct.wetness == viaArena.wetness);
    CHECK(genfield::checksum(genfield::build(toArena(f), genfield::fixtureRegion(arena))) == genfield::checksum(arenaSurface));
    CHECK(toArena(elsewhere.field).seed != arena.seed);
    printCounts("arena preview", planBiome(arena, meadowRecipe));
    CHECK(digest(snap) == digest(simulate(73, 4, 240)) && digest(snap) != digest(later));

    // A region in the sea is refused with a reason; so is one straddling nothing but water.
    int ocean = -1;
    for (int i = 0; i < snap.world->size() && ocean < 0; ++i)
        if (snap.world->cells[size_t(i)].h < -800)
        {
            const planet::V q = snap.world->grid.points[size_t(i)];
            bool deep = true;
            for (int n : snap.world->grid.links[size_t(i)])
                deep = deep && snap.world->cells[size_t(n)].h < -400;
            ocean = deep ? i : -1;
            (void)q;
        }
    CHECK(ocean >= 0);
    const Placed sea = place(snap, surfaceOf(snap.world->grid.points[size_t(ocean)]));
    std::printf("sea anchor: %s\n", sea.error.c_str());
    CHECK(!sea.ok() && sea.error.find("sea") != std::string::npos);

    // Invalid input fails with a reason.
    CHECK(!place({}, home).ok());
    CHECK(!place(snap, {7, 0, 0}).ok() && !place(snap, {0, 2, 0}).ok() && !place(snap, {0, std::nan(""), 0}).ok());
    Scale odd;
    odd.radiusMetres = 1234.5;
    CHECK(!place(snap, home, odd).ok());
    CHECK(!genfield::build(f, {3, 0, 3, 5}).ok());

    if (failures)
        return std::fprintf(stderr, "%d checks failed\n", failures), 1;
    std::puts("planet ground tests passed");
    return 0;
}
