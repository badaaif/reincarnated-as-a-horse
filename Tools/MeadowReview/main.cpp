// Prints the MeadowReview record, its checks and the per-layer counts in the reference view, or
// writes the scene for the Blender preview.
//   build/meadow-review              record, checks and counts
//   build/meadow-review scene DIR    DIR/field.obj, DIR/backdrop.obj and DIR/scene.csv, for Tools/MeadowReview/preview.py
#include "Features/MeadowReview/MeadowReview.h"
#include <chrono>
#include <cstdio>
#include <string>

int main(int argc, char** argv)
{
    const auto start = std::chrono::steady_clock::now();
    const review::Scene s = review::plan();
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    if (!s.ok())
        return std::fprintf(stderr, "%s\n", s.error.c_str()), 1;
    if (argc > 2 && std::string(argv[1]) == "scene")
    {
        const std::string dir = argv[2];
        const genfield::Surface g = genfield::build(s.field, genfield::fixtureRegion(s.field));
        FILE* obj = std::fopen((dir + "/field.obj").c_str(), "w");
        FILE* csv = std::fopen((dir + "/scene.csv").c_str(), "w");
        if (!g.ok() || !obj || !csv)
            return std::fprintf(stderr, "cannot write to %s\n", dir.c_str()), 1;
        // Blender metres, Y flipped (Unreal is left-handed).
        std::fprintf(obj, "o Field\n");
        for (const genfield::Vertex& v : g.vertices)
            std::fprintf(obj, "v %.4f %.4f %.4f %.4f %.4f %.4f\n", v.x / 100, -v.y / 100, v.z / 100, v.colour.r / 255.0, v.colour.g / 255.0, v.colour.b / 255.0);
        for (size_t t = 0; t < g.vertices.size(); t += 3)
            std::fprintf(obj, "f %zu %zu %zu\n", t + 1, t + 3, t + 2);
        std::fclose(obj);
        std::fprintf(csv, "kind,name,x,y,z,yaw,sx,sy,sz\n");
        for (const auto& p : s.plans)
            for (const auto& b : p.batches)
                for (const auto& i : b.items)
                    std::fprintf(csv, "batch,%s,%.1f,%.1f,%.1f,%.1f,%.3f,%.3f,%.3f\n", b.name.c_str(), i.x, i.y, i.z, i.yaw, i.scale[0], i.scale[1], i.scale[2]);
        for (const auto& fp : s.farm.footprints)
            std::fprintf(csv, "farm,%s,%.1f,%.1f,0,%.1f,%.1f,%.1f,%.1f\n", fp.solid ? "solid" : "open", fp.x, fp.y, fp.yaw, fp.hx, fp.hy, fp.height);
        for (const auto& p : s.farm.pieces)
            std::fprintf(csv, "piece,%d,%.1f,%.1f,%.1f,%.1f,1,1,1\n", int(p.kind), p.x, p.y, p.z, p.yaw);
        for (const auto& p : review::lineup())
            std::fprintf(csv, "horse,%u,%.1f,%.1f,%.1f,%.1f,1,1,1\n", unsigned(p.outfit), p.x, p.y, genfield::surfaceHeight(s.field, p.x, p.y), p.yaw);
        const review::View v = review::referenceView(s, review::captureCamera());
        std::fprintf(csv, "camera,capture,%.1f,%.1f,%.1f,%.5f,%.5f,%.5f,%.3f\n", v.x, v.y, v.z, v.fx, v.fy, v.fz, review::Camera{}.fov);
        const review::View c = review::referenceView(s);
        std::fprintf(csv, "camera,chase,%.1f,%.1f,%.1f,%.5f,%.5f,%.5f,%.3f\n", c.x, c.y, c.z, c.fx, c.fy, c.fz, review::Camera{}.fov);
        std::fclose(csv);
        FILE* ridge = std::fopen((dir + "/backdrop.obj").c_str(), "w");
        if (!ridge)
            return 1;
        std::fprintf(ridge, "o Backdrop\n");
        const auto tris = vista::backdrop(69, vista::afternoon(review::kHour, review::wind()).sunAzimuth);
        for (const vista::Tri& t : tris)
            for (const auto& p : t.p)
                std::fprintf(ridge, "v %.3f %.3f %.3f %.4f %.4f %.4f\n", p[0] / 100, -p[1] / 100, p[2] / 100, t.colour.r / 255.0, t.colour.g / 255.0,
                             t.colour.b / 255.0);
        for (size_t t = 0; t < tris.size(); ++t)
            std::fprintf(ridge, "f %zu %zu %zu\n", 3 * t + 1, 3 * t + 3, 3 * t + 2);
        std::fclose(ridge);
        return 0;
    }
    std::printf("%s", review::record(s).c_str());
    std::printf("planned %zu patches in %.0f ms\n", s.plans.size(), ms);
    for (const auto& p : review::checkStarts(s))
        std::printf("START PROBLEM %s\n", p.c_str());
    for (const auto& p : review::checkLineup(s))
        std::printf("LINEUP PROBLEM %s\n", p.c_str());
    const review::RouteReport r = review::checkRoute(s);
    for (const auto& p : r.problems)
        std::printf("ROUTE PROBLEM %s\n", p.c_str());
    std::printf("route %.0f m, clearance %.0f cm, steepest %.1f degrees, highest ground %.0f cm\n", r.length / 100, r.clearance, r.steepest, r.highest);
    size_t totals[biome::LayerCount] = {};
    for (const auto& p : s.plans)
        for (int l = 0; l < biome::LayerCount; ++l)
            totals[l] += p.count(biome::Layer(l));
    for (const char* name : {"chase", "capture"})
    {
        const review::View v = review::referenceView(s, std::string(name) == "chase" ? review::Camera{} : review::captureCamera());
        const review::ViewCounts c = review::countInView(s, v);
        std::printf("reference view (%s camera): %zu instances, %zu solids, %zu farm pieces in frame\n", name, c.total, c.solids, c.farmPieces);
        for (int l = 0; l < biome::LayerCount; ++l)
            std::printf("  %-10s %6zu in view of %6zu\n", biome::layerName(biome::Layer(l)), c.layers[l], totals[l]);
    }
    return 0;
}
