// Writes the backdrop and farm layout for previews:
//   build/meadow-vista layout OUT.txt [--hour 16] [--farm X Y YAW]
// Lines: "tri x y z x y z x y z r g b" (backdrop, Unreal cm) and "piece KIND x y z yaw" and "sun ELEV AZIMUTH KELVIN".
#include "Features/MeadowVista/Vista.h"
#include <cstdio>
#include <cstring>
#include <string>

int main(int argc, char** argv)
{
    double hour = 16;
    vista::Place place;
    const char* out = nullptr;
    for (int i = 1; i < argc; ++i)
    {
        if (!std::strcmp(argv[i], "--hour") && i + 1 < argc)
            hour = std::stod(argv[++i]);
        else if (!std::strcmp(argv[i], "--farm") && i + 3 < argc)
        {
            place.x = std::stod(argv[++i]);
            place.y = std::stod(argv[++i]);
            place.yaw = std::stod(argv[++i]);
        }
        else if (!std::strcmp(argv[i], "layout") && i + 1 < argc)
            out = argv[++i];
    }
    if (const std::string error = vista::validatePlace(place); !error.empty())
        return std::fprintf(stderr, "%s\n", error.c_str()), 1;
    FILE* file = out ? std::fopen(out, "w") : nullptr;
    if (!file)
        return std::fprintf(stderr, "usage: meadow-vista layout OUT.txt [--hour 16] [--farm X Y YAW]\n"), 2;
    const vista::Light light = vista::afternoon(hour);
    std::fprintf(file, "sun %.3f %.3f %.0f\n", light.sunElevation, light.sunAzimuth, light.kelvin);
    const auto tris = vista::backdrop(69, light.sunAzimuth);
    for (const vista::Tri& t : tris)
        std::fprintf(file, "tri %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %d %d %d\n", t.p[0][0], t.p[0][1], t.p[0][2], t.p[1][0], t.p[1][1],
                     t.p[1][2], t.p[2][0], t.p[2][1], t.p[2][2], t.colour.r, t.colour.g, t.colour.b);
    for (const vista::Piece& p : vista::farm(place).pieces)
        std::fprintf(file, "piece %d %.1f %.1f %.1f %.2f\n", int(p.kind), p.x, p.y, p.z, p.yaw);
    std::fclose(file);
    std::printf("hour %.2f: sun %.1f deg up at azimuth %.1f, %zu backdrop triangles\n", hour, light.sunElevation, light.sunAzimuth, tris.size());
    return 0;
}
