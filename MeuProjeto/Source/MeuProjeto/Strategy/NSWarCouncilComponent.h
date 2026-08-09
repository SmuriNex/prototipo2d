#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Strategy/NSWarSystemsTypes.h"
#include "NSWarCouncilComponent.generated.h"

UCLASS(ClassGroup=(Strategy), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSWarCouncilComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UNSWarCouncilComponent();
    bool BeginCouncil(int32 PlayerIndex, FName FactionId, int32 Round);
    bool BeginCouncil(int32 PlayerIndex, FName FactionId, int32 Round,
        const FNSPlayerStrategicState& ExistingState, bool bHasValidWarriorTarget);
    bool ChooseDirective(int32 PlayerIndex, FName DirectiveId, int32 Round,
        const FGuid& TargetInstanceId, const TArray<FGuid>& ValidWarriorTargets,
        FString& OutMessage);
    void ResetMatch();
    const TArray<FNSWarCouncilDirective>& GetPendingOptions(int32 PlayerIndex) const;
    bool HasPendingChoice(int32 PlayerIndex) const;
    const FNSPlayerStrategicState& GetPlayerState(int32 PlayerIndex) const;
    void RestorePlayerState(int32 PlayerIndex, const FNSPlayerStrategicState& State);
    void ClearBrokenTarget(int32 PlayerIndex, const FGuid& RemovedInstanceId);
    int32 CollectPeriodicIncome(int32 PlayerIndex, int32 Round);
    bool ConsumeFactoryWhistle(int32 PlayerIndex, int32 Round,
        FNSBuffModifiers& OutModifiers);
    float GetSellRefundRatio(int32 PlayerIndex, float DefaultRatio) const;
    bool UpgradeOwnedDirectiveWithSeal(int32 PlayerIndex);
    void ApplyUnitEffects(int32 PlayerIndex, class ANSBoardUnit* Unit,
        bool bInvading) const;
    void ApplyFieldEffects(int32 PlayerIndex, class ANSBoardField* Field) const;
    int32 GetImmediateGoldValue(int32 PlayerIndex, FName DirectiveId) const;

private:
    UPROPERTY(Transient) TMap<int32, FNSPlayerStrategicState> PlayerStates;
    UPROPERTY(Transient) TMap<int32, FName> PendingFactions;
    UPROPERTY(Transient) TMap<int32, int32> PendingRounds;
    UPROPERTY(Transient) TMap<int32, FNSWarCouncilDirective> PendingChoiceByPlayer;
    TMap<int32, TArray<FNSWarCouncilDirective>> PendingOptions;
    static const TArray<FNSWarCouncilDirective> EmptyOptions;
    static const FNSPlayerStrategicState EmptyState;
};
