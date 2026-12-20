#include "Foundation/PastureFeature.h"
#include "Pasture.h"

bool UPastureFeature::ShouldCreateSubsystem(UObject* Outer) const
{
    if (!Super::ShouldCreateSubsystem(Outer))
        return false;
    FString List;
    FParse::Value(FCommandLine::Get(), TEXT("PastureFeatures="), List, false);
    return bEnabledByDefault || IsListed(List, FeatureName());
}

bool UPastureFeature::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

FString UPastureFeature::FeatureName() const
{
    FString Name = GetClass()->GetName();
    Name.RemoveFromEnd(TEXT("Feature"));
    return Name;
}

bool UPastureFeature::IsListed(const FString& List, const FString& Name)
{
    TArray<FString> Names;
    List.ParseIntoArray(Names, TEXT(","));
    return Names.ContainsByPredicate([&](const FString& Entry) { return Entry.TrimStartAndEnd().Equals(Name, ESearchCase::IgnoreCase); });
}

UActorComponent* UPastureFeature::AddReplicatedComponent(AHorseRunner& Horse, TSubclassOf<UActorComponent> Class)
{
    if (!Horse.HasAuthority())
        return nullptr;
    auto* Component = NewObject<UActorComponent>(&Horse, Class);
    Component->SetIsReplicated(true);
    Horse.AddInstanceComponent(Component);
    Component->RegisterComponent();
    return Component;
}
