#include "Features/RideNaqeeb/RideNaqeeb.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNaqeebAssets, "HorseGame.RideNaqeeb.Assets",
                                EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNaqeebAssets::RunTest(const FString& Parameters)
{
    const auto* Feature = GetDefault<URideNaqeebFeature>();
    const auto* Model = Feature->Model.Get();
    if (!TestNotNull(TEXT("Naqeeb"), Model) || !TestEqual(TEXT("Clips"), Feature->Clips.Num(), 5))
        return false;
    TestEqual(TEXT("Bones"), Model->GetRefSkeleton().GetNum(), 36);
    TestEqual(TEXT("Materials"), Model->GetMaterials().Num(), 6);
    const int32 Frames[] = {30, 20, 18, 15, 35};
    for (int32 I = 0; I < 5; ++I)
    {
        const auto* Clip = Feature->Clips[I].Get();
        if (!TestNotNull(TEXT("Animation"), Clip))
            continue;
        TestTrue(*Clip->GetName(), Clip->GetSkeleton() == Model->GetSkeleton());
        TestTrue(*Clip->GetName(), FMath::IsNearlyEqual(Clip->GetPlayLength(), Frames[I] / 30.f));
    }
    return true;
}
#endif
