// Offline tests for GroundStreaming.h and the streaming course. No engine needed:
//   Tools/GroundStreaming/build.sh
#include "../../Tools/GroundStreaming/Scenario.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <tuple>

namespace
{
int failures = 0;
#define CHECK(cond)                                                                    \
    do                                                                                 \
    {                                                                                  \
        if (!(cond))                                                                   \
        {                                                                              \
            std::printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond);            \
            ++failures;                                                                \
        }                                                                              \
    } while (0)

using streaming::TileKey;

// Runs a peer until nothing is pending: builds finish at once and every result is applied.
void settle(streaming::Streamer& s, const std::vector<streaming::Rider>& riders, std::optional<uint32_t> viewer = {})
{
    for (int i = 0; i < 400; ++i)
    {
        s.update(riders, viewer);
        for (const streaming::Job& j : s.dispatch())
            s.complete(streaming::build(j));
        s.apply();
        if (s.stats().pending() == 0)
            return;
    }
    std::printf("  settle did not finish\n");
    ++failures;
}

// Triangle edges lying on the line X = at (vertical = true) or Y = at, as sorted point pairs.
using Segment = std::tuple<float, float, float, float>;
std::set<Segment> edgeSegments(const std::vector<genfield::Vertex>& v, float at, bool vertical)
{
    std::set<Segment> out;
    for (size_t t = 0; t + 2 < v.size(); t += 3)
        for (int k = 0; k < 3; ++k)
        {
            const genfield::Vertex& a = v[t + size_t(k)];
            const genfield::Vertex& b = v[t + size_t((k + 1) % 3)];
            const bool on = vertical ? (a.x == at && b.x == at) : (a.y == at && b.y == at);
            if (!on)
                continue;
            float pa = vertical ? a.y : a.x, pb = vertical ? b.y : b.x, za = a.z, zb = b.z;
            if (pb < pa)
                std::swap(pa, pb), std::swap(za, zb);
            out.insert({pa, za, pb, zb});
        }
    return out;
}

bool facesUp(const std::vector<genfield::Vertex>& v)
{
    for (const genfield::Vertex& x : v)
        if (!(x.nz > 0))
            return false;
    return true;
}

struct Slope final : genfield::Ground
{
    double height(double x, double y) const override { return 40 + 0.02 * x + 30 * std::sin(y / 300.0) * std::cos(x / 410.0); }
    void weights(double, double, genfield::Sample& s) const override { s.soil = 0.6, s.wetness = 0.3; }
};

void edgesMatchAtEveryLevel(const genfield::Field& f, TileKey a)
{
    const double size = f.layout.patchSize;
    const TileKey east{a.x + 1, a.y}, north{a.x, a.y + 1};
    const float lineX = float(f.layout.originX + double(east.x) * size), lineY = float(f.layout.originY + double(north.y) * size);
    const auto collisionEast = edgeSegments(genfield::build(f, genfield::patchRegion(f, a.x, a.y)).vertices, lineX, true);
    CHECK(collisionEast.size() == size_t(genfield::cellsPerPatch(f.layout)));
    for (int la = 0; la <= streaming::kMaxLevel; ++la)
    {
        const auto mesh = streaming::visualMesh(f, a, la);
        CHECK(facesUp(mesh));
        CHECK(edgeSegments(mesh, lineX, true) == collisionEast);
        for (int lb = 0; lb <= streaming::kMaxLevel; ++lb)
        {
            CHECK(edgeSegments(mesh, lineX, true) == edgeSegments(streaming::visualMesh(f, east, lb), lineX, true));
            CHECK(edgeSegments(mesh, lineY, false) == edgeSegments(streaming::visualMesh(f, north, lb), lineY, false));
        }
    }
}
} // namespace

