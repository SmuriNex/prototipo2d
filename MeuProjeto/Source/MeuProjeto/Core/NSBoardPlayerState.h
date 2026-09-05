#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "NSBoardPlayerState.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FNSOnGoldChanged, int32);

UCLASS()
class MEUPROJETO_API ANSBoardPlayerState : public APlayerState
{
    GENERATED_BODY()

public:
    ANSBoardPlayerState();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    int32 GetGold() const { return Gold; }
    bool CanAfford(int32 Cost) const { return Cost >= 0 && Gold >= Cost; }
    bool TrySpendGold(int32 Cost);
    void AddGold(int32 Amount);
    void ResetEconomy();
    FNSOnGoldChanged& OnGoldChanged() { return GoldChanged; }

private:
    UFUNCTION()
    void OnRep_Gold();
    void SetGold(int64 NewGold);

    UPROPERTY(ReplicatedUsing = OnRep_Gold)
    int32 Gold = 10;

    FNSOnGoldChanged GoldChanged;
};
