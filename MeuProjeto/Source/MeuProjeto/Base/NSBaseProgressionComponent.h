#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Cards/NSCardTypes.h"
#include "NSBaseProgressionComponent.generated.h"

class ANSBoardPlayerState;

UCLASS(ClassGroup=(Base), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSBaseProgressionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSBaseProgressionComponent();
    void ResetProgression();
    int32 GetLevel() const { return CurrentLevel; }
    int32 GetSoldierCount() const;
    float GetSoldierStatMultiplier() const;
    int32 GetNextUpgradeCost() const;
    bool CanUpgrade(const ANSBoardPlayerState* PlayerState) const;
    bool TryUpgrade(ANSBoardPlayerState* PlayerState);
    bool TryUpgradeWithDiscount(ANSBoardPlayerState* PlayerState, int32 Discount,
        int32& OutPaidCost);
    void RollbackLastUpgrade(ANSBoardPlayerState* PlayerState, int32 Refund);

private:
    const FNSBaseLevelDefinition* FindLevel(int32 Level) const;
    UPROPERTY(VisibleInstanceOnly) int32 CurrentLevel = 1;
};
