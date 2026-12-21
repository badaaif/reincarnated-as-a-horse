#pragma once

#include "CoreMinimal.h"

// The seam between the Trail Menu and an online-play backend such as EOS.
//
// A backend fills in every function at startup and calls Reset() on shutdown. While nothing is
// registered, or IsConfigured() is false, OPEN A FIELD starts an IP listen server, JOIN FRIENDS takes
// an IPv4 address and a typed code shows "ONLINE PLAY NOT SET UP. USE AN ADDRESS."
//
// The menu calls these on the game thread and polls Status(), Busy() and Failed() while a page is open.
struct HORSEGAME_API FFieldRides
{
    static FFieldRides& Get();

    // True when the backend can host and join right now.
    TFunction<bool()> IsConfigured;

    // Creates a session, then opens the current place as a listen server. Options carry no leading
    // '?', for example "MaxPlayers=4?FieldName=BAYLEY'S FIELD". Travel with "?listen?" + Options so
    // the game session reads MaxPlayers and the Trail Menu reads FieldName.
    TFunction<void(const FString& Options)> Host;

    // Finds the field for a normalized code (upper case, no spaces or dashes, such as "H7K3QX") and
    // travels to it.
    TFunction<void(const FString& Code)> Join;

    // Leaves or ends the current session. The menu travels back to the title itself afterwards.
    TFunction<void()> Leave;

    // The code friends type to join this host's field. Empty until hosting.
    TFunction<FString()> Code;

    // A short upper-case status or failure, such as "FINDING THE FIELD". Empty when idle.
    TFunction<FString()> Status;

    // True while Host or Join is still working.
    TFunction<bool()> Busy;

    // True after Host or Join failed. Status() says why.
    TFunction<bool()> Failed;

    // A backend is registered, configured or not.
    bool Registered() const { return (bool)IsConfigured; }
    // A backend is registered and configured.
    bool Online() const { return IsConfigured && IsConfigured(); }
    FString CodeNow() const { return Online() && Code ? Code() : FString(); }
    FString StatusNow() const { return Online() && Status ? Status() : FString(); }
    bool IsBusy() const { return Online() && Busy && Busy(); }
    bool HasFailed() const { return Online() && Failed && Failed(); }

    // Unregisters the backend.
    void Reset() { *this = FFieldRides(); }
};
