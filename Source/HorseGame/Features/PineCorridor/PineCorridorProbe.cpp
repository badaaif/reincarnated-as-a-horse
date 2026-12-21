#include "Features/PineCorridor/PineCorridorProbe.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "Features/BiomeRecipes/BiomeRecipesActor.h"
#include "Features/GenerationField/GenerationField.h"
#include "Features/PineCorridor/PineCorridor.h"
#include "GameFramework/PlayerState.h"
#include "Pasture.h"

namespace
{
AHorseRunner* PineCorridorPeer(UWorld* World, const AHorseRunner& Self)
{
    for (TActorIterator<AHorseRunner> It(World); It; ++It)
        if (*It != &Self)
            return *It;
    return nullptr;
}

constexpr double PineCorridorLane = 70; // Either side of the path's centre, so the riders pass the gate side by side.
} // namespace

void UPineCorridorProbe::Drive(AHorseRunner& Self, float DeltaTime)
{
    auto* Field = AGenerationField::Find(GetWorld());
    auto* Biome = ABiomeRecipes::Find(GetWorld());
    auto* Peer = PineCorridorPeer(GetWorld(), Self);
    if (!Field || !Field->IsBuilt() || !Biome || !Biome->IsBuilt() || !Peer)
    {
        if (Elapsed > 30)
            Fail(TEXT("the field or corridor never appeared; enable GenerationField, StreamFord and PineCorridor with -FieldPatches=3x2"));
        return;
    }
    if (Biome->AuthorityDigest() == 0)
        return;
    if (Biome->AuthorityDigest() != Biome->SolidDigest())
        return Fail(FString::Printf(TEXT("trunks differ from the server: digest %016llx here, %016llx there"),
                                    (unsigned long long)Biome->SolidDigest(), (unsigned long long)Biome->AuthorityDigest()));
    const genfield::Layout& Layout = Field->Definition().layout;
    const corridor::Design Design;
    const FVector At = Self.GetActorLocation();
    const double U = At.X - Layout.originX, V = At.Y - Layout.originY;
    if (!bStarted)
    {
        const APlayerState* Mine = Self.GetPlayerState();
        const APlayerState* Theirs = Peer->GetPlayerState();
        if (!Mine || !Theirs)
            return;
        Lane = Mine->GetPlayerId() < Theirs->GetPlayerId() ? -PineCorridorLane : PineCorridorLane;
        // The gate's two old firs are trunks on this peer: something blocks a short sweep at each.
        for (const int32 Side : {-1, 1})
        {
            const double FirV = genfield::detail::pathCentre(Layout, Design.gateU) + Side * (Layout.pathHalfWidth + Layout.pathFeather + 200);
            const FVector Fir(Layout.originX + Design.gateU, Layout.originY + FirV, At.Z);
            FHitResult Hit;
            const bool bHit = GetWorld()->SweepSingleByChannel(Hit, Fir + FVector(0, 0, 300), Fir - FVector(0, 0, 50), FQuat::Identity,
                                                               ECC_Pawn, FCollisionShape::MakeSphere(20));
            if (!bHit || Hit.GetActor() != Biome)
                return Fail(FString::Printf(TEXT("no old-fir trunk at the gate's %s side"), Side < 0 ? TEXT("left") : TEXT("right")));
        }
        bStarted = true;
        Self.RequestGait(EHorseGait::Gallop);
        UE_LOG(LogTemp, Display, TEXT("PineCorridorProbe: lane %.0f, %d trees, %d solids, digest %016llx"), Lane, Biome->Count(biome::Trees),
               Biome->SolidCount(), (unsigned long long)Biome->SolidDigest());
    }
    const double End = Design.gapU + Design.gapHalfWidth + 100;
    if (U < End)
    {
        const double PathV = genfield::detail::pathCentre(Layout, FMath::Max(U, 0.0));
        Self.AddMovementInput(FVector(250, PathV + Lane - V, 0).GetSafeNormal());
        if (U > Design.gateU - 100)
        {
            Slowest = FMath::Min(Slowest, double(Self.GetVelocity().Size2D()));
            ++Samples;
        }
        if (Elapsed > 60)
            Fail(FString::Printf(TEXT("still at field (%.0f, %.0f) after %.0f s"), U, V, Elapsed));
        return;
    }
    if (Samples < 10)
        return Fail(FString::Printf(TEXT("only %d speed samples on the ride"), Samples));
    if (Slowest < 0.6 * AHorseRunner::GaitSpeed(EHorseGait::Gallop))
        return Fail(FString::Printf(TEXT("slowed to %.0f cm/s between the gate and the gap"), Slowest));
    Pass(FString::Printf(TEXT("galloped through the old-fir gate and across the forest gap (slowest %.0f cm/s); %d solids match the server (%016llx)"),
                         Slowest, Biome->SolidCount(), (unsigned long long)Biome->SolidDigest()));
}
