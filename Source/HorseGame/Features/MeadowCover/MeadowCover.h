#pragma once
// MeadowCover: grass and wildflowers planned from the generation field. Plain C++20 with no Unreal
// types, so Tools/MeadowCover/tests.cpp runs it offline and every peer plans the same instances.
//
// Callers choose a Preset and ask for one patch at a time. They get back batched instance
// transforms keyed by an opaque clump index. Which blades a clump has, and which mesh draws it,
// stay inside the adapter (MeadowCoverActor.cpp) and the art script (Tools/MeadowCover/clumps.py).
//
// Grass and flowers draw from separate field layers, so turning flowers off, or changing their
// density, leaves every grass instance where it was.
#include "Features/GenerationField/Field.h"

// Placement thresholds must round the same on every peer: no FMA contraction (DetMath.h).
GENFIELD_EXACT_BEGIN

namespace meadow
{

// Clumps the art script exports. Grass clumps come in a lush and a dry colouring of the same blades.
enum Clump : uint8_t
{
    FineGrass,   // short, dense, upright
    ArchedGrass, // tall, curving outward
    BroadGrass,  // low and wide
    SeedGrass,   // thin stems with seed heads, commoner when dry
    WhiteFlowers,
    YellowFlowers,
    ClumpCount
};

inline constexpr int kGrassClumps = 4;

struct Preset
{
    const char* name = "Lush";
    bool dry = false;          // Selects the dry colouring of every grass clump.
    double grassSpacing = 24;  // Candidate cell for grass, cm.
    double grassDensity = 0.9; // Chance a candidate grows on ideal ground.
    double moisture = 1.0;     // How strongly wetness raises density (0 ignores it).
    double flowerSpacing = 32; // Candidate cell for flowers, cm.
    double flowerDensity = 0.7;
    double driftSize = 260;    // Wavelength of flower drifts, cm.
    double driftCover = 0.32;  // Share of the meadow inside a drift.
    double clumpWeights[kGrassClumps] = {0.38, 0.27, 0.25, 0.10};
    double minScale = 0.75, maxScale = 1.3;
    bool flowers = true;
};

inline Preset lush() { return {}; }

inline Preset dry()
{
    Preset p;
    p.name = "Dry";
    p.dry = true;
    p.grassSpacing = 34;
    p.grassDensity = 0.75;
    p.moisture = 1.6;
    p.flowerDensity = 0.25;
    p.driftCover = 0.12;
    p.clumpWeights[0] = 0.3, p.clumpWeights[1] = 0.12, p.clumpWeights[2] = 0.18, p.clumpWeights[3] = 0.4;
    p.minScale = 0.6, p.maxScale = 1.05;
    return p;
}

struct Instance
{
    uint64_t id = 0; // The field candidate's stable id.
    float x = 0, y = 0, z = 0;
    float yaw = 0;   // Degrees about +Z.
    float scale = 1;
    bool operator==(const Instance&) const = default;
};

struct PatchCover
{
    std::string error;
    genfield::PatchId patch;
    std::vector<Instance> clumps[ClumpCount]; // Batched by clump, each in candidate order.
    bool ok() const { return error.empty(); }
    size_t count() const
    {
        size_t n = 0;
        for (const auto& c : clumps)
            n += c.size();
        return n;
    }
};

// No hard exclusion and no track. The shoulders thin by weight in suitability().
inline genfield::Layer grassLayer(const Preset& p) { return {genfield::layerId("MeadowGrass"), p.grassSpacing, 0.55, 0.0, 0.82}; }

namespace detail
{
inline uint32_t pick(genfield::Random& r, const double* weights, int n)
{
    double total = 0;
    for (int i = 0; i < n; ++i)
        total += weights[i];
    double roll = r.uniform() * total;
    for (int i = 0; i < n; ++i)
        if ((roll -= weights[i]) < 0)
            return uint32_t(i);
    return uint32_t(n - 1);
}

inline Instance place(const genfield::Candidate& c, genfield::Random& r, const Preset& p)
{
    Instance out;
    out.id = c.id;
    out.x = float(c.x), out.y = float(c.y), out.z = float(c.z);
    out.yaw = float(360 * r.uniform());
    out.scale = float(p.minScale + (p.maxScale - p.minScale) * r.uniform());
    return out;
}

// Ground suits grass: wetter is denser, steep faces and the path shoulder thin it out.
inline double suitability(const genfield::Sample& s, const Preset& p)
{
    const double wet = genfield::dm::pow(0.35 + 0.65 * s.wetness, p.moisture);
    const double slope = genfield::detail::smoothstep(0.82, 0.95, s.nz);
    const double shoulder = 1 - genfield::detail::smoothstep(0.05, 0.55, s.path);
    return wet * slope * shoulder;
}
} // namespace detail

inline PatchCover plan(const genfield::Field& f, const Preset& p, genfield::PatchId patch)
{
    PatchCover out;
    out.patch = patch;
    if (!(p.grassSpacing >= 10 && p.flowerSpacing >= 10 && p.driftSize > 0 && p.minScale > 0 && p.maxScale >= p.minScale))
        return out.error = "preset spacing must be at least 10 cm and scales positive", out;
    // Grass. Each candidate's own stream decides whether it grows, its clump, yaw and scale.
    const genfield::Placement grass = genfield::candidates(f, grassLayer(p), patch);
    if (!grass.ok())
        return out.error = grass.error, out;
    for (const genfield::Candidate& c : grass.items)
    {
        genfield::Random r{genfield::mix(c.id ^ 0x6D656164u)};
        if (r.uniform() >= p.grassDensity * detail::suitability(c.at, p))
            continue;
        const uint32_t clump = detail::pick(r, p.clumpWeights, kGrassClumps);
        out.clumps[clump].push_back(detail::place(c, r, p));
    }
    if (!p.flowers)
        return out;
    // Flowers gather in drifts: a low-frequency field picks the drifts, a second picks their colour,
    // so each drift is mostly one colour and drifts cross patch edges without a seam.
    const genfield::Layer flowerLayer{genfield::layerId("MeadowFlowers"), p.flowerSpacing, 0.3, 0.0, 0.85};
    const genfield::Placement flowers = genfield::candidates(f, flowerLayer, patch);
    if (!flowers.ok())
        return out.error = flowers.error, out;
    const uint32_t driftChannel = genfield::layerId("MeadowDrift"), colourChannel = genfield::layerId("MeadowDriftColour");
    for (const genfield::Candidate& c : flowers.items)
    {
        const double drift = genfield::detail::noise(f, driftChannel, c.x, c.y, p.driftSize);
        const double inside = genfield::detail::smoothstep(1 - p.driftCover - 0.08, 1 - p.driftCover + 0.08, drift);
        genfield::Random r{genfield::mix(c.id ^ 0x666C6F77u)};
        if (r.uniform() >= p.flowerDensity * inside * (0.5 + 0.5 * c.at.wetness))
            continue;
        const bool white = genfield::detail::noise(f, colourChannel, c.x, c.y, p.driftSize * 0.9) < 0.5;
        out.clumps[white ? WhiteFlowers : YellowFlowers].push_back(detail::place(c, r, p));
    }
    return out;
}

} // namespace meadow

GENFIELD_EXACT_END
