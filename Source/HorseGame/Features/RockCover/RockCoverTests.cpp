#include "Features/RockCover/RockCoverActor.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Misc/AutomationTest.h"
#include "UObject/Package.h"

#if WITH_DEV_AUTOMATION_TESTS
// The same planner calls as Tools/RockCover/tests.cpp, through the module that ships them, plus the
// adapter's collision shapes and mesh names.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRockCoverOrder, "HorseGame.RockCover.StonesIgnoreBuildOrder",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FRockCoverOrder::RunTest(const FString& Parameters)
{
    const genfield::Field Field;
    const rocks::PatchStones Second = rocks::plan(Field, rocks::bank(), {1, 0});
    const rocks::PatchStones First = rocks::plan(Field, rocks::bank(), {0, 0});
    const rocks::PatchStones Again = rocks::plan(Field, rocks::bank(), {1, 0});
    if (!TestTrue(TEXT("Planned"), First.ok() && Second.ok() && Again.ok() && Second.stones.size() == Again.stones.size()))
        return false;
    int32 Moved = 0;
    for (size_t I = 0; I < Second.stones.size(); ++I)
        Moved += !Second.stones[I].sameBody(Again.stones[I]);
    TestEqual(TEXT("Stones moved on a revisit"), Moved, 0);
    rocks::Preset Mossy = rocks::bank();
    Mossy.mossWetness = 0.05;
    const rocks::PatchStones Green = rocks::plan(Field, Mossy, {0, 0});
    int32 BodiesChanged = Green.stones.size() == First.stones.size() ? 0 : 1;
    for (size_t I = 0; I < FMath::Min(Green.stones.size(), First.stones.size()); ++I)
        BodiesChanged += !Green.stones[I].sameBody(First.stones[I]);
    TestEqual(TEXT("Moss moved a footprint"), BodiesChanged, 0);
    TestTrue(TEXT("The probe boulder exists on the default seed"), rocks::probeBoulder(Field, rocks::bank()).has_value());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRockCoverShapes, "HorseGame.RockCover.CollisionFollowsFootprint",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FRockCoverShapes::RunTest(const FString& Parameters)
{
    rocks::Stone Ledge;
    Ledge.shape = rocks::Ledge;
    Ledge.x = 100, Ledge.y = 200, Ledge.z = 5;
    Ledge.footprint = {true, 0, 150, 50, 30, 70};
    FVector Extent;
    float Radius;
    const FTransform Box = RockCoverArt::CollisionTransform(Ledge, Extent, Radius);
    TestEqual(TEXT("Ledge box"), Extent, FVector(150, 50, 35));
    TestEqual(TEXT("Ledge centre"), Box.GetLocation(), FVector(100, 200, 40));
    TestTrue(TEXT("Ledge yaw"), FMath::IsNearlyEqual(Box.Rotator().Yaw, 30.0, 1e-3));
    rocks::Stone Boulder = Ledge;
    Boulder.shape = rocks::Boulder;
    Boulder.footprint = {false, 70, 0, 0, 0, 100};
    RockCoverArt::CollisionTransform(Boulder, Extent, Radius);
    TestEqual(TEXT("Boulder sphere"), Radius, 70.f);
    Boulder.mossy = true;
    Boulder.mineral = rocks::Slate;
    Boulder.worn = true;
    TestEqual(TEXT("Mesh name"), RockCoverArt::MeshPath(Boulder),
              FString(TEXT("/Game/Features/RockCover/SM_Rock_Boulder_Worn_Slate_Moss.SM_Rock_Boulder_Worn_Slate_Moss")));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRockCoverBatches, "HorseGame.RockCover.BatchesNeverCollide",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// Test clients run with -nullrhi and draw no gravel, so a riding probe cannot show that gravel never
// slows a horse. The adapter configures every drawn batch and every solid through these functions.
bool FRockCoverBatches::RunTest(const FString& Parameters)
{
    auto* Batch = NewObject<UInstancedStaticMeshComponent>(GetTransientPackage());
    RockCoverArt::ConfigureBatch(*Batch);
    TestTrue(TEXT("Batch has no collision"), Batch->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
    TestFalse(TEXT("Batch affects navigation"), Batch->CanEverAffectNavigation());
    auto* Solid = NewObject<UBoxComponent>(GetTransientPackage());
    RockCoverArt::ConfigureSolid(*Solid);
    TestTrue(TEXT("Solid collides"), Solid->GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics);
    TestTrue(TEXT("Solid blocks pawns"), Solid->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block);
    TestTrue(TEXT("Solid cannot be stepped onto"), Solid->CanCharacterStepUpOn == ECB_No);
    TestTrue(TEXT("Solid is static"), Solid->Mobility == EComponentMobility::Static);
    TestEqual(TEXT("Meadow preset"), FString(ANSI_TO_TCHAR(RockCoverArt::PresetOf(1).name)), FString(TEXT("Meadow")));
    TestEqual(TEXT("Preset flag"), int32(RockCoverArt::PresetFromCommandLine(TEXT("-RockPreset=Meadow"))), 1);
    TestEqual(TEXT("Default preset"), int32(RockCoverArt::PresetFromCommandLine(TEXT(""))), 0);
    return true;
}
#endif
