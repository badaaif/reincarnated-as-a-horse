#include "Features/GroundStreaming/GroundStreamingActor.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
// The engine build runs the same calls as Tools/GroundStreaming/tests.cpp through the module that
// ships them, plus the adapter's conversion to mesh sections.

namespace
{
void GroundStreamingSettle(streaming::Streamer& S, const std::vector<streaming::Rider>& Riders)
{
    for (int32 I = 0; I < 400 && (I == 0 || S.stats().pending() > 0); ++I)
    {
        S.update(Riders);
        for (const streaming::Job& J : S.dispatch())
            S.complete(streaming::build(J));
        S.apply();
    }
}

// Count of collision edge points on the line X = At that a visual mesh does not share.
int32 GroundStreamingEdgeMismatches(const std::vector<genfield::Vertex>& A, const std::vector<genfield::Vertex>& B, float At)
{
    TSet<FVector3f> Left, Right;
    for (const genfield::Vertex& V : A)
        if (V.x == At)
            Left.Add(FVector3f(V.x, V.y, V.z));
    for (const genfield::Vertex& V : B)
        if (V.x == At)
            Right.Add(FVector3f(V.x, V.y, V.z));
    return Left.Difference(Right).Num() + Right.Difference(Left).Num() + (Left.Num() == 0);
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGroundStreamingEdges, "HorseGame.GroundStreaming.DetailLevelsShareEdges",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGroundStreamingEdges::RunTest(const FString& Parameters)
{
    const genfield::Field Field = streamcourse::field();
    const float Line = float(Field.layout.originX + 7 * Field.layout.patchSize);
    for (int32 A = 0; A <= streaming::kMaxLevel; ++A)
        for (int32 B = 0; B <= streaming::kMaxLevel; ++B)
            TestEqual(FString::Printf(TEXT("Edge points differing between level %d and level %d"), A, B),
                      GroundStreamingEdgeMismatches(streaming::visualMesh(Field, {6, 1}, A), streaming::visualMesh(Field, {7, 1}, B), Line), 0);
    TArray<FVector> Vertices, Normals;
    TArray<int32> Triangles;
    TArray<FColor> Colours;
    const std::vector<genfield::Vertex> Coarse = streaming::visualMesh(Field, {6, 1}, 2);
    GroundStreamingMesh::ToSection(Coarse, Vertices, Triangles, Normals, Colours);
    TestEqual(TEXT("One vertex per corner"), Vertices.Num(), int32(Coarse.size()));
    TestTrue(TEXT("Coarser than full detail"), Coarse.size() < 2400 / 2);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGroundStreamingCancel, "HorseGame.GroundStreaming.CancelledResultsAreRefused",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGroundStreamingCancel::RunTest(const FString& Parameters)
{
    const genfield::Field Field = streamcourse::field();
    streaming::Streamer S(streamcourse::config(true), Field);
    const double Y = streamcourse::pathY(Field, 0);
    S.update({{1, 0, Y}});
    std::vector<streaming::Job> Jobs = S.dispatch();
    TestTrue(TEXT("Jobs started"), !Jobs.empty());
    S.update({{1, -4500, Y}});
    int32 Refused = 0;
    for (const streaming::Job& J : Jobs)
    {
        streaming::Job Copy = J;
        Copy.cancelled.reset(); // Pretend the builder never looked at the flag.
        Refused += S.complete(streaming::build(Copy)) == streaming::Result::Cancelled;
    }
    TestEqual(TEXT("Results refused after the rider left"), Refused, int32(Jobs.size()));
    TestTrue(TEXT("Nothing applied"), S.apply().empty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGroundStreamingRemovedBoulderTest, "HorseGame.GroundStreaming.RemovedBoulderStaysGone",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGroundStreamingRemovedBoulderTest::RunTest(const FString& Parameters)
{
    const genfield::Field Field = streamcourse::field();
    const streamcourse::TestEdit Edit = streamcourse::testEdit(Field);
    if (!TestTrue(TEXT("The course has a test boulder"), Edit.id != 0))
        return false;
    streaming::Streamer S(streamcourse::config(true), Field);
    const std::vector<streaming::Rider> Start{{1, streamcourse::kStartX, -2500}}, Far{{1, 4200, streamcourse::pathY(Field, 4200)}};
    GroundStreamingSettle(S, Start);
    TestTrue(TEXT("Removed once"), S.edits().remove(Edit.tile, Edit.id));
    GroundStreamingSettle(S, Start);
    GroundStreamingSettle(S, Far);
    TestNull(TEXT("Evicted"), S.tile(Edit.tile));
    GroundStreamingSettle(S, Start);
    const streaming::TileState* Tile = S.tile(Edit.tile);
    if (!TestNotNull(TEXT("Rebuilt"), Tile))
        return false;
    TestTrue(TEXT("Has collision again"), Tile->hasCollision);
    for (const streaming::Boulder& B : Tile->boulders)
        TestNotEqual(TEXT("Boulder id"), B.id, Edit.id);
    TestTrue(TEXT("Footing for the rider"), S.footingSafe(Start));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGroundStreamingSavedEditsTest, "HorseGame.GroundStreaming.SavedEditsRoundTrip",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGroundStreamingSavedEditsTest::RunTest(const FString& Parameters)
{
    const genfield::Field Field = streamcourse::field();
    const streamcourse::TestEdit Edit = streamcourse::testEdit(Field);
    streaming::EditRecord Record;
    Record.remove(Edit.tile, Edit.id);
    const std::string Text = streaming::saveEdits(Record.all(), Field.seed, Field.version);
    TestTrue(TEXT("Same edits, same bytes"), Text == streaming::saveEdits(Record.all(), Field.seed, Field.version));
    const std::optional<streaming::EditRecord::Map> Loaded = streaming::loadEdits(Text, Field.seed, Field.version);
    TestTrue(TEXT("Round trip"), Loaded.has_value() && *Loaded == Record.all());
    TestFalse(TEXT("Truncated file refused"), streaming::loadEdits(Text.substr(0, Text.size() / 2), Field.seed, Field.version).has_value());
    TestFalse(TEXT("Other seed refused"), streaming::loadEdits(Text, Field.seed + 1, Field.version).has_value());
    return true;
}
#endif
