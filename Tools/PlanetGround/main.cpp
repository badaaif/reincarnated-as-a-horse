// Debug readout and preview export for planet ground.
//
//   build/planet-ground sample [--seed 73] [--depth 4] [--step 240] [--at FACE U V] [X Y]
//   build/planet-ground obj OUT.obj [same options]
//   build/planet-ground biome [Preset[:Preset]] [same options]
//   build/planet-ground field-obj fixed|arena OUT.obj [same options]
//   build/planet-ground biome-csv fixed|arena [Preset[:Preset]] [same options]
//
// Without --at, the anchor is the temperate cell PlanetGround picks. X and Y are world cm on the
// anchor's face; they default to the middle of the two patches. `obj` writes the generation field's
// fixed test fixture and the planet patches 15 m beside it, each with its marker layer, in Blender
// metres with Y flipped and the planet patches lowered to the fixture's height. `biome` plans one
// BiomeRecipes preset (default AlpineMeadow, or a blend A:B along the field) on the fixed field, on
// the planet patches and on their arena framing, and prints the counts per layer. `field-obj` and
// `biome-csv` write the fixed field or the arena framing and its plan in the formats
// Tools/BiomeRecipes/preview.py reads, so both render from the same camera.
#include "Features/BiomeRecipes/BiomeRecipes.h"
#include "Features/PlanetGround/PlanetGround.h"
#include <cstdio>
#include <cstring>
#include <string>

using namespace planetground;

static void write(FILE* out, const genfield::Field& f, double dy, double dz, size_t& base)
{
    const genfield::Surface s = genfield::build(f, genfield::fixtureRegion(f));
    const double ox = f.layout.originX, oy = f.layout.originY;
    auto vertex = [&](double x, double y, double z, genfield::Rgb c) {
        // Both fields are shown at the fixture's place: subtract each field's own origin.
        std::fprintf(out, "v %.4f %.4f %.4f %.4f %.4f %.4f\n", (x - ox + 1000) / 100, -(y - oy + 100 + dy) / 100, (z + dz) / 100,
                     c.r / 255.0, c.g / 255.0, c.b / 255.0);
    };
    for (const auto& v : s.vertices)
        vertex(v.x, v.y, v.z, v.colour);
    for (size_t t = 0; t < s.vertices.size(); t += 3)
        std::fprintf(out, "f %zu %zu %zu\n", base + t + 1, base + t + 3, base + t + 2);
    base += s.vertices.size();
    const genfield::Layer markers{genfield::layerId("Markers"), 70};
    for (int px = 0; px < f.layout.patchesX; ++px)
        for (const auto& c : genfield::candidates(f, markers, {px, 0}).items)
        {
            const genfield::Rgb tint = px ? genfield::Rgb{60, 70, 140} : genfield::Rgb{150, 40, 40};
            for (int k = 0; k < 8; ++k)
                vertex(c.x + (k & 1 ? 6 : -6), c.y + (k & 2 ? 6 : -6), c.z + (k & 4 ? 12 : 0), tint);
            const int quads[6][4] = {{0, 2, 3, 1}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 6, 7, 3}, {0, 4, 6, 2}, {1, 3, 7, 5}};
            for (auto& q : quads)
                std::fprintf(out, "f %zu %zu %zu %zu\n", base + q[0] + 1, base + q[1] + 1, base + q[2] + 1, base + q[3] + 1);
            base += 8;
        }
}

