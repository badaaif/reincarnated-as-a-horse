#include "Features/TrailMenu/TrailRules.h"
#include "Kismet/GameplayStatics.h"

namespace TrailMenu
{
TConstArrayView<FPlace> Places()
{
    static const FPlace List[] = {{TEXT("PINE VALLEY"), TEXT("/Game/Features/PineValley/PineTrail")}};
    return List;
}

const TCHAR* TitleMap()
{
    return Places()[0].Map;
}

bool ValidAddress(const FString& Address)
{
    FString Host = Address, Port;
    if (Address.Contains(TEXT(":")))
    {
        Address.Split(TEXT(":"), &Host, &Port);
        if (Port.IsEmpty() || Port.Len() > 5 || !Port.IsNumeric() || FCString::Atoi(*Port) < 1 ||
            FCString::Atoi(*Port) > 65535)
            return false;
    }
    for (TCHAR C : Host)
        if (!FChar::IsDigit(C) && C != '.')
            return false;
    TArray<FString> Parts;
    Host.ParseIntoArray(Parts, TEXT("."), false);
    if (Parts.Num() != 4)
        return false;
    for (const auto& Part : Parts)
        if (Part.IsEmpty() || Part.Len() > 3 || FCString::Atoi(*Part) > 255)
            return false;
    for (TCHAR C : Port)
        if (!FChar::IsDigit(C))
            return false;
    return true;
}

FString NormalizeCode(const FString& Typed)
{
    FString Out;
    for (TCHAR C : Typed)
        if (C != ' ' && C != '-')
            Out.AppendChar(FChar::ToUpper(C));
    return Out;
}

bool IsCodeChar(TCHAR C)
{
    return ((C >= 'A' && C <= 'Z') || (C >= '2' && C <= '9')) && C != 'O' && C != 'I';
}

bool ValidCode(const FString& Normalized)
{
    if (Normalized.Len() != 6)
        return false;
    for (TCHAR C : Normalized)
        if (!IsCodeChar(C))
            return false;
    return true;
}

FString FormatCode(const FString& Code)
{
    const FString Clean = NormalizeCode(Code);
    return ValidCode(Clean) ? Clean.Left(3) + TEXT(" ") + Clean.Right(3) : Code;
}

ETarget ParseTarget(const FString& Typed, FString& Out)
{
    const FString Trimmed = Typed.TrimStartAndEnd();
    if (ValidAddress(Trimmed))
    {
        Out = Trimmed;
        return ETarget::Address;
    }
    const FString Code = NormalizeCode(Trimmed);
    if (ValidCode(Code))
    {
        Out = Code;
        return ETarget::Code;
    }
    Out.Empty();
    return ETarget::Invalid;
}

bool IsFieldNameChar(TCHAR C)
{
    C = FChar::ToUpper(C);
    return (C >= 'A' && C <= 'Z') || FChar::IsDigit(C) || C == ' ' || C == '\'' || C == '.' || C == '-';
}

FString CleanFieldName(const FString& Raw)
{
    FString Out;
    for (TCHAR C : Raw)
    {
        if (!IsFieldNameChar(C) || (C == ' ' && (Out.IsEmpty() || Out.EndsWith(TEXT(" ")))))
            continue;
        Out.AppendChar(FChar::ToUpper(C));
    }
    return Out.Left(MaxFieldName).TrimEnd();
}

FString FieldOptions(int32 Horses, const FString& FieldName)
{
    const int32 Room = FMath::Clamp(Horses, MinHorses, MaxHorses);
    const FString Name = CleanFieldName(FieldName);
    return Name.IsEmpty() ? FString::Printf(TEXT("MaxPlayers=%d"), Room)
                          : FString::Printf(TEXT("MaxPlayers=%d?FieldName=%s"), Room, *Name);
}

FString FieldNameFrom(const FString& Options, const FString& MapName)
{
    const FString Name = CleanFieldName(UGameplayStatics::ParseOption(Options, TEXT("FieldName")));
    if (!Name.IsEmpty())
        return Name;
    return MapName == TEXT("PineTrail") ? TEXT("PINE VALLEY") : TEXT("THE ARENA");
}

EFailure ClassifyFailure(ENetworkFailure::Type Type, const FString& Error)
{
    switch (Type)
    {
    case ENetworkFailure::OutdatedClient:
        return EFailure::OldClient;
    case ENetworkFailure::OutdatedServer:
        return EFailure::OldServer;
    case ENetworkFailure::ConnectionTimeout:
    case ENetworkFailure::ConnectionLost:
    case ENetworkFailure::NetDriverCreateFailure:
        return EFailure::NobodyCame;
    case ENetworkFailure::PendingConnectionFailure:
    case ENetworkFailure::FailureReceived:
        if (Error.Contains(TEXT("full")))
            return EFailure::Full;
        if (Error.Contains(TEXT("incompatible")) || Error.Contains(TEXT("outdated")))
            return EFailure::OldClient;
        if (Error.IsEmpty() || Error.Contains(TEXT("timed out")) || Error.Contains(TEXT("timeout")))
            return EFailure::NobodyCame;
        return EFailure::Refused;
    default:
        return EFailure::Refused;
    }
}

FCopy FailureCopy(EFailure Failure, const FString& Target, const FString& Status)
{
    const FString Where = Target.IsEmpty() ? FString(TEXT("THE FIELD")) : FormatCode(Target);
    switch (Failure)
    {
    case EFailure::Full:
        return {TEXT("FIELD FULL"),
                Target.IsEmpty() ? FString(TEXT("THAT FIELD HAS NO ROOM LEFT."))
                                 : FString::Printf(TEXT("THE FIELD AT %s HAS NO ROOM LEFT."), *Where),
                TEXT("THE HOST CHOSE HOW MANY HORSES FIT. TRY AGAIN WHEN ONE WANDERS OFF."), true};
    case EFailure::OldClient:
        return {TEXT("WRONG PAPERWORK"), TEXT("YOUR BUILD IS OLDER THAN THE HOST'S."),
                TEXT("UPDATE THE GAME, THEN RIDE OVER AGAIN."), false};
    case EFailure::OldServer:
        return {TEXT("WRONG PAPERWORK"), TEXT("THE HOST'S BUILD IS OLDER THAN YOURS."),
                TEXT("THE HOST NEEDS TO UPDATE BEFORE YOU CAN SHARE A FIELD."), false};
    case EFailure::NobodyCame:
        return {TEXT("NOBODY CAME TO THE GATE"), FString::Printf(TEXT("NO ANSWER FROM %s."), *Where),
                TEXT("THE ADDRESS MAY BE WRONG, OR THE FIELD HAS CLOSED."), true};
    case EFailure::NotSetUp:
        return {TEXT("NO CODES HERE"), TEXT("ONLINE PLAY NOT SET UP. USE AN ADDRESS."),
                TEXT("THE HOST'S ADDRESS IS ON THEIR INVITE PAGE, LIKE 192.168.1.20:7777."), false};
    case EFailure::OpenFailed:
        return {TEXT("THE GATE IS STUCK"),
                Status.IsEmpty() ? FString(TEXT("THE FIELD DID NOT OPEN.")) : Status,
                TEXT("THE OFFICE APOLOGISES. TRY AGAIN IN A MOMENT."), true};
    case EFailure::Refused:
    case EFailure::None:
    default:
        return {TEXT("COULD NOT JOIN"),
                Status.IsEmpty() ? FString::Printf(TEXT("%s TURNED YOU AWAY."), *Where) : Status,
                TEXT("CHECK THE CODE OR ADDRESS WITH THE HOST."), true};
    }
}

FString ExitLine(const FExit& Exit)
{
    const FString Field = Exit.Field.IsEmpty() ? FString(TEXT("THE FIELD")) : Exit.Field;
    switch (Exit.Kind)
    {
    case EExit::Left:
        return FString::Printf(TEXT("YOU LEFT %s."), *Field);
    case EExit::Closed:
        return FString::Printf(TEXT("YOU CLOSED %s."), *Field);
    case EExit::HostClosed:
        return Exit.Who.IsEmpty() ? FString(TEXT("THE HOST CLOSED THE FIELD. EVERYONE WAS SENT HOME."))
                                  : FString::Printf(TEXT("%s CLOSED THE FIELD. EVERYONE WAS SENT HOME."), *Exit.Who);
    case EExit::SentHome:
        return TEXT("THE HOST SENT YOU HOME.");
    case EExit::Lost:
        return FString::Printf(TEXT("LOST THE CONNECTION TO %s."), *Field);
    default:
        return FString();
    }
}

bool CanRideBack(const FExit& Exit)
{
    return (Exit.Kind == EExit::Left || Exit.Kind == EExit::Lost) && !Exit.Target.IsEmpty();
}

FString RideBackLine(const FExit& Exit)
{
    if (!CanRideBack(Exit))
        return FString();
    return Exit.Kind == EExit::Lost ? TEXT("THE GATE MAY STILL BE OPEN") : FString::Printf(TEXT("%s IS STILL OPEN"),
                                                                                        *(Exit.Field.IsEmpty() ? FString(TEXT("THE FIELD")) : Exit.Field));
}
} // namespace TrailMenu
