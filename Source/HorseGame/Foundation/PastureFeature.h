#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PastureFeature.generated.h"

class AHorseRunner;

// One slice's entry point. Subclass it in the slice's own folder; Unreal creates it in every game
// world on the server and each client, so a slice never edits Pasture.cpp to attach itself.
//
// A feature is off until it is listed in -PastureFeatures=Name,Other on the command line or sets
// bEnabledByDefault in its constructor. The name is the class name without its U prefix or a
// trailing "Feature": URailFixtureFeature is "RailFixture".
UCLASS(Abstract)
class HORSEGAME_API UPastureFeature : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

    // Called on every peer whenever a horse begins play, including horses that replicate to a
    // late joiner. Check Horse.HasAuthority() for server decisions.
    virtual void HorseReady(AHorseRunner& Horse) {}

    FString FeatureName() const;
    static bool IsListed(const FString& List, const FString& Name);

protected:
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

    // Adds a component on the server that replicates to every client. Use it for anything that
    // needs Server RPCs from the owning player or replicated per-horse state.
    // Returns null on clients.
    UActorComponent* AddReplicatedComponent(AHorseRunner& Horse, TSubclassOf<UActorComponent> Class);
    template <class T>
    T* AddReplicatedComponent(AHorseRunner& Horse);

    bool bEnabledByDefault = false;
};

template <class T>
T* UPastureFeature::AddReplicatedComponent(AHorseRunner& Horse)
{
    return Cast<T>(AddReplicatedComponent(Horse, T::StaticClass()));
}
