// Writes planned stones for previews: build/rock-cover csv OUT.csv [--preset bank|meadow] [--seed N]
#include "Features/RockCover/RockCover.h"
#include <cstdio>
#include <cstring>

int main(int argc, char** argv)
{
    genfield::Field f;
    rocks::Preset p = rocks::bank();
    const char* out = nullptr;
    for (int i = 1; i < argc; ++i)
    {
        if (!std::strcmp(argv[i], "--preset") && i + 1 < argc)
            p = std::strcmp(argv[++i], "meadow") ? rocks::bank() : rocks::meadow();
        else if (!std::strcmp(argv[i], "--seed") && i + 1 < argc)
            f.seed = std::strtoull(argv[++i], nullptr, 10);
        else if (!std::strcmp(argv[i], "csv") && i + 1 < argc)
            out = argv[++i];
    }
    FILE* file = out ? std::fopen(out, "w") : nullptr;
    if (!file)
        return std::fprintf(stderr, "usage: rock-cover csv OUT.csv [--preset bank|meadow] [--seed N]\n"), 2;
    std::fprintf(file, "shape,x,y,z,yaw,sx,sy,sz,mineral,worn,mossy,solid\n");
    size_t total = 0;
    for (int py = 0; py < f.layout.patchesY; ++py)
        for (int px = 0; px < f.layout.patchesX; ++px)
        {
            const rocks::PatchStones s = rocks::plan(f, p, {px, py});
            if (!s.ok())
                return std::fprintf(stderr, "%s\n", s.error.c_str()), 1;
            for (const rocks::Stone& t : s.stones)
                std::fprintf(file, "%d,%.2f,%.2f,%.2f,%.2f,%.3f,%.3f,%.3f,%d,%d,%d,%d\n", t.shape, t.x, t.y, t.z, t.yaw, t.scale[0], t.scale[1],
                             t.scale[2], t.mineral, t.worn, t.mossy, t.collision == rocks::Collision::Solid);
            total += s.stones.size();
        }
    std::fclose(file);
    std::printf("%s preset: %zu stones\n", p.name, total);
    return 0;
}
