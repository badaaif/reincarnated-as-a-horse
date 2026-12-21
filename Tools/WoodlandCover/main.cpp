// Writes planned woodland items for previews:
//   build/woodland-cover csv OUT.csv [--preset showcase|open|grove] [--seed N]
//   build/woodland-cover obj OUT.obj [--seed N]     the two-by-two woodland field surface, for Blender
#include "Features/WoodlandCover/WoodlandCover.h"
#include <cstdio>
#include <cstring>

int main(int argc, char** argv)
{
    genfield::Field f;
    woods::Preset p = woods::showcase();
    f.layout.patchesY = 2; // The woodland fixture: -FieldPatches=2x2.
    const char* out = nullptr;
    const char* obj = nullptr;
    for (int i = 1; i < argc; ++i)
    {
        if (!std::strcmp(argv[i], "--preset") && i + 1 < argc)
        {
            const char* name = argv[++i];
            p = !std::strcmp(name, "open") ? woods::openPair() : !std::strcmp(name, "grove") ? woods::grove() : woods::showcase();
        }
        else if (!std::strcmp(argv[i], "--seed") && i + 1 < argc)
            f.seed = std::strtoull(argv[++i], nullptr, 10);
        else if (!std::strcmp(argv[i], "csv") && i + 1 < argc)
            out = argv[++i];
        else if (!std::strcmp(argv[i], "obj") && i + 1 < argc)
            obj = argv[++i];
    }
    if (obj)
    {
        const genfield::Surface s = genfield::build(f, genfield::fixtureRegion(f));
        FILE* o = std::fopen(obj, "w");
        if (!s.ok() || !o)
            return std::fprintf(stderr, "cannot write %s\n", obj), 1;
        std::fprintf(o, "o Field\n");
        for (const genfield::Vertex& v : s.vertices)
            std::fprintf(o, "v %.4f %.4f %.4f %.4f %.4f %.4f\n", v.x / 100, -v.y / 100, v.z / 100, v.colour.r / 255.0, v.colour.g / 255.0,
                         v.colour.b / 255.0);
        for (size_t t = 0; t < s.vertices.size(); t += 3)
            std::fprintf(o, "f %zu %zu %zu\n", t + 1, t + 3, t + 2);
        std::fclose(o);
        return 0;
    }
    FILE* file = out ? std::fopen(out, "w") : nullptr;
    if (!file)
        return std::fprintf(stderr, "usage: woodland-cover csv OUT.csv [--preset showcase|open|grove] [--seed N]\n"), 2;
    std::fprintf(file, "kind,x,y,z,yaw,scale,id\n");
    size_t total = 0;
    for (int py = 0; py < f.layout.patchesY; ++py)
        for (int px = 0; px < f.layout.patchesX; ++px)
        {
            const woods::PatchWoods w = woods::plan(f, p, {px, py});
            if (!w.ok())
                return std::fprintf(stderr, "%s\n", w.error.c_str()), 1;
            for (const woods::Item& i : w.items)
                std::fprintf(file, "%d,%.2f,%.2f,%.3f,%.2f,%.3f,%016llx\n", int(i.kind), i.x, i.y, i.z, i.yaw, i.scale, (unsigned long long)i.id);
            total += w.items.size();
        }
    std::fclose(file);
    std::printf("%s preset: %zu items\n", p.name, total);
    return 0;
}
