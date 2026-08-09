#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/NSMatchTypes.h"
#include "Cards/NSCardTypes.h"
#include "TimerManager.h"
#include "Strategy/NSWarSystemsTypes.h"
#include "NSMatchFlowComponent.generated.h"

class ANSMatchGameState;

UCLASS(ClassGroup=(Match), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSMatchFlowComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UNSMatchFlowComponent();
    void Configure(const FNSGameplayBalance& Balance);
    ENSStrategicEvent GetEventAfterRound(int32 CompletedRound) const;
    float GetDuration(ENSMatchPhase Phase) const;
    void BeginTimedPhase(ANSMatchGameState* State, ENSMatchPhase Phase,
        const FTimerDelegate& Completion);
    void PausePhase();
    void ResumePhase();
    void CancelPhase();
    bool IsPaused() const { return bPaused; }
    float GetPausedRemaining() const { return PausedRemaining; }
    const TArray<int32>& GetWarCouncilRounds() const { return WarCouncilRounds; }
    // Legado de compatibilidade: o Mercado de Guerra nao possui mais agenda
    // ativa. O array permanece somente para leitores antigos e e sempre vazio.
    const TArray<int32>& GetWarMarketRounds() const { return WarMarketRounds; }

private:
    FTimerHandle PhaseTimer;
    FTimerDelegate PendingCompletion;
    ENSMatchPhase ActivePhase = ENSMatchPhase::DeckSelection;
    TArray<int32> WarCouncilRounds;
    // Legado inativo; nao preencher a partir do catalogo ou de configuracoes.
    TArray<int32> WarMarketRounds;
    float PreparationDuration = 30.0f;
    float CombatDuration = 8.0f;
    float ResolutionDuration = 4.0f;
    float WarCouncilDuration = 40.0f;
    float MatchEndedDuration = 8.0f;
    float PausedRemaining = 0.0f;
    bool bPaused = false;
};
