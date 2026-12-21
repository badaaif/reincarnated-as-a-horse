#include "Features/OnlinePlay/OnlinePlay.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameMapsSettings.h"
#include "IEOSSDKManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Online/Auth.h"
#include "Online/Lobbies.h"
#include "Online/OnlineErrorDefinitions.h"
#include "Online/OnlineServices.h"
#include "SocketSubsystem.h"
#include "IPAddress.h"

#include "EOSShared.h"
#if WITH_EOS_SDK
#if defined(EOS_PLATFORM_BASE_FILE_NAME)
#include EOS_PLATFORM_BASE_FILE_NAME
#endif
#include "eos_connect.h"
#include "eos_sdk.h"
#include "EOSSharedTypes.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogOnlinePlay, Log, All);

using namespace UE::Online;

namespace OnlinePlay
{
const TCHAR *const CodeAlphabet = TEXT("ABCDEFGHJKLMNPQRSTUVWXYZ23456789");
const FSchemaAttributeId CodeAttribute = TEXT("RideCode");
const FSchemaAttributeId HostAttribute = TEXT("HostAddress");
// OnlineServicesEOSGS reads this key as the lobby's bucket instead of a schema attribute.
const FSchemaAttributeId BucketAttribute = TEXT("EOSGS_BUCKET_ID_ATTRIBUTE_KEY");
const TCHAR *const Bucket = TEXT("HorseRide");
const FName LobbyName = TEXT("HorseRide");

FString MakeCode(FRandomStream &Random)
{
    const int32 Letters = FCString::Strlen(CodeAlphabet);
    FString Code;
    for (int32 I = 0; I < CodeLength; ++I)
        Code.AppendChar(CodeAlphabet[Random.RandRange(0, Letters - 1)]);
    return Code;
}

FString NormalizeCode(const FString &Typed)
{
    FString Code;
    for (TCHAR C : Typed)
        if (!FChar::IsWhitespace(C) && C != '-')
            Code.AppendChar(FChar::ToUpper(C));
    return Code;
}

bool IsCode(const FString &Text)
{
    if (Text.Len() != CodeLength)
        return false;
    for (TCHAR C : Text)
        if (!FCString::Strchr(CodeAlphabet, C) || C == 0)
            return false;
    return true;
}

FString SpacedCode(const FString &Code)
{
    return Code.Len() == CodeLength ? Code.Left(3) + TEXT(" ") + Code.Right(3) : Code;
}

bool IsHostAddress(const FString &Address)
{
    // A ProductUserId is 32 hexadecimal digits.
    if (!Address.StartsWith(TEXT("EOS:"), ESearchCase::CaseSensitive) || Address.Len() != 36)
        return false;
    for (int32 I = 4; I < Address.Len(); ++I)
        if (!FChar::IsHexDigit(Address[I]))
            return false;
    return true;
}

FString TravelUrl(const FString &HostAddress)
{
    return IsHostAddress(HostAddress) ? FString::Printf(TEXT("[%s]"), *HostAddress) : FString();
}

FString StatusText(EStatus Status)
{
    switch (Status)
    {
    case EStatus::SigningIn:
        return TEXT("SIGNING IN…");
    case EStatus::OpeningRide:
        return TEXT("OPENING YOUR RIDE…");
    case EStatus::FindingRide:
        return TEXT("FINDING RIDE…");
    case EStatus::Connecting:
        return TEXT("CONNECTING…");
    default:
        return FString();
    }
}

FString FailureText(EFailure Failure)
{
    switch (Failure)
    {
    case EFailure::NotSetUp:
        return TEXT("ONLINE PLAY NOT SET UP");
    case EFailure::SignIn:
        return TEXT("COULD NOT SIGN IN TO EPIC");
    case EFailure::Unreachable:
        return TEXT("CAN'T REACH EPIC. CHECK YOUR CONNECTION");
    case EFailure::NoRide:
        return TEXT("NO RIDE WITH THAT CODE");
    case EFailure::RideFull:
        return TEXT("THAT RIDE IS FULL");
    case EFailure::OtherVersion:
        return TEXT("YOUR FRIEND IS ON A DIFFERENT BUILD");
    case EFailure::HostFailed:
        return TEXT("COULD NOT OPEN A RIDE");
    case EFailure::JoinFailed:
        return TEXT("COULD NOT JOIN THAT RIDE");
    case EFailure::Lost:
        return TEXT("LOST THE RIDE. YOUR FRIEND MAY HAVE LEFT");
    default:
        return FString();
    }
}

EFailure FailureFromError(const FOnlineError &Error, EFailure Fallback)
{
    if (Error == Errors::NoConnection() || Error == Errors::Timeout() || Error == Errors::RequestFailure())
        return EFailure::Unreachable;
    if (Error == Errors::NotConfigured() || Error == Errors::MissingInterface() || Error == Errors::NotImplemented())
        return EFailure::NotSetUp;
    if (Error == Errors::InvalidCreds() || Error == Errors::InvalidAuth() || Error == Errors::InvalidUser() ||
        Error == Errors::AccessDenied() || Error == Errors::NotLoggedIn())
        return EFailure::SignIn;
    if (Error == Errors::IncompatibleVersion())
        return EFailure::OtherVersion;
    if (Error == Errors::NotFound())
        return EFailure::NoRide;
    if (Error == Errors::SessionFull())
        return EFailure::RideFull;
    return Fallback;
}
} // namespace OnlinePlay

