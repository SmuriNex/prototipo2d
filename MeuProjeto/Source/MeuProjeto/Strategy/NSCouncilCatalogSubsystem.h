#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Strategy/NSStrategicGameplayTypes.h"
#include "NSCouncilCatalogSubsystem.generated.h"

/**
 * Catalogo data-driven das recompensas do Conselho 2.0.
 *
 * O catalogo nao possui raridade, tiers ou upgrades: cada recompensa e uma
 * escolha unica com um efeito modular. A validacao garante que as cinco
 * familias obrigatorias estejam presentes antes de uma partida poder usar o
 * Conselho.
 */
UCLASS()
class MEUPROJETO_API UNSCouncilCatalogSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    bool Reload();
    bool IsValid() const { return bValid; }
    const TArray<FString>& GetErrors() const { return Errors; }
    int32 GetRewardCount() const { return Rewards.Num(); }

    const FNSCouncilRewardDefinition* FindReward(FName RewardId) const;
    void GetCategories(TArray<FName>& OutCategories) const;
    void GetRewardsForCategory(FName CategoryId,
        TArray<FNSCouncilRewardDefinition>& OutRewards) const;
    void GetAllRewards(TArray<FNSCouncilRewardDefinition>& OutRewards) const;

private:
    TMap<FName, FNSCouncilRewardDefinition> Rewards;
    TArray<FString> Errors;
    bool bValid = false;
};

