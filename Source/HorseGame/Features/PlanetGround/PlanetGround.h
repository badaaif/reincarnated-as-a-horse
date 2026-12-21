#pragma once
// PlanetGround: generation-field ground sampled from a planet simulation snapshot. Plain C++20 on
// top of Field.h and the Planet experiment's headers, so Tools/PlanetGround runs it offline.
//
// Snapshot  An immutable planet::World at one step. Sampling never ticks or edits it, so every
//           patch built from one snapshot sees the same world, including applied edits.
// Surface   A cube face and face coordinates (u, v) in [-1, 1], mapped to the sphere by
//           planet::cube. These are the stable surface coordinates: a point keeps them whichever
//           patch, anchor or snapshot samples it.
// Units     World X = u · S and world Y = v · S in centimetres, with S = radius in cm, so one world
//           centimetre is one real centimetre at the face centre. The stretch grows towards the
//           face edges (about 2.8 times across the face at the corners). +X follows u, +Y follows v
//           and +Z points away from the planet. Faces 0–2 appear mirrored compared with the
//           simulation's right-handed frame, because Unreal is left-handed.
// Height    World Z = baseZ + elevation (m) · 100 · reliefScale + fine relief. Elevation is the
//           simulation's interpolated cell height (sea level 0). Fine relief is value noise on
//           the sphere itself, so it is continuous across cube-face edges. Its amplitude rises
//           with elevation and falls with sediment.
// Weights   soil from cell soil (0.5–1 maps to 0–1), wetness from mean rain and groundwater,
//           exclusion 1 below sea level, path 0. Each gets a little fine noise.
// Identity  Placement candidates come from Field.h. Their ids use world cells, which are face
//           coordinates, so they are tied to the surface. Height and weights may change between
//           snapshots; x, y and id do not.
#include "Features/GenerationField/Field.h"
#include "Features/Planet/World.h"

// Placement thresholds must round the same on every peer: no FMA contraction (DetMath.h).
GENFIELD_EXACT_BEGIN

