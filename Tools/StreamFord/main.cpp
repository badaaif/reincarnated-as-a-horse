// Summary and preview export for StreamFord.h. No engine needed.
//   build/stream-ford [SEED] [PxQ]                     prints the design, depths, routes and biome counts
//   build/stream-ford [SEED] [PxQ] obj OUT.obj         also writes ground, water and a biome sketch for preview.py
// The field is the Hill test field with the authored stream; the biome is pine forest with the
// stream's clearances.
// The planet simulation (Features/Planet, not this slice) trips -Wconversion; quiet it here only.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wconversion"
#include "Features/PlanetGround/PlanetGround.h"
#pragma GCC diagnostic pop
#include "Features/StreamFord/StreamFord.h"
#include <cstdio>
#include <cstdlib>
#include <string>

namespace
{
void colourOf(const stream::Materials& m, const genfield::Sample& s, double& r, double& g, double& b)
{
    // Display colours, 0..1: meadow by soil, dirt, gravel, wet silt, stone.
    const double meadow[3] = {0.42 + 0.2 * (1 - s.soil), 0.6, 0.25}, dirt[3] = {0.78, 0.6, 0.38}, gravel[3] = {0.7, 0.68, 0.62},
                 silt[3] = {0.36, 0.33, 0.26}, stone[3] = {0.55, 0.55, 0.58};
    const double* c[5] = {meadow, dirt, gravel, silt, stone};
    const double w[5] = {m.meadow, m.dirt, m.gravel, m.silt, m.stone};
    double out[3] = {0, 0, 0};
    for (int k = 0; k < 5; ++k)
        for (int j = 0; j < 3; ++j)
            out[j] += w[k] * c[k][j];
    const double pale = s.path >= 0.6 ? 1 : s.path >= 0.3 ? 0.5 : 0;
    r = out[0] + (0.91 - out[0]) * pale, g = out[1] + (0.72 - out[1]) * pale, b = out[2] + (0.46 - out[2]) * pale;
}
} // namespace

