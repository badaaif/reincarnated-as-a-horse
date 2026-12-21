#include "Features/Paddock/PaddockProbe.h"

#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Features/BiomeRecipes/BiomeRecipesActor.h"
#include "Features/GenerationField/GenerationField.h"
#include "Features/MeadowVista/MeadowVistaActor.h"
#include "Features/Paddock/PaddockFeature.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerState.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"
#include "Pasture.h"

namespace
{
constexpr double PaddockReach = 150;       // A waypoint counts as reached within this distance.
constexpr double PaddockSnagSpeed = 0.6;   // Of a gallop: below this on open ground, a hoof is caught.
constexpr float PaddockSnagTime = 0.4f;    // For this long.
constexpr float PaddockSnagGrace = 1.0f;   // After each waypoint, to settle the turn.
constexpr double PaddockSink = 10;         // Capsule bottom below the drawn ground: through a seam.
constexpr double PaddockFloat = 25;        // Above it while walking: standing on something unseen.
constexpr double PaddockGroundMatch = 1.5; // Traced ground against the drawn surface.
constexpr float PaddockWallTime = 3.5f;
constexpr float PaddockReturnTime = 5.f;

int32 PaddockRiders()
{
    int32 N = 2;
    FParse::Value(FCommandLine::Get(), TEXT("PaddockRiders="), N);
    return FMath::Clamp(N, 2, 8);
}

bool PaddockLate() { return FParse::Param(FCommandLine::Get(), TEXT("PaddockLate")); }

TArray<AHorseRunner*> PaddockHorses(UWorld* World)
{
    TArray<AHorseRunner*> Out;
    for (TActorIterator<AHorseRunner> It(World); It; ++It)
        Out.Add(*It);
    return Out;
}

FString PaddockSolids(const UWorld* World)
{
    const ABiomeRecipes* Biome = ABiomeRecipes::Find(World);
    return Biome ? FString::Printf(TEXT("dressed, %d solids match the server (%016llx)"), Biome->SolidCount(), (unsigned long long)Biome->SolidDigest())
                 : FString(TEXT("bare field"));
}

double PaddockNearestOther(UWorld* World, const AHorseRunner& Self)
{
    double Nearest = TNumericLimits<double>::Max();
    for (TActorIterator<AHorseRunner> It(World); It; ++It)
        if (*It != &Self)
            Nearest = FMath::Min(Nearest, FVector::Dist2D(It->GetActorLocation(), Self.GetActorLocation()));
    return Nearest;
}

uint64 PaddockMix(uint64 Hash, int64 Value)
{
    // FNV-1a over the value's bytes.
    for (int32 I = 0; I < 8; ++I)
    {
        Hash ^= uint64(Value >> (8 * I)) & 0xff;
        Hash *= 0x100000001b3ull;
    }
    return Hash;
}

const TCHAR* PaddockSpotName(int32 Spot)
{
    static TArray<FString> Names;
    if (Names.IsEmpty())
        for (const paddock::Spot& S : paddock::spots())
            Names.Add(UTF8_TO_TCHAR(S.name));
    return Names.IsValidIndex(Spot) ? *Names[Spot] : TEXT("no spot");
}
} // namespace

UPaddockProbe::UPaddockProbe()
{
    // The server copy watches for its horse's return after a breach.
    PrimaryComponentTick.bAllowTickOnDedicatedServer = true;
}

void UPaddockProbe::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(UPaddockProbe, Returned, COND_OwnerOnly);
}

FString UPaddockProbe::Seen() const
{
    TArray<FString> Missing;
    if (!bSawWalk)
        Missing.Add(TEXT("walk"));
    if (!bSawGallop)
        Missing.Add(TEXT("gallop"));
    if (Turned < 120)
        Missing.Add(FString::Printf(TEXT("turn (%.0f degrees)"), Turned));
    if (!bSawJump)
        Missing.Add(TEXT("jump"));
    return Missing.Num() ? TEXT("never saw it ") + FString::Join(Missing, TEXT(", ")) : TEXT("saw everything");
}

void UPaddockProbe::ServerBreach_Implementation(uint8 Kind)
{
    auto* Horse = Cast<AHorseRunner>(GetOwner());
    const UPaddockFeature* Paddock = UPaddockFeature::Find(GetWorld());
    if (!Horse || !Paddock || (Kind != 1 && Kind != 2) || PendingBreach)
        return;
    const FVector At = Horse->GetActorLocation();
    // Past the east wall, or two metres under the ground where the horse stands.
    const FVector To = Kind == 1 ? FVector(paddock::kWallInner + 250, 1500, 300)
                                 : FVector(At.X, At.Y, genfield::surfaceHeight(paddock::field(), At.X, At.Y) - 300);
    PendingBreach = Kind;
    PendingFor = 0;
    ReturnsBefore = Paddock->Returns();
    Horse->SetActorLocation(To, false, nullptr, ETeleportType::TeleportPhysics);
    UE_LOG(LogTemp, Display, TEXT("PaddockProbe: server moved %s %s to (%.0f, %.0f, %.0f)"), *Horse->GetName(),
           Kind == 1 ? TEXT("past the east wall") : TEXT("under the ground"), To.X, To.Y, To.Z);
}

