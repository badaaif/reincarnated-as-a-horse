// Offline checks of the Paddock layout and rules, on the dressed meadow and the bare field.
//   ./Tools/Paddock/build.sh
#include "Features/Paddock/Paddock.h"
#include <cstdio>

namespace
{
int failures = 0;

void expect(bool ok, const char* what)
{
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    failures += !ok;
}

void expectNone(const std::vector<std::string>& problems, const char* what)
{
    for (const std::string& p : problems)
        std::printf("      %s\n", p.c_str());
    expect(problems.empty(), what);
}

using paddock::Point;

void testSameMeadow(const review::Scene& dressed)
{
    const genfield::Field f = paddock::field(), r = review::field();
    // Guards paddock::field() against drifting from the review's ground.
    expect(f.seed == r.seed && f.preset == r.preset && paddock::field().layout.hillX == r.layout.hillX &&
               genfield::checksum(genfield::build(f, genfield::fixtureRegion(f))) == genfield::checksum(genfield::build(r, genfield::fixtureRegion(r))),
           "the Paddock's ground is the review field, triangle for triangle");
    expect(biome::digest(dressed.solids, dressed.field.seed) == 0x1b16afd41e90ec56ull, "the dressed meadow keeps MeadowReview v1's solids and clearings");
    const review::Scene b = paddock::bare();
    expect(b.ok() && b.solids.empty() && b.farm.footprints.empty(), "the bare setting has no solids and no farm");
}

void testLayout(const review::Scene& dressed)
{
    const paddock::Report d = paddock::inspect(dressed);
    expectNone(d.problems, "dressed: starts, return spots, rooms, lanes and limits pass");
    const paddock::Report b = paddock::inspect(paddock::bare());
    expectNone(b.problems, "bare: the same layout passes on the bare field");
    expect(d.laneClearance >= review::kHorseReach + 100, "the lanes keep at least 2.4 m from any solid in the dressed meadow");
    expect(b.laneClearance > 1e299, "the bare lanes have no solids to clear");
    std::printf("      lanes: clearance %.0f cm, steepest %.1f degrees; ground within jumping reach of a wall at most %.0f cm\n", d.laneClearance,
                d.steepestLane, d.nearWallHeight);
}

void testLanesCrossSeamsAndClimb()
{
    // The descent and runout must cross patch joins and the field's outer edge, so riding them
    // shows a caught hoof if collision has a seam.
    const genfield::Layout& l = paddock::field().layout;
    int crossX = 0, crossY = 0;
    for (const paddock::Lane& lane : paddock::lanes())
        for (size_t i = 0; i + 1 < lane.points.size(); ++i)
        {
            const auto &a = lane.points[i], &b = lane.points[i + 1];
            for (int k = 0; k <= l.patchesX; ++k)
            {
                const double x = l.originX + k * l.patchSize;
                crossX += (a.x - x) * (b.x - x) < 0;
            }
            for (int k = 0; k <= l.patchesY; ++k)
            {
                const double y = l.originY + k * l.patchSize;
                crossY += (a.y - y) * (b.y - y) < 0;
            }
        }
    expect(crossX >= 6 && crossY >= 2, "the lanes cross patch joins both ways");
    const auto ls = paddock::lanes();
    const auto& edge = ls.back().points.back();
    expect(edge.x + paddock::kWallInner < 300 && edge.x < l.originX + l.runout,
           "the runout ends past the field's runout, by the west wall");
    const review::Point top = review::hillTop(paddock::field());
    expect(ls[0].points.back().x == top.x && ls[0].points.back().y == top.y && ls[1].points.front().x == top.x,
           "the climb ends and the descent starts on the hill top");
    expect(genfield::surfaceHeight(paddock::field(), top.x, top.y) > 380, "the hill top is about 4 m up");
}

void testPlacement()
{
    const auto all = paddock::spots();
    std::array<bool, paddock::kStarts> none{};
    expect(paddock::choose({}, none) == 0, "the first horse takes Start 1");
    // Join order fills the starts in turn.
    std::vector<Point> horses;
    std::array<bool, paddock::kStarts> claimed{};
    for (int i = 0; i < 4; ++i)
    {
        const int s = paddock::choose(horses, claimed);
        expect(s == i, "each joining horse takes the next start");
        claimed[size_t(s)] = true;
        horses.push_back({all[size_t(s)].x, all[size_t(s)].y});
    }
    // Rider 4 leaves; rider 1 rides over and stands on Start 4. A rejoin must not land on rider 1.
    claimed[3] = false;
    horses.pop_back();
    horses[0] = {all[3].x + 50, all[3].y - 40};
    const int rejoin = paddock::choose(horses, claimed);
    expect(rejoin != 3, "a rejoin skips a free start someone stands on");
    expect(rejoin == 4, "it takes the first free return spot instead");
    bool clear = true;
    for (const Point& h : horses)
        clear &= genfield::dm::hypot(h.x - all[size_t(rejoin)].x, h.y - all[size_t(rejoin)].y) >= paddock::kOccupied;
    expect(clear, "the rejoin spot is at least 3 m from every horse");
    // The MeadowReview rule (first unclaimed slot) would have put it on rider 1.
    expect(paddock::occupied(all[3], horses), "the unclaimed start is occupied, so a claim-only rule would stack horses");
    // Return to one's own start when it is clear, even before free starts.
    claimed = {true, true, true, true};
    horses = {{all[1].x, all[1].y}, {all[2].x, all[2].y}};
    expect(paddock::choose(horses, claimed, 3) == 3, "a returning horse goes back to its own clear start");
    horses.push_back({all[3].x, all[3].y});
    expect(paddock::choose(horses, claimed, 3) == 4, "if someone stands on its start, it takes a return spot");
    // Every spot occupied: the emptiest one.
    horses.clear();
    for (const auto& s : all)
        horses.push_back({s.x + 10, s.y});
    horses[6] = {all[6].x + 290, all[6].y};
    expect(paddock::choose(horses, claimed) == 6, "with every spot taken, the one with most room");
    // A claimed start whose rider rode away is used before stacking.
    horses = {{0, 0}};
    claimed = {true, true, true, true};
    std::vector<Point> returns;
    for (size_t i = paddock::kStarts; i < paddock::kSpots; ++i)
        returns.push_back({all[i].x, all[i].y});
    expect(paddock::choose(returns, claimed) == 0, "with every return spot taken, an empty held start");
    expect(paddock::spotAt(all[2].x + 100, all[2].y) == 2 && paddock::spotAt(0, 0) == paddock::kNone, "spotAt finds a spot within 1.5 m");
}

void testLimits()
{
    const genfield::Field f = paddock::field();
    const double ground = genfield::surfaceHeight(f, -1800, 700);
    const double z = ground + paddock::kCapsuleHalfHeight;
    expect(paddock::breach(f, -1800, 700, z) == paddock::Breach::None, "a standing horse is inside");
    expect(paddock::breach(f, -4916, 1700, 88) == paddock::Breach::None, "a horse against the west wall is inside");
    expect(paddock::breach(f, -4980, 1700, 88) == paddock::Breach::Outside, "a horse in or past the wall is outside");
    expect(paddock::breach(f, 1700, 5200, 400) == paddock::Breach::Outside, "a horse over the north wall is outside");
    expect(paddock::breach(f, -1800, 700, z + 600) == paddock::Breach::None, "a jumping horse is inside");
    expect(paddock::breach(f, -1800, 700, z - 100) == paddock::Breach::None, "a horse a metre into the ground is left to collision");
    expect(paddock::breach(f, -1800, 700, z - 200) == paddock::Breach::Below, "a horse two metres under the ground is below");
    const review::Point top = review::hillTop(f);
    const double hill = genfield::surfaceHeight(f, top.x, top.y);
    expect(paddock::breach(f, top.x, top.y, 88) == paddock::Breach::Below, "under the hill counts from the hill's surface");
    expect(paddock::breach(f, top.x, top.y, hill + 88) == paddock::Breach::None, "on the hill top is inside");
    expect(paddock::breach(f, std::nan(""), 0, 88) == paddock::Breach::Outside, "a broken position is outside");
    expect(paddock::carry(458) > 1000 && paddock::carry(458) < 1300, "a gallop jump from the hill top carries 10 to 13 m");
}

void testWallRays()
{
    for (const paddock::WallRay& w : paddock::wallRays())
    {
        const double len = genfield::dm::hypot(w.dx, w.dy);
        expect(len == 1 && (w.dx == 0 || w.dy == 0), "wall rays are axis-aligned unit directions");
        const double start = w.dx ? w.x * w.dx : w.y * w.dy;
        expect(start > 0 && paddock::kWallInner - start < 500, "wall rays start within 5 m of their wall");
    }
}

} // namespace

int main()
{
    const review::Scene dressed = review::plan();
    if (!dressed.ok())
        return std::fprintf(stderr, "%s\n", dressed.error.c_str()), 1;
    testSameMeadow(dressed);
    testLayout(dressed);
    testLanesCrossSeamsAndClimb();
    testPlacement();
    testLimits();
    testWallRays();
    std::printf("%s: %d failure%s\n", failures ? "FAILED" : "passed", failures, failures == 1 ? "" : "s");
    return failures ? 1 : 0;
}
