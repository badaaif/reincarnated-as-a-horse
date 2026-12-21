#include "Features/GenerationField/FieldMarkers.h"
#include "Features/GenerationField/GenerationField.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
// The engine build runs the same calls as Tools/GenerationField/tests.cpp, through the module that
// ships them, plus the adapter's conversion to mesh sections.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGenerationFieldSeams, "HorseGame.GenerationField.HalvesMatchTheWhole",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGenerationFieldSeams::RunTest(const FString& Parameters)
{
    genfield::Field Field;
    Field.layout.originX = -1000;
    Field.layout.originY = -1000;
    Field.layout.patchesY = 2;
    Field.layout.hillX = 1000; // On the seam, at the world origin.
    Field.layout.hillY = 1000;
    const int64 N = genfield::cellsPerPatch(Field.layout);
    const genfield::Surface Whole = genfield::build(Field, genfield::fixtureRegion(Field));
    const genfield::Surface Right = genfield::build(Field, {N, 0, 2 * N, 2 * N});
    const genfield::Surface Left = genfield::build(Field, {0, 0, N, 2 * N});
    if (!TestTrue(TEXT("Built"), Whole.ok() && Left.ok() && Right.ok()))
        return false;
    int32 Mismatches = 0;
    for (int64 J = 0; J < 2 * N; ++J)
        for (int64 I = 0; I < 2 * N; ++I)
        {
            const genfield::Vertex* Part = I < N ? Left.cell(I, J) : Right.cell(I, J);
            for (int32 K = 0; K < 6; ++K)
                Mismatches += !(Whole.cell(I, J)[K] == Part[K]);
        }
    TestEqual(TEXT("Cells differing between the whole and its halves"), Mismatches, 0);
    TestTrue(TEXT("The seam crosses the hill"), Whole.corner(N, N) > 100);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGenerationFieldMarkers, "HorseGame.GenerationField.MarkersHaveOneOwner",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGenerationFieldMarkers::RunTest(const FString& Parameters)
{
    genfield::Field Field;
    const genfield::Layer Markers{genfield::layerId("Markers"), AFieldMarkers::Spacing};
    TMap<uint64, genfield::PatchId> Owners;
    int32 Duplicates = 0;
    for (const genfield::PatchId Patch : {genfield::PatchId{1, 0}, genfield::PatchId{0, 0}, genfield::PatchId{-1, -1}})
        for (const genfield::Candidate& C : genfield::candidates(Field, Markers, Patch).items)
        {
            Duplicates += Owners.Contains(C.id);
            Owners.Add(C.id, C.owner);
            TestTrue(TEXT("Owned by the patch that contains it"), genfield::patchAt(Field, C.x, C.y) == Patch);
        }
    TestEqual(TEXT("Markers placed twice"), Duplicates, 0);
    TestTrue(TEXT("Enough markers"), Owners.Num() > 200);
    genfield::Field Other = Field;
    Other.seed = Field.seed + 1;
    const auto Before = genfield::candidates(Field, Markers, {0, 0}).items, After = genfield::candidates(Other, Markers, {0, 0}).items;
    if (!TestTrue(TEXT("Markers in patch (0, 0)"), !Before.empty() && !After.empty()))
        return false;
    TestNotEqual(TEXT("A new seed moves the markers"), After.front().id, Before.front().id);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGenerationFieldInvalid, "HorseGame.GenerationField.InvalidExtentFails",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGenerationFieldInvalid::RunTest(const FString& Parameters)
{
    const genfield::Field Field;
    TestFalse(TEXT("Empty region"), genfield::build(Field, {4, 0, 4, 9}).ok());
    TestFalse(TEXT("Inverted region"), genfield::build(Field, {0, 9, 4, 0}).ok());
    TestTrue(TEXT("Nothing built on failure"), genfield::build(Field, {0, 0, 4096, 4096}).vertices.empty());
    genfield::Field Bad = Field;
    Bad.layout.cell = 30;
    TestFalse(TEXT("Patch not a whole number of cells"), genfield::validate(Bad).empty());
    const genfield::Field Parsed = GenerationFieldMesh::FromCommandLine(TEXT("-FieldSeed=9 -FieldPreset=flat -FieldPatches=3x2"));
    TestTrue(TEXT("Command line"), Parsed.seed == 9 && Parsed.preset == genfield::Preset::Flat && Parsed.layout.patchesX == 3 &&
                                       Parsed.layout.patchesY == 2);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGenerationFieldSection, "HorseGame.GenerationField.SectionMatchesSurface",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGenerationFieldSection::RunTest(const FString& Parameters)
{
    const genfield::Field Field;
    const genfield::Surface Surface = genfield::build(Field, genfield::patchRegion(Field, 1, 0));
    if (!TestTrue(TEXT("Built"), Surface.ok()))
        return false;
    TArray<FVector> Vertices, Normals;
    TArray<int32> Triangles;
    TArray<FColor> Colours;
    GenerationFieldMesh::ToSection(Surface, Vertices, Triangles, Normals, Colours);
    TestEqual(TEXT("Three indices per triangle"), Triangles.Num(), Vertices.Num());
    TestEqual(TEXT("Twenty by twenty cells of two triangles"), Triangles.Num(), 20 * 20 * 6);
    int32 Down = 0, Off = 0, Glowing = 0;
    for (int32 T = 0; T < Triangles.Num(); T += 3)
    {
        // Unreal's face normal for (P0, P1, P2) is (P1 - P2) x (P0 - P2).
        const FVector P0 = Vertices[Triangles[T]], P1 = Vertices[Triangles[T + 1]], P2 = Vertices[Triangles[T + 2]];
        const FVector Face = FVector::CrossProduct(P1 - P2, P0 - P2).GetSafeNormal();
        Down += Face.Z <= 0;
        Off += !Face.Equals(Normals[T], 1e-3);
        for (int32 K = 0; K < 3; ++K)
            Glowing += Colours[T + K].A != 0;
        Off += FMath::Abs(genfield::surfaceHeight(Field, P0.X, P0.Y) - P0.Z) > 1e-2;
    }
    TestEqual(TEXT("Triangles facing down"), Down, 0);
    TestEqual(TEXT("Normals or heights off the surface"), Off, 0);
    TestEqual(TEXT("Glowing vertices"), Glowing, 0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGenerationFieldLayout, "HorseGame.GenerationField.CallerLayoutRoundTrips",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGenerationFieldLayout::RunTest(const FString& Parameters)
{
    genfield::Layout Mine;
    Mine.originX = -4800, Mine.originY = -4500, Mine.hillX = 5700, Mine.hillRadius = 1700, Mine.pathBend = 1800, Mine.relief = 6;
    genfield::Layout Back;
    TestTrue(TEXT("Unpacks its own packing"), GenerationFieldMesh::UnpackLayout(GenerationFieldMesh::PackLayout(Mine), Back));
    TestTrue(TEXT("Every value survives"), GenerationFieldMesh::PackLayout(Back) == GenerationFieldMesh::PackLayout(Mine));
    TestFalse(TEXT("Refuses a short array"), GenerationFieldMesh::UnpackLayout(TArray<double>{1, 2, 3}, Back));
    TestFalse(TEXT("A caller layout differs from the default"),
              GenerationFieldMesh::PackLayout(Mine) == GenerationFieldMesh::PackLayout(genfield::Layout()));
    return true;
}

#endif

// The same pinned digest as Tools/GenerationField/tests.cpp. A Windows or Mac build that rounds any
// placement function differently from the Linux server fails here instead of desynchronising.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGenerationFieldDetMathGolden, "HorseGame.GenerationField.DetMathGolden",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FGenerationFieldDetMathGolden::RunTest(const FString&)
{
    const uint64 Got = genfield::dm::goldenHash();
    TestEqual(TEXT("deterministic math digest"), Got, uint64(genfield::dm::kGoldenHash));
    TestEqual(TEXT("hypot(3, 4)"), genfield::dm::hypot(3, 4), 5.0);
    return true;
}