using namespace OnlinePlay;

void UOnlinePlaySubsystem::Initialize(FSubsystemCollectionBase &Collection)
{
    Super::Initialize(Collection);
    if (GEngine)
    {
        GEngine->OnNetworkFailure().AddUObject(this, &UOnlinePlaySubsystem::NetworkFailure);
        GEngine->OnTravelFailure().AddUObject(this, &UOnlinePlaySubsystem::TravelFailure);
    }
}

void UOnlinePlaySubsystem::Deinitialize()
{
    if (GEngine)
    {
        GEngine->OnNetworkFailure().RemoveAll(this);
        GEngine->OnTravelFailure().RemoveAll(this);
    }
    Leave();
    Services.Reset();
    Super::Deinitialize();
}

bool UOnlinePlaySubsystem::IsBusy() const
{
    return Status == EStatus::SigningIn || Status == EStatus::OpeningRide || Status == EStatus::FindingRide ||
           Status == EStatus::Connecting;
}

FString UOnlinePlaySubsystem::StatusText() const
{
    return Status == EStatus::Failed ? FailureText(Failure) : OnlinePlay::StatusText(Status);
}

bool UOnlinePlaySubsystem::IsConfigured()
{
    FString ProductId;
    GConfig->GetString(TEXT("OnlineServices.EOS"), TEXT("ProductId"), ProductId, GEngineIni);
    if (!ProductId.IsEmpty())
        return true;
    FString Shared;
    GConfig->GetString(TEXT("OnlineServices.EOS"), TEXT("PlatformConfigName"), Shared, GEngineIni);
    if (!Shared.IsEmpty())
        return true;
    IEOSSDKManager *SDK = IEOSSDKManager::Get();
    return SDK && !SDK->GetDefaultPlatformConfigName().IsEmpty();
}

void UOnlinePlaySubsystem::Fail(EFailure Why)
{
    UE_LOG(LogOnlinePlay, Warning, TEXT("Online play failed: %s"), *FailureText(Why));
    ResetLobby();
    Status = EStatus::Failed;
    Failure = Why;
}

