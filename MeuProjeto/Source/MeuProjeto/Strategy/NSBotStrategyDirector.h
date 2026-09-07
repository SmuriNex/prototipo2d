#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Components/ActorComponent.h"
#include "Strategy/NSWarSystemsTypes.h"
#include "NSBotStrategyDirector.generated.h"

struct FNSPersistentPlayerBoardState;
struct FNSPersistentUnitState;
class UNSCardCatalogSubsystem;

/** Somente informacao publica liberada nos cinco segundos finais. */
struct FNSBotRevealedOpponentObservation
{
    bool bRevealed = false;
    bool bGhost = false;
    int32 PlayerIndex = INDEX_NONE;
    int32 BaseHealth = 0;
    int32 WarriorCount = 0;
    int32 FrontlineCount = 0;
    int32 BacklineCount = 0;
    int32 RangedCount = 0;
};

UCLASS(ClassGroup=(Strategy), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSBotStrategyDirector : public UActorComponent
{
    GENERATED_BODY()
public:
    UNSBotStrategyDirector();
    FName ChooseDirective(const TArray<FNSWarCouncilDirective>& Options,
        const FNSPersistentPlayerBoardState& Board, int32 Gold) const;
    // Diretrizes individuais precisam de um alvo persistente. A escolha nunca
    // depende da ordem de iteracao: campeoes, nivel e InstanceId definem a
    // prioridade de forma reproduzivel.
    FGuid ChooseDirectiveTarget(const FNSWarCouncilDirective& Directive,
        const FNSPersistentPlayerBoardState& Board) const;
    FName ChooseSpecialization(const FNSCardDefinition& Warrior,
        const FNSPersistentPlayerBoardState& Board) const;
    // Legado: nao chamado por bots no produto ativo apos a remocao do Mercado.
    int32 ChooseMarketOffer(const TArray<FNSWarMarketOffer>& Offers,
        const FNSPersistentPlayerBoardState& Board, int32 Gold) const;
    FName ChooseRecruitmentFocus(const FNSPersistentPlayerBoardState& Board) const;
    FName ChooseDoctrine(const TArray<FNSDoctrineDefinition>& Options,
        const FNSPersistentPlayerBoardState& Board, int32 Gold,
        const UNSCardCatalogSubsystem* Catalog) const;
    float ScoreDoctrine(const FNSDoctrineDefinition& Doctrine,
        const FNSPersistentPlayerBoardState& Board, int32 Gold,
        const UNSCardCatalogSubsystem* Catalog) const;
    FName ChooseCouncilReward(const TArray<FNSCouncilRewardDefinition>& Options,
        const FNSPersistentPlayerBoardState& Board, int32 BaseHealth,
        int32 Gold) const;
    float ScoreCouncilReward(const FNSCouncilRewardDefinition& Reward,
        const FNSPersistentPlayerBoardState& Board, int32 BaseHealth,
        int32 Gold) const;
    float ScoreFractureCell(const FNSFractureBonusDefinition& Bonus,
        const FNSPersistentUnitState& Warrior,
        const FNSPersistentPlayerBoardState& Board,
        const FNSCardDefinition* WarriorDefinition) const;
    /** Escolha estável para os poderes que exigem alvo na Preparação. */
    FGuid ChooseFactionPowerTarget(const FNSPersistentPlayerBoardState& Board,
        const UNSCardCatalogSubsystem* Catalog) const;
    int32 ChooseColumnAfterOpponentReveal(const FNSCardDefinition& Warrior,
        const FNSBotRevealedOpponentObservation& Observation,
        int32 CurrentColumn) const;
    float GetCombatV2CompositionWeight(const FNSCardDefinition& Candidate,
        const FNSPersistentPlayerBoardState& Board,
        const UNSCardCatalogSubsystem* Catalog) const;
    // A melhoria e uma decisao economica normal: o chamador ainda executa os
    // dois cliques e desconta o custo, exatamente como na Base local.
    bool ShouldUpgradeBase(const FNSPersistentPlayerBoardState& Board, int32 Gold,
        int32 UpgradeCost, int32 Round) const;
    // Ordem de slots para que a IA tenha formacoes reproduziveis sem ganhar
    // acesso a areas que o jogador nao pode usar.
    void GetPlacementPreference(const FNSCardDefinition& Card,
        TArray<FIntPoint>& OutCells) const;
    float ScorePlacementCell(const FNSCardDefinition& Card,
        const FNSPersistentPlayerBoardState& Board, int32 Row, int32 Column,
        const UNSCardCatalogSubsystem* Catalog) const;
};
