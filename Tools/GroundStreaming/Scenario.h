#pragma once
// The repeatable streaming course, shared by tests.cpp and main.cpp. A deterministic, tick-based
// stand-in for a dedicated server and its clients: every peer runs its own streaming::Streamer,
// builds finish after a set number of ticks, and two riders gallop an out-and-back route.
//
// Course  Course.h: a strip of 10 × 3 tiles along the arena's south side.
// Route   Both riders leave the starts and ride south onto the path. Rider 1 gallops east and
//         rider 2 west, so they split up. They meet in the middle, then each rides to the end the
//         other visited, which has been evicted by then, and both return home. Repeated `cycles`.
// Peers   server (collision for every rider, no meshes), one (rider 1's client, full detail),
//         two (rider 2's client, one detail level lower) and late (joins at the first meeting,
//         no rider of its own).
#include "Features/GroundStreaming/Course.h"

#include <cstdio>
#include <string>

// Placement thresholds must round the same on every peer: no FMA contraction (DetMath.h).
GENFIELD_EXACT_BEGIN

namespace streamcourse
{

struct Waypoint
{
    double x = 0, y = 0;
    bool meet = false; // Wait here until every rider has reached its own meeting point.
};

struct Horse
{
    uint32_t id = 0;
    double x = 0, y = 0, vx = 0, vy = 0;
    std::vector<Waypoint> route;
    size_t next = 0;
    int meets = 0;
    bool atMeet = false;
    uint64_t held = 0; // Ticks spent stopped at the edge of missing ground.
    bool done() const { return next >= route.size(); }
    streaming::Rider rider() const { return {id, x, y, vx, vy}; }
};

inline std::vector<Horse> horses(const genfield::Field& f, int cycles)
{
    std::vector<Horse> out(2);
    const double startY[2] = {-1575, -1365}, lane[2] = {-70, 70};
    const double legs[2][3] = {{4200, -200, -4200}, {-4200, 200, 4200}};
    for (int h = 0; h < 2; ++h)
    {
        Horse& horse = out[size_t(h)];
        horse.id = uint32_t(h + 1);
        horse.x = -1800, horse.y = startY[h];
        auto on = [&](double x, bool meet = false) { horse.route.push_back({x, pathY(f, x) + lane[h], meet}); };
        for (int c = 0; c < cycles; ++c)
        {
            on(-1800);
            on(legs[h][0]);
            on(legs[h][1], true);
            on(legs[h][2]);
            on(-1800);
            horse.route.push_back({-1800, startY[h], true});
        }
    }
    return out;
}

struct Peer
{
    std::string name;
    streaming::Streamer streamer;
    std::optional<uint32_t> viewer;
    struct Flight
    {
        uint64_t due;
        streaming::TileBuild build;
    };
    std::vector<Flight> flights;
    size_t maxResident = 0, maxPending = 0, maxApplied = 0, maxTiles = 0;
    uint64_t solidsChecked = 0;
};

struct Options
{
    uint64_t seed = 73;
    int cycles = 2;
    double tickRate = 30;
    int normalDelay = 3;          // Ticks from dispatch to a finished build.
    int slowDelay = 40;           // During the forced slow load.
    uint64_t slowFrom = 120, slowTo = 480;
    bool lateJoin = true;
    bool edit = true;
    uint64_t reseedAt = 0;        // Tick at which every peer moves to seed + 1. 0 never.
    uint64_t maxTicks = 20000;
    bool print = false;           // One line per simulated second.
};

struct Report
{
    std::vector<std::string> failures;
    uint64_t ticks = 0, held = 0;
    uint64_t serverLag = 0; // Ticks a rider's own client had ground ahead but the server did not: a correction in a real session.
    uint64_t editTile = 0, editId = 0, editEvictions = 0, editRebuilds = 0;
    bool edited = false, lateJoined = false;
    size_t serverMaxResident = 0, maxPending = 0, maxApplied = 0, maxTiles = 0;
    uint64_t evicted = 0, cancelled = 0, rejectedStale = 0, rejectedCancelled = 0, overBudget = 0, staleApplied = 0;
    uint64_t solidsChecked = 0, lateSolids = 0;
    size_t finalPending = 0;
    uint64_t digest = 0; // Of every applied checksum and rider position, to compare runs.
    std::vector<uint64_t> evictedPerCycle;
    bool ok() const { return failures.empty(); }
};

inline Report run(const Options& o)
{
    Report rep;
    genfield::Field f = field(o.seed);
    std::vector<Horse> riders = horses(f, o.cycles);
    std::vector<Peer> peers;
    peers.reserve(4); // The late joiner must not move the others.
    peers.push_back({"server", streaming::Streamer(config(true), f), std::nullopt, {}});
    peers.push_back({"one", streaming::Streamer(config(false, 0), f), 1u, {}});
    peers.push_back({"two", streaming::Streamer(config(false, 1), f), 2u, {}});
    Peer& server = peers[0];
    auto fail = [&](const std::string& what) {
        if (rep.failures.size() < 20)
            rep.failures.push_back("tick " + std::to_string(rep.ticks) + ": " + what);
    };
    // Every peer must build identical solids for the same tile, seed and removals.
    std::map<std::tuple<int64_t, int64_t, uint64_t, std::vector<uint64_t>>, uint64_t> solids;
    // The test edit: a boulder near where the riders first cross onto the course.
    const TestEdit edit = testEdit(f);
    const streaming::TileKey editKey = edit.tile;
    const uint64_t editId = edit.id;
    if (o.edit && !editId)
        fail("no boulder in the edit tile");
    rep.editId = editId;
    rep.editTile = uint64_t(editKey.x) << 32 | uint64_t(editKey.y);
    bool serverEvictedEditTile = false;
    uint64_t cycleEvicted = 0;
    int lastCycleMeets = 0;
    const double step = kGallop / o.tickRate;
    rep.digest = genfield::mix(o.seed);

    for (uint64_t tick = 1; tick <= o.maxTicks; ++tick)
    {
        rep.ticks = tick;
        if (o.reseedAt && tick == o.reseedAt)
        {
            f = field(o.seed + 1);
            for (Peer& p : peers)
                p.streamer.setField(f);
        }
        // Late joiner: arrives when the riders first meet, with the edits it would be sent.
        if (o.lateJoin && !rep.lateJoined && riders[0].meets >= 1 && riders[1].meets >= 1)
        {
            peers.push_back({"late", streaming::Streamer(config(false, 0), f), std::nullopt, {}});
            rep.lateJoined = true;
        }
        Peer& srv = peers[0];
        // The server removes the test boulder once it holds that tile; clients receive the record.
        if (o.edit && !rep.edited && srv.streamer.tile(editKey) && srv.streamer.tile(editKey)->hasCollision)
            rep.edited = srv.streamer.edits().remove(editKey, editId);
        for (size_t i = 1; i < peers.size(); ++i)
            peers[i].streamer.edits().assign(srv.streamer.edits().all());

        std::vector<streaming::Rider> list;
        for (const Horse& h : riders)
            list.push_back(h.rider());
        const int delay = tick >= o.slowFrom && tick < o.slowTo ? o.slowDelay : o.normalDelay;
        for (Peer& p : peers)
        {
            streaming::Streamer& s = p.streamer;
            const streaming::Update u = s.update(list, p.viewer);
            if (&p == &srv)
                for (const streaming::TileKey& k : u.retired)
                    if (k == editKey && rep.edited)
                        serverEvictedEditTile = true, ++rep.editEvictions;
            for (streaming::Job& j : s.dispatch())
                p.flights.push_back({tick + uint64_t(delay), streaming::build(j)});
            for (size_t i = 0; i < p.flights.size();)
                if (p.flights[i].due <= tick)
                {
                    s.complete(std::move(p.flights[i].build));
                    p.flights.erase(p.flights.begin() + std::ptrdiff_t(i));
                }
                else
                    ++i;
            for (const streaming::Apply& a : s.apply())
            {
                if (a.retire)
                {
                    if (&p == &srv && a.key == editKey && rep.edited)
                        serverEvictedEditTile = true, ++rep.editEvictions;
                    continue;
                }
                const streaming::TileBuild& b = *a.build;
                if (b.token != s.token())
                    ++rep.staleApplied, fail(p.name + " applied a stale build");
                if (!a.collision)
                    continue;
                const auto key = std::make_tuple(a.key.x, a.key.y, s.field().seed, s.edits().removed(a.key));
                const auto [it, fresh] = solids.try_emplace(key, b.checksum);
                if (!fresh && it->second != b.checksum)
                    fail(p.name + " built different solids for tile " + std::to_string(a.key.x) + "," + std::to_string(a.key.y));
                ++p.solidsChecked;
                rep.digest = genfield::mix(rep.digest ^ b.checksum);
                if (a.key == editKey && rep.edited)
                {
                    for (const streaming::Boulder& stone : b.boulders)
                        if (stone.id == editId)
                            fail(p.name + " restored the removed boulder");
                    if (&p == &srv && serverEvictedEditTile)
                        ++rep.editRebuilds;
                }
            }
            const streaming::Stats st = s.stats();
            p.maxResident = std::max(p.maxResident, st.resident);
            p.maxPending = std::max(p.maxPending, st.running + st.ready);
            p.maxApplied = std::max(p.maxApplied, st.appliedLastCall);
            p.maxTiles = std::max(p.maxTiles, st.tiles);
            if (st.resident > std::max(s.config().maxResident, st.required))
                fail(p.name + " holds " + std::to_string(st.resident) + " tiles");
            if (st.running + st.ready > s.config().maxJobs)
                fail(p.name + " has " + std::to_string(st.running + st.ready) + " jobs");
            if (st.appliedLastCall > s.config().applyPerTick)
                fail(p.name + " applied too many tiles in one tick");
        }

        // Ride. A horse stops where its own client or the server lacks ground ahead.
        for (Horse& h : riders)
        {
            if (h.done())
            {
                h.vx = h.vy = 0;
                continue;
            }
            const Waypoint& w = h.route[h.next];
            const double dx = w.x - h.x, dy = w.y - h.y, d = genfield::dm::hypot(dx, dy);
            if (d < 1e-6)
            {
                if (w.meet)
                {
                    h.atMeet = true;
                    if (!std::all_of(riders.begin(), riders.end(), [&](const Horse& o2) {
                            return o2.meets > h.meets || (o2.atMeet && o2.meets == h.meets);
                        }))
                    {
                        h.vx = h.vy = 0;
                        continue;
                    }
                    h.atMeet = false;
                    ++h.meets;
                }
                ++h.next;
                continue;
            }
            const double move = std::min(step, d);
            const double nx = h.x + dx / d * move, ny = h.y + dy / d * move;
            Peer& own = peers[h.id];
            if (own.streamer.canStand(nx, ny) && !srv.streamer.canStand(nx, ny))
                ++rep.serverLag;
            if (!srv.streamer.canStand(nx, ny) || !own.streamer.canStand(nx, ny))
            {
                ++h.held, h.vx = h.vy = 0;
                continue;
            }
            h.x = nx, h.y = ny;
            h.vx = dx / d * kGallop, h.vy = dy / d * kGallop;
        }
        for (const Horse& h : riders)
        {
            if (!srv.streamer.canStand(h.x, h.y))
                fail("rider " + std::to_string(h.id) + " has no server ground");
            if (!peers[h.id].streamer.canStand(h.x, h.y))
                fail("rider " + std::to_string(h.id) + " has no ground on its own client");
            rep.digest = genfield::mix(rep.digest ^ uint64_t(std::llround(h.x)) ^ uint64_t(std::llround(h.y)) << 20);
        }
        if (riders[0].meets / 2 != lastCycleMeets)
        {
            lastCycleMeets = riders[0].meets / 2;
            rep.evictedPerCycle.push_back(srv.streamer.stats().evicted - cycleEvicted);
            cycleEvicted = srv.streamer.stats().evicted;
        }
        if (o.print && tick % uint64_t(o.tickRate) == 0)
        {
            std::printf("%5.0fs", double(tick) / o.tickRate);
            for (const Peer& p : peers)
            {
                const streaming::Stats st = p.streamer.stats();
                std::printf("  %s res %2zu pend %zu bodies %3zu", p.name.c_str(), st.resident, st.pending(), st.collisionBodies);
            }
            std::printf("  held %llu\n", static_cast<unsigned long long>(riders[0].held + riders[1].held));
        }
        if (std::all_of(riders.begin(), riders.end(), [](const Horse& h) { return h.done(); }))
        {
            // Let every peer settle, then stop.
            bool settled = true;
            for (const Peer& p : peers)
                settled &= p.streamer.stats().pending() == 0 && p.flights.empty();
            if (settled)
                break;
        }
    }
    if (!std::all_of(riders.begin(), riders.end(), [](const Horse& h) { return h.done(); }))
        fail("the route did not finish");
    for (const Horse& h : riders)
        rep.held += h.held;
    for (const Peer& p : peers)
    {
        const streaming::Stats st = p.streamer.stats();
        rep.maxPending = std::max(rep.maxPending, p.maxPending);
        rep.maxApplied = std::max(rep.maxApplied, p.maxApplied);
        rep.maxTiles = std::max(rep.maxTiles, p.maxTiles);
        rep.cancelled += st.cancelled, rep.rejectedStale += st.rejectedStale, rep.rejectedCancelled += st.rejectedCancelled;
        rep.overBudget += st.overBudget;
        rep.solidsChecked += p.solidsChecked;
        rep.finalPending += st.pending() + p.flights.size();
        if (p.name == "late")
            rep.lateSolids = p.solidsChecked;
        // Nothing resident may hold an old generation or the removed boulder.
        for (const auto& [k, t] : p.streamer.tiles())
        {
            if (t.hasCollision && t.collisionToken != p.streamer.token())
                fail(p.name + " still holds old collision at the end");
            for (const streaming::Boulder& b : t.boulders)
                if (rep.edited && b.id == editId)
                    fail(p.name + " holds the removed boulder at the end");
        }
    }
    rep.serverMaxResident = server.maxResident;
    rep.evicted = server.streamer.stats().evicted;
    return rep;
}

} // namespace streamcourse

GENFIELD_EXACT_END
