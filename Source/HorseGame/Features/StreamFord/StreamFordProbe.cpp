#include "Features/StreamFord/StreamFordProbe.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Features/GenerationField/GenerationField.h"
#include "Features/StreamFord/StreamFordActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerState.h"
#include "Pasture.h"

namespace
{
AHorseRunner* StreamFordProbePeer(UWorld* World, const AHorseRunner& Self)
{
    for (TActorIterator<AHorseRunner> It(World); It; ++It)
        if (*It != &Self)
            return *It;
    return nullptr;
}

constexpr double StreamProbeApproach = 700; // From the ford along the main trail, each side.
constexpr double StreamProbeReach = 55;    // A waypoint counts as reached within this distance.
} // namespace

void UStreamFordProbe::Plan(const UStreamFordFeature& Stream, bool bFirst, bool bClosed)
{
    const stream::Ground& G = *Stream.GetStream();
    // Keep separate lanes for the riders, including where the first rider
    // stops at the end of the return trip and the other comes round the spring.
    const double Lane = bFirst ? 70 : -70;
    const FVector2D Across(G.acrossX(), G.acrossY());
    const FVector2D Ford = FVector2D(G.fordX(), G.fordY()) + FVector2D(G.downX(), G.downY()) * Lane;
    const double R = G.design().routeOffset();
    auto Add = [&](const FVector2D& P, bool bRaised) {
        Route.Add(P);
        RouteRaised.Add(bRaised);
    };
    auto Raised = [&](bool bForward) {
        const auto& Line = G.raisedRoute(); // From the +side fork round the spring to the -side fork.
        const int32 N = int32(Line.size());
        for (int32 K = 4; K < N - 1; K += 4)
        {
            const int32 I = bForward ? K : N - 1 - K;
            const auto& P = Line[I];
            const auto& A = Line[I - 1];
            const auto& B = Line[I + 1];
            const FVector2D Normal = FVector2D(B.y - A.y, A.x - B.x).GetSafeNormal();
            Add(FVector2D(P.x, P.y) + Normal * Lane, true);
        }
    };
    const FVector2D Near = Ford - Across * StreamProbeApproach, Far = Ford + Across * StreamProbeApproach;
    Add(Near, false);
    if (bClosed)
    {
        Add(Ford - Across * R, false);
        Raised(false);
        Add(Far, true);
        Add(Ford + Across * R, false);
        Raised(true);
        Add(Near, true);
    }
    else
    {
        Add(Far, false);
        if (bFirst)
            Add(Near, false);
        else
        {
            Add(Ford + Across * R, false);
            Raised(true);
            Add(Near, true);
        }
    }
}

bool UStreamFordProbe::Track(const AGenerationField& Field, AHorseRunner& Horse, double SinkLimit, double FloatLimit)
{
    const FVector At = Horse.GetActorLocation();
    if (Horse.GetCharacterMovement()->IsFalling())
        return true;
    const double Bottom = At.Z - Horse.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const double Gap = Bottom - Field.SurfaceZ(At);
    const genfield::Layout& L = Field.Definition().layout;
    const bool bOnField = At.X > L.originX && At.X < L.originX + L.patchesX * L.patchSize && At.Y > L.originY &&
                          At.Y < L.originY + L.patchesY * L.patchSize;
    if (!bOnField)
        return true;
    LowestGap = FMath::Min(LowestGap, Gap);
    HighestGap = FMath::Max(HighestGap, Gap);
    if (Gap < SinkLimit || Gap > FloatLimit)
    {
        Fail(FString::Printf(TEXT("%s stood %.1f cm from the built ground at (%.0f, %.0f), allowed %.0f to %.0f"), *Horse.GetName(), Gap, At.X,
                             At.Y, SinkLimit, FloatLimit));
        return false;
    }
    return true;
}

