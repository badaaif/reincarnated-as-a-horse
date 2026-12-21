// Prints a biome plan's counts per layer and batch, or writes its pieces as CSV for previews.
//   build/biome-recipes [Preset|Preset:Preset] [seed] [patchesXxY] [csv]
//   build/biome-recipes obj OUT.obj [seed] [patchesXxY]
// A pair blends the first into the second along the field's U, from 25% to 75% of its width.
// `obj` writes the bare field surface with vertex colours, in Blender metres (Y flipped), for
// Tools/BiomeRecipes/preview.py.
#include "Features/BiomeRecipes/BiomeRecipes.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>

int main(int argc, char** argv)
{
    const std::string which = argc > 1 ? argv[1] : "AlpineMeadow";
    const int shift = which == "obj" ? 1 : 0;
    genfield::Field f;
    if (argc > 2 + shift)
        f.seed = std::strtoull(argv[2 + shift], nullptr, 10);
    if (argc > 3 + shift && std::sscanf(argv[3 + shift], "%dx%d", &f.layout.patchesX, &f.layout.patchesY) != 2)
        return std::fprintf(stderr, "patches must look like 2x1\n"), 2;
    if (shift)
    {
        const genfield::Surface s = genfield::build(f, genfield::fixtureRegion(f));
        FILE* out = argc > 2 ? std::fopen(argv[2], "w") : nullptr;
        if (!s.ok() || !out)
            return std::fprintf(stderr, "usage: biome-recipes obj OUT.obj [seed] [patches]\n"), 1;
        std::fprintf(out, "o Field\n");
        for (const genfield::Vertex& v : s.vertices)
            std::fprintf(out, "v %.4f %.4f %.4f %.4f %.4f %.4f\n", v.x / 100, -v.y / 100, v.z / 100, v.colour.r / 255.0, v.colour.g / 255.0,
                         v.colour.b / 255.0);
        for (size_t t = 0; t < s.vertices.size(); t += 3)
            std::fprintf(out, "f %zu %zu %zu\n", t + 1, t + 3, t + 2);
        std::fclose(out);
        return 0;
    }
    const bool csv = argc > 4 && std::string(argv[4]) == "csv";
    biome::Recipe r;
    const size_t colon = which.find(':');
    const auto a = biome::presetByName(which.substr(0, colon));
    const auto b = colon == std::string::npos ? std::nullopt : biome::presetByName(which.substr(colon + 1));
    if (!a || (colon != std::string::npos && !b))
        return std::fprintf(stderr, "presets: AlpineMeadow, PineForest, DryGrassland\n"), 2;
    const double width = f.layout.patchesX * f.layout.patchSize;
    r = b ? biome::transect(*a, *b, 0.25 * width, 0.75 * width, {biome::vista()}) : biome::single(*a, {biome::vista()});
    const auto start = std::chrono::steady_clock::now();
    const auto plans = biome::planArea(f, r, {0, 0}, {f.layout.patchesX - 1, f.layout.patchesY - 1});
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    if (csv)
    {
        std::printf("batch,id,x,y,z,yaw,sx,sy,sz\n");
        for (const auto& p : plans)
            for (const auto& bt : p.batches)
                for (const auto& i : bt.items)
                    std::printf("%s,%016llx,%.2f,%.2f,%.2f,%.2f,%.3f,%.3f,%.3f\n", bt.name.c_str(), (unsigned long long)i.id, i.x, i.y, i.z, i.yaw,
                                i.scale[0], i.scale[1], i.scale[2]);
        return 0;
    }
    biome::LayerStats total[biome::LayerCount];
    std::vector<biome::Solid> solids;
    double canopy = 0;
    for (const auto& p : plans)
    {
        if (!p.ok())
            return std::fprintf(stderr, "%s\n", p.error.c_str()), 1;
        for (int l = 0; l < biome::LayerCount; ++l)
        {
            total[l].planned += p.layers[l].planned, total[l].kept += p.layers[l].kept;
            for (int k = 0; k < biome::ReasonCount; ++k)
                total[l].rejected[k] += p.layers[l].rejected[k];
        }
        solids.insert(solids.end(), p.solids.begin(), p.solids.end());
        canopy += p.canopy / double(plans.size());
    }
    std::printf("%s seed %llu, %dx%d patches, %.0f ms: %zu solids, canopy %.0f%%, digest %016llx\n", which.c_str(), (unsigned long long)f.seed,
                f.layout.patchesX, f.layout.patchesY, ms, solids.size(), 100 * canopy, (unsigned long long)biome::digest(solids, f.seed));
    for (int l = 0; l < biome::LayerCount; ++l)
    {
        std::printf("  %-10s kept %5zu of %5zu", biome::layerName(biome::Layer(l)), total[l].kept, total[l].planned);
        for (int k = 0; k < biome::ReasonCount; ++k)
            if (total[l].rejected[k])
                std::printf(", %s %zu", biome::reasonName(biome::Reason(k)), total[l].rejected[k]);
        std::printf("\n");
    }
    return 0;
}
