#pragma once
// Paddock: the opt-in four-friend field (#4). Plain C++20 with no Unreal types, so
// Tools/Paddock/tests.cpp checks the same data and rules every peer and the server use.
//
// The ground, biome, farm and clearings are MeadowReview's (#70), unchanged: the same seed, hill,
// runout and clearings, built by MeadowReviewArt::SpawnScene. The bare setting keeps only the
// ground, for physics tests. This header adds what play needs on top:
//   starts   four starts in a loose arc facing the cart's room, then four return spots behind them;
//   rooms    open ground kept for the future cart (#9) and seesaw, on the hill's shoulder and
//            beside the runout. Nothing stands there yet;
//   lanes    the travel paths: a broad climb, a direct descent and a long runout to the west wall;
//   limits   the arena walls, and the server's rule for a horse that is through or under them;
//   choose   where a joining, returning or recovered horse goes: a free, unoccupied safe spot.
//
// Units and axes match the field: centimetres, Unreal world axes (+X forward, +Y right, +Z up).
#include "Features/MeadowReview/MeadowReview.h"
#include <array>
#include <span>

GENFIELD_EXACT_BEGIN

namespace paddock
{

// Changing a start, room, lane or limit changes the playtest layout. Bump with it.
inline constexpr uint32_t kVersion = 1;

inline genfield::Field field() { return review::field(); }

using review::Gait;
using review::Point;

// ---------------------------------------------------------------------------------------------
// Rooms for what comes next. Circles of open, walkable ground with no solid or shrub inside.

struct Room
{
    const char* name = "";
    double x = 0, y = 0, radius = 0;
};

// The cart stands across the lower south-west shoulder of the hill, where the slope starts.
inline Room cartRoom() { return {"Cart", 350, 650, 400}; }
// The seesaw stands on flat grass beside the runout, with clear ground at both plank ends.
inline Room seesawRoom() { return {"Seesaw", -3400, 900, 350}; }
inline std::array<Room, 2> rooms() { return {{cartRoom(), seesawRoom()}}; }

// ---------------------------------------------------------------------------------------------
// Safe spots. The first four are the starts: a loose arc 22 m from the cart's room, each facing
// it, about 6 m apart so noses stay clear. The other four are return spots further back, used when
// a start is taken or someone stands on it.

struct Spot
{
    const char* name = "";
    double x = 0, y = 0, yaw = 0;
};

inline constexpr size_t kStarts = 4;
inline constexpr size_t kSpots = 8;

inline std::array<Spot, kSpots> spots()
{
    return {{
        {"Start 1", -1750, 1300, -17},
        {"Start 2", -1850, 725, -2},
        {"Start 3", -1800, 150, 13},
        {"Start 4", -1600, -380, 28},
        {"Return 1", -2700, 1200, -10},
        {"Return 2", -2550, 750, -2},
        {"Return 3", -2500, 0, 13},
        {"Return 4", -2250, -700, 27},
    }};
}

// ---------------------------------------------------------------------------------------------
// Travel paths. Every rider of PaddockProbe rides them in order; the runout and the wall run are
// shifted sideways per rider so four horses can share them.

struct Lane
{
    const char* name = "";
    std::vector<review::Waypoint> points;
    double halfWidth = 0; // Kept clear of solids, rooms and starts on both sides of the centre line.
};

inline constexpr double kWallRunY = 1800; // The runout heads west along this line to the wall.

inline std::vector<Lane> lanes()
{
    return {
        // The broad climb: from the open centre up the south-west face, the review route's climb.
        {"Climb", {{"Foot", -900, 700, Gait::Trot}, {"Crest", 900, 2100, Gait::Canter}}, 300},
        // The direct descent down the west face (the review's hill run), at a gallop.
        {"Descent", {{"Crest", 900, 2100, Gait::Gallop}, {"Bottom", -100, 1200, Gait::Gallop}}, 300},
        // The long, forgiving runout: flat grass west to the field's edge by the arena wall.
        {"Runout",
         {{"Bottom", -100, 1200, Gait::Gallop}, {"Turn", -1300, kWallRunY, Gait::Gallop}, {"Edge", -4700, kWallRunY, Gait::Gallop}},
         300},
    };
}

// Riders spread across the runout this far apart, centred on the lane.
inline constexpr double kRiderSpacing = 150;
inline double riderOffset(size_t rider, size_t riders) { return (double(rider) - 0.5 * double(riders - 1)) * kRiderSpacing; }

// ---------------------------------------------------------------------------------------------
// Limits. The built-in arena's walls: 100 m square, 3 m tall, 50 cm thick, inner faces at ±49.5 m.

inline constexpr double kWallInner = vista::kArenaHalf - 50;
inline constexpr double kWallTop = 300;
inline constexpr double kHorseRadius = review::kHorseRadius;
inline constexpr double kCapsuleHalfHeight = review::kCapsuleHalfHeight;
inline constexpr double kJumpApex = 420.0 * 420.0 / (2 * 980); // JumpZVelocity 420 under default gravity: 90 cm.
inline constexpr double kGallop = 772;                          // AHorseRunner::GaitSpeed(Gallop).

// The server returns a horse whose centre is past a wall's inner face (through or over it) or
// this far below the ground under it (through a seam or the floor).
inline constexpr double kBeyondWall = kWallInner + 10;
inline constexpr double kBelowGround = 150;

enum class Breach : uint8_t
{
    None,
    Outside, // past a wall
    Below,   // under the ground
};

inline const char* breachName(Breach b)
{
    switch (b)
    {
    case Breach::Outside: return "past the arena wall";
    case Breach::Below: return "under the ground";
    default: return "inside";
    }
}

// (x, y, z) is the capsule centre. Beyond the field, surfaceHeight gives the field's base height,
// 2 cm above the arena floor.
inline Breach breach(const genfield::Field& f, double x, double y, double z)
{
    if (!(std::abs(x) <= kBeyondWall && std::abs(y) <= kBeyondWall)) // NaN counts as outside.
        return Breach::Outside;
    if (!(z - kCapsuleHalfHeight >= genfield::surfaceHeight(f, x, y) - kBelowGround))
        return Breach::Below;
    return Breach::None;
}

// How far a galloping horse can carry from the highest ground before it lands: up to the apex of a
// jump, then down from there to the arena floor. Ground this close to a wall must stay low enough
// that a jump cannot clear the wall.
inline double carry(double fromHeight)
{
    const double up = 420.0 / 980, down = std::sqrt(2 * (fromHeight + kJumpApex) / 980);
    return kGallop * (up + down);
}

// ---------------------------------------------------------------------------------------------
// Placement. A spot is occupied when another horse's centre is within kOccupied of it: two
// capsules and a clear stride between noses.

inline constexpr double kOccupied = 300;
inline constexpr int kNone = -1;

inline bool occupied(const Spot& s, std::span<const Point> horses)
{
    for (const Point& h : horses)
        if (genfield::dm::hypot(h.x - s.x, h.y - s.y) < kOccupied)
            return true;
    return false;
}

// Where a horse goes. `others` are the other horses in the field now; `claimed[i]` says whether
// another rider holds start i; `own` is the start this horse holds, or kNone.
//   1. its own start, if no one stands on it;
//   2. the first unclaimed, unoccupied start;
//   3. the first unoccupied return spot;
//   4. the first unoccupied start someone else holds but has ridden away from;
//   5. if every spot is occupied, the one whose nearest horse is furthest away.
inline int choose(std::span<const Point> others, const std::array<bool, kStarts>& claimed, int own = kNone)
{
    const auto all = spots();
    if (own >= 0 && own < int(kStarts) && !occupied(all[size_t(own)], others))
        return own;
    for (size_t i = 0; i < kStarts; ++i)
        if (!claimed[i] && !occupied(all[i], others))
            return int(i);
    for (size_t i = kStarts; i < kSpots; ++i)
        if (!occupied(all[i], others))
            return int(i);
    for (size_t i = 0; i < kStarts; ++i)
        if (!occupied(all[i], others))
            return int(i);
    int best = 0;
    double bestGap = -1;
    for (size_t i = 0; i < kSpots; ++i)
    {
        double gap = 1e300;
        for (const Point& h : others)
            gap = std::min(gap, genfield::dm::hypot(h.x - all[i].x, h.y - all[i].y));
        if (gap > bestGap)
            bestGap = gap, best = int(i);
    }
    return best;
}

// The spot within `tolerance` of (x, y), or kNone.
inline int spotAt(double x, double y, double tolerance = 150)
{
    const auto all = spots();
    for (size_t i = 0; i < kSpots; ++i)
        if (genfield::dm::hypot(x - all[i].x, y - all[i].y) < tolerance)
            return int(i);
    return kNone;
}

// ---------------------------------------------------------------------------------------------
// Rays toward each wall that cross no solid in the dressed meadow. Engine probes trace them in both
// settings: each must end on the arena wall at its inner face.

struct WallRay
{
    const char* name = "";
    double x = 0, y = 0;   // Start, on open ground.
    double dx = 0, dy = 0; // Unit direction toward the wall.
};

inline std::array<WallRay, 4> wallRays()
{
    return {{
        {"West", -4600, kWallRunY, -1, 0},
        {"East", 4600, 1500, 1, 0},
        {"North", 3000, 4600, 0, 1},
        {"South", 3600, -4600, 0, -1},
    }};
}

// ---------------------------------------------------------------------------------------------
// The layout, checked against a planned scene. A bare scene has no solids, so the same checks hold
// for both settings; tests.cpp runs them on both.

inline double segmentDistance(double px, double py, double ax, double ay, double bx, double by)
{
    const double dx = bx - ax, dy = by - ay, len2 = dx * dx + dy * dy;
    const double t = len2 > 0 ? std::clamp(((px - ax) * dx + (py - ay) * dy) / len2, 0.0, 1.0) : 0.0;
    return genfield::dm::hypot(px - ax - t * dx, py - ay - t * dy);
}

inline double laneDistance(const Lane& lane, double x, double y)
{
    double d = 1e300;
    for (size_t i = 0; i + 1 < lane.points.size(); ++i)
        d = std::min(d, segmentDistance(x, y, lane.points[i].x, lane.points[i].y, lane.points[i + 1].x, lane.points[i + 1].y));
    return d;
}

inline double slopeDegrees(const genfield::Field& f, double x, double y)
{
    return std::acos(std::clamp(genfield::sample(f, x, y).nz, -1.0, 1.0)) * 180 / review::kPi;
}

// Every point of a lane's band (centre line and both edges), every 25 cm.
template <class Visit>
void forLane(const Lane& lane, Visit&& visit)
{
    for (size_t i = 0; i + 1 < lane.points.size(); ++i)
    {
        const review::Waypoint &a = lane.points[i], &b = lane.points[i + 1];
        const double len = genfield::dm::hypot(b.x - a.x, b.y - a.y), nx = -(b.y - a.y) / len, ny = (b.x - a.x) / len;
        const int steps = std::max(1, int(len / 25));
        for (int k = 0; k <= steps; ++k)
            for (const double side : {-lane.halfWidth, 0.0, lane.halfWidth})
            {
                const double t = double(k) / steps;
                visit(a.x + t * (b.x - a.x) + side * nx, a.y + t * (b.y - a.y) + side * ny);
            }
    }
}

// Every point of a room, on a 25 cm grid.
template <class Visit>
void forRoom(const Room& r, Visit&& visit)
{
    for (double x = r.x - r.radius; x <= r.x + r.radius; x += 25)
        for (double y = r.y - r.radius; y <= r.y + r.radius; y += 25)
            if (genfield::dm::hypot(x - r.x, y - r.y) <= r.radius)
                visit(x, y);
}

// Solids only: biome solids and the farm. The arena walls are the limits, checked separately.
inline review::Nearest nearestObstacle(const review::Scene& s, double x, double y)
{
    review::Nearest n;
    for (const biome::Solid& solid : s.solids)
        if (const double d = biome::detail::distance(solid.footprint, x, y); d < n.distance)
            n = {d, std::string(biome::layerName(solid.layer)) + " " + std::to_string(solid.id)};
    for (const vista::Footprint& fp : s.farm.footprints)
        if (const double d = review::farmDistance(fp, x, y); d < n.distance)
            n = {d, "farm"};
    return n;
}

inline constexpr double kSpotClearance = review::kHorseReach + 60; // From a spot to any solid: 2 m.
inline constexpr double kLaneSlope = 25;                          // Degrees, well under the 44.8 walkable limit.
inline constexpr double kStartSlope = 5;

struct Report
{
    std::vector<std::string> problems;
    double laneClearance = 1e300; // Smallest distance from a lane band to a solid.
    double steepestLane = 0;      // Degrees.
    double nearWallHeight = 0;    // Highest ground a galloping jump could carry to a wall from.
};

inline Report inspect(const review::Scene& s)
{
    Report r;
    char line[200];
    auto add = [&](const char* fmt, auto... args) {
        std::snprintf(line, sizeof line, fmt, args...);
        r.problems.push_back(line);
    };
    const auto all = spots();
    const auto rs = rooms();
    const std::vector<Lane> ls = lanes();
    const genfield::Layout& l = s.field.layout;

    for (size_t i = 0; i < kSpots; ++i)
    {
        const Spot& p = all[i];
        const genfield::Sample at = genfield::sample(s.field, p.x, p.y);
        if (slopeDegrees(s.field, p.x, p.y) > kStartSlope)
            add("%s: slope %.1f degrees", p.name, slopeDegrees(s.field, p.x, p.y));
        if (at.path > 0)
            add("%s: on the path", p.name);
        if (const review::Nearest n = nearestObstacle(s, p.x, p.y); n.distance < kSpotClearance)
            add("%s: %.0f cm from %s", p.name, n.distance, n.what.c_str());
        if (kWallInner - std::max(std::abs(p.x), std::abs(p.y)) < kSpotClearance)
            add("%s: too close to a wall", p.name);
        for (size_t j = 0; j < i; ++j)
            if (genfield::dm::hypot(p.x - all[j].x, p.y - all[j].y) < kOccupied + 2 * kHorseRadius)
                add("%s: too close to %s", p.name, all[j].name);
        for (const Room& room : rs)
            if (genfield::dm::hypot(p.x - room.x, p.y - room.y) < room.radius + kSpotClearance)
                add("%s: inside the %s room", p.name, room.name);
        for (const Lane& lane : ls)
            if (laneDistance(lane, p.x, p.y) < lane.halfWidth + review::kHorseReach)
                add("%s: on the %s lane", p.name, lane.name);
        // Facing the cart, nose clear: the 4 m ahead of a start crosses no other start.
        if (i < kStarts)
        {
            const Room cart = cartRoom();
            const double toCart = std::atan2(cart.y - p.y, cart.x - p.x) * 180 / review::kPi;
            if (std::abs(toCart - p.yaw) > 5)
                add("%s: faces %.0f, the cart is at %.0f", p.name, p.yaw, toCart);
            const double a = review::radians(p.yaw), fx = genfield::dm::cos(a), fy = genfield::dm::sin(a);
            for (size_t j = 0; j < kSpots; ++j)
                if (j != i && segmentDistance(all[j].x, all[j].y, p.x, p.y, p.x + 400 * fx, p.y + 400 * fy) < 2 * kHorseRadius + 100)
                    add("%s: %s stands in front of its nose", p.name, all[j].name);
            // In sight of each other: no solid between any two starts.
            for (size_t j = 0; j < i; ++j)
                for (int k = 0; k <= 20; ++k)
                {
                    const double t = k / 20.0, x = p.x + t * (all[j].x - p.x), y = p.y + t * (all[j].y - p.y);
                    if (nearestObstacle(s, x, y).distance < kHorseRadius)
                    {
                        add("%s and %s: a solid stands between them", p.name, all[j].name);
                        break;
                    }
                }
        }
    }

    for (const Room& room : rs)
    {
        double steepest = 0;
        forRoom(room, [&](double x, double y) {
            steepest = std::max(steepest, slopeDegrees(s.field, x, y));
            if (kWallInner - std::max(std::abs(x), std::abs(y)) < review::kHorseReach)
                add("%s room: too close to a wall at (%.0f, %.0f)", room.name, x, y);
        });
        if (const review::Nearest n = nearestObstacle(s, room.x, room.y); n.distance < room.radius + review::kHorseReach)
            add("%s room: %.0f cm from %s", room.name, n.distance - room.radius, n.what.c_str());
        if (steepest > kLaneSlope)
            add("%s room: slope %.1f degrees", room.name, steepest);
        for (const Lane& lane : ls)
            if (laneDistance(lane, room.x, room.y) < room.radius + lane.halfWidth)
                add("%s room: overlaps the %s lane", room.name, lane.name);
        for (const auto& p : s.plans)
            for (const biome::Batch& b : p.batches)
                if (b.layer == biome::Understory)
                    for (const biome::Placed& i : b.items)
                        if (genfield::dm::hypot(i.x - room.x, i.y - room.y) < room.radius)
                        {
                            add("%s room: a shrub at (%.0f, %.0f)", room.name, i.x, i.y);
                            break;
                        }
    }
    for (size_t i = 0; i < rs.size(); ++i)
        for (size_t j = 0; j < i; ++j)
            if (genfield::dm::hypot(rs[i].x - rs[j].x, rs[i].y - rs[j].y) < rs[i].radius + rs[j].radius + 2 * review::kHorseReach)
                add("%s and %s rooms overlap", rs[i].name, rs[j].name);

    for (const Lane& lane : ls)
        forLane(lane, [&](double x, double y) {
            const review::Nearest n = nearestObstacle(s, x, y);
            r.laneClearance = std::min(r.laneClearance, n.distance);
            r.steepestLane = std::max(r.steepestLane, slopeDegrees(s.field, x, y));
            if (n.distance < review::kHorseReach)
                add("%s lane: %.0f cm from %s at (%.0f, %.0f)", lane.name, n.distance, n.what.c_str(), x, y);
            if (kWallInner - std::max(std::abs(x), std::abs(y)) < review::kHorseReach)
                add("%s lane: too close to a wall at (%.0f, %.0f)", lane.name, x, y);
        });
    if (r.steepestLane > kLaneSlope)
        add("the lanes reach %.1f degrees", r.steepestLane);

    // Limits: a galloping jump from any ground near a wall cannot clear it. Sample the whole arena
    // floor and field every 25 cm; the field ends at baseZ, the floor beyond is flat.
    const double highest = l.baseZ + l.hillHeight + 6 * l.relief;
    const double reach = carry(highest);
    for (double x = -kWallInner; x <= kWallInner; x += 25)
        for (double y = -kWallInner; y <= kWallInner; y += 25)
            if (kWallInner - std::max(std::abs(x), std::abs(y)) < reach)
            {
                const double z = genfield::surfaceHeight(s.field, x, y);
                r.nearWallHeight = std::max(r.nearWallHeight, z);
            }
    if (r.nearWallHeight + kJumpApex + 20 >= kWallTop)
        add("ground %.0f cm high within %.0f cm of a wall: a jump could clear it", r.nearWallHeight, reach);
    for (const WallRay& w : wallRays())
        for (double d = 0; d <= kWallInner - std::abs(w.dx ? w.x : w.y); d += 25)
            if (const review::Nearest n = nearestObstacle(s, w.x + d * w.dx, w.y + d * w.dy); n.distance < 50)
            {
                add("%s wall ray: crosses %s", w.name, n.what.c_str());
                break;
            }
    return r;
}

// The bare setting: the same field with no biome or farm.
inline review::Scene bare()
{
    review::Scene s;
    s.field = field();
    if (std::string e = genfield::validate(s.field); !e.empty())
        s.error = e;
    return s;
}

// ---------------------------------------------------------------------------------------------
// The record a session is filed with.

inline constexpr const char* kDressedFeatures = "Paddock,MeadowLight,MeadowBackdrop";

inline std::string record(const review::Scene& s, const Report& r, bool dressed)
{
    std::string out;
    char line[256];
    auto add = [&](const char* fmt, auto... args) {
        std::snprintf(line, sizeof line, fmt, args...);
        out += line;
        out += '\n';
    };
    const genfield::Layout& l = s.field.layout;
    add("Paddock v%u (%s): MeadowReview v%u field, seed %llu, %dx%d patches from (%.0f, %.0f)", kVersion, dressed ? "dressed" : "bare",
        review::kVersion, (unsigned long long)s.field.seed, l.patchesX, l.patchesY, l.originX, l.originY);
    if (dressed && !s.plans.empty())
        add("biome %s, %zu clearings, %zu solids, digest %016llx; farm at (%.0f, %.0f)", s.recipe.from.name.c_str(), s.recipe.overrides.size(),
            s.solids.size(), (unsigned long long)biome::digest(s.solids, s.field.seed), review::farmPlace().x, review::farmPlace().y);
    else if (dressed)
        add("biome %s, %zu clearings (BiomeRecipes logs the solid digest); farm at (%.0f, %.0f)", s.recipe.from.name.c_str(),
            s.recipe.overrides.size(), review::farmPlace().x, review::farmPlace().y);
    else
        add("%s", "bare: ground only, no biome or farm");
    for (const Spot& p : spots())
        add("%s: (%.0f, %.0f, %.0f) yaw %.0f, slope %.1f", p.name, p.x, p.y, genfield::surfaceHeight(s.field, p.x, p.y), p.yaw,
            slopeDegrees(s.field, p.x, p.y));
    for (const Room& room : rooms())
        add("%s room: (%.0f, %.0f) radius %.0f", room.name, room.x, room.y, room.radius);
    for (const Lane& lane : lanes())
    {
        std::string pts;
        for (const auto& w : lane.points)
            pts += " " + std::string(w.name) + "(" + std::to_string(int(w.x)) + "," + std::to_string(int(w.y)) + ")";
        add("%s lane, half width %.0f:%s", lane.name, lane.halfWidth, pts.c_str());
    }
    if (!dressed)
        add("lanes: steepest %.1f degrees, no solids", r.steepestLane);
    else if (s.plans.empty())
        add("lanes: steepest %.1f degrees; solids are planned by each peer (build/paddock checks their clearance)", r.steepestLane);
    else
        add("lanes: steepest %.1f degrees, nearest solid %.0f cm", r.steepestLane, r.laneClearance);
    add("limits: walls at +-%.0f, %.0f cm tall; highest ground in jumping reach of a wall %.0f cm; return past +-%.0f or %.0f cm under the "
        "ground",
        kWallInner, kWallTop, r.nearWallHeight, kBeyondWall, kBelowGround);
    return out;
}

} // namespace paddock

GENFIELD_EXACT_END