void UPaddockProbe::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (!PendingBreach || !GetOwner()->HasAuthority())
        return;
    const UPaddockFeature* Paddock = UPaddockFeature::Find(GetWorld());
    const FVector At = GetOwner()->GetActorLocation();
    PendingFor += DeltaTime;
    // Returned only if the Paddock counted a return and this horse now stands on a spot inside.
    if (Paddock && Paddock->Returns() > ReturnsBefore && paddock::breach(paddock::field(), At.X, At.Y, At.Z) == paddock::Breach::None &&
        paddock::spotAt(At.X, At.Y) != paddock::kNone)
    {
        Returned |= PendingBreach;
        PendingBreach = 0;
        GetOwner()->ForceNetUpdate();
    }
    else if (PendingFor > PaddockReturnTime)
    {
        UE_LOG(LogTemp, Warning, TEXT("PaddockProbe: %s was not returned; it is at (%.0f, %.0f, %.0f)"), *GetOwner()->GetName(), At.X, At.Y, At.Z);
        PendingBreach = 0;
    }
}

bool UPaddockProbe::SceneReady(FString& Why) const
{
    const AGenerationField* Field = AGenerationField::Find(GetWorld());
    if (!Field || !Field->IsBuilt())
        return Why = TEXT("the Paddock field has not been built; list Paddock on every process"), false;
    if (Field->Definition().seed != paddock::field().seed || Field->Definition().layout.originX != paddock::field().layout.originX)
        return Why = TEXT("the field is not the Paddock's"), false;
    const bool bBare = PaddockArt::FromCommandLine(FCommandLine::Get()).bBare;
    const ABiomeRecipes* Biome = ABiomeRecipes::Find(GetWorld());
    if (bBare)
    {
        if (Biome || AMeadowFarm::Find(GetWorld()))
            return Why = TEXT("the bare setting has a biome or farm"), false;
        return true;
    }
    if (!Biome || !Biome->IsBuilt())
        return Why = TEXT("the meadow biome has not been built"), false;
    if (!AMeadowFarm::Find(GetWorld()))
        return Why = TEXT("the dressed setting has no farm"), false;
    if (Biome->AuthorityDigest() == 0)
        return Why = TEXT("the server's solid digest never arrived"), false;
    if (Biome->AuthorityDigest() != Biome->SolidDigest())
        return Why = FString::Printf(TEXT("solids differ from the server: %016llx here, %016llx there"), (unsigned long long)Biome->SolidDigest(),
                                     (unsigned long long)Biome->AuthorityDigest()),
               false;
    return true;
}