static void configRejectsBadValues()
{
    std::puts("config rejects bad values with a reason");
    streaming::Config c;
    CHECK(streaming::validate(c).empty());
    auto bad = [](auto edit) {
        streaming::Config x;
        edit(x);
        return !streaming::validate(x).empty();
    };
    CHECK(bad([](streaming::Config& x) { x.radius = -1; }));
    CHECK(bad([](streaming::Config& x) { x.lookahead = std::nan(""); }));
    CHECK(bad([](streaming::Config& x) { x.maxJobs = 0; }));
    CHECK(bad([](streaming::Config& x) { x.applyPerTick = 0; }));
    CHECK(bad([](streaming::Config& x) { x.collision = x.visuals = false; }));
    CHECK(bad([](streaming::Config& x) { x.detailBias = 3; }));
    CHECK(bad([](streaming::Config& x) { x.bounded = true; }));
    streaming::Config broken;
    broken.maxResident = 0;
    streaming::Streamer s(broken, streamcourse::field());
    CHECK(s.error() == "maxResident must be at least 1");
    s.update({{1, 0, -3500}});
    CHECK(s.dispatch().empty() && s.stats().tiles == 0);
    genfield::Field badField = streamcourse::field();
    badField.layout.cell = 33;
    CHECK(!streaming::Streamer(streaming::Config{}, badField).error().empty());
}

static void detailLevelsShareTheirEdges()
{
    std::puts("tiles at different detail levels share every edge segment with each other and with collision");
    edgesMatchAtEveryLevel(streamcourse::field(), {6, 1});
    edgesMatchAtEveryLevel(streamcourse::field(), {-1, -1}); // Negative indices, off the course.
    genfield::Field outside = streamcourse::field();
    outside.ground = std::make_shared<Slope>();
    edgesMatchAtEveryLevel(outside, {2, 0});
    const genfield::Field f = streamcourse::field();
    CHECK(streaming::visualMesh(f, {6, 1}, 0).size() == 2400);
    CHECK(streaming::visualMesh(f, {6, 1}, 1).size() < 1000);
    CHECK(streaming::visualMesh(f, {6, 1}, 2).size() < 500);
}

static void lookaheadAndBlockers()
{
    std::puts("a galloping rider requires the tiles ahead; missing neighbours become blockers");
    const genfield::Field f = streamcourse::field();
    streaming::Streamer s(streamcourse::config(true), f);
    const double y = streamcourse::pathY(f, -500);
    // Both in tile 4. The galloping one is near its east edge and crosses into tile 6 within 1.5 s.
    const streaming::Rider still{1, -500, y}, fast{1, -100, y, streamcourse::kGallop, 0};
    s.update({still});
    CHECK(!s.tile({6, 1}) || !s.tile({6, 1})->required);
    s.update({fast});
    CHECK(s.tile({6, 1}) && s.tile({6, 1})->required);
    CHECK(!s.tile({2, 1}) || !s.tile({2, 1})->required); // Nothing extra behind.
    // Only the rider's own tile built: its neighbours are blockers, the rider's tile is not.
    streaming::Streamer one(streamcourse::config(true), f);
    one.update({still});
    for (streaming::Job& j : one.dispatch())
        if (j.key == TileKey{4, 1})
            one.complete(streaming::build(j));
    one.apply();
    CHECK(one.footingSafe({still}));
    const auto blocks = one.blockers({still});
    CHECK(std::find(blocks.begin(), blocks.end(), TileKey{4, 1}) == blocks.end());
    CHECK(std::find(blocks.begin(), blocks.end(), TileKey{5, 1}) != blocks.end());
    CHECK(std::none_of(blocks.begin(), blocks.end(), [](TileKey k) { return k.y > 2 || k.y < 0; })); // Bounded.
    CHECK(one.canStand(-500, -1000)); // Off the course: the arena floor.
}

static void cancelledJobsAreRefused()
{
    std::puts("leaving a neighbourhood cancels its jobs and refuses their results");
    streaming::Config c;
    c.visuals = false;
    streaming::Streamer s(c, streamcourse::field());
    s.update({{1, 0, 0}});
    std::vector<streaming::Job> jobs = s.dispatch();
    CHECK(jobs.size() == c.maxJobs);
    std::vector<streaming::TileBuild> early;
    for (const streaming::Job& j : jobs)
        early.push_back(streaming::build(j)); // Built before the cancellation.
    s.update({{1, 50000, 50000}});            // Teleport far away.
    CHECK(s.stats().cancelled == jobs.size());
    for (const streaming::Job& j : jobs)
        CHECK(j.cancelled->load());
    CHECK(streaming::build(jobs[0]).cancelled); // A builder that checks the flag skips the work.
    for (streaming::TileBuild& b : early)
        CHECK(s.complete(std::move(b)) == streaming::Result::Cancelled);
    CHECK(s.apply().empty());
    for (const auto& [k, t] : s.tiles())
        CHECK(streaming::distance(k, streaming::tileAt(s.field(), 50000, 50000)) <= 2);
}

