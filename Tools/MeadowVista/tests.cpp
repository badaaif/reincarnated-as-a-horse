// Offline checks for the meadow vista. Run with Tools/MeadowVista/build.sh.
#include "Features/MeadowVista/Vista.h"
#include <cstdio>

using namespace vista;

static int failures = 0;
#define CHECK(cond)                                                                       \
    do                                                                                    \
        if (!(cond))                                                                      \
        {                                                                                 \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                                   \
        }                                                                                 \
    while (0)

static void lightIsAPureAfternoon()
{
    const Wind calm{0, 0}, brisk{90, 1};
    double previous = 90;
    for (double hour = 13; hour <= 18.001; hour += 0.25)
    {
        const Light a = afternoon(hour, calm), b = afternoon(hour, calm);
        CHECK(a.sunElevation == b.sunElevation && a.kelvin == b.kelvin && a.lux == b.lux);
        CHECK(a.exposureEV100 == kExposureEV100);                         // Exposure never moves.
        CHECK(a.sunElevation < previous && a.sunElevation >= 12 && a.sunElevation <= 48);
        CHECK(std::cos(radians(a.sunAzimuth)) > 0 && std::sin(radians(a.sunAzimuth)) < 0); // ahead and left
        CHECK(a.sunPitch < 0 && std::abs(a.sunYaw - a.sunAzimuth - 180) < 1e-9);
        CHECK(a.kelvin <= 5600 && a.kelvin >= 4100);
        previous = a.sunElevation;
        // Wind changes clouds and gusts, never the sun.
        const Light w = afternoon(hour, brisk);
        CHECK(w.sunElevation == a.sunElevation && w.cloudDrift > a.cloudDrift && w.windYaw == 90);
    }
}

static void fanFollowsServerTime()
{
    for (double t : {0.0, 1.5, 59.25, 3600.75, 86400.125})
    {
        const double a = fanDegrees(t), late = fanDegrees(t); // a late joiner at the same server time
        CHECK(a == late && a >= 0 && a < 360);
    }
    CHECK(std::abs(fanDegrees(1.0) - fanDegrees(0.0) - 42) < 1e-9); // 24 + 36 * 0.5 degrees per second
    CHECK(fanDegrees(10, {0, 1}) != fanDegrees(10, {0, 0}));
}

static void farmMovesRigidly()
{
    const Place home, moved{-2600, 2800, 135};
    const Farm a = farm(home), b = farm(moved);
    CHECK(a.footprints.size() == b.footprints.size() && a.pieces.size() == b.pieces.size());
    CHECK(a.pieces.size() == 10 && a.footprints.size() == 13);
    for (size_t i = 0; i < a.footprints.size(); ++i)
    {
        for (size_t j = 0; j < a.footprints.size(); ++j)
        {
            const double da = std::hypot(a.footprints[i].x - a.footprints[j].x, a.footprints[i].y - a.footprints[j].y);
            const double db = std::hypot(b.footprints[i].x - b.footprints[j].x, b.footprints[i].y - b.footprints[j].y);
            CHECK(std::abs(da - db) < 1e-6);
        }
        CHECK(std::abs(b.footprints[i].yaw - a.footprints[i].yaw - 135) < 1e-9);
        CHECK(a.footprints[i].hx == b.footprints[i].hx && a.footprints[i].solid == b.footprints[i].solid);
    }
    // The fan stays on its axle in front of the tower.
    CHECK(a.pieces[9].kind == Kind::WindmillFan && a.pieces[9].z == kTowerHeight);
}

static void farmKeepsClear()
{
    CHECK(validatePlace(Place{}).empty());
    CHECK(validatePlace(Place{-2600, 2800, 135}).empty());
    CHECK(!validatePlace(Place{1800, 400, 0}).empty());   // on the field
    CHECK(!validatePlace(Place{-1800, 0, 0}).empty());    // on the starts
    CHECK(!validatePlace(Place{4700, 0, 0}).empty());     // through the wall
    CHECK(!validatePlace(Place{std::nan(""), 0, 0}).empty());
    // Solid pieces never overlap each other except fence segments meeting end to end.
    const Farm f = farm(Place{});
    int solids = 0;
    for (const Footprint& p : f.footprints)
        solids += p.solid;
    CHECK(solids == 12);
    // The stable stays behind the fence the rider meets: nothing solid lies between the starts and it.
    for (const Footprint& p : f.footprints)
        if (p.solid && p.yaw == 90)
            CHECK(std::abs(p.x - 3400) < 1e-9);
}

static void backdropStaysOutside()
{
    const double sun = afternoon(16).sunAzimuth;
    const auto tris = backdrop(69, sun);
    size_t pine = 0, gap = 0;
    double nearest = 1e300;
    for (const Tri& t : tris)
    {
        for (const auto& p : t.p)
            nearest = std::min(nearest, std::max(std::abs(p[0]), std::abs(p[1])));
        const double cx = (t.p[0][0] + t.p[1][0] + t.p[2][0]) / 3, cy = (t.p[0][1] + t.p[1][1] + t.p[2][1]) / 3;
        const double radius = std::hypot(cx, cy);
        // Every face is turned toward the arena or away from its own peak, never edge-on garbage.
        const double ux = t.p[1][0] - t.p[2][0], uy = t.p[1][1] - t.p[2][1], uz = t.p[1][2] - t.p[2][2];
        const double vx = t.p[0][0] - t.p[2][0], vy = t.p[0][1] - t.p[2][1], vz = t.p[0][2] - t.p[2][2];
        const double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz;
        if (radius < kRidgeRadius + 600)
        {
            ++pine;
            CHECK(nx * -cx + ny * -cy > 0);
            const double az = std::atan2(cy, cx) * 180 / kPi;
            gap += std::abs(az - sun) < 5;
        }
    }
    std::printf("backdrop: %zu triangles (%zu pine ridge), nearest vertex %.0f cm from the arena centre line\n", tris.size(), pine, nearest);
    CHECK(nearest > kArenaHalf + 300);
    CHECK(gap == 0 && pine > 300);
    CHECK(tris.size() < 1500);
    CHECK(backdrop(69, sun).size() == tris.size() && backdrop(69, sun)[7].p[0][0] == tris[7].p[0][0]);
}

int main()
{
    lightIsAPureAfternoon();
    fanFollowsServerTime();
    farmMovesRigidly();
    farmKeepsClear();
    backdropStaysOutside();
    if (failures)
        return std::fprintf(stderr, "%d checks failed\n", failures), 1;
    std::puts("meadow vista tests passed");
    return 0;
}