int main(int argc, char** argv)
{
    uint32_t seed = 73;
    int depth = 4, step = 240;
    bool at = false;
    Anchor anchor;
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i)
    {
        if (!std::strcmp(argv[i], "--seed") && i + 1 < argc)
            seed = uint32_t(std::strtoul(argv[++i], nullptr, 10));
        else if (!std::strcmp(argv[i], "--depth") && i + 1 < argc)
            depth = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--step") && i + 1 < argc)
            step = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--at") && i + 3 < argc)
            at = true, anchor = {std::atoi(argv[i + 1]), std::atof(argv[i + 2]), std::atof(argv[i + 3])}, i += 3;
        else
            args.push_back(argv[i]);
    }
    const Snapshot snap = simulate(seed, depth, step);
    if (!at)
        anchor = temperate(snap);
    const Placed placed = place(snap, anchor);
    if (!placed.ok())
        return std::fprintf(stderr, "%s\n", placed.error.c_str()), 1;
    const genfield::Field& f = placed.field;
    if (!args.empty() && args[0] == "sample")
    {
        const double x = args.size() >= 3 ? std::stod(args[1]) : f.layout.originX + 1000;
        const double y = args.size() >= 3 ? std::stod(args[2]) : f.layout.originY + 500;
        const Readout r = static_cast<const Ground&>(*f.ground).readout(x, y);
        const genfield::Sample s = genfield::sample(f, x, y);
        std::printf("seed %u step %d face %d u %.7f v %.7f cell %d\n", seed, step, r.surface.face, r.surface.u, r.surface.v, r.cell);
        std::printf("elevation %.1f m, temperature %.1f C, mean rain %.3f, soil %.2f, groundwater %.2f, plants %.2f, sediment %.1f\n",
                    r.elevation, r.temperature, r.meanRain, r.soil, r.groundwater, r.plants, r.sediment);
        std::printf("world Z %.1f cm (fine relief %.1f), normal %.3f %.3f %.3f, soil %.2f, wetness %.2f, exclusion %.2f\n", s.height, r.relief,
                    s.nx, s.ny, s.nz, s.soil, s.wetness, s.exclusion);
        return 0;
    }
    const bool exportField = args.size() == 3 && args[0] == "field-obj", exportPlan = args.size() >= 2 && args[0] == "biome-csv";
    if (exportField || exportPlan)
    {
        if (args[1] != "fixed" && args[1] != "arena")
            return std::fprintf(stderr, "say fixed or arena\n"), 2;
        const genfield::Field chosen = args[1] == "arena" ? toArena(f) : genfield::Field{};
        if (exportField)
        {
            const genfield::Surface s = genfield::build(chosen, genfield::fixtureRegion(chosen));
            FILE* out = std::fopen(args[2].c_str(), "w");
            if (!s.ok() || !out)
                return std::fprintf(stderr, "cannot write %s\n", args[2].c_str()), 1;
            std::fprintf(out, "o Field\n");
            for (const genfield::Vertex& v : s.vertices)
                std::fprintf(out, "v %.4f %.4f %.4f %.4f %.4f %.4f\n", v.x / 100, -v.y / 100, v.z / 100, v.colour.r / 255.0, v.colour.g / 255.0,
                             v.colour.b / 255.0);
            for (size_t t = 0; t < s.vertices.size(); t += 3)
                std::fprintf(out, "f %zu %zu %zu\n", t + 1, t + 3, t + 2);
            std::fclose(out);
            return 0;
        }
        const auto preset = biome::presetByName(args.size() >= 3 ? args[2] : "AlpineMeadow");
        if (!preset)
            return std::fprintf(stderr, "unknown preset\n"), 2;
        std::printf("batch,id,x,y,z,yaw,sx,sy,sz\n");
        for (const auto& p : biome::planArea(chosen, biome::single(*preset), {0, 0}, {chosen.layout.patchesX - 1, chosen.layout.patchesY - 1}))
            for (const auto& bt : p.batches)
                for (const auto& i : bt.items)
                    std::printf("%s,%016llx,%.2f,%.2f,%.2f,%.2f,%.3f,%.3f,%.3f\n", bt.name.c_str(), (unsigned long long)i.id, i.x, i.y, i.z, i.yaw,
                                i.scale[0], i.scale[1], i.scale[2]);
        return 0;
    }
    if (!args.empty() && args[0] == "biome")
    {
        const std::string name = args.size() >= 2 ? args[1] : "AlpineMeadow";
        const size_t colon = name.find(':');
        const auto from = biome::presetByName(name.substr(0, colon));
        const auto to = colon == std::string::npos ? std::optional<biome::Preset>() : biome::presetByName(name.substr(colon + 1));
        if (!from || (colon != std::string::npos && !to))
            return std::fprintf(stderr, "unknown preset %s\n", name.c_str()), 2;
        const biome::Recipe recipe = to ? biome::transect(*from, *to, 600, 1400) : biome::single(*from);
        auto report = [&](const char* label, const genfield::Field& field) {
            std::printf("%-8s", label);
            const auto plans = biome::planArea(field, recipe, {0, 0}, {field.layout.patchesX - 1, field.layout.patchesY - 1});
            size_t solids = 0;
            for (int l = 0; l < biome::LayerCount; ++l)
            {
                size_t n = 0;
                for (const auto& p : plans)
                    n += p.count(biome::Layer(l));
                std::printf(" %s %zu", biome::layerName(biome::Layer(l)), n);
            }
            for (const auto& p : plans)
            {
                if (!p.ok())
                    return void(std::printf(" error: %s\n", p.error.c_str()));
                solids += p.solids.size();
            }
            std::printf(" | solids %zu\n", solids);
        };
        std::printf("%s, seed %u step %d, anchor face %d u %.5f v %.5f, world %016llx\n", name.c_str(), seed, step, anchor.face, anchor.u,
                    anchor.v, (unsigned long long)digest(snap));
        report("fixed", genfield::Field{});
        report("planet", f);
        report("arena", toArena(f));
        return 0;
    }
    if (args.size() == 2 && args[0] == "obj")
    {
        FILE* out = std::fopen(args[1].c_str(), "w");
        if (!out)
            return std::fprintf(stderr, "cannot write %s\n", args[1].c_str()), 1;
        size_t base = 0;
        std::fprintf(out, "o Fixture\n");
        write(out, genfield::Field{}, 0, 0, base);
        const genfield::Surface s = genfield::build(f, genfield::fixtureRegion(f));
        double low = 1e18;
        for (double h : s.heights)
            low = std::min(low, h);
        std::fprintf(out, "o Planet\n");
        write(out, f, 1500, f.layout.baseZ - low, base);
        std::fclose(out);
        std::printf("wrote %s: fixture and planet patches at face %d u %.5f v %.5f\n", args[1].c_str(), anchor.face, anchor.u, anchor.v);
        return 0;
    }
    std::fprintf(stderr, "usage: planet-ground sample [X Y] | obj OUT.obj | biome [Preset[:Preset]]   [--seed N] [--depth N] [--step N] [--at FACE U V]\n");
    return 2;
}
