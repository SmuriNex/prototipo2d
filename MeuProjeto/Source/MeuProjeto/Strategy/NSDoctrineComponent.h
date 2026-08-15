#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Strategy/NSStrategicGameplayTypes.h"
#include "NSDoctrineComponent.generated.h"

UCLASS(ClassGroup=(Strategy), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSDoctrineComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSDoctrineComponent();
    bool BeginSelection(const TArray<int32>& PlayerIndices, int32 MatchSeed);
    bool ChooseDoctrine(int32 PlayerIndex, FName DoctrineId, bool bAutomatic,
        FString& OutMessage);
    void ResetMatch();

    bool HasPendingChoice(int32 PlayerIndex) const;
    bool HasAnyPendingChoice() const;
    const TArray<FNSDoctrineDefinition>& GetPendingOptions(int32 PlayerIndex) const;
    const FNSDoctrinePlayerState& GetPlayerState(int32 PlayerIndex) const;
    const FNSDoctrineDefinition* GetSelectedDoctrine(int32 PlayerIndex) const;
    FName GetSelectedDoctrineId(int32 PlayerIndex) const;
    FName GetSelectedCategoryId(int32 PlayerIndex) const;

private:
    UPROPERTY(Transient) TMap<int32, FNSDoctrinePlayerState> PlayerStates;
    TMap<int32, TArray<FNSDoctrineDefinition>> PendingOptions;
    static const TArray<FNSDoctrineDefinition> EmptyOptions;
    static const FNSDoctrinePlayerState EmptyState;
};
