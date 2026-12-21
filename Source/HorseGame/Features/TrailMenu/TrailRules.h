#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"

// The Trail Menu's rules for codes, addresses, field options, failures and exits. No world needed.
namespace TrailMenu
{
// The only place so far. Other maps join this list when they exist.
struct FPlace
{
    const TCHAR* Name;
    const TCHAR* Map;
};
TConstArrayView<FPlace> Places();
const TCHAR* TitleMap();

constexpr int32 MinHorses = 2, MaxHorses = 4, MaxFieldName = 22, MaxTyped = 21;

// IPv4 with an optional port, such as 192.168.1.20:7777.
bool ValidAddress(const FString& Address);

// Upper case without spaces or dashes: "h7k 3qx" becomes "H7K3QX".
FString NormalizeCode(const FString& Typed);
// Six characters from A-Z and 2-9, never 0, O, 1 or I.
bool ValidCode(const FString& Normalized);
bool IsCodeChar(TCHAR C);
// "H7K3QX" becomes "H7K 3QX". Anything else is returned as it is.
FString FormatCode(const FString& Code);

enum class ETarget : uint8
{
    Invalid,
    Address,
    Code
};
// Decides what JOIN FRIENDS was given. Out is the trimmed address or the normalized code.
ETarget ParseTarget(const FString& Typed, FString& Out);

// Upper case, letters, digits, spaces and ' . - only, single spaces, at most MaxFieldName long.
FString CleanFieldName(const FString& Raw);
bool IsFieldNameChar(TCHAR C);
// The options a host travels with after "?listen?": "MaxPlayers=4?FieldName=BAYLEY'S FIELD".
FString FieldOptions(int32 Horses, const FString& FieldName);
// The field name a server was opened with, or the place's name.
FString FieldNameFrom(const FString& Options, const FString& MapName);

enum class EFailure : uint8
{
    None,
    Full,
    OldClient,
    OldServer,
    NobodyCame,
    NotSetUp,
    Refused,
    OpenFailed
};
// What a failed join means to a rider.
EFailure ClassifyFailure(ENetworkFailure::Type Type, const FString& Error);

struct FCopy
{
    FString Heading;
    FString Line;
    FString Detail;
    bool bRetry = false;
};
// Target is the code or address being joined. Status is the backend's explanation, if any, shown as it is.
FCopy FailureCopy(EFailure Failure, const FString& Target, const FString& Status = FString());

enum class EExit : uint8
{
    None,
    Left,       // a guest chose LEAVE
    Closed,     // the host chose CLOSE THE FIELD
    HostClosed, // a guest's host closed the field
    SentHome,   // the host sent this rider home
    Lost        // the connection dropped
};
struct FExit
{
    EExit Kind = EExit::None;
    FString Field;  // the field's name
    FString Who;    // the host, for HostClosed
    FString Target; // the address or code to ride back to
};
// The line under the title rows. Empty for None.
FString ExitLine(const FExit& Exit);
bool CanRideBack(const FExit& Exit);
// The [R] RIDE BACK strip.
FString RideBackLine(const FExit& Exit);
} // namespace TrailMenu