void UStreamFordProbe::Drive(AHorseRunner& Self, float DeltaTime)
{
    AGenerationField* Field = AGenerationField::Find(GetWorld());
    const UStreamFordFeature* Stream = GetWorld()->GetSubsystem<UStreamFordFeature>();
    AHorseRunner* Peer = StreamFordProbePeer(GetWorld(), Self);
    if (!Field || !Field->IsBuilt() || !Stream || !Stream->IsReady() || !Peer)
    {
        if (Elapsed > 40)
            Fail(TEXT("the generation field never built with the stream (is -FieldPatches at least 3x2?)"));
        return;
    }
    if (!Stream->DigestMatches())
    {
        if (Elapsed > 40)
            Fail(TEXT("this client's water and ground never matched the server's digest"));
        return;
    }
    if (Next == INDEX_NONE)
    {
        const APlayerState* Mine = Self.GetPlayerState();
        const APlayerState* Theirs = Peer->GetPlayerState();
        if (!Mine || !Theirs)
            return;
        Plan(*Stream, Mine->GetPlayerId() < Theirs->GetPlayerId(), Stream->GetStream()->design().fordClosed);
        Next = 0;
        Self.RequestGait(EHorseGait::Trot);
    }
    if (!Track(*Field, Self, -4, 16))
        return;
    const stream::Ground& G = *Stream->GetStream();
    const FVector At = Self.GetActorLocation();
    const stream::Water W = Stream->WaterAt(At);
    if (Next < Route.Num() && RouteRaised[Next] && W.wet)
        return Fail(FString::Printf(TEXT("on the raised route but in %.1f cm of water at (%.0f, %.0f)"), W.depth, At.X, At.Y));
    if (W.wet)
    {
        if (G.design().fordClosed)
            return Fail(TEXT("the ford is closed, but the horse entered the water"));
        DeepestWade = FMath::Max(DeepestWade, W.depth);
        if (W.depth > G.design().wadeLimit + 2)
            return Fail(FString::Printf(TEXT("waded %.1f cm deep, beyond the %.0f cm limit"), W.depth, G.design().wadeLimit));
    }
    // A wade counts when the horse crosses the channel's centre line while in the water.
    const double Side = (At.X - G.fordX()) * G.acrossX() + (At.Y - G.fordY()) * G.acrossY();
    if (W.wet && PreviousSide != 0 && FMath::Sign(Side) != FMath::Sign(PreviousSide))
        ++Wades;
    PreviousSide = Side;
    if (Next < Route.Num())
    {
        const FVector2D To = Route[Next];
        const FVector2D Here(At.X, At.Y);
        if (FVector2D::Distance(Here, To) < StreamProbeReach)
            ++Next;
        else
            Self.AddMovementInput(FVector((To - Here).GetSafeNormal(), 0));
    }
    if (Next >= Route.Num())
    {
        const bool bClosed = G.design().fordClosed;
        const APlayerState* Mine = Self.GetPlayerState();
        const APlayerState* Theirs = Peer->GetPlayerState();
        const bool bFirst = Mine && Theirs && Mine->GetPlayerId() < Theirs->GetPlayerId();
        const int32 WadesWanted = bClosed ? 0 : bFirst ? 2 : 1;
        if (Wades != WadesWanted)
            return Fail(FString::Printf(TEXT("finished the route with %d wades through the ford, expected %d"), Wades, WadesWanted));
        return Pass(FString::Printf(TEXT("%s: %d wades, deepest %.1f cm (limit %.0f); footing %.1f to %.1f cm; digest matches the server"),
                                    bClosed ? TEXT("raised route both ways, ford closed") : bFirst ? TEXT("ford out and back") : TEXT("ford out, raised route home"),
                                    Wades, DeepestWade, G.design().wadeLimit, LowestGap, HighestGap));
    }
    if (Elapsed > 60)
        Fail(FString::Printf(TEXT("waypoint %d of %d at %s after %.0f s"), Next, Route.Num(), *At.ToCompactString(), Elapsed));
}

void UStreamFordProbe::Watch(AHorseRunner& Peer, float DeltaTime)
{
    const AGenerationField* Field = AGenerationField::Find(GetWorld());
    const UStreamFordFeature* Stream = GetWorld()->GetSubsystem<UStreamFordFeature>();
    if (Field && Field->IsBuilt() && Stream && Stream->IsReady())
        Track(*Field, Peer, -15, 40); // Remote horses are interpolated: looser bounds.
}