void UOnlinePlaySubsystem::SignIn(TFunction<void()> Then)
{
    Failure = EFailure::None;
    if (!IsConfigured())
        return Fail(EFailure::NotSetUp);
    if (!Services)
        Services = GetServices(EOnlineServices::Epic);
    IAuthPtr Auth = Services ? Services->GetAuthInterface() : nullptr;
    if (!Auth || !Services->GetLobbiesInterface())
        return Fail(EFailure::NotSetUp);

    const FPlatformUserId User = FPlatformMisc::GetPlatformUserForUserIndex(0);
    TOnlineResult<FAuthGetLocalOnlineUserByPlatformUserId> Existing = Auth->GetLocalOnlineUserByPlatformUserId({User});
    if (Existing.IsOk() && Existing.GetOkValue().AccountInfo->LoginStatus == ELoginStatus::LoggedIn)
    {
        Account = Existing.GetOkValue().AccountInfo->AccountId;
        return Then();
    }

    Status = EStatus::SigningIn;
    const uint32 Attempt = Attempts;
    // EOS Connect logs in with a device ID: no Epic account and no browser.
    CreateDeviceId(
        [this, Attempt, Auth, User, Then = MoveTemp(Then)](bool bOk) mutable
        {
            if (!Current(Attempt))
                return;
            if (!bOk)
                return Fail(EFailure::SignIn);
            FAuthLogin::Params Login;
            Login.PlatformUserId = User;
            Login.CredentialsType = LoginCredentialsType::ExternalAuth;
            Login.CredentialsToken.Emplace<FExternalAuthToken>(
                FExternalAuthToken{ExternalLoginType::DeviceIdAccessToken, FString()});
            Auth->Login(MoveTemp(Login))
                .OnComplete(this,
                            [this, Attempt, Then = MoveTemp(Then)](const TOnlineResult<FAuthLogin> &Result)
                            {
                                if (!Current(Attempt))
                                    return;
                                if (Result.IsError())
                                {
                                    UE_LOG(LogOnlinePlay, Warning, TEXT("EOS login: %s"),
                                           *Result.GetErrorValue().GetLogString());
                                    return Fail(FailureFromError(Result.GetErrorValue(), EFailure::SignIn));
                                }
                                Account = Result.GetOkValue().AccountInfo->AccountId;
                                Then();
                            });
        });
}

void UOnlinePlaySubsystem::CreateDeviceId(TFunction<void(bool bOk)> Done)
{
#if WITH_EOS_SDK
    IEOSSDKManager *SDK = IEOSSDKManager::Get();
    const TArray<IEOSPlatformHandlePtr> Platforms = SDK ? SDK->GetActivePlatforms() : TArray<IEOSPlatformHandlePtr>();
    EOS_HConnect Connect = Platforms.Num() ? EOS_Platform_GetConnectInterface(*Platforms[0]) : nullptr;
    if (!Connect)
        return Done(false);
    const FTCHARToUTF8 Model(*FString::Printf(TEXT("%s PC"), ANSI_TO_TCHAR(FPlatformProperties::IniPlatformName())));
    EOS_Connect_CreateDeviceIdOptions Options = {};
    Options.ApiVersion = EOS_CONNECT_CREATEDEVICEID_API_LATEST;
    Options.DeviceModel = Model.Get();
    // The ID is kept on this machine until deleted, so it already exists after the first ride.
    EOS_Async(EOS_Connect_CreateDeviceId, Connect, Options,
              [Done = MoveTemp(Done)](const EOS_Connect_CreateDeviceIdCallbackInfo *Data)
              {
                  const bool bOk = Data->ResultCode == EOS_EResult::EOS_Success ||
                                   Data->ResultCode == EOS_EResult::EOS_DuplicateNotAllowed;
                  if (!bOk)
                      UE_LOG(LogOnlinePlay, Warning, TEXT("EOS device ID: %s"),
                             ANSI_TO_TCHAR(EOS_EResult_ToString(Data->ResultCode)));
                  Done(bOk);
              });
#else
    Done(false);
#endif
}

void UOnlinePlaySubsystem::Host()
{
    Leave();
    bHost = true;
    SignIn([this]() { OpenRide(); });
}

