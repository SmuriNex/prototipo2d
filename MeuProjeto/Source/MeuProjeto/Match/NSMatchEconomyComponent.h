#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Components/ActorComponent.h"
#include "Core/NSMatchTypes.h"
#include "NSMatchEconomyComponent.generated.h"

class ANSMatchGameState;

/**
 * Single authority for result income and consecutive-loss protection.
 * Wallet mutations stay in GameMode/PlayerState so every official Gold event
 * still reaches Gameplay V2 and Fortune through the existing facade.
 */
UCLASS(ClassGroup=(Match), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSMatchEconomyComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSMatchEconomyComponent();

    void Configure(const FNSGameplayBalance& Balance);
    int32 RegisterRoundResult(ANSMatchGameState* State, int32 PlayerIndex,
        ENSRoundResult Result) const;
    int32 ConsumePendingIncome(ANSMatchGameState* State, int32 PlayerIndex) const;

    int32 GetVictoryIncome() const { return VictoryIncome; }
    int32 GetDefeatIncome() const { return DefeatIncome; }
    int32 GetLossProtectionThreshold() const { return LossProtectionThreshold; }

private:
    int32 VictoryIncome = 3;
    int32 DefeatIncome = 2;
    int32 LossProtectionThreshold = 3;
};
