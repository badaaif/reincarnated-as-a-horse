#pragma once

#include "Foundation/PastureFeature.h"
#include "Online/CoreOnline.h"
#include "Online/OnlineAsyncOpHandle.h"
#include "Engine/EngineBaseTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "OnlinePlay.generated.h"

namespace UE::Online
{
class IOnlineServices;
} // namespace UE::Online
class UNetDriver;

// Rules that need no network, kept apart so tests can check them.
namespace OnlinePlay
{
constexpr int32 CodeLength = 6;
constexpr int32 MaxRiders = 4;
// No 0/O or 1/I, so a code read aloud or from a screenshot can't be mistyped.
extern const TCHAR *const CodeAlphabet;

FString MakeCode(FRandomStream &Random);
// Uppercases and drops spaces and dashes, so "h7k 3qx" and "H7K-3QX" find the same ride. This is the
// same rule as the TrailMenu slice's code field, so a code it passes on is already normalized.
FString NormalizeCode(const FString &Typed);
bool IsCode(const FString &Text);
// "H7K3QX" -> "H7K 3QX", easier to read out to a friend.
FString SpacedCode(const FString &Code);

// The host publishes its EOS P2P address, "EOS:<ProductUserId>". FURL reads a colon as a port,
// so the travel URL brackets it like an IPv6 host. Empty when the address isn't an EOS address.
bool IsHostAddress(const FString &Address);

// Host options are travel options without a leading '?', such as "MaxPlayers=4?FieldName=BAYLEY'S
// FIELD". MaxPlayers sizes the lobby (default 4). The listen server travels with "listen?" + Options.
int32 LobbySize(const FString &Options);
FString ListenOptions(const FString &Options);
FString TravelUrl(const FString &HostAddress);

enum class EStatus : uint8
{
    Idle,
    SigningIn,
    OpeningRide,
    FindingRide,
    Connecting,
    Hosting,
    Joined,
    Failed
};

enum class EFailure : uint8
{
    None,
    NotSetUp,
    SignIn,
    Unreachable,
    NoRide,
    RideFull,
    OtherVersion,
    HostFailed,
    JoinFailed,
    Lost
};

FString StatusText(EStatus Status);
FString FailureText(EFailure Failure);
EFailure FailureFromError(const UE::Online::FOnlineError &Error, EFailure Fallback);
} // namespace OnlinePlay

// Host and join rides through Epic Online Services. Lives on the game instance so the lobby
// survives the host's travel to its listen server and a friend's travel to the host.
UCLASS()
class HORSEGAME_API UOnlinePlaySubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
  public:
    void Initialize(FSubsystemCollectionBase &Collection) override;
    void Deinitialize() override;

    // The public API backs the Trail Menu's FFieldRides registry (Features/TrailMenu/FieldRides.h).

    // Signs in, opens a lobby with a fresh code, then reopens the current place as a listen server
    // with "listen?" + Options.
    void Host(const FString &Options = FString());
    // Signs in, finds the lobby with this code, joins it and travels to the host over EOS P2P.
    void Join(const FString &Code);
    // Leaves the lobby. A host also hides it from search first, so the code stops working.
    // Cancels a host or join still in progress. The caller travels back to the title itself.
    void Leave();
    // The 6-character code friends type. Empty until hosting.
    FString Code() const
    {
        return State == OnlinePlay::EStatus::Hosting ? RideCode : FString();
    }
    // A short upper-case status or failure, such as "FINDING RIDE…". Empty when idle.
    FString Status() const;
    // True while Host or Join is still working.
    bool Busy() const;
    // True after Host or Join failed. Status() says why.
    bool Failed() const
    {
        return State == OnlinePlay::EStatus::Failed;
    }

    OnlinePlay::EStatus Stage() const
    {
        return State;
    }
    OnlinePlay::EFailure GetFailure() const
    {
        return Failure;
    }
    bool IsHosting() const
    {
        return State == OnlinePlay::EStatus::Hosting;
    }
    bool IsHostAttempt() const
    {
        return bHost;
    }
    int32 FriendCount() const
    {
        return FMath::Max(0, Members - 1);
    }

    // False exactly when the EOS keys or Online Services EOS are missing. Starts the services the
    // first time the keys are present.
    bool IsConfigured();
    // EOS keys are present, from .env.eos through Tools/server.sh or a shared EOSSDK platform config.
    static bool HasCredentials();

    // Fills every FFieldRides function with this subsystem; Unregister resets them if they are ours.
    // Initialize and Deinitialize call these.
    void Register();
    void Unregister();

    // Called by UOnlinePlayFeature in every new game world.
    void WorldReady(UWorld &World);


  private:
    void SignIn(TFunction<void()> Then);
    void CreateDeviceId(TFunction<void(bool bOk)> Done);
    void OpenRide();
    void FindRide();
    void EnterRide(const UE::Online::FLobbyId &Lobby);
    void TravelToHost(const FString &HostAddress);
    void Fail(OnlinePlay::EFailure Why);
    void Watch(const UE::Online::FLobbyId &Lobby, int32 MemberCount);
    void ResetLobby();
    void NetworkFailure(UWorld *World, UNetDriver *, ENetworkFailure::Type, const FString &);
    void TravelFailure(UWorld *World, ETravelFailure::Type, const FString &);
    bool Current(uint32 Attempt) const
    {
        return Attempt == Attempts;
    }

    TSharedPtr<UE::Online::IOnlineServices> Services;
    UE::Online::FAccountId Account;
    UE::Online::FLobbyId Lobby;
    TArray<UE::Online::FOnlineEventDelegateHandle> LobbyEvents;
    FString RideCode;
    FString HostOptions;
    FString HostMap;
    OnlinePlay::EStatus State = OnlinePlay::EStatus::Idle;
    OnlinePlay::EFailure Failure = OnlinePlay::EFailure::None;
    int32 Members = 0;
    // Bumped by each Host, Join or Leave, so callbacks from an abandoned attempt do nothing.
    uint32 Attempts = 0;
    bool bTravelling = false;
    bool bHost = false;
    bool bTriedServices = false;
};

// Tells the subsystem when a world starts, so it can confirm a host is listening or tidy up after
// a friend returns to the title.
UCLASS()
class UOnlinePlayFeature : public UPastureFeature
{
    GENERATED_BODY()
  public:
    UOnlinePlayFeature();
    void OnWorldBeginPlay(UWorld &World) override;
};