namespace planetground
{

inline constexpr uint32_t kSimulationVersion = 2; // Matches Planet-v2 journals and checkpoints.

struct Snapshot
{
    std::shared_ptr<const planet::World> world;
    uint32_t seed = 0;
    uint32_t version = kSimulationVersion;
    int step = 0;
};

// Runs a fresh simulation to an absolute step. The result is shared and never changes.
inline Snapshot simulate(uint32_t seed, int depth, int step)
{
    auto world = std::make_shared<planet::World>(seed, depth);
    while (world->step < step)
        world->tick();
    return {world, seed, kSimulationVersion, step};
}

struct Anchor
{
    int face = 0;
    double u = 0, v = 0;
};

struct Scale
{
    double radiusMetres = 6371000; // A whole number of 10 m, so faces hold whole 10 m patches.
    double reliefScale = 1;        // Multiplies simulated elevation.
    double fineRelief = 1;         // Multiplies fine relief.
};

inline double cmPerFaceUnit(const Scale& s) { return s.radiusMetres * 100; }

// The face and face coordinates of a direction.
inline Anchor surfaceOf(planet::V p)
{
    const double ax = std::abs(p.x), ay = std::abs(p.y), az = std::abs(p.z);
    if (ax >= ay && ax >= az)
        return {p.x > 0 ? 0 : 3, p.y / p.x, p.z / p.x};
    if (ay >= az)
        return {p.y > 0 ? 1 : 4, p.z / p.y, p.x / p.y};
    return {p.z > 0 ? 2 : 5, p.x / p.z, p.y / p.z};
}

namespace detail
{
// Value noise in [0, 1] on a 3D lattice, keyed like genfield::key.
inline double noise3(uint64_t seed, uint32_t channel, double x, double y, double z)
{
    const double fx = std::floor(x), fy = std::floor(y), fz = std::floor(z);
    const auto ix = static_cast<int64_t>(fx), iy = static_cast<int64_t>(fy), iz = static_cast<int64_t>(fz);
    auto fade = [](double t) { return t * t * t * (t * (t * 6 - 15) + 10); };
    const double tx = fade(x - fx), ty = fade(y - fy), tz = fade(z - fz);
    auto at = [&](int64_t a, int64_t b, int64_t c) {
        uint64_t h = genfield::mix(seed ^ genfield::mix(channel));
        h = genfield::mix(h ^ static_cast<uint64_t>(a));
        h = genfield::mix(h ^ static_cast<uint64_t>(b));
        return genfield::unit(genfield::mix(h ^ static_cast<uint64_t>(c)));
    };
    auto lerp = [](double a, double b, double t) { return a + (b - a) * t; };
    const double x00 = lerp(at(ix, iy, iz), at(ix + 1, iy, iz), tx), x10 = lerp(at(ix, iy + 1, iz), at(ix + 1, iy + 1, iz), tx);
    const double x01 = lerp(at(ix, iy, iz + 1), at(ix + 1, iy, iz + 1), tx), x11 = lerp(at(ix, iy + 1, iz + 1), at(ix + 1, iy + 1, iz + 1), tx);
    return lerp(lerp(x00, x10, ty), lerp(x01, x11, ty), tz);
}
inline constexpr uint32_t kFineA = genfield::layerId("planet.fineA"), kFineB = genfield::layerId("planet.fineB"),
                          kSoilJitter = genfield::layerId("planet.soil"), kWetJitter = genfield::layerId("planet.wet");
} // namespace detail

// What the simulation says at one point, for the debug readout.
struct Readout
{
    Anchor surface;
    int cell = -1;
    double elevation = 0, temperature = 0, meanRain = 0, soil = 0, groundwater = 0, plants = 0, sediment = 0;
    double relief = 0; // Fine relief, cm.
};

class Ground final : public genfield::Ground
{
public:
    Ground(Snapshot snapshot, int face, Scale scale, double baseZ)
        : Snap(std::move(snapshot)), Face(face), Size(scale), Base(baseZ), S(cmPerFaceUnit(scale))
    {
    }

    planet::V direction(double x, double y) const { return planet::cube(Face, x / S, y / S); }

    double height(double x, double y) const override
    {
        const planet::V p = direction(x, y);
        return Base + field(p, &planet::Cell::h) * 100 * Size.reliefScale + relief(p);
    }

    void weights(double x, double y, genfield::Sample& out) const override
    {
        const planet::V p = direction(x, y);
        const double fine = detail::noise3(Snap.seed, detail::kSoilJitter, p.x * S / 900, p.y * S / 900, p.z * S / 900) - 0.5;
        const double wetFine = detail::noise3(Snap.seed, detail::kWetJitter, p.x * S / 700, p.y * S / 700, p.z * S / 700) - 0.5;
        out.soil = genfield::detail::clamp01((field(p, &planet::Cell::soil) - 0.5) * 2 + 0.3 * fine);
        const double rain = field(p, &planet::Cell::meanRain), ground = field(p, &planet::Cell::ground);
        out.wetness = genfield::detail::clamp01(0.55 * rain / 0.45 + 0.45 * ground + 0.3 * wetFine);
        out.exclusion = 1 - genfield::detail::smoothstep(-2, 2, field(p, &planet::Cell::h));
        out.path = 0;
    }

    Readout readout(double x, double y) const
    {
        const planet::V p = direction(x, y);
        Readout r;
        r.surface = surfaceOf(p);
        r.cell = Snap.world->grid.nearest(p);
        r.elevation = field(p, &planet::Cell::h);
        r.temperature = field(p, &planet::Cell::temp);
        r.meanRain = field(p, &planet::Cell::meanRain);
        r.soil = field(p, &planet::Cell::soil);
        r.groundwater = field(p, &planet::Cell::ground);
        r.plants = field(p, &planet::Cell::plants);
        r.sediment = field(p, &planet::Cell::sediment);
        r.relief = relief(p);
        return r;
    }

