// Offline checks for planet ground. Run with Tools/PlanetGround/build.sh.
#include "Features/PlanetGround/PlanetGround.h"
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
    const double along = 0.31;
    const Placed a = place(snap, {0, 1, along}, {}, 2, 1), b = place(snap, {1, along, 1}, {}, 1, 2);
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
    std::printf("cube-face edge: height gap %.2e cm, normal gap %.2e, weight gap %.2e\n", gap, tilt, weight);
    CHECK(gap < 1e-6 && tilt < 5e-4 && weight < 1e-9);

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
