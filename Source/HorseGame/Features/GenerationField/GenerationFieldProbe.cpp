#include "Features/GenerationField/GenerationFieldProbe.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Features/GenerationField/GenerationField.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerState.h"
#include "Pasture.h"

namespace
{
AHorseRunner* FieldProbePeer(UWorld* World, const AHorseRunner& Self)
{
    for (TActorIterator<AHorseRunner> It(World); It; ++It)
        if (*It != &Self)
            return *It;
    return nullptr;
}

// Field-local coordinates: U along the patches, V across them.
FVector2D FieldProbeLocal(const genfield::Layout& Layout, const FVector& World)
{
    return FVector2D(World.X - Layout.originX, World.Y - Layout.originY);
}

constexpr double FieldProbeJoinU = 1000; // The edge shared by patch (0, 0) and patch (1, 0).
constexpr double FieldProbeTurnU = 1650; // Past the hilltop.
constexpr double FieldProbeHomeU = 250;
} // namespace

bool UGenerationFieldProbe::Track(const AGenerationField& Field, AHorseRunner& Horse, double SinkLimit, double FloatLimit)
{
    const genfield::Layout& Layout = Field.Definition().layout;
    const FVector At = Horse.GetActorLocation();
    const FVector2D Local = FieldProbeLocal(Layout, At);
    const bool bOnField = Local.X > 0 && Local.X < Layout.patchesX * Layout.patchSize && Local.Y > 0 &&
                          Local.Y < Layout.patchesY * Layout.patchSize;
    if (PreviousU != TNumericLimits<double>::Lowest() && bOnField)
    {
        bCrossedOut |= PreviousU < FieldProbeJoinU && Local.X >= FieldProbeJoinU;
        bCrossedBack |= bCrossedOut && PreviousU >= FieldProbeJoinU && Local.X < FieldProbeJoinU;
    }
    PreviousU = Local.X;
    if (!bOnField)
        return true;
    const auto* Movement = Horse.GetCharacterMovement();
    const double Bottom = At.Z - Horse.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    HighestHoof = FMath::Max(HighestHoof, Bottom);
    if (FMath::Abs(Local.X - FieldProbeJoinU) < 150)
        SlowestAtJoin = FMath::Min(SlowestAtJoin, double(Horse.GetVelocity().Size2D()));
    if (Movement->IsFalling())
        return true;
    // The capsule rests a couple of centimetres above its floor, a little more on a slope.
    const double Gap = Bottom - Field.SurfaceZ(At);
    LowestGap = FMath::Min(LowestGap, Gap);
    HighestGap = FMath::Max(HighestGap, Gap);
    ++GroundedSamples;
    if (Gap < SinkLimit || Gap > FloatLimit)
    {
        Fail(FString::Printf(TEXT("%s stood %.1f cm from the surface at field %s"), *Horse.GetName(), Gap, *Local.ToString()));
        return false;
    }
    return true;
}

void UGenerationFieldProbe::Drive(AHorseRunner& Self, float DeltaTime)
{
    auto* Field = AGenerationField::Find(GetWorld());
    auto* Peer = FieldProbePeer(GetWorld(), Self);
    if (!Field || !Field->IsBuilt() || !Peer)
    {
        if (Elapsed > 20)
            Fail(TEXT("the generation field never appeared; enable GenerationField on every process"));
        return;
    }
    const genfield::Layout& Layout = Field->Definition().layout;
    const FVector2D Local = FieldProbeLocal(Layout, Self.GetActorLocation());
    if (Lane == 0)
    {
        // Ride either side of the path's centre line so the horses never meet. Player ids agree on
        // every client whenever each one first sees the field.
        const APlayerState* Mine = Self.GetPlayerState();
        const APlayerState* Theirs = Peer->GetPlayerState();
        if (!Mine || !Theirs)
            return;
        Lane = Mine->GetPlayerId() < Theirs->GetPlayerId() ? -70 : 70;
        Self.RequestGait(EHorseGait::Gallop);
        UE_LOG(LogTemp, Display, TEXT("GenerationFieldProbe: start at field %s, lane %.0f, checksum %016llx"), *Local.ToString(), Lane,
               Field->Checksum());
    }
    // The capsule rests about 2 cm above a level floor and up to about 6 cm above a 25 degree face.
    if (!Track(*Field, Self, -3, 15))
        return;
    if (Leg == 0 && Local.X >= FieldProbeTurnU)
        Leg = 1;
    else if (Leg == 1 && Local.X <= FieldProbeHomeU)
    {
        Leg = 2;
        const double Gallop = AHorseRunner::GaitSpeed(EHorseGait::Gallop);
        if (!bCrossedOut || !bCrossedBack)
            return Fail(FString::Printf(TEXT("crossed the join out %d back %d"), bCrossedOut, bCrossedBack));
        if (SlowestAtJoin < 0.6 * Gallop)
            return Fail(FString::Printf(TEXT("snagged at the join: slowed to %.0f cm/s"), SlowestAtJoin));
        if (GroundedSamples < 30)
            return Fail(FString::Printf(TEXT("only %d grounded samples on the field"), GroundedSamples));
        UE_LOG(LogTemp, Display, TEXT("GenerationFieldProbe: rode out and back, slowest %.0f cm/s at the join, grounded gap %.1f to %.1f cm"),
               SlowestAtJoin, LowestGap, HighestGap);
    }
    if (Leg == 2)
    {
        // Pass for both horses at once: this client must also have watched the peer's ride.
        const auto* Watcher = Peer->FindComponentByClass<UGenerationFieldProbe>();
        if (Watcher && Watcher->CrossedBothWays() &&
            FieldProbeLocal(Layout, Peer->GetActorLocation()).X <= FieldProbeHomeU)
            return Pass(FString::Printf(TEXT("rode out and back across the join (slowest %.0f cm/s, grounded gap %.1f to %.1f cm) "
                                             "and watched the peer do it (gap %.1f to %.1f cm)"),
                                        SlowestAtJoin, LowestGap, HighestGap, Watcher->LowestGap, Watcher->HighestGap));
    }
    if (Leg < 2)
    {
        const double TargetV = genfield::detail::pathCentre(Layout, Local.X) + Lane;
        const double Ahead = Leg == 0 ? 250 : -250;
        Self.AddMovementInput(FVector(Ahead, TargetV - Local.Y, 0).GetSafeNormal());
    }
    if (Elapsed > 45)
        Fail(FString::Printf(TEXT("still on leg %d at field %s after %.0f s"), Leg, *Local.ToString(), Elapsed));
}

void UGenerationFieldProbe::Watch(AHorseRunner& Peer, float DeltaTime)
{
    auto* Field = AGenerationField::Find(GetWorld());
    if (!Field || !Field->IsBuilt())
        return;
    // Simulated proxies smooth between server updates, so allow a looser band than the rider.
    // The driving copy reads this copy's progress and passes for both.
    Track(*Field, Peer, -12, 35);
}
