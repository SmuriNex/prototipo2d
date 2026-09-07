#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/NSMatchTypes.h"
#include "Strategy/NSStrategicGameplayTypes.h"
#include "NSWarCouncilV2Component.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FNSOnCouncilPublicStateChanged,
    const FNSCouncilPublicState& /* State */);
DECLARE_MULTICAST_DELEGATE_TwoParams(FNSOnCouncilRewardPicked,
    int32 /* PlayerIndex */, const FNSCouncilRewardDefinition& /* Reward */);

/**
 * Conselho 2.0: um pool publico e compartilhado, consumido em ordem
 * deterministica por vida crescente. A interface apenas exibe este estado;
 * toda validacao de turno e consumo acontece aqui.
 */
UCLASS(ClassGroup=(Strategy), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSWarCouncilV2Component : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSWarCouncilV2Component();

    /**
     * Cria o pool e entra em Analysis. Jogadores eliminados sao ignorados.
     * O pool possui exatamente dez opcoes unicas, duas por familia. Como a
     * partida tem no maximo oito participantes, nenhum turno fica sem premio.
     */
    bool BeginCouncil(const TArray<FNSMatchPlayerData>& Players, int32 CouncilIndex,
        int32 Round, int32 MatchSeed, FString& OutMessage);

    /** Fecha a janela de analise e permite a primeira escolha. */
    bool BeginPicking(FString& OutMessage);

    /** Apenas o jogador atual pode consumir uma opcao ainda disponivel. */
    bool TryChooseReward(int32 PlayerIndex, int32 OptionIndex,
        FNSCouncilRewardDefinition& OutReward, FString& OutMessage);

    void ResetCouncil();

    const FNSCouncilPublicState& GetPublicState() const { return PublicState; }
    int32 GetCurrentPlayerIndex() const { return PublicState.GetCurrentPlayerIndex(); }
    bool IsInAnalysis() const { return PublicState.PickPhase == ENSCouncilPickPhase::Analysis; }
    bool IsPicking() const { return PublicState.PickPhase == ENSCouncilPickPhase::Picking; }
    bool IsComplete() const { return PublicState.IsComplete(); }
    const FNSCouncilRewardDefinition* FindRewardForOption(int32 OptionIndex) const;
    void GetAvailableOptions(TArray<FNSCouncilRewardOption>& OutOptions) const;

    FNSOnCouncilPublicStateChanged& OnPublicStateChanged() { return PublicStateChanged; }
    FNSOnCouncilRewardPicked& OnRewardPicked() { return RewardPicked; }

private:
    bool BuildSharedPool(int32 MatchSeed, FString& OutMessage);
    void BroadcastState();

    UPROPERTY(Transient)
    FNSCouncilPublicState PublicState;

    /** Definicoes privadas; a UI recebe somente FNSCouncilRewardOption. */
    TArray<FNSCouncilRewardDefinition> PoolDefinitions;
    int32 CouncilSeed = 0;

    FNSOnCouncilPublicStateChanged PublicStateChanged;
    FNSOnCouncilRewardPicked RewardPicked;
};