// Traces every spot, lane and room from above: the first thing a horse's capsule meets must be the
// ground, and a line must meet it at the drawn height. Each wall ray must end on the arena wall.
bool UPaddockProbe::TraceLayout(FString& Why)
{
    UWorld* World = GetWorld();
    const genfield::Field Field = paddock::field();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PaddockLayout), true);
    for (TActorIterator<AHorseRunner> It(World); It; ++It)
        Query.AddIgnoredActor(*It);
    // The Entry arena's visible floor lies level with the flat part of the generated ground, so a
    // trace may meet either there. The second query leaves the arena out to prove the field itself answers.
    const APastureState* Arena = World->GetGameState<APastureState>();
    FCollisionQueryParams FieldOnly = Query;
    if (Arena)
        FieldOnly.AddIgnoredActor(Arena);
    auto Allowed = [&](const FHitResult& Hit, double Surface) {
        if (Cast<AGenerationField>(Hit.GetActor()))
            return true;
        return Arena && Hit.GetActor() == Arena && Hit.GetComponent() && Hit.GetComponent()->GetFName() == TEXT("Floor") &&
               FMath::Abs(Hit.ImpactPoint.Z - Surface) <= PaddockGroundMatch;
    };
    const FCollisionShape Capsule = FCollisionShape::MakeCapsule(float(paddock::kHorseRadius), float(paddock::kCapsuleHalfHeight));
    // A 2 cm ball for what a hoof meets, and a plain line as a second witness (counted below).
    const FCollisionShape Ball = FCollisionShape::MakeSphere(2);
    uint64 Hash = 0xcbf29ce484222325ull;
    int32 Samples = 0;
    int32 LineMisses = 0;
    int32 OnArenaFloor = 0;
    double Steepest = 0;
    auto Sample = [&](double X, double Y, const TCHAR* What) {
        const double Surface = genfield::surfaceHeight(Field, X, Y);
        const FVector Above(X, Y, Surface + 1000), Below(X, Y, Surface - 200);
        FHitResult First;
        if (!World->SweepSingleByChannel(First, Above, Below, FQuat::Identity, ECC_Pawn, Ball, Query))
            return Why = FString::Printf(TEXT("%s: no ground under (%.0f, %.0f)"), What, X, Y), false;
        if (!Allowed(First, Surface))
            return Why = FString::Printf(TEXT("%s: hidden collision at (%.0f, %.0f, %.1f) over ground drawn at %.1f: %s"), What, X, Y,
                                         First.ImpactPoint.Z, Surface, *GetNameSafe(First.GetComponent())),
                   false;
        OnArenaFloor += !Cast<AGenerationField>(First.GetActor());
        FHitResult Line;
        if (!World->SweepSingleByChannel(Line, Above, Below, FQuat::Identity, ECC_Pawn, Ball, FieldOnly) ||
            !Cast<AGenerationField>(Line.GetActor()))
            return Why = FString::Printf(TEXT("%s: the generated ground has no collision at (%.0f, %.0f)%s"), What, X, Y,
                                         Line.bBlockingHit ? *(TEXT(", hit ") + GetNameSafe(Line.GetComponent())) : TEXT("")),
                   false;
        if (FMath::Abs(Line.ImpactPoint.Z - Surface) > PaddockGroundMatch)
            return Why = FString::Printf(TEXT("%s: collision at %.1f cm where the ground is drawn at %.1f cm (%.0f, %.0f)"), What, Line.ImpactPoint.Z,
                                         Surface, X, Y),
                   false;
        FHitResult Ray;
        LineMisses += !World->LineTraceSingleByChannel(Ray, Above, Below, ECC_Pawn, FieldOnly) || !Cast<AGenerationField>(Ray.GetActor());
        FHitResult Body;
        if (World->SweepSingleByChannel(Body, Above, FVector(X, Y, Surface + paddock::kCapsuleHalfHeight - 30), FQuat::Identity, ECC_Pawn,
                                        Capsule, Query) &&
            !Allowed(Body, Surface))
            return Why = FString::Printf(TEXT("%s: a horse at (%.0f, %.0f) would stand on %s"), What, X, Y, *GetNameSafe(Body.GetComponent())), false;
        Steepest = FMath::Max(Steepest, FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Line.ImpactNormal.Z, -1.0, 1.0))));
        Hash = PaddockMix(Hash, FMath::RoundToInt64(Line.ImpactPoint.Z * 10));
        ++Samples;
        return true;
    };
    for (const paddock::Spot& S : paddock::spots())
        if (!Sample(S.x, S.y, UTF8_TO_TCHAR(S.name)))
            return false;
    const int32 SpotSamples = Samples;
    double SteepestSpot = Steepest;
    Steepest = 0;
    bool bOk = true;
    for (const paddock::Lane& Lane : paddock::lanes())
        paddock::forLane(Lane, [&](double X, double Y) { bOk = bOk && Sample(X, Y, UTF8_TO_TCHAR(Lane.name)); });
    if (!bOk)
        return false;
    const int32 LaneSamples = Samples - SpotSamples;
    for (const paddock::Room& Room : paddock::rooms())
        paddock::forRoom(Room, [&](double X, double Y) { bOk = bOk && Sample(X, Y, UTF8_TO_TCHAR(Room.name)); });
    if (!bOk)
        return false;
    const int32 RoomSamples = Samples - SpotSamples - LaneSamples;
    FString Walls;
    for (const paddock::WallRay& W : paddock::wallRays())
    {
        const double Z = genfield::surfaceHeight(Field, W.x, W.y) + 100;
        const FVector From(W.x, W.y, Z), To(W.x + 800 * W.dx, W.y + 800 * W.dy, Z);
        FHitResult Hit;
        if (!World->LineTraceSingleByChannel(Hit, From, To, ECC_Pawn, Query))
            return Why = FString::Printf(TEXT("%s wall ray: nothing stops a horse"), UTF8_TO_TCHAR(W.name)), false;
        const double Face = W.dx ? Hit.ImpactPoint.X * W.dx : Hit.ImpactPoint.Y * W.dy;
        if (!Cast<APastureState>(Hit.GetActor()) || FMath::Abs(Face - paddock::kWallInner) > 1)
            return Why = FString::Printf(TEXT("%s wall ray: stopped by %s at %.0f, expected the arena wall at %.0f"), UTF8_TO_TCHAR(W.name),
                                         *GetNameSafe(Hit.GetComponent()), Face, paddock::kWallInner),
                   false;
        // The wall's top, from above.
        FHitResult Top;
        const FVector Over(W.x + (paddock::kWallInner + 25 - FMath::Abs(W.dx ? W.x : W.y)) * W.dx,
                           W.y + (paddock::kWallInner + 25 - FMath::Abs(W.dx ? W.x : W.y)) * W.dy, 1000);
        if (!World->LineTraceSingleByChannel(Top, Over, Over - FVector(0, 0, 1200), ECC_Pawn, Query) || Top.ImpactPoint.Z < paddock::kWallTop - 1)
            return Why = FString::Printf(TEXT("%s wall: its top is at %.0f cm, lower than %.0f"), UTF8_TO_TCHAR(W.name), Top.ImpactPoint.Z,
                                         paddock::kWallTop),
                   false;
        Hash = PaddockMix(Hash, FMath::RoundToInt64(Face * 10));
        Hash = PaddockMix(Hash, FMath::RoundToInt64(Top.ImpactPoint.Z * 10));
        Walls += FString::Printf(TEXT(" %s %.0f/%.0f"), UTF8_TO_TCHAR(W.name), Face, Top.ImpactPoint.Z);
    }
    Layout = FString::Printf(TEXT("layout %016llx: %d spots (steepest %.1f), %d lane and %d room samples hit only the ground at its drawn "
                                  "height (steepest %.1f); walls%s"),
                             (unsigned long long)Hash, SpotSamples, SteepestSpot, LaneSamples, RoomSamples, Steepest, *Walls);
    UE_LOG(LogTemp, Display, TEXT("PaddockProbe: %d of %d plain line traces from above missed the ground's collision; %d samples met the "
                                  "arena floor level with the ground first"),
           LineMisses, Samples, OnArenaFloor);
    UE_LOG(LogTemp, Display, TEXT("PaddockProbe %s (v%u, %s)"), *Layout, paddock::kVersion, *PaddockSolids(World));
    return true;
}

