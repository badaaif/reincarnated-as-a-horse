#include "Features/WoodlandCover/WoodlandCoverProbe.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "Features/GenerationField/GenerationField.h"
#include "Features/WoodlandCover/WoodlandCoverActor.h"
#include "GameFramework/PlayerState.h"
#include "Pasture.h"

namespace
{
AHorseRunner* WoodlandProbePeer(UWorld* World, const AHorseRunner& Self)
{
    for (TActorIterator<AHorseRunner> It(World); It; ++It)
        if (*It != &Self)
            return *It;
    return nullptr;
}

constexpr double WoodlandProbeEndU = 1650; // Past the gateway, on the hill.
} // namespace

void UWoodlandCoverProbe::Track(const AWoodlandCover& Woods, const AHorseRunner& Horse)
{
    const FVector At = Horse.GetActorLocation();
    const TArray<FVector>& Firs = Woods.LandmarkLocations();
    for (int32 I = 0; I < Firs.Num(); ++I)
    {
        // Passing a fir: crossing the line through its trunk, within 6 m of it to the side.
        if (PreviousX < Firs[I].X && At.X >= Firs[I].X && FMath::Abs(At.Y - Firs[I].Y) < 600)
            Passed.AddUnique(Woods.LandmarkIds()[I]);
        if (FMath::Abs(At.X - Firs[I].X) < 250)
            SlowestInGap = FMath::Min(SlowestInGap, double(Horse.GetVelocity().Size2D()));
    }
    PreviousX = At.X;
}

void UWoodlandCoverProbe::Drive(AHorseRunner& Self, float DeltaTime)
{
    auto* Field = AGenerationField::Find(GetWorld());
    auto* Woods = AWoodlandCover::Find(GetWorld());
    auto* Peer = WoodlandProbePeer(GetWorld(), Self);
    if (!Field || !Field->IsBuilt() || !Woods || !Woods->IsBuilt() || !Peer)
    {
        if (Elapsed > 20)
            Fail(TEXT("the field or woodland never appeared; enable GenerationField and WoodlandCover on every process"));
        return;
    }
    if (Woods->LandmarkIds().Num() != 2)
        return Fail(FString::Printf(TEXT("expected the two landmark firs, found %d"), Woods->LandmarkIds().Num()));
    const genfield::Layout& Layout = Field->Definition().layout;
    const double U = Self.GetActorLocation().X - Layout.originX, V = Self.GetActorLocation().Y - Layout.originY;
    if (Lane == 0)
    {
        const APlayerState* Mine = Self.GetPlayerState();
        const APlayerState* Theirs = Peer->GetPlayerState();
        if (!Mine || !Theirs)
            return;
        Lane = Mine->GetPlayerId() < Theirs->GetPlayerId() ? -60 : 60;
        Self.RequestGait(EHorseGait::Gallop);
    }
    Track(*Woods, Self);
    if (!bDone && U >= WoodlandProbeEndU)
    {
        bDone = true;
        FString Ids;
        for (uint64 Id : Passed)
            Ids += FString::Printf(TEXT("%s%016llx"), Ids.IsEmpty() ? TEXT("") : TEXT(","), Id);
        UE_LOG(LogTemp, Display, TEXT("WoodlandCoverProbe: passed old firs %s, slowest %.0f cm/s in the gap"), *Ids, SlowestInGap);
        if (!ThroughTheGap())
            return Fail(FString::Printf(TEXT("passed %d of the two old firs"), Passed.Num()));
        if (SlowestInGap < 0.6 * AHorseRunner::GaitSpeed(EHorseGait::Gallop))
            return Fail(FString::Printf(TEXT("slowed to %.0f cm/s between the firs"), SlowestInGap));
    }
    if (bDone)
    {
        const auto* Watcher = Peer->FindComponentByClass<UWoodlandCoverProbe>();
        if (Watcher && Watcher->ThroughTheGap())
            return Pass(FString::Printf(TEXT("both riders went between the old firs; %d solid trunks and logs"), Woods->SolidCount()));
    }
    else
        Self.AddMovementInput(FVector(250, genfield::detail::pathCentre(Layout, U) + Lane - V, 0).GetSafeNormal());
    if (Elapsed > 45)
        Fail(FString::Printf(TEXT("at field (%.0f, %.0f) after %.0f s, passed %d firs"), U, V, Elapsed, Passed.Num()));
}

void UWoodlandCoverProbe::Watch(AHorseRunner& Peer, float DeltaTime)
{
    if (const auto* Woods = AWoodlandCover::Find(GetWorld()); Woods && Woods->IsBuilt())
        Track(*Woods, Peer);
}