void UOnlinePlaySubsystem::OpenRide()
{
    // The P2P address is the signed-in ProductUserId, as NetDriverEOS will listen on it.
    ISocketSubsystem *Sockets = ISocketSubsystem::Get(TEXT("EOS"));
    const FString Address = Sockets ? Sockets->GetLocalBindAddr(*GLog)->ToString(false) : FString();
    if (!IsHostAddress(Address))
    {
        UE_LOG(LogOnlinePlay, Warning, TEXT("No EOS P2P address to host on (got '%s')"), *Address);
        return Fail(EFailure::HostFailed);
    }
    Status = EStatus::OpeningRide;
    FRandomStream Random(FPlatformTime::Cycles() ^ GetTypeHash(Address));
    Code = MakeCode(Random);

    FCreateLobby::Params Params;
    Params.LocalAccountId = Account;
    Params.LocalName = LobbyName;
    Params.SchemaId = TEXT("LobbyBase");
    Params.MaxMembers = MaxRiders;
    Params.JoinPolicy = ELobbyJoinPolicy::PublicAdvertised;
    Params.Attributes.Add(CodeAttribute, Code);
    Params.Attributes.Add(HostAttribute, Address);
    Params.Attributes.Add(BucketAttribute, Bucket);
    const uint32 Attempt = Attempts;
    Services->GetLobbiesInterface()
        ->CreateLobby(MoveTemp(Params))
        .OnComplete(this,
                    [this, Attempt](const TOnlineResult<FCreateLobby> &Result)
                    {
                        if (Result.IsError())
                        {
                            UE_LOG(LogOnlinePlay, Warning, TEXT("Create lobby: %s"),
                                   *Result.GetErrorValue().GetLogString());
                            if (Current(Attempt))
                                Fail(FailureFromError(Result.GetErrorValue(), EFailure::HostFailed));
                            return;
                        }
                        const TSharedPtr<const FLobby> &Created = Result.GetOkValue().Lobby;
                        if (!Current(Attempt))
                        {
                            // Cancelled while the lobby was being made. Don't leave it findable.
                            if (Created && Services)
                                Services->GetLobbiesInterface()->LeaveLobby({Account, Created->LobbyId});
                            return;
                        }
                        Watch(Created->LobbyId, Created->Members.Num());
                        Status = EStatus::Hosting;
                        bTravelling = true;
                        UE_LOG(LogOnlinePlay, Display, TEXT("Hosting ride %s"), *Code);
                        // The host keeps riding on the trail, now as a listen server over EOS P2P.
                        UGameplayStatics::OpenLevel(GetGameInstance(), FName(UGameMapsSettings::GetGameDefaultMap()),
                                                    true, TEXT("listen"));
                    });
}

void UOnlinePlaySubsystem::Join(const FString &Typed)
{
    Leave();
    bHost = false;
    Code = NormalizeCode(Typed);
    if (!IsCode(Code))
        return Fail(EFailure::NoRide);
    SignIn([this]() { FindRide(); });
}

void UOnlinePlaySubsystem::FindRide()
{
    Status = EStatus::FindingRide;
    FFindLobbies::Params Params;
    Params.LocalAccountId = Account;
    Params.MaxResults = 4;
    Params.Filters.Add({CodeAttribute, ESchemaAttributeComparisonOp::Equals, Code});
    const uint32 Attempt = Attempts;
    Services->GetLobbiesInterface()
        ->FindLobbies(MoveTemp(Params))
        .OnComplete(this,
                    [this, Attempt](const TOnlineResult<FFindLobbies> &Result)
                    {
                        if (!Current(Attempt))
                            return;
                        if (Result.IsError())
                            return Fail(FailureFromError(Result.GetErrorValue(), EFailure::NoRide));
                        for (const TSharedRef<const FLobby> &Found : Result.GetOkValue().Lobbies)
                        {
                            const FSchemaVariant *Host = Found->Attributes.Find(HostAttribute);
                            if (!Host || !IsHostAddress(Host->GetString()))
                                continue;
                            if (Found->Members.Num() >= MaxRiders)
                                return Fail(EFailure::RideFull);
                            return EnterRide(Found->LobbyId);
                        }
                        Fail(EFailure::NoRide);
                    });
}

void UOnlinePlaySubsystem::EnterRide(const FLobbyId &Found)
{
    FJoinLobby::Params Params;
    Params.LocalAccountId = Account;
    Params.LocalName = LobbyName;
    Params.LobbyId = Found;
    const uint32 Attempt = Attempts;
    Services->GetLobbiesInterface()
        ->JoinLobby(MoveTemp(Params))
        .OnComplete(this,
                    [this, Attempt](const TOnlineResult<FJoinLobby> &Result)
                    {
                        if (Result.IsError())
                        {
                            if (Current(Attempt))
                                Fail(FailureFromError(Result.GetErrorValue(), EFailure::JoinFailed));
                            return;
                        }
                        const TSharedPtr<const FLobby> &Joined = Result.GetOkValue().Lobby;
                        if (!Current(Attempt))
                        {
                            if (Joined && Services)
                                Services->GetLobbiesInterface()->LeaveLobby({Account, Joined->LobbyId});
                            return;
                        }
                        Watch(Joined->LobbyId, Joined->Members.Num());
                        const FSchemaVariant *Host = Joined->Attributes.Find(HostAttribute);
                        TravelToHost(Host ? Host->GetString() : FString());
                    });
}

