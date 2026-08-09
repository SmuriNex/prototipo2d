#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Components/ActorComponent.h"
#include "Strategy/NSWarSystemsTypes.h"
#include "NSBotStrategyDirector.generated.h"

struct FNSPersistentPlayerBoardState;

UCLASS(ClassGroup=(Strategy), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSBotStrategyDirector : public UActorComponent
{
    GENERATED_BODY()
public:
    UNSBotStrategyDirector();
    FName ChooseDirective(const TArray<FNSWarCouncilDirective>& Options,
        const FNSPersistentPlayerBoardState& Board, int32 Gold) const;
    FName ChooseSpecialization(const FNSCardDefinition& Warrior,
        const FNSPersistentPlayerBoardState& Board) const;
    int32 ChooseMarketOffer(const TArray<FNSWarMarketOffer>& Offers,
        const FNSPersistentPlayerBoardState& Board, int32 Gold) const;
    FName ChooseRecruitmentFocus(const FNSPersistentPlayerBoardState& Board) const;
    // A melhoria e uma decisao economica normal: o chamador ainda executa os
    // dois cliques e desconta o custo, exatamente como na Base local.
    bool ShouldUpgradeBase(const FNSPersistentPlayerBoardState& Board, int32 Gold,
        int32 UpgradeCost, int32 Round) const;
    // Ordem de slots para que a IA tenha formacoes reproduziveis sem ganhar
    // acesso a areas que o jogador nao pode usar.
    void GetPlacementPreference(const FNSCardDefinition& Card,
        TArray<FIntPoint>& OutCells) const;
};