static void editsSurviveRebuildsAndEviction()
{
    std::puts("a removed boulder stays gone through an in-flight build, eviction and return");
    const genfield::Field f = streamcourse::field();
    streaming::Streamer s(streamcourse::config(true), f);
    const streaming::Rider home{1, -1500, streamcourse::pathY(f, -1500)};
    const TileKey tile = streaming::tileAt(f, home.x, home.y);
    settle(s, {home});
    const std::vector<streaming::Boulder> before = s.tile(tile)->boulders;
    if (before.empty())
        return std::puts("  FAILED: no boulder in the test tile"), void(++failures);
    const uint64_t id = before.front().id, oldChecksum = s.tile(tile)->checksum;
    // Rebuild the tile (a new generation) and remove the boulder while that build runs.
    s.setField(f);
    s.update({home});
    std::vector<streaming::Job> jobs = s.dispatch();
    CHECK(s.edits().remove(tile, id));
    CHECK(!s.edits().remove(tile, id));
    int stale = 0;
    for (const streaming::Job& j : jobs)
        stale += s.complete(streaming::build(j)) == streaming::Result::Stale && j.key == tile;
    CHECK(stale == 1);
    CHECK(s.tile(tile)->hasCollision); // The old collision stays meanwhile.
    settle(s, {home});
    auto lacks = [&]() {
        const streaming::TileState* t = s.tile(tile);
        return t && t->hasCollision && std::none_of(t->boulders.begin(), t->boulders.end(), [&](const auto& b) { return b.id == id; });
    };
    CHECK(lacks());
    CHECK(s.tile(tile)->boulders.size() + 1 == before.size());
    CHECK(s.tile(tile)->checksum != oldChecksum);
    settle(s, {{1, 4200, streamcourse::pathY(f, 4200)}});
    CHECK(!s.tile(tile));
    settle(s, {home});
    CHECK(lacks());
    // A client given the record by assignment builds the same solids.
    streaming::Streamer client(streamcourse::config(false), f);
    client.edits().assign(s.edits().all());
    settle(client, {home}, 1u);
    CHECK(client.tile(tile) && client.tile(tile)->checksum == s.tile(tile)->checksum);
}