void UOnlinePlaySubsystem::TravelToHost(const FString &HostAddress)
{
    const FString Url = TravelUrl(HostAddress);
    APlayerController *Player = GetGameInstance()->GetFirstLocalPlayerController();
    if (Url.IsEmpty() || !Player)
        return Fail(EFailure::JoinFailed);
    Status = EStatus::Connecting;
    bTravelling = true;
    UE_LOG(LogOnlinePlay, Display, TEXT("Joining ride %s at %s"), *Code, *Url);
    Player->ClientTravel(Url, TRAVEL_Absolute);
}

void UOnlinePlaySubsystem::Watch(const FLobbyId &Joined, int32 MemberCount)
{
    Lobby = Joined;
    Members = MemberCount;
    ILobbiesPtr Lobbies = Services->GetLobbiesInterface();
    LobbyEvents.Add(Lobbies->OnLobbyMemberJoined().Add(this,
                                                       [this](const FLobbyMemberJoined &Event)
                                                       {
                                                           if (Event.Lobby->LobbyId == Lobby)
                                                               Members = Event.Lobby->Members.Num();
                                                       }));
    LobbyEvents.Add(Lobbies->OnLobbyMemberLeft().Add(this,
                                                     [this](const FLobbyMemberLeft &Event)
                                                     {
                                                         if (Event.Lobby->LobbyId == Lobby)
                                                             Members = Event.Lobby->Members.Num();
                                                     }));
}

void UOnlinePlaySubsystem::ResetLobby()
{
    for (FOnlineEventDelegateHandle &Handle : LobbyEvents)
        Handle.Unbind();
    LobbyEvents.Reset();
    if (Lobby.IsValid() && Services)
    {
        ILobbiesPtr Lobbies = Services->GetLobbiesInterface();
        const FLobbyId Left = Lobby;
        const FAccountId Me = Account;
        if (Status == EStatus::Hosting)
        {
            // Hide the lobby first: leaving hands it to a friend, and a new joiner would then find
            // a code that points at a host who has gone.
            Lobbies->ModifyLobbyJoinPolicy({Me, Left, ELobbyJoinPolicy::InvitationOnly})
                .OnComplete([Lobbies, Me, Left](const TOnlineResult<FModifyLobbyJoinPolicy> &)
                            { Lobbies->LeaveLobby({Me, Left}); });
        }
        else
            Lobbies->LeaveLobby({Me, Left});
    }
    Lobby = FLobbyId();
    Members = 0;
    bTravelling = false;
}

void UOnlinePlaySubsystem::Leave()
{
    ++Attempts;
    ResetLobby();
    Status = EStatus::Idle;
    Failure = EFailure::None;
    Code.Empty();
}

void UOnlinePlaySubsystem::WorldReady(UWorld &World)
{
    if (World.WorldType != EWorldType::Game || World.GetNetMode() == NM_DedicatedServer)
        return;
    const ENetMode Mode = World.GetNetMode();
    if (Status == EStatus::Hosting && bTravelling)
    {
        bTravelling = false;
        if (Mode != NM_ListenServer)
            Fail(EFailure::HostFailed);
    }
    else if (Status == EStatus::Connecting && Mode == NM_Client)
    {
        bTravelling = false;
        Status = EStatus::Joined;
    }
    else if ((Status == EStatus::Hosting || Status == EStatus::Joined) && Mode == NM_Standalone)
        // Back at the title after leaving or losing the ride.
        Leave();
}

void UOnlinePlaySubsystem::NetworkFailure(UWorld *, UNetDriver *, ENetworkFailure::Type, const FString &Why)
{
    if (Status == EStatus::Connecting)
        Fail(EFailure::JoinFailed);
    else if (Status == EStatus::Joined)
        Fail(EFailure::Lost);
}

void UOnlinePlaySubsystem::TravelFailure(UWorld *, ETravelFailure::Type, const FString &)
{
    if (Status == EStatus::Connecting)
        Fail(EFailure::JoinFailed);
    else if (Status == EStatus::Hosting && bTravelling)
        Fail(EFailure::HostFailed);
}

UOnlinePlayFeature::UOnlinePlayFeature()
{
    bEnabledByDefault = true;
}

void UOnlinePlayFeature::OnWorldBeginPlay(UWorld &World)
{
    Super::OnWorldBeginPlay(World);
    if (UGameInstance *Game = World.GetGameInstance())
        if (auto *Online = Game->GetSubsystem<UOnlinePlaySubsystem>())
            Online->WorldReady(World);
}