bool UPaddockProbe::CheckGround(AHorseRunner& Self, const TCHAR* Where)
{
    const FVector At = Self.GetActorLocation();
    if (FMath::Abs(At.X) > paddock::kWallInner - paddock::kHorseRadius + 5 || FMath::Abs(At.Y) > paddock::kWallInner - paddock::kHorseRadius + 5)
        return Fail(FString::Printf(TEXT("role %d got past a wall at (%.0f, %.0f, %.0f) %s"), Role, At.X, At.Y, At.Z, Where)), false;
    const UCharacterMovementComponent* Movement = Self.GetCharacterMovement();
    if (!Movement->IsMovingOnGround())
        return true;
    const double Bottom = At.Z - Self.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    // Beyond the field the arena floor is 2 cm under the field's base height.
    const double Ground = genfield::surfaceHeight(paddock::field(), At.X, At.Y);
    if (Bottom < Ground - PaddockSink)
        return Fail(FString::Printf(TEXT("role %d sank %.0f cm into the ground at (%.0f, %.0f) %s"), Role, Ground - Bottom, At.X, At.Y, Where)), false;
    if (Bottom > Ground + PaddockFloat)
        return Fail(FString::Printf(TEXT("role %d walked %.0f cm above the drawn ground at (%.0f, %.0f) %s, on %s"), Role, Bottom - Ground, At.X, At.Y,
                                    Where, *GetNameSafe(Movement->CurrentFloor.HitResult.GetComponent()))),
               false;
    return true;
}

bool UPaddockProbe::CheckReturned(AHorseRunner& Self, uint8 Bit, const TCHAR* What, FString& Note)
{
    if (!(Returned & Bit))
        return false;
    const FVector At = Self.GetActorLocation();
    const int32 Spot = paddock::spotAt(At.X, At.Y);
    const double Nearest = PaddockNearestOther(GetWorld(), Self);
    if (Spot == paddock::kNone || paddock::breach(paddock::field(), At.X, At.Y, At.Z) != paddock::Breach::None)
        return false; // The correction has not reached this client yet.
    const double Moved = FVector::Dist2D(At, BreachedFrom);
    const double Turn = FMath::Abs(FMath::FindDeltaAngleDegrees(Self.GetActorRotation().Yaw, paddock::spots()[size_t(Spot)].yaw));
    if (Moved < 150 || Turn > 5)
        return false; // Not back yet on this screen: still where it was, or still facing the old way.
    if (Nearest < paddock::kOccupied - 50)
    {
        Fail(FString::Printf(TEXT("role %d was returned from %s to %s, only %.0f cm from another horse"), Role, What, PaddockSpotName(Spot), Nearest));
        return false;
    }
    Note = FString::Printf(TEXT("returned from %s to %s, %.0f cm from where it was, facing the cart"), What, PaddockSpotName(Spot), Moved);
    return true;
}

