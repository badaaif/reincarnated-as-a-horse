#include "Features/Passerby/PasserbyProbe.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "Features/Passerby/Passerby.h"
#include "Features/RideNaqeeb/RideNaqeeb.h"
#include "Pasture.h"

namespace
{
constexpr double RunUp = 1100; // from the tourist to where a ride past begins

const AHorseRunner* OtherHorse(const UWorld* World, const AHorseRunner& Horse)
{
    for (TActorIterator<AHorseRunner> It(const_cast<UWorld*>(World)); It; ++It)
        if (*It != &Horse)
            return *It;
    return nullptr;
}
} // namespace

void UPasserbyProbe::Next()
{
    ++Step;
    StepAt = Elapsed;
}

// Settled once, while both horses still stand at their starts.
bool UPasserbyProbe::GoesFirst(const AHorseRunner& Horse, const AHorseRunner& Other)
{
    return Horse.GetActorLocation().Y > Other.GetActorLocation().Y;
}

void UPasserbyProbe::RidePast(AHorseRunner& Self, const APasserby& Tourist, double Beyond)
{
    // The arena's route runs along X with the trail's middle on its -Y side.
    const FVector Goal(Tourist.GetActorLocation().X + Way * Beyond, passerby::arena().at(0).at.y - passerby::kBesideTrail, 0);
    Self.AddMovementInput((Goal - Self.GetActorLocation()).GetSafeNormal2D());
}

void UPasserbyProbe::Drive(AHorseRunner& Self, float DeltaTime)
{
    const auto* Tourist = APasserby::Find(GetWorld());
    const auto* Pride = Self.FindComponentByClass<UHorsePride>();
    const auto* Mesh = Self.FindComponentByClass<UNaqeebMesh>();
    const AHorseRunner* Peer = OtherHorse(GetWorld(), Self);
    if (!Tourist || !Pride || !Mesh || !Peer)
    {
        if (Elapsed > 5)
            Fail(TEXT("the rider has no tourist, pride, Naqeeb mesh or peer"));
        return;
    }
    if (!Role)
        Role = GoesFirst(Self, *Peer) ? 1 : 2;
    const passerby::State State = Tourist->GetState();
    const FVector At = Tourist->GetActorLocation();
    const double Waited = Elapsed - StepAt;
    const bool bMine = Tourist->GetHorse() == &Self;
    const float Speed = Self.GetVelocity().Size2D();
    switch (Step)
    {
    case 0: // The second rider stays out of the way until the first has had a pat.
        if (Role == 2 && !(State.lessons == 1 && State.respect == 1 && State.mode == passerby::Mode::Stroll))
        {
            if (Waited > 45)
                Fail(TEXT("the tourist never became polite and free"));
            return;
        }
        Way = At.X > 500 ? 1 : -1; // begin on the open side and ride back across the arena
        Self.RequestGait(EHorseGait::Gallop);
        Next();
        break;
    case 1: // Line up on the trail.
    {
        const FVector Start(At.X - Way * RunUp, passerby::arena().at(0).at.y - passerby::kBesideTrail, 0);
        Self.AddMovementInput((Start - Self.GetActorLocation()).GetSafeNormal2D());
        if (FVector::Dist2D(Self.GetActorLocation(), Start) < 150)
        {
            Self.RequestGait(EHorseGait::Trot);
            Next();
        }
        else if (Waited > 20)
            Fail(TEXT("never lined up with the tourist"));
        break;
    }
    case 2:
        RidePast(Self, *Tourist, 1500);
        if (Role == 1 && Pride->GetKickedAt() >= 0)
        {
            Slowest = Speed;
            Next();
        }
        else if (Role == 2 && Pride->GetKickedAt() >= 0)
            Fail(TEXT("kicked a polite tourist"));
        else if (Role == 2 && Way * (Self.GetActorLocation().X - At.X) > 700)
        {
            if (bGreeted)
                Pass(TEXT("a polite tourist bowed and was not kicked"));
            else
                Fail(TEXT("the polite tourist ignored a passing horse"));
        }
        else if (Waited > 15)
            Fail(FString::Printf(TEXT("nothing happened within %.0f s of riding past"), Waited));
        bGreeted |= bMine && (State.mode == passerby::Mode::Greet || State.mode == passerby::Mode::Pet);
        break;
    case 3: // Ride straight on. The kick must not touch the controls.
        RidePast(Self, *Tourist, 3000);
        Slowest = FMath::Min<double>(Slowest, Speed);
        if (Waited < .9)
        {
            if (Waited > .2 && !Mesh->Turns.Contains(TEXT("Passerby")))
                Fail(TEXT("the server heard a kick but the horse does not move its legs"));
            return;
        }
        if (State.mode != passerby::Mode::Lesson || !bMine)
            Fail(TEXT("the kick did not land"));
        else if (Slowest < .8 * AHorseRunner::GaitSpeed(EHorseGait::Trot))
            Fail(FString::Printf(TEXT("the kick slowed the horse to %.0f cm/s"), Slowest));
        Next();
        break;
    case 4: // Stop with a shoulder beside the spot where the tourist gets up.
    {
        const FVector Stand(State.to.x - Way * 40, State.to.y - 120, 0);
        if (FVector::Dist2D(Self.GetActorLocation(), Stand) > 60 && State.mode == passerby::Mode::Lesson)
        {
            Self.RequestGait(EHorseGait::Walk);
            Self.AddMovementInput((Stand - Self.GetActorLocation()).GetSafeNormal2D());
        }
        if (bMine && State.mode == passerby::Mode::Pet)
        {
            Pass(FString::Printf(TEXT("kicked at %.0f cm/s or more, then got a pat"), Slowest));
            Next();
        }
        else if (Waited > passerby::kLessonSeconds + 6)
            Fail(FString::Printf(TEXT("no pat %.0f cm from the tourist"), FVector::Dist2D(Self.GetActorLocation(), At)));
        break;
    }
    default: // Enjoy it, then leave the trail to the other rider.
        if (State.mode != passerby::Mode::Pet && Self.GetActorLocation().Y > 1500)
        {
            Self.RequestGait(EHorseGait::Trot);
            Self.AddMovementInput(FVector(0, -1, 0));
        }
    }
}

