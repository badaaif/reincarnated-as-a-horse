#include "Engine/SkeletalMesh.h"
#include "Features/DateGrove/DateGrove.h"
#include "Features/DateGrove/Palms.h"
#include "Features/RideNaqeeb/RideNaqeeb.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
// Tools/DateGrove/tests.cpp covers the rules, dance and shapes offline. These tests cover what
// only Unreal knows: the imported skeleton, the maps and the replicated classes.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDateGroveSkeleton, "HorseGame.DateGrove.DancesOnTheImportedSkeleton",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDateGroveSkeleton::RunTest(const FString& Parameters)
{
    const auto* Model = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Features/RideNaqeeb/Naqeeb.Naqeeb"));
    if (!TestNotNull(TEXT("Naqeeb"), Model))
        return false;
    const std::vector<dategrove::Joint> Rest = UNaqeebMesh::RestJoints(*Model);
    dategrove::Dancer Dancer;
    if (!TestTrue(TEXT("Every joint the dance needs exists"), Dancer.setup(Rest)))
        return false;
    // Tools/DateGrove/rest-pose.txt holds the same joints, so the offline results apply here.
    for (const dategrove::Joint& Joint : Rest)
    {
        const FVector At(Joint.at.x, Joint.at.y, Joint.at.z);
        if (Joint.name == "Pelvis")
            TestEqual(TEXT("Pelvis"), At, FVector(71.111, 0, 138.667), .5);
        else if (Joint.name == "Scapula_L")
            TestEqual(TEXT("Left shoulder"), At, FVector(-40.444, 17.333, 149.778), .5);
    }
    TestTrue(TEXT("An idle horse keeps its pose"), Dancer.pose(3, 0, 0, {}).empty());
    TestFalse(TEXT("A dancing horse moves"), Dancer.pose(3, 1, 0, {}).empty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDateGroveSetup, "HorseGame.DateGrove.Setup",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDateGroveSetup::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("The arena has a grove"), ADateGrove::Spot(TEXT("UEDPIE_0_Entry")).IsSet());
    TestTrue(TEXT("Pine Valley has a grove"), ADateGrove::Spot(TEXT("PineTrail")).IsSet());
    TestFalse(TEXT("Unchecked maps have none"), ADateGrove::Spot(TEXT("TrailTest")).IsSet());
    TestTrue(TEXT("The grove replicates"), GetDefault<ADateGrove>()->GetIsReplicated());
    TestEqual(TEXT("The tray starts full"), GetDefault<ADateGrove>()->GetBunches(), dategrove::kFullTray);
    return true;
}
#endif