void UPaddockProbe::CheckRejoin(AHorseRunner& Self)
{
    FString Why;
    if (!SceneReady(Why))
    {
        if (Elapsed > 30)
            Fail(Why);
        return;
    }
    if (!bLayoutDone)
    {
        if (!TraceLayout(Why))
            return Fail(Why);
        bLayoutDone = true;
    }
    if (Elapsed < 4)
        return; // Let every horse already in the field replicate.
    const TArray<AHorseRunner*> Horses = PaddockHorses(GetWorld());
    TSet<int32> Players;
    for (const AHorseRunner* Horse : Horses)
        if (const APlayerState* State = Horse->GetPlayerState())
            Players.Add(State->GetPlayerId());
    const FVector At = Self.GetActorLocation();
    const int32 Spot = paddock::spotAt(At.X, At.Y);
    const double Nearest = PaddockNearestOther(GetWorld(), Self);
    if (Horses.Num() != Riders || Players.Num() != Riders)
    {
        if (Elapsed > 20)
            Fail(FString::Printf(TEXT("after rejoining: %d horses for %d players, expected %d"), Horses.Num(), Players.Num(), Riders));
        return;
    }
    if (Spot == paddock::kNone)
        return Fail(FString::Printf(TEXT("rejoined at (%.0f, %.0f), not on a Paddock spot"), At.X, At.Y));
    if (Nearest < paddock::kOccupied - 20)
        return Fail(FString::Printf(TEXT("rejoined at %s only %.0f cm from another horse"), PaddockSpotName(Spot), Nearest));
    if (paddock::breach(paddock::field(), At.X, At.Y, At.Z) != paddock::Breach::None)
        return Fail(FString::Printf(TEXT("rejoined outside the limits at (%.0f, %.0f, %.0f)"), At.X, At.Y, At.Z));
    const UPaddockRider* Rider = Self.FindComponentByClass<UPaddockRider>();
    const int32 Expected = Spot < int32(paddock::kStarts) ? Spot : paddock::kNone;
    if (!Rider || Rider->Start != Expected)
        return Fail(FString::Printf(TEXT("rejoined on %s but holds start %d"), PaddockSpotName(Spot), Rider ? Rider->Start : -2));
    Pass(FString::Printf(TEXT("rejoined at %s, %.0f cm from the nearest horse, beside %d horses, one per player; %s; %s"), PaddockSpotName(Spot),
                         Nearest, Horses.Num() - 1, *Layout, *PaddockSolids(GetWorld())));
}