void UPasserbyProbe::Watch(AHorseRunner& Peer, float DeltaTime)
{
    const auto* Tourist = APasserby::Find(GetWorld());
    const auto* Pride = Peer.FindComponentByClass<UHorsePride>();
    auto* Mesh = Peer.FindComponentByClass<UNaqeebMesh>();
    const AHorseRunner* Self = OtherHorse(GetWorld(), Peer);
    if (!Tourist || !Pride || !Mesh || !Self)
    {
        if (Elapsed > 5)
            Fail(TEXT("the peer has no tourist, pride or Naqeeb mesh"));
        return;
    }
    if (!Role)
        Role = GoesFirst(Peer, *Self) ? 1 : 2;
    // Headless clients normally skip bone refresh when nothing is rendered.
    Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    const passerby::State State = Tourist->GetState();
    const bool bPeers = Tourist->GetHorse() == &Peer;
    if (Role == 1)
    {
        if (Pride->GetKickedAt() >= 0)
            HoofHigh = FMath::Max<double>(HoofHigh, Mesh->GetSocketTransform(TEXT("Hoof_H_L"), RTS_Component).GetLocation().Z);
        if (bPeers && State.mode == passerby::Mode::Lesson)
            HipsHigh = FMath::Max(HipsHigh, Tourist->GetHipHeight());
        if (bPeers && State.mode == passerby::Mode::Pet)
        {
            const FString Seen = FString::Printf(TEXT("the peer's hoof rose to %.0f cm and the tourist to %.0f cm, then came the pat"), HoofHigh, HipsHigh);
            if (HoofHigh > 70 && HipsHigh > 350)
                Pass(Seen);
            else
                Fail(Seen);
        }
    }
    else if (Pride->GetKickedAt() >= 0)
        Fail(TEXT("the peer kicked a polite tourist"));
    else if (bPeers && State.mode == passerby::Mode::Greet)
        bGreeted = true;
    else if (bGreeted && State.mode == passerby::Mode::Stroll)
        Pass(TEXT("the tourist bowed to the peer and walked on"));
    if (Elapsed > 60) // before Tools/test-server.sh gives up
        Fail(TEXT("never saw the peer meet the tourist"));
}
