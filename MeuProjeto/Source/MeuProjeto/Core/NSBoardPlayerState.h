#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "NSBoardPlayerState.generated.h"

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
    bool HasChampionToken() const { return bChampionTokenAvailable; }
    const FGuid& GetChampionInstanceId() const { return ChampionInstanceId; }
    bool TryConsumeChampionToken(const FGuid& UnitInstanceId);
    void ReturnChampionToken(const FGuid& UnitInstanceId);

private:
    UPROPERTY(Replicated)
    int32 Gold = 10;
    UPROPERTY(Replicated)
    bool bChampionTokenAvailable = true;
    UPROPERTY(Replicated)
    FGuid ChampionInstanceId;
};
