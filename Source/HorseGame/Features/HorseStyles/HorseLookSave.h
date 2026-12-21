#pragma once

#include "CoreMinimal.h"
#include "Features/HorseStyles/HorseLook.h"
#include "GameFramework/SaveGame.h"
#include "HorseLookSave.generated.h"

// The look a player stamped in the Rebirth Office, kept on their own machine and sent to whichever
// server they ride on next. Saved/SaveGames/HorseLook.sav.
UCLASS()
class UHorseLookSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY()
    FHorseLook Look;

    static bool Exists();
    // Unset when there is no save or it no longer passes HorseLook::Check.
    static TOptional<FHorseLook> Load();
    static bool Store(const FHorseLook& Stamped);
};
