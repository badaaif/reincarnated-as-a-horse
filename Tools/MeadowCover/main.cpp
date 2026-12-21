// Writes planned meadow instances for previews: build/meadow-cover csv OUT.csv [--preset lush|dry] [--no-flowers] [--seed N]
#include "Features/MeadowCover/MeadowCover.h"
#include <cstdio>
#include <cstring>
#include <string>

int main(int argc, char** argv)
{
    genfield::Field f;
    meadow::Preset p = meadow::lush();
    const char* out = nullptr;
    for (int i = 1; i < argc; ++i)
    {
        if (!std::strcmp(argv[i], "--preset") && i + 1 < argc)
            p = std::strcmp(argv[++i], "dry") ? meadow::lush() : meadow::dry();
        else if (!std::strcmp(argv[i], "--no-flowers"))
            p.flowers = false;
        else if (!std::strcmp(argv[i], "--seed") && i + 1 < argc)
            f.seed = std::strtoull(argv[++i], nullptr, 10);
        else if (!std::strcmp(argv[i], "csv") && i + 1 < argc)
            out = argv[++i];
    }
    FILE* file = out ? std::fopen(out, "w") : nullptr;
    if (!file)
        return std::fprintf(stderr, "usage: meadow-cover csv OUT.csv [--preset lush|dry] [--no-flowers] [--seed N]\n"), 2;
    std::fprintf(file, "clump,x,y,z,yaw,scale\n");
    size_t total = 0;
    for (int py = 0; py < f.layout.patchesY; ++py)
        for (int px = 0; px < f.layout.patchesX; ++px)
        {
            const meadow::PatchCover c = meadow::plan(f, p, {px, py});
            if (!c.ok())
                return std::fprintf(stderr, "%s\n", c.error.c_str()), 1;
            for (int k = 0; k < meadow::ClumpCount; ++k)
                for (const meadow::Instance& i : c.clumps[k])
                    std::fprintf(file, "%d,%.2f,%.2f,%.3f,%.2f,%.3f\n", k, i.x, i.y, i.z, i.yaw, i.scale);
            total += c.count();
        }
    std::fclose(file);
    std::printf("%s preset: %zu instances\n", p.name, total);
    return 0;
}