void UPaddockProbe::Drive(AHorseRunner& Self, float DeltaTime)
{
    Riders = PaddockRiders();
    if (PaddockLate())
        return CheckRejoin(Self);
    if (bFinished)
        return Park(Self);
    FString Why;
    if (!bLayoutDone)
    {
        if (!SceneReady(Why))
        {
            if (Elapsed > 30)
                Fail(Why);
            return;
        }
        if (!TraceLayout(Why))
            return Fail(Why);
        bLayoutDone = true;
    }
    const TArray<AHorseRunner*> Horses = PaddockHorses(GetWorld());
    if (Role < 0)
    {
        TArray<int32> Ids;
        for (const AHorseRunner* Horse : Horses)
            if (const APlayerState* State = Horse->GetPlayerState())
                Ids.Add(State->GetPlayerId());
        const APlayerState* Mine = Self.GetPlayerState();
        if (Horses.Num() < Riders || Ids.Num() < Riders || !Mine)
        {
            if (Elapsed > 60)
                Fail(FString::Printf(TEXT("only %d of %d riders joined"), Horses.Num(), Riders));
            return;
        }
        Ids.Sort();
        Role = Ids.IndexOfByKey(Mine->GetPlayerId());
        // A moment for every client to see every horse, then one rider every 4 s.
        Wait = 2.f + 4.f * float(Role);
        const FVector At = Self.GetActorLocation();
        const int32 Spot = paddock::spotAt(At.X, At.Y);
        const double Nearest = PaddockNearestOther(GetWorld(), Self);
        if (Spot == paddock::kNone || Spot >= int32(paddock::kStarts))
            return Fail(FString::Printf(TEXT("role %d began at (%.0f, %.0f), not on a start"), Role, At.X, At.Y));
        if (Nearest < paddock::kOccupied)
            return Fail(FString::Printf(TEXT("role %d began on %s only %.0f cm from another horse"), Role, PaddockSpotName(Spot), Nearest));
        const UPaddockRider* Rider = Self.FindComponentByClass<UPaddockRider>();
        if (!Rider || Rider->Start != Spot)
        {
            if (Elapsed > 30)
                Fail(FString::Printf(TEXT("role %d stands on %s but holds start %d"), Role, PaddockSpotName(Spot), Rider ? Rider->Start : -2));
            Role = -1;
            return;
        }
        StartedAt = At;
        Notes = FString::Printf(TEXT("began on %s, which it holds"), PaddockSpotName(Spot));
        UE_LOG(LogTemp, Display, TEXT("PaddockProbe: role %d of %d on %s at (%.0f, %.0f)"), Role, Riders, PaddockSpotName(Spot), At.X, At.Y);
    }
    if (Horses.Num() != Riders)
        return Fail(FString::Printf(TEXT("%d horses in the field during the ride, expected %d"), Horses.Num(), Riders));
    if ((Wait -= DeltaTime) > 0)
        return;
    if (Elapsed > 170)
        return Fail(FString::Printf(TEXT("role %d still riding after %.0f s (phase %d, waypoint %d)"), Role, Elapsed, int32(Phase), Next));
    PhaseTime += DeltaTime;
    if (Phase != EPaddockProbePhase::BreachOutside && Phase != EPaddockProbePhase::BreachBelow && !CheckGround(Self, TEXT("while riding")))
        return;
    const UCharacterMovementComponent* Movement = Self.GetCharacterMovement();
    bJumped |= Movement->IsFalling() && Self.GetVelocity().Z > 100;

    switch (Phase)
    {
    case EPaddockProbePhase::Walk:
        if (Gait != uint8(EHorseGait::Walk))
        {
            Gait = uint8(EHorseGait::Walk);
            Self.RequestGait(EHorseGait::Walk);
        }
        Self.AddMovementInput(Self.GetActorForwardVector());
        if (PhaseTime > 3)
        {
            const double Moved = FVector::Dist2D(Self.GetActorLocation(), StartedAt);
            if (Moved < 250)
                return Fail(FString::Printf(TEXT("role %d walked only %.0f cm in 3 s"), Role, Moved));
            Phase = EPaddockProbePhase::Ride, PhaseTime = 0;
        }
        return;
    case EPaddockProbePhase::Ride:
        return Ride(Self, DeltaTime);
    case EPaddockProbePhase::Wall:
    {
        // Gallop into the west wall and jump against it: the wall must hold.
        const FVector At = Self.GetActorLocation();
        const double Lane = paddock::kWallRunY + paddock::riderOffset(size_t(Role), size_t(Riders));
        Self.AddMovementInput(FVector(-paddock::kWallInner - 500 - At.X, Lane - At.Y, 0).GetSafeNormal());
        WestMost = FMath::Min(WestMost, At.X);
        if (!bWallJump && At.X < -4600)
        {
            Self.Jump();
            bWallJump = true;
            bJumped = false;
            JumpHeld = 0;
        }
        if (bWallJump && (JumpHeld += DeltaTime) > 0.2f)
            Self.StopJumping();
        if (PhaseTime > PaddockWallTime)
        {
            if (!bJumped)
                return Fail(FString::Printf(TEXT("role %d never left the ground jumping at the wall (%.0f, %.0f)"), Role, At.X, At.Y));
            if (WestMost > -4700)
                return Fail(FString::Printf(TEXT("role %d stopped short of the wall at x %.0f"), Role, WestMost));
            WallAt = At;
            Notes += FString::Printf(TEXT(", held by the west wall at x %.0f after a jump"), WestMost);
            Phase = EPaddockProbePhase::BreachOutside, PhaseTime = 0, bAsked = false;
        }
        return;
    }
    case EPaddockProbePhase::BreachOutside:
    case EPaddockProbePhase::BreachBelow:
    {
        const bool bOutside = Phase == EPaddockProbePhase::BreachOutside;
        const uint8 Bit = bOutside ? 1 : 2;
        if (!bAsked)
        {
            BreachedFrom = Self.GetActorLocation();
            ServerBreach(Bit);
            bAsked = true;
        }
        FString Note;
        if (CheckReturned(Self, Bit, bOutside ? TEXT("past the east wall") : TEXT("under the ground"), Note))
        {
            Notes += TEXT(", ") + Note;
            if (bOutside)
                Phase = EPaddockProbePhase::Wander, PhaseTime = 0, bAsked = false;
            else
                Phase = EPaddockProbePhase::Done, PhaseTime = 0;
        }
        else if (PhaseTime > PaddockReturnTime + 1)
        {
            const FVector At = Self.GetActorLocation();
            const int32 Spot = paddock::spotAt(At.X, At.Y);
            return Fail(FString::Printf(TEXT("role %d was not returned from %s within %.0f s; it is at (%.0f, %.0f, %.0f) yaw %.0f (spot %s yaw %.0f), "
                                             "%.0f cm from where it was, server confirmed %d"),
                                        Role, bOutside ? TEXT("past the east wall") : TEXT("under the ground"), PaddockReturnTime + 1, At.X, At.Y, At.Z,
                                        Self.GetActorRotation().Yaw, PaddockSpotName(Spot), Spot == paddock::kNone ? 0.0 : paddock::spots()[size_t(Spot)].yaw,
                                        FVector::Dist2D(At, BreachedFrom), int32((Returned & Bit) != 0)));
        }
        return;
    }
    case EPaddockProbePhase::Wander:
        // Off the start, so a return from under the ground is a move this client can see.
        if (Gait != uint8(EHorseGait::Walk))
        {
            Gait = uint8(EHorseGait::Walk);
            Self.RequestGait(EHorseGait::Walk);
        }
        Self.AddMovementInput(Self.GetActorForwardVector());
        if (PhaseTime > 2.5f)
            Phase = EPaddockProbePhase::BreachBelow, PhaseTime = 0, bAsked = false;
        return;
    case EPaddockProbePhase::Done:
    {
        int32 Seen = 0;
        FString Missing;
        for (AHorseRunner* Peer : Horses)
            if (Peer != &Self)
                if (const auto* Watcher = Peer->FindComponentByClass<UPaddockProbe>())
                {
                    if (Watcher->SawAll())
                        ++Seen;
                    else
                        Missing += FString::Printf(TEXT(" %s: %s;"), *Peer->GetName(), *Watcher->Seen());
                }
        if (Seen == Riders - 1)
        {
            bFinished = true;
            Pass(FString::Printf(TEXT("role %d %s; slowest descent and runout %.0f cm/s; saw all %d peers walk, gallop, turn and jump; %d horses; %s; %s"),
                                 Role, *Notes, SlowestDescent, Seen, Horses.Num(), *Layout, *PaddockSolids(GetWorld())));
        }
        else if (PhaseTime > 60)
            Fail(FString::Printf(TEXT("role %d saw %d of %d peers do everything:%s"), Role, Seen, Riders - 1, *Missing));
        return;
    }
    }
}