static void savedEditsSurviveARestart()
{
    std::puts("saved edits survive a restart; bad files are refused whole");
    const genfield::Field f = streamcourse::field();
    const streaming::Rider home{1, -1500, streamcourse::pathY(f, -1500)};
    const TileKey tile = streaming::tileAt(f, home.x, home.y);
    // The run that never restarts.
    streaming::Streamer kept(streamcourse::config(true), f);
    settle(kept, {home});
    if (kept.tile(tile)->boulders.empty())
        return std::puts("  FAILED: no boulder in the test tile"), void(++failures);
    const uint64_t id = kept.tile(tile)->boulders.front().id;
    CHECK(kept.edits().remove(tile, id));
    settle(kept, {home});
    // Save, write atomically (temp file and rename, as the server does), restart, load.
    const std::string text = streaming::saveEdits(kept.edits().all(), f.seed, f.version);
    CHECK(text == streaming::saveEdits(kept.edits().all(), f.seed, f.version)); // Same record, same bytes.
    const std::string path = "build/ground-edits-test.txt";
    {
        std::ofstream(path + ".tmp", std::ios::binary) << text;
        CHECK(std::rename((path + ".tmp").c_str(), path.c_str()) == 0);
    }
    std::ifstream file(path, std::ios::binary);
    const std::string read((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    CHECK(read == text);
    std::string why;
    const auto loaded = streaming::loadEdits(read, f.seed, f.version, &why);
    CHECK(loaded && why.empty());
    streaming::Streamer restarted(streamcourse::config(true), f);
    if (loaded)
        restarted.edits().assign(*loaded);
    settle(restarted, {home});
    const streaming::TileState* t = restarted.tile(tile);
    CHECK(t && std::none_of(t->boulders.begin(), t->boulders.end(), [&](const auto& b) { return b.id == id; }));
    CHECK(t && t->checksum == kept.tile(tile)->checksum);
    // Ride away until the tile is evicted, then back: still gone after the restart.
    settle(restarted, {{1, 4200, streamcourse::pathY(f, 4200)}});
    CHECK(!restarted.tile(tile));
    settle(restarted, {home});
    CHECK(restarted.tile(tile) && restarted.tile(tile)->checksum == kept.tile(tile)->checksum);
    // Saving the restarted record gives the same file.
    CHECK(streaming::saveEdits(restarted.edits().all(), f.seed, f.version) == text);
    // Refusals: truncated, altered, another seed or version, empty.
    for (size_t cut : {size_t(0), size_t(10), text.size() / 2, text.size() - 1})
        CHECK(!streaming::loadEdits(text.substr(0, cut), f.seed, f.version));
    std::string altered = text;
    altered[altered.find("tile ") + 5] ^= 1;
    CHECK(!streaming::loadEdits(altered, f.seed, f.version, &why) && why.find("checksum") != std::string::npos);
    CHECK(!streaming::loadEdits(text, f.seed + 1, f.version, &why) && why.find("seed") != std::string::npos);
    CHECK(!streaming::loadEdits(text, f.seed, f.version + 1));
    // An empty record round-trips to no edits.
    const auto none = streaming::loadEdits(streaming::saveEdits({}, f.seed, f.version), f.seed, f.version);
    CHECK(none && none->empty());
    std::remove(path.c_str());
}

static void serverKeepsBothNeighbourhoods()
{
    std::puts("the server keeps collision around both riders while they are apart");
    const genfield::Field f = streamcourse::field();
    streaming::Streamer s(streamcourse::config(true), f);
    const std::vector<streaming::Rider> apart{{1, -4200, streamcourse::pathY(f, -4200)}, {2, 4200, streamcourse::pathY(f, 4200)}};
    settle(s, apart);
    CHECK(s.footingSafe(apart));
    for (int64_t y = 0; y < 3; ++y)
    {
        for (int64_t x : {0, 1, 8, 9})
            CHECK(s.tile({x, y}) && s.tile({x, y})->hasCollision);
        for (int64_t x : {3, 4, 5, 6})
            CHECK(!s.tile({x, y}));
    }
    // Only the ring just beyond each neighbourhood is blocked, never the riders' own tiles.
    for (const TileKey k : s.blockers(apart))
        CHECK(k.x == 2 || k.x == 7);
}

static void detailNeverChangesCollision()
{
    std::puts("clients at different detail build identical collision");
    const genfield::Field f = streamcourse::field();
    const std::vector<streaming::Rider> riders{{1, -500, streamcourse::pathY(f, -500)}};
    streaming::Streamer fine(streamcourse::config(false, 0), f), coarse(streamcourse::config(false, 2), f), server(streamcourse::config(true), f);
    settle(fine, riders, 1u), settle(coarse, riders, 1u), settle(server, riders);
    int compared = 0, differentLevels = 0;
    for (const auto& [k, t] : server.tiles())
    {
        const streaming::TileState *a = fine.tile(k), *b = coarse.tile(k);
        CHECK(a && b && a->checksum == t.checksum && b->checksum == t.checksum);
        differentLevels += a && b && a->level != b->level;
        ++compared;
    }
    CHECK(compared == 9 && differentLevels == compared);
}

static void serverRingContainsTheClients()
{
    std::puts("the server requires every tile a client requires for the same riders, plus its longer lookahead");
    const genfield::Field f = streamcourse::field();
    size_t extra = 0, checked = 0;
    for (double vx : {-772.0, 0.0, 772.0})
        for (double x : {-4600.0, -1800.0, 0.0, 2600.0, 4600.0})
        {
            streaming::Streamer server(streamcourse::config(true), f), client(streamcourse::config(false), f);
            const std::vector<streaming::Rider> riders{{1, x, streamcourse::pathY(f, x), vx, 0}, {2, -x, streamcourse::pathY(f, -x), -vx, 0}};
            server.update(riders);
            client.update(riders);
            for (const auto& [k, t] : client.tiles())
                if (t.required)
                {
                    const streaming::TileState* s = server.tile(k);
                    CHECK(s && s->required);
                    ++checked;
                }
            for (const auto& [k, t] : server.tiles())
                extra += t.required && !(client.tile(k) && client.tile(k)->required);
        }
    CHECK(checked > 0 && extra > 0);
}

static void courseRuns()
{
    std::puts("the course: two riders split up, meet, swap ends and return, with a slow load and a late joiner");
    const streamcourse::Report r = streamcourse::run({});
    for (const std::string& f : r.failures)
        std::printf("  %s\n", f.c_str());
    CHECK(r.ok());
    CHECK(r.held > 0); // The forced slow load stopped a rider at least once, on solid ground.
    CHECK(r.lateJoined && r.lateSolids > 20);
    CHECK(r.edited && r.editEvictions >= 2 && r.editRebuilds >= 2);
    CHECK(r.serverMaxResident <= 26 && r.maxPending <= 4 && r.maxApplied == 1);
    CHECK(r.finalPending == 0);
    CHECK(r.digest == streamcourse::run({}).digest);
}

static void normalLoadNeverHoldsAGallop()
{
    std::puts("at the normal build delay nobody is ever held");
    streamcourse::Options o;
    o.slowDelay = o.normalDelay;
    const streamcourse::Report r = streamcourse::run(o);
    CHECK(r.ok() && r.held == 0);
    CHECK(r.serverLag == 0); // The server never trails a client, so nobody would be corrected.
}

static void footingUnderAnyDelay()
{
    std::puts("any build delay holds riders at the edge but never drops them");
    uint64_t previous = 0;
    for (int delay : {1, 10, 40, 90, 150})
    {
        streamcourse::Options o;
        o.cycles = 1, o.normalDelay = delay, o.slowDelay = delay, o.slowFrom = 0, o.slowTo = 0;
        const streamcourse::Report r = streamcourse::run(o);
        for (const std::string& f : r.failures)
            std::printf("  delay %d: %s\n", delay, f.c_str());
        std::printf("  delay %3d ticks: held %llu ticks\n", delay, static_cast<unsigned long long>(r.held));
        CHECK(r.ok());
        CHECK(r.held >= previous);
        previous = r.held;
    }
    CHECK(previous > 0);
}

static void reseedRefusesStaleResults()
{
    std::puts("a seed change mid-load refuses every old result and keeps old collision until replaced");
    streamcourse::Options o;
    o.reseedAt = 300; // Inside the slow load, with builds in flight.
    const streamcourse::Report r = streamcourse::run(o);
    for (const std::string& f : r.failures)
        std::printf("  %s\n", f.c_str());
    CHECK(r.ok());
    CHECK(r.rejectedStale > 0 && r.staleApplied == 0);
}

static void residencyStaysBounded()
{
    std::puts("five cycles: residency and jobs stay bounded and evictions repeat");
    streamcourse::Options o;
    o.cycles = 5;
    const streamcourse::Report r = streamcourse::run(o);
    CHECK(r.ok());
    CHECK(r.serverMaxResident <= 26 && r.maxPending <= 4 && r.maxTiles <= 30);
    CHECK(r.evictedPerCycle.size() == 5);
    for (size_t i = 1; i < r.evictedPerCycle.size(); ++i)
        CHECK(r.evictedPerCycle[i] >= 40 && r.evictedPerCycle[i] <= 60);
    CHECK(r.finalPending == 0);
}

int main()
{
    const auto course = streamcourse::field(73);
    for (int x = 0; x < course.layout.patchesX; ++x)
        for (const auto& rock : streaming::boulders(course, {x, 1}))
        {
            CHECK(std::abs(rock.y - streamcourse::pathY(course, rock.x)) >= 150 + 1.31 * rock.radius);
            CHECK(std::hypot(rock.x - streamcourse::kStartX, rock.y + 3100) >= 180);
        }
    configRejectsBadValues();
    detailLevelsShareTheirEdges();
    lookaheadAndBlockers();
    cancelledJobsAreRefused();
    editsSurviveRebuildsAndEviction();
    savedEditsSurviveARestart();
    serverKeepsBothNeighbourhoods();
    detailNeverChangesCollision();
    serverRingContainsTheClients();
    courseRuns();
    normalLoadNeverHoldsAGallop();
    footingUnderAnyDelay();
    reseedRefusesStaleResults();
    residencyStaysBounded();
    if (failures)
        return std::printf("%d ground streaming checks failed\n", failures), 1;
    std::puts("ground streaming tests passed");
}