int main(int argc, char** argv)
{
    genfield::Field f;
    f.seed = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 73;
    int px = 3, py = 2;
    if (argc > 2)
        std::sscanf(argv[2], "%dx%d", &px, &py);
    f.layout.patchesX = px, f.layout.patchesY = py;
    const stream::Built b = stream::build(f, stream::authored(f));
    if (!b.ok())
    {
        std::fprintf(stderr, "refused: %s\n", b.error.c_str());
        return 1;
    }
    const stream::Ground& g = *b.ground;
    const stream::Design& d = g.design();
    double ford = 0;
    for (double k = -(d.halfWidth + 80); k <= d.halfWidth + 80; k += 5)
    {
        const stream::Water w = g.water(g.fordX() + g.acrossX() * k, g.fordY() + g.acrossY() * k);
        if (w.wet)
            ford = std::max(ford, w.depth);
    }
    size_t waterTriangles = 0;
    for (int j = 0; j < py; ++j)
        for (int i = 0; i < px; ++i)
            waterTriangles += stream::waterSheet(g, genfield::patchRegion(b.field, i, j)).size() / 3;
    std::printf("seed %llu, %dx%d: channel %.0f cm, ford at (%.0f, %.0f) %.1f cm deep (wade limit %.0f), lowest bed Z %.1f\n",
                (unsigned long long)f.seed, px, py, g.length(), g.fordX(), g.fordY(), ford, d.wadeLimit, g.lowestBed());
    std::printf("water level %.1f at the spring, %.1f at the pond; %zu water triangles; raised route %zu points; digest %016llx\n",
                g.levelAt(0), g.levelAt(g.length()), waterTriangles, g.raisedRoute().size(), (unsigned long long)stream::digest(g));
    const auto clear = stream::overrides(g);
    const biome::Recipe recipe = biome::single(biome::pineForest(), clear);
    int layers[biome::LayerCount] = {};
    int solids = 0;
    const auto plans = biome::planArea(b.field, recipe, {0, 0}, {px - 1, py - 1});
    for (const auto& plan : plans)
    {
        for (const auto& batch : plan.batches)
            layers[batch.layer] += int(batch.items.size());
        solids += int(plan.solids.size());
    }
    std::printf("pine forest with %zu clearances:", clear.size());
    for (int k = 0; k < biome::LayerCount; ++k)
        std::printf(" %s %d", biome::layerName(biome::Layer(k)), layers[k]);
    std::printf(", %d solids\n", solids);
    if (argc == 5 && std::string(argv[3]) == "obj")
    {
        FILE* out = std::fopen(argv[4], "w");
        if (!out)
            return 1;
        // Metres, Y flipped to Blender's right-handed axes. Ground with material colours, then water.
        int base = 1;
        const genfield::Surface s = genfield::build(b.field, genfield::fixtureRegion(b.field));
        std::fprintf(out, "o Ground\n");
        for (size_t k = 0; k < s.vertices.size(); ++k)
        {
            const auto& v = s.vertices[k];
            const genfield::Sample at = genfield::sample(b.field, v.x, v.y);
            double r, gg, bb;
            colourOf(g.materials(v.x, v.y), at, r, gg, bb);
            std::fprintf(out, "v %.3f %.3f %.3f %.3f %.3f %.3f\n", v.x / 100, -v.y / 100, v.z / 100, r, gg, bb);
        }
        for (size_t k = 0; k < s.vertices.size(); k += 3)
            std::fprintf(out, "f %zu %zu %zu\n", base + k, base + k + 2, base + k + 1);
        base += int(s.vertices.size());
        const auto water = stream::waterSheet(g, genfield::fixtureRegion(b.field));
        std::fprintf(out, "o Water\n");
        for (const auto& w : water)
        {
            const double deep = std::min(1.0, std::max(0.0, w.depth / 50));
            const double foam = w.foam;
            std::fprintf(out, "v %.3f %.3f %.3f %.3f %.3f %.3f\n", w.x / 100, -w.y / 100, w.z / 100, 0.35 - 0.2 * deep + 0.6 * foam,
                         0.62 - 0.25 * deep + 0.35 * foam, 0.72 - 0.15 * deep + 0.25 * foam);
        }
        for (size_t k = 0; k < water.size(); k += 3)
            std::fprintf(out, "f %zu %zu %zu\n", base + k, base + k + 2, base + k + 1);
        base += int(water.size());
        // Solids as small columns: trees tall, rocks low.
        std::fprintf(out, "o Solids\n");
        for (const auto& plan : plans)
            for (const auto& sol : plan.solids)
            {
                const double x = sol.footprint.x / 100, y = -sol.footprint.y / 100, r = std::max(0.15, sol.footprint.box ? sol.footprint.halfWidth / 100 : sol.footprint.radius / 100);
                const double z0 = genfield::surfaceHeight(b.field, sol.footprint.x, sol.footprint.y) / 100;
                const double z1 = z0 + (sol.layer == biome::Trees ? 4.5 : 0.5);
                const double c[3] = {sol.layer == biome::Trees ? 0.16 : 0.5, sol.layer == biome::Trees ? 0.36 : 0.5, sol.layer == biome::Trees ? 0.2 : 0.52};
                for (int k = 0; k < 8; ++k)
                    std::fprintf(out, "v %.3f %.3f %.3f %.3f %.3f %.3f\n", x + ((k & 1) ? r : -r), y + ((k & 2) ? r : -r), (k & 4) ? z1 : z0, c[0], c[1], c[2]);
                const int q[6][4] = {{0, 1, 3, 2}, {4, 6, 7, 5}, {0, 4, 5, 1}, {2, 3, 7, 6}, {0, 2, 6, 4}, {1, 5, 7, 3}};
                for (const auto& face : q)
                    std::fprintf(out, "f %d %d %d %d\n", base + face[0], base + face[1], base + face[2], base + face[3]);
                base += 8;
            }
        std::fclose(out);
        std::printf("wrote %s\n", argv[4]);
    }
    return 0;
}