void UPaddockProbe::Ride(AHorseRunner& Self, float DeltaTime)
{
    // Foot and crest of the climb, the descent, then the runout to the edge, shifted per rider.
    struct FPaddockStop
    {
        FVector2D At;
        EHorseGait Gait;
        bool bFast;
    };
    const double Shift = paddock::riderOffset(size_t(Role), size_t(Riders));
    TArray<FPaddockStop> Stops;
    for (const paddock::Lane& Lane : paddock::lanes())
        // Each lane after the first starts where the last one ended.
        for (size_t I = Stops.Num() > 0 ? 1 : 0; I < Lane.points.size(); ++I)
        {
            const review::Waypoint& W = Lane.points[I];
            const bool bRunout = W.y == paddock::kWallRunY;
            Stops.Add({FVector2D(W.x, W.y + (bRunout ? Shift : 0)), EHorseGait(W.gait), Stops.Num() >= 2});
        }
    if (Next >= Stops.Num())
    {
        Phase = EPaddockProbePhase::Wall, PhaseTime = 0;
        return;
    }
    const FPaddockStop& Target = Stops[Next];
    const FVector At = Self.GetActorLocation();
    const FVector2D ToGoal = Target.At - FVector2D(At.X, At.Y);
    if (uint8(Target.Gait) != Gait)
    {
        Gait = uint8(Target.Gait);
        Self.RequestGait(Target.Gait);
    }
    if (ToGoal.Size() < PaddockReach)
    {
        UE_LOG(LogTemp, Display, TEXT("PaddockProbe: role %d reached stop %d at (%.0f, %.0f) after %.1f s"), Role, Next, At.X, At.Y, Elapsed);
        ++Next;
        BestRemaining = TNumericLimits<double>::Max();
        SinceProgress = SinceWaypoint = Slow = 0;
        return;
    }
    Self.AddMovementInput(FVector(ToGoal.X, ToGoal.Y, 0).GetSafeNormal());
    SinceWaypoint += DeltaTime;
    // On the descent and runout: a jump on open ground, and no sudden stop that the slope does not explain.
    const UCharacterMovementComponent* Movement = Self.GetCharacterMovement();
    if (Target.bFast && SinceWaypoint > PaddockSnagGrace && Movement->IsMovingOnGround())
    {
        const double Speed = Self.GetVelocity().Size2D();
        SlowestDescent = FMath::Min(SlowestDescent, Speed);
        Slow = Speed < PaddockSnagSpeed * paddock::kGallop ? Slow + DeltaTime : 0;
        if (Slow > PaddockSnagTime)
            return Fail(FString::Printf(TEXT("role %d caught at (%.0f, %.0f, %.0f) galloping to stop %d: %.0f cm/s for %.1f s"), Role, At.X, At.Y, At.Z,
                                        Next, Speed, Slow));
    }
    if (Target.bFast && !bRunoutJump && At.X < -2500)
    {
        Self.Jump();
        bRunoutJump = true;
        JumpHeld = 0;
    }
    if (bRunoutJump && (JumpHeld += DeltaTime) > 0.2f)
        Self.StopJumping();
    if (ToGoal.Size() < BestRemaining - 50)
    {
        BestRemaining = ToGoal.Size();
        SinceProgress = 0;
    }
    else if ((SinceProgress += DeltaTime) > 12)
        Fail(FString::Printf(TEXT("role %d stuck at (%.0f, %.0f) on the way to stop %d"), Role, At.X, At.Y, Next));
}

