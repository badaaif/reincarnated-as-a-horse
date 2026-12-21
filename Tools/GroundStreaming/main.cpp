// Runs the streaming course and prints one line per simulated second and a summary.
//
//   build/ground-streaming [--seed 73] [--cycles 2] [--normal 3] [--slow 40] [--reseed TICK]
//                          [--no-edit] [--no-late] [--quiet]
//   build/ground-streaming edge [--seed 73]   compares the shared edge of two tiles at every level pair
#include "../../Tools/GroundStreaming/Scenario.h"

#include <cstring>

int main(int argc, char** argv)
{
    streamcourse::Options o;
    o.print = true;
    bool edge = false;
    for (int i = 1; i < argc; ++i)
    {
        auto next = [&]() { return i + 1 < argc ? std::strtoull(argv[++i], nullptr, 10) : 0ull; };
        if (!std::strcmp(argv[i], "edge"))
            edge = true;
        else if (!std::strcmp(argv[i], "--seed"))
            o.seed = next();
        else if (!std::strcmp(argv[i], "--cycles"))
            o.cycles = int(next());
        else if (!std::strcmp(argv[i], "--normal"))
            o.normalDelay = int(next());
        else if (!std::strcmp(argv[i], "--slow"))
            o.slowDelay = int(next());
        else if (!std::strcmp(argv[i], "--reseed"))
            o.reseedAt = next();
        else if (!std::strcmp(argv[i], "--no-edit"))
            o.edit = false;
        else if (!std::strcmp(argv[i], "--no-late"))
            o.lateJoin = false;
        else if (!std::strcmp(argv[i], "--quiet"))
            o.print = false;
        else
            return std::fprintf(stderr, "unknown argument %s\n", argv[i]), 2;
    }
    if (edge)
    {
        const genfield::Field f = streamcourse::field(o.seed);
        for (int level = 0; level <= streaming::kMaxLevel; ++level)
            std::printf("tile 6,1 level %d: %zu triangles\n", level, streaming::visualMesh(f, {6, 1}, level).size() / 3);
        return 0;
    }
    const streamcourse::Report r = streamcourse::run(o);
    std::printf("\n%llu ticks (%.1f s), held %llu ticks (%.1f s) at the edge of missing ground, server behind a client %llu ticks\n",
                static_cast<unsigned long long>(r.ticks), double(r.ticks) / o.tickRate, static_cast<unsigned long long>(r.held),
                double(r.held) / o.tickRate, static_cast<unsigned long long>(r.serverLag));
    std::printf("server: max resident %zu, evicted %llu; all peers: max running+ready %zu, max applied per tick %zu, most tiles tracked %zu\n",
                r.serverMaxResident, static_cast<unsigned long long>(r.evicted), r.maxPending, r.maxApplied, r.maxTiles);
    std::printf("cancelled %llu, refused cancelled %llu, refused stale %llu, stale applied %llu, over budget %llu\n",
                static_cast<unsigned long long>(r.cancelled), static_cast<unsigned long long>(r.rejectedCancelled),
                static_cast<unsigned long long>(r.rejectedStale), static_cast<unsigned long long>(r.staleApplied),
                static_cast<unsigned long long>(r.overBudget));
    std::printf("solids compared %llu (late joiner %llu); edit %016llx removed %d, tile evicted %llu times and rebuilt %llu times without it\n",
                static_cast<unsigned long long>(r.solidsChecked), static_cast<unsigned long long>(r.lateSolids),
                static_cast<unsigned long long>(r.editId), r.edited, static_cast<unsigned long long>(r.editEvictions),
                static_cast<unsigned long long>(r.editRebuilds));
    std::printf("server evictions per cycle:");
    for (uint64_t e : r.evictedPerCycle)
        std::printf(" %llu", static_cast<unsigned long long>(e));
    std::printf("\ndigest %016llx\n", static_cast<unsigned long long>(r.digest));
    for (const std::string& f : r.failures)
        std::printf("FAIL %s\n", f.c_str());
    return r.ok() ? 0 : 1;
}