    const Snapshot& snapshot() const { return Snap; }
    int face() const { return Face; }

private:
    double field(planet::V p, double planet::Cell::*member) const
    {
        const planet::World& w = *Snap.world;
        return w.grid.field(p, [&](int i) { return w.cells[size_t(i)].*member; });
    }

    // Up to about a metre of broad swells and a few centimetres of facets, rougher on high
    // rock and smoother on deep sediment.
    double relief(planet::V p) const
    {
        const double rugged = genfield::detail::clamp01(field(p, &planet::Cell::h) / 2500);
        const double smooth = genfield::detail::clamp01(field(p, &planet::Cell::sediment) / 60);
        const double amplitude = Size.fineRelief * (40 + 60 * rugged) * (1 - 0.4 * smooth);
        const double a = detail::noise3(Snap.seed, detail::kFineA, p.x * S / 600, p.y * S / 600, p.z * S / 600);
        const double b = detail::noise3(Snap.seed, detail::kFineB, p.x * S / 180, p.y * S / 180, p.z * S / 180);
        return amplitude * (0.8 * a + 0.2 * b);
    }

    Snapshot Snap;
    int Face;
    Scale Size;
    double Base;
    double S;
};

struct Placed
{
    std::string error;
    genfield::Field field;
    bool ok() const { return error.empty(); }
};

// A generation field whose patch (0, 0) is the whole patch containing the anchor. Patches line up
// with the face lattice, so neighbouring anchors share patches, ids and edges.
inline Placed place(const Snapshot& snapshot, const Anchor& anchor, const Scale& scale = {}, int patchesX = 2, int patchesY = 1)
{
    Placed out;
    if (!snapshot.world || snapshot.world->size() == 0)
        return out.error = "the snapshot has no world", out;
    if (anchor.face < 0 || anchor.face > 5 || !(std::abs(anchor.u) <= 1) || !(std::abs(anchor.v) <= 1))
        return out.error = "the anchor needs a face from 0 to 5 and coordinates within [-1, 1]", out;
    if (!(scale.radiusMetres >= 1000) || std::fmod(scale.radiusMetres, 10) != 0 || !std::isfinite(scale.reliefScale) ||
        !std::isfinite(scale.fineRelief))
        return out.error = "the radius must be a whole number of 10 m, at least 1 km", out;
    genfield::Field& f = out.field;
    f.seed = snapshot.seed;
    f.layout.patchesX = patchesX, f.layout.patchesY = patchesY;
    const double S = cmPerFaceUnit(scale), size = f.layout.patchSize;
    // Keep the patches on this face: the last patch must end at or before the face edge.
    const double last = S - size * std::max(patchesX, patchesY);
    f.layout.originX = std::floor(std::clamp(anchor.u * S, -S, last) / size) * size;
    f.layout.originY = std::floor(std::clamp(anchor.v * S, -S, last) / size) * size;
    f.ground = std::make_shared<Ground>(snapshot, anchor.face, scale, f.layout.baseZ);
    if (std::string e = genfield::validate(f); !e.empty())
        return out.error = e, out;
    return out;
}

// A temperate, moist, low-lying land cell near a face centre, where the cube mapping stretches
// least: the first place to ride. Ties go to the lower index.
inline Anchor temperate(const Snapshot& snapshot)
{
    const planet::World& w = *snapshot.world;
    int best = -1;
    double score = -1e9;
    for (int i = 0; i < w.size(); ++i)
    {
        const planet::Cell& c = w.cells[size_t(i)];
        if (c.h < 20 || c.h > 1500 || c.temp < 6 || c.temp > 18)
            continue;
        const Anchor a = surfaceOf(w.grid.points[size_t(i)]);
        const double s = c.meanRain - std::abs(c.temp - 12) * 0.02 - c.h * 0.0001 - 0.3 * std::max(std::abs(a.u), std::abs(a.v));
        if (s > score)
            score = s, best = i;
    }
    return surfaceOf(w.grid.points[size_t(best < 0 ? 0 : best)]);
}

} // namespace planetground

GENFIELD_EXACT_END