// After passing: if a rider has left, the first rider stands on the start it freed, so a rejoin
// has to find another spot.
void UPaddockProbe::Park(AHorseRunner& Self)
{
    if (Role != 0 || bParked || Riders < 3)
        return;
    const TArray<AHorseRunner*> Horses = PaddockHorses(GetWorld());
    if (ParkTarget < 0)
    {
        if (Horses.Num() != Riders - 1)
            return;
        const auto All = paddock::spots();
        for (int32 I = 0; I < int32(paddock::kStarts) && ParkTarget < 0; ++I)
        {
            bool bFree = true;
            for (const AHorseRunner* Horse : Horses)
                bFree &= FVector2D::Distance(FVector2D(Horse->GetActorLocation()), FVector2D(All[size_t(I)].x, All[size_t(I)].y)) >= paddock::kOccupied;
            if (bFree)
                ParkTarget = I;
        }
        if (ParkTarget < 0)
            return;
        UE_LOG(LogTemp, Display, TEXT("PaddockProbe: role 0 rides to stand on the freed %s"), PaddockSpotName(ParkTarget));
        Self.RequestGait(EHorseGait::Trot);
    }
    const paddock::Spot S = paddock::spots()[size_t(ParkTarget)];
    const FVector At = Self.GetActorLocation();
    // Around the other starts on the cart's side, then onto the spot.
    const FVector2D Via(-1100, S.y);
    bVia |= FVector2D::Distance(FVector2D(At), Via) < PaddockReach;
    const FVector2D Goal = bVia ? FVector2D(S.x, S.y) : Via;
    const FVector2D To = Goal - FVector2D(At.X, At.Y);
    if (bVia && To.Size() < 40)
    {
        bParked = true;
        UE_LOG(LogTemp, Display, TEXT("PaddockProbe: parked on %s at (%.0f, %.0f)"), PaddockSpotName(ParkTarget), At.X, At.Y);
        return;
    }
    if (bVia && To.Size() < 300)
        Self.RequestGait(EHorseGait::Walk);
    Self.AddMovementInput(FVector(To.X, To.Y, 0).GetSafeNormal());
}

void UPaddockProbe::Watch(AHorseRunner& Peer, float DeltaTime)
{
    const FVector Velocity = Peer.GetVelocity();
    const double Speed = Velocity.Size2D();
    bSawWalk |= Peer.Gait == EHorseGait::Walk && Speed > 80;
    bSawGallop |= Peer.Gait == EHorseGait::Gallop && Speed > 0.75 * paddock::kGallop;
    const FVector At = Peer.GetActorLocation();
    const double Ground = genfield::surfaceHeight(paddock::field(), At.X, At.Y);
    bSawJump |= Velocity.Z > 100 && At.Z - paddock::kCapsuleHalfHeight > Ground + 25;
    const double Yaw = Peer.GetActorRotation().Yaw;
    if (bHaveYaw && Speed > 100)
        Turned += FMath::Abs(FMath::FindDeltaAngleDegrees(LastYaw, Yaw));
    LastYaw = Yaw;
    bHaveYaw = true;
}
