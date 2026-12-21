// Command-line access to the generation field, the same calls the Unreal adapter makes.
//
//   build/generation-field sample X Y [--seed 73] [--preset hill|flat]
//   build/generation-field checksum [--seed 73] [--preset hill|flat]
//   build/generation-field obj OUT.obj [--seed 73] [--preset hill|flat]
//
// `obj` writes the fixture surface with vertex colours and one small cube per marker candidate,
// converted to Blender's right-handed metres (Y flipped), for previews.
#include "Field.h"
#include <cstdio>
#include <cstring>
#include <string>

using namespace genfield;

static const Layer kMarkers{layerId("Markers"), 70};

int main(int argc, char** argv)
{
    Field f;
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i)
    {
        if (!std::strcmp(argv[i], "--seed") && i + 1 < argc)
            f.seed = std::strtoull(argv[++i], nullptr, 10);
        else if (!std::strcmp(argv[i], "--preset") && i + 1 < argc)
            f.preset = std::strcmp(argv[++i], "flat") ? Preset::Hill : Preset::Flat;
        else
            args.push_back(argv[i]);
    }
    if (args.size() == 3 && args[0] == "sample")
    {
        const double x = std::stod(args[1]), y = std::stod(args[2]);
        const Sample s = sample(f, x, y);
        const Rgb c = surfaceColour(s, s.nz);
        const PatchId p = patchAt(f, x, y);
        std::printf("height %.3f surface %.3f normal %.4f %.4f %.4f soil %.3f wetness %.3f path %.3f exclusion %.3f "
                    "colour %02x%02x%02x patch %lld %lld\n",
                    s.height, surfaceHeight(f, x, y), s.nx, s.ny, s.nz, s.soil, s.wetness, s.path, s.exclusion, c.r, c.g, c.b,
                    (long long)p.x, (long long)p.y);
        return 0;
    }
    if (args.size() == 1 && args[0] == "checksum")
    {
        const Surface s = build(f, fixtureRegion(f));
        if (!s.ok())
            return std::fprintf(stderr, "%s\n", s.error.c_str()), 1;
        size_t markers = 0;
        for (int px = 0; px < f.layout.patchesX; ++px)
            for (int py = 0; py < f.layout.patchesY; ++py)
                markers += candidates(f, kMarkers, {px, py}).items.size();
        std::printf("seed %llu version %u checksum %016llx markers %zu\n", (unsigned long long)f.seed, f.version,
                    (unsigned long long)checksum(s), markers);
        return 0;
    }
    if (args.size() == 2 && args[0] == "obj")
    {
        const Surface s = build(f, fixtureRegion(f));
        FILE* out = std::fopen(args[1].c_str(), "w");
        if (!s.ok() || !out)
            return std::fprintf(stderr, "cannot write %s\n", args[1].c_str()), 1;
        auto vertex = [&](double x, double y, double z, Rgb c) {
            std::fprintf(out, "v %.4f %.4f %.4f %.4f %.4f %.4f\n", x / 100, -y / 100, z / 100, c.r / 255.0, c.g / 255.0, c.b / 255.0);
        };
        std::fprintf(out, "o Field\n");
        for (const Vertex& v : s.vertices)
            vertex(v.x, v.y, v.z, v.colour);
        // OBJ faces wind counter-clockwise in a right-handed frame; the Y flip reverses Unreal's order.
        for (size_t t = 0; t < s.vertices.size(); t += 3)
            std::fprintf(out, "f %zu %zu %zu\n", t + 1, t + 3, t + 2);
        size_t base = s.vertices.size();
        std::fprintf(out, "o Markers\n");
        for (int px = 0; px < f.layout.patchesX; ++px)
            for (const Candidate& c : candidates(f, kMarkers, {px, 0}).items)
            {
                const Rgb tint = px ? Rgb{60, 70, 140} : Rgb{150, 40, 40};
                const double h = 6;
                for (int k = 0; k < 8; ++k)
                    vertex(c.x + (k & 1 ? h : -h), c.y + (k & 2 ? h : -h), c.z + (k & 4 ? 2 * h : 0), tint);
                const int quads[6][4] = {{0, 2, 3, 1}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 6, 7, 3}, {0, 4, 6, 2}, {1, 3, 7, 5}};
                for (auto& q : quads)
                    std::fprintf(out, "f %zu %zu %zu %zu\n", base + q[0] + 1, base + q[1] + 1, base + q[2] + 1, base + q[3] + 1);
                base += 8;
            }
        std::fclose(out);
        return 0;
    }
    std::fprintf(stderr, "usage: generation-field sample X Y | checksum | obj OUT.obj  [--seed N] [--preset hill|flat]\n");
    return 2;
}
