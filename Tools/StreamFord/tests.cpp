// Offline checks for StreamFord.h. Tools/StreamFord/build.sh builds and runs them; no engine needed.
// The planet simulation (Features/Planet, not this slice) trips -Wconversion; quiet it here only.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wconversion"
#include "Features/PlanetGround/PlanetGround.h"
#pragma GCC diagnostic pop
#include "Features/StreamFord/StreamFord.h"
#include <algorithm>
#include <cstdio>
#include <tuple>

namespace
{
int failures = 0;

void check(bool ok, const char* what)
{
    if (!ok)
    {
        ++failures;
        std::printf("FAIL: %s\n", what);
    }
}

genfield::Field testField(uint64_t seed = 73, int px = 3, int py = 2, genfield::Preset preset = genfield::Preset::Hill)
{
    genfield::Field f;
    f.seed = seed;
    f.preset = preset;
    f.layout.patchesX = px, f.layout.patchesY = py;
    return f;
}

stream::Built built(const genfield::Field& f, const stream::Design& d)
{
    stream::Built b = stream::build(f, d);
    if (!b.ok())
        std::printf("  build refused: %s\n", b.error.c_str());
    return b;
}

using Key = std::tuple<double, double, double, double, double>;
std::vector<Key> keys(const std::vector<stream::WaterVertex>& v)
{
    std::vector<Key> k;
    for (const auto& w : v)
        k.emplace_back(w.x, w.y, w.z, w.depth, w.foam);
    std::sort(k.begin(), k.end());
    return k;
}

// Every patch, built alone in either order, matches the same cells of one whole-fixture build:
// ground vertices bit for bit and the water sheet as a set.
bool patchesMatchWhole(const genfield::Field& f, const stream::Ground& g)
{
    const genfield::Region all = genfield::fixtureRegion(f);
    const genfield::Surface whole = genfield::build(f, all);
    const auto wholeWater = keys(stream::waterSheet(g, all));
    const int64_t nx = all.x1 - all.x0;
    bool same = whole.error.empty();
    for (int pass = 0; pass < 2; ++pass)
    {
        std::vector<stream::WaterVertex> water;
        for (int k = 0; k < f.layout.patchesX * f.layout.patchesY; ++k)
        {
            const int index = pass == 0 ? k : f.layout.patchesX * f.layout.patchesY - 1 - k;
            const int64_t px = index % f.layout.patchesX, py = index / f.layout.patchesX;
            const genfield::Region r = genfield::patchRegion(f, px, py);
            const genfield::Surface s = genfield::build(f, r);
            for (int64_t j = r.y0; j < r.y1; ++j)
                for (int64_t i = r.x0; i < r.x1; ++i)
                    for (int64_t v = 0; v < 6; ++v)
                        same &= s.vertices[size_t(((j - r.y0) * (r.x1 - r.x0) + (i - r.x0)) * 6 + v)] ==
                                whole.vertices[size_t(((j - all.y0) * nx + (i - all.x0)) * 6 + v)];
            const auto part = stream::waterSheet(g, r);
            water.insert(water.end(), part.begin(), part.end());
        }
        same &= keys(water) == wholeWater;
    }
    return same && !wholeWater.empty();
}

double segmentDistance(const biome::Footprint& fp, double x0, double y0, double x1, double y1)
{
    double best = 1e300;
    for (int i = 0; i <= 200; ++i)
        best = std::min(best, biome::detail::distance(fp, x0 + (x1 - x0) * i / 200, y0 + (y1 - y0) * i / 200));
    return best;
}

void authoredFits()
{
    for (uint64_t seed = 1; seed <= 20; ++seed)
        for (auto preset : {genfield::Preset::Hill, genfield::Preset::Flat})
        {
            const genfield::Field f = testField(seed, 3, 2, preset);
            const stream::Built b = built(f, stream::authored(f));
            check(b.ok(), "the authored stream fits a 3 x 2 field on every seed");
            if (b.ok())
                check(b.ground->lowestBed() >= 5, "the bed stays above the arena floor");
        }
    const genfield::Field small = testField(73, 2, 1);
    const stream::Built refused = stream::build(small, stream::authored(small));
    check(!refused.ok() && refused.error.find("3 x 2") != std::string::npos, "a 2 x 1 field is refused with the size it needs");
}

void ordersAgree()
{
    const genfield::Field f = testField();
    const stream::Built b = built(f, stream::authored(f));
    if (!b.ok())
        return check(false, "authored build");
    check(patchesMatchWhole(b.field, *b.ground), "patches in both orders match one whole build, ground and water");
    // The channel lies along the edge between patch rows: its water spans both rows.
    const genfield::Region top = genfield::patchRegion(b.field, 1, 1), bottom = genfield::patchRegion(b.field, 1, 0);
    check(!stream::waterSheet(*b.ground, top).empty() && !stream::waterSheet(*b.ground, bottom).empty(),
          "the water continues across the patch edge");
}

// No hidden deep step: along the channel the bed changes gently; across it nothing is steeper than
// the bank cap, and the ford's approaches are gentler still.
void noHiddenStep()
{
    const genfield::Field f = testField();
    const stream::Built b = built(f, stream::authored(f));
    if (!b.ok())
        return check(false, "authored build");
    const stream::Ground& g = *b.ground;
    double steepest = 0;
    const auto& line = g.centreLine();
    for (size_t i = 1; i < line.size(); ++i)
    {
        const double dz = g.height(line[i].x, line[i].y) - g.height(line[i - 1].x, line[i - 1].y);
        const double ds = std::sqrt((line[i].x - line[i - 1].x) * (line[i].x - line[i - 1].x) + (line[i].y - line[i - 1].y) * (line[i].y - line[i - 1].y));
        steepest = std::max(steepest, std::abs(dz) / ds);
    }
    std::printf("  steepest bed step along the channel %.3f\n", steepest);
    check(steepest <= 0.2, "the bed along the channel never steps by more than 0.2");
    const genfield::Surface s = genfield::build(b.field, genfield::fixtureRegion(b.field));
    const stream::Design& d = g.design();
    double worstCut = 1, worstFord = 1;
    for (size_t k = 0; k < s.vertices.size(); k += 3)
    {
        const auto& v = s.vertices[k];
        const double cx = (s.vertices[k].x + s.vertices[k + 1].x + s.vertices[k + 2].x) / 3;
        const double cy = (s.vertices[k].y + s.vertices[k + 1].y + s.vertices[k + 2].y) / 3;
        const double along = (cx - g.fordX()) * g.downX() + (cy - g.fordY()) * g.downY();
        const double across = (cx - g.fordX()) * g.acrossX() + (cy - g.fordY()) * g.acrossY();
        const stream::Water w = g.water(cx, cy);
        const bool carved = w.wet || g.materials(cx, cy).stone + g.materials(cx, cy).silt > 0.5;
        if (carved)
            worstCut = std::min(worstCut, double(v.nz));
        if (std::abs(along) < d.fordLength / 2 && std::abs(across) < d.halfWidth + 150)
            worstFord = std::min(worstFord, double(v.nz));
    }
    std::printf("  steepest carved facet %.1f deg, steepest at the ford %.1f deg\n", std::acos(worstCut) * 180 / 3.14159265,
                std::acos(worstFord) * 180 / 3.14159265);
    check(worstCut >= 0.85, "no carved facet is steeper than about 32 degrees");
    check(worstFord >= 0.95, "the ford and its approaches stay under about 18 degrees");
}

void fordWadeable()
{
    const genfield::Field f = testField();
    stream::Design d = stream::authored(f);
    for (int closed = 0; closed < 2; ++closed)
    {
        d.fordClosed = closed == 1;
        const stream::Built b = built(f, d);
        if (!b.ok())
            return check(false, "authored build");
        const stream::Ground& g = *b.ground;
        double deepest = 0;
        for (double k = -(d.halfWidth + 80); k <= d.halfWidth + 80; k += 5)
        {
            const stream::Water w = g.water(g.fordX() + g.acrossX() * k, g.fordY() + g.acrossY() * k);
            if (w.wet)
                deepest = std::max(deepest, w.depth);
        }
        std::printf("  ford %s: deepest %.1f cm (wade limit %.0f)\n", closed ? "closed" : "open", deepest, d.wadeLimit);
        if (closed)
            check(deepest > d.wadeLimit, "a closed ford is too deep to wade");
        else
            check(deepest > 5 && deepest <= d.wadeLimit, "the open ford holds water no deeper than the wade limit");
    }
}

// With the ford closed and the water raised, the raised route still connects both sides, dry and above the flood.
void raisedRouteStaysDry()
{
    const genfield::Field f = testField();
    for (double flood : {0.0, 20.0, stream::kFloodMax})
    {
        stream::Design d = stream::authored(f);
        d.fordClosed = true;
        d.flood = flood;
        const stream::Built b = built(f, d);
        if (!b.ok())
            return check(false, "flooded build");
        const stream::Ground& g = *b.ground;
        const auto& route = g.raisedRoute();
        double lowest = 1e300;
        bool dry = true;
        for (size_t i = 0; i + 1 < route.size(); ++i)
            for (int k = 0; k < 4; ++k)
            {
                const double x = route[i].x + (route[i + 1].x - route[i].x) * k / 4, y = route[i].y + (route[i + 1].y - route[i].y) * k / 4;
                const stream::Water w = g.water(x, y);
                dry &= !w.wet;
                lowest = std::min(lowest, -w.depth);
            }
        std::printf("  flood %.0f cm: raised route at least %.1f cm above the water\n", flood, lowest);
        check(dry && lowest >= 10, "the raised route stays dry and 10 cm above a closed, flooded stream");
        // Both ends meet the main trail, on opposite sides of the water.
        const auto& main = g.mainTrail();
        auto onMain = [&](const stream::detail::P2& p) {
            const double ux = main[1].x - main[0].x, uy = main[1].y - main[0].y, len = std::sqrt(ux * ux + uy * uy);
            return std::abs((p.x - main[0].x) * uy - (p.y - main[0].y) * ux) / len < 1e-6;
        };
        const double sideA = (route.front().x - g.fordX()) * g.acrossX() + (route.front().y - g.fordY()) * g.acrossY();
        const double sideB = (route.back().x - g.fordX()) * g.acrossX() + (route.back().y - g.fordY()) * g.acrossY();
        check(onMain(route.front()) && onMain(route.back()) && sideA * sideB < 0, "the raised route forks from the main trail on both banks");
    }
}

void surfaceFollowsChannel(const stream::Ground& g, const char* label)
{
    const stream::Design& d = g.design();
    // Across the channel clear of the ford's gravel: downstream, where the ford window has ended.
    const double t = d.fordDistance + d.fordLength / 2 + d.fordTaper + 20;
    const auto& line = g.centreLine();
    size_t at = 0;
    double best = 1e300;
    for (size_t i = 0; i < line.size(); ++i)
    {
        const double e = std::abs(g.inspect(line[i].x, line[i].y).t - t);
        if (e < best)
            best = e, at = i;
    }
    const double cx = line[at].x, cy = line[at].y;
    auto m = [&](double k) { return g.materials(cx + g.acrossX() * k, cy + g.acrossY() * k); };
    auto wet = [&](double k) {
        genfield::Sample s;
        g.weights(cx + g.acrossX() * k, cy + g.acrossY() * k, s);
        return s.wetness;
    };
    const double hw = g.inspect(cx, cy).halfWidth;
    const stream::Materials bed = m(0), edge = m(hw + 40), away = m(hw + 900);
    check(bed.silt + bed.gravel > 0.9, label);
    check(edge.silt > std::max({edge.meadow, edge.dirt, edge.gravel, edge.stone}), "wet silt lines the water's edge");
    check(away.meadow > 0.8, "meadow away from the stream");
    check(wet(hw + 40) > 0.9 && wet(hw + 200) > wet(hw + 500), "the grass is wettest beside the water");
    genfield::Sample water;
    g.weights(cx, cy, water);
    check(water.exclusion > 0 && water.exclusion < 0.3, "the water excludes placement without the keep-out colour");
}

// Move the ford from one side of a patch edge to the other: both build in any order, the landing
// and dry approach stay clear of every biome solid, and the banks follow the channel.
void fordAcrossPatchEdge()
{
    const genfield::Field f = testField(73, 4, 2);
    for (double fordDistance : {540.0, 560.0})
    {
        stream::Design d = stream::along(f.layout, 1, 0, f.seed);
        d.fordDistance = fordDistance;
        const stream::Built b = built(f, d);
        if (!b.ok())
            return check(false, "4 x 2 build");
        const stream::Ground& g = *b.ground;
        const double fordU = g.fordX() - f.layout.originX;
        check(patchesMatchWhole(b.field, g), "with the ford moved, patches in both orders match one whole build");
        surfaceFollowsChannel(g, "the bed is gravel and silt wherever the ford sits");
        const auto clear = stream::overrides(g);
        const biome::Recipe recipe = biome::single(biome::pineForest(), clear);
        check(biome::validate(recipe).empty(), "the clearances are valid biome overrides");
        int solids = 0, inLanding = 0, inWater = 0;
        const auto landing = std::find_if(clear.begin(), clear.end(), [](const biome::Override& o) { return o.name == "FordLanding"; });
        for (const auto& plan : biome::planArea(b.field, recipe, {0, 0}, {f.layout.patchesX - 1, f.layout.patchesY - 1}))
            for (const biome::Solid& s : plan.solids)
            {
                ++solids;
                const double lx = f.layout.originX, ly = f.layout.originY;
                inLanding += segmentDistance(s.footprint, landing->u0 + lx, landing->v0 + ly, landing->u1 + lx, landing->v1 + ly) <
                             landing->halfWidth - 1e-6;
                for (const auto& p : g.centreLine())
                    if (biome::detail::distance(s.footprint, p.x, p.y) < d.halfWidth)
                    {
                        ++inWater;
                        break;
                    }
            }
        std::printf("  ford at U %.0f: %d solids, %d in the landing, %d in the water\n", fordU, solids, inLanding, inWater);
        check(solids > 0 && inLanding == 0 && inWater == 0, "no solid stands in the ford's landing, its approach or the water");
    }
}

void authoredSurface()
{
    const genfield::Field f = testField();
    const stream::Built b = built(f, stream::authored(f));
    if (b.ok())
        surfaceFollowsChannel(*b.ground, "the bed is gravel and silt");
}

void deterministic()
{
    const genfield::Field f = testField();
    const stream::Built a = built(f, stream::authored(f)), b = built(f, stream::authored(f));
    const genfield::Field other = testField(74);
    const stream::Built c = built(other, stream::authored(other));
    if (!a.ok() || !b.ok() || !c.ok())
        return check(false, "builds");
    check(stream::digest(*a.ground) == stream::digest(*b.ground), "identical inputs give the identical water and ground");
    check(stream::digest(*a.ground) != stream::digest(*c.ground), "another seed gives another stream");
    std::printf("  seed 73 digest %016llx\n", (unsigned long long)stream::digest(*a.ground));
}

void invalidRejected()
{
    const genfield::Field f = testField();
    auto refused = [&](auto edit, const char* what) {
        stream::Design d = stream::authored(f);
        edit(d);
        check(!stream::validate(f, d).empty(), what);
    };
    refused([](stream::Design& d) { d.fordDepth = 40; }, "a ford deeper than the wade limit is refused");
    refused([](stream::Design& d) { d.bankSlope = 0.9; }, "a bank steeper than 31 degrees is refused");
    refused([](stream::Design& d) { d.bendAmplitude = 300; }, "bends that could reach the raised route are refused");
    refused([](stream::Design& d) { d.flood = 50; }, "a flood beyond the documented range is refused");
    refused([](stream::Design& d) { d.fordDistance = 100; }, "a ford beside the spring is refused");
    refused([](stream::Design& d) { d.halfWidth = -1; }, "a negative width is refused");
}

// On planet ground the stream follows the simulation's drainage edge downhill.
void planetTraced()
{
    const planetground::Snapshot snap = planetground::simulate(73, 4, 240);
    const planetground::Anchor anchor = planetground::temperate(snap);
    const planetground::Placed placed = planetground::place(snap, anchor, {}, 3, 3);
    if (!placed.ok())
        return check(false, placed.error.c_str());
    const genfield::Layout& l = placed.field.layout;
    const double cx = l.originX + l.patchesX * l.patchSize / 2, cy = l.originY + l.patchesY * l.patchSize / 2;
    const stream::Drainage drain = stream::drainage(snap, anchor.face, cx, cy);
    if (!drain.ok())
        return check(false, drain.error.c_str());
    stream::Design d = stream::along(l, drain.dirX, drain.dirY, placed.field.seed);
    d.lift = 0; // Raw planet coordinates: no arena floor underneath.
    const stream::Built b = built(placed.field, d);
    if (!b.ok())
        return check(false, "planet build");
    const stream::Ground& g = *b.ground;
    std::printf("  planet face %d: drains from cell %d (%.0f m) to %d (%.0f m), direction (%.3f, %.3f)\n", anchor.face, drain.cell,
                drain.cellHeight, drain.down, drain.downHeight, drain.dirX, drain.dirY);
    check(drain.cellHeight > drain.downHeight, "the drainage edge runs downhill");
    bool falls = true;
    for (double t = 25; t <= g.length(); t += 25)
        falls &= g.levelAt(t) <= g.levelAt(t - 25) + 1e-9;
    check(falls, "the water level never rises downstream");
    const auto& ground = static_cast<const planetground::Ground&>(*placed.field.ground);
    const double springH = ground.readout(g.centreLine().front().x, g.centreLine().front().y).elevation;
    const double pondH = ground.readout(g.centreLine().back().x, g.centreLine().back().y).elevation;
    std::printf("  simulation elevation at the spring %.4f m, at the pond %.4f m\n", springH, pondH);
    check(springH > pondH, "the spring sits higher on the planet than the pond");
    check(patchesMatchWhole(b.field, g), "planet patches in both orders match one whole build");
    const genfield::Field arenaLike = testField(73, 3, 3);
    check(stream::build(arenaLike, stream::along(arenaLike.layout, drain.dirX, drain.dirY)).ok(), "the planet direction fits a 3 x 3 arena field");
}
} // namespace

int main()
{
    authoredFits();
    ordersAgree();
    noHiddenStep();
    fordWadeable();
    raisedRouteStaysDry();
    authoredSurface();
    fordAcrossPatchEdge();
    deterministic();
    invalidRejected();
    planetTraced();
    if (failures)
    {
        std::printf("%d stream ford checks failed\n", failures);
        return 1;
    }
    std::printf("stream ford tests passed\n");
    return 0;
}
