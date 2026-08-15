#include "Match/NSMatchFlowComponent.h"

#include "Core/NSMatchGameState.h"
#include "Engine/World.h"
#include "TimerManager.h"

UNSMatchFlowComponent::UNSMatchFlowComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    WarCouncilRounds.Reset();
    WarMarketRounds.Reset();
}

void UNSMatchFlowComponent::Configure(const FNSGameplayBalance& Balance)
{
    PreparationDuration = Balance.PreparationDuration;
    CombatDuration = Balance.CombatDuration;
    ResolutionDuration = Balance.ResolutionDuration;
    MatchEndedDuration = Balance.MatchEndedDuration;
    // Conselho 2.0 e um marco raro e compartilhado da partida: no maximo dois
    // encontros. O catalogo ainda decide quais rodadas usa, mas valores
    // antigos/duplicados nao podem reintroduzir uma sequencia infinita.
    WarCouncilDuration = FMath::Max(1.0f, Balance.WarCouncilDuration);
    WarCouncilRounds = Balance.WarCouncilRounds;
    WarCouncilRounds.RemoveAll([](const int32 Round) { return Round <= 0; });
    WarCouncilRounds.Sort();
    TArray<int32> UniqueCouncilRounds;
    for (const int32 Round : WarCouncilRounds)
    {
        if (!UniqueCouncilRounds.Contains(Round))
        {
            UniqueCouncilRounds.Add(Round);
        }
    }
    WarCouncilRounds = MoveTemp(UniqueCouncilRounds);
    if (WarCouncilRounds.Num() > 2)
    {
        WarCouncilRounds.SetNum(2);
    }
    // O enum de fase permanece apenas para compatibilidade de artefatos
    // antigos. Nenhuma partida agenda Mercado.
    WarMarketRounds.Reset();
}

ENSStrategicEvent UNSMatchFlowComponent::GetEventAfterRound(const int32 CompletedRound) const
{
    if (WarCouncilRounds.Contains(CompletedRound))
        return ENSStrategicEvent::WarCouncil;
    // Mercado de Guerra removido do fluxo ativo. A verificacao explicita evita
    // que um arquivo de dados legado consiga reintroduzir essa fase.
    return ENSStrategicEvent::None;
}

float UNSMatchFlowComponent::GetDuration(const ENSMatchPhase Phase) const
{
    switch (Phase)
    {
    case ENSMatchPhase::Preparation: return PreparationDuration;
    case ENSMatchPhase::Combat: return CombatDuration;
    case ENSMatchPhase::Resolution: return ResolutionDuration;
    case ENSMatchPhase::WarCouncil: return WarCouncilDuration;
    case ENSMatchPhase::WarMarket: return 0.0f;
    case ENSMatchPhase::MatchEnded: return MatchEndedDuration;
    default: return 0.0f;
    }
}

void UNSMatchFlowComponent::BeginTimedPhase(ANSMatchGameState* State,
    const ENSMatchPhase Phase, const FTimerDelegate& Completion)
{
    CancelPhase();
    ActivePhase = Phase;
    PendingCompletion = Completion;
    const float Duration = GetDuration(Phase);
    if (State) State->SetPhase(Phase, Duration);
    if (Duration > 0.0f && GetWorld())
        GetWorld()->GetTimerManager().SetTimer(PhaseTimer, Completion, Duration, false);
}

void UNSMatchFlowComponent::PausePhase()
{
    if (bPaused || !GetWorld() || !GetWorld()->GetTimerManager().IsTimerActive(PhaseTimer)) return;
    PausedRemaining = GetWorld()->GetTimerManager().GetTimerRemaining(PhaseTimer);
    GetWorld()->GetTimerManager().PauseTimer(PhaseTimer);
    bPaused = true;
}

void UNSMatchFlowComponent::ResumePhase()
{
    if (!bPaused || !GetWorld()) return;
    GetWorld()->GetTimerManager().UnPauseTimer(PhaseTimer);
    bPaused = false;
}

void UNSMatchFlowComponent::CancelPhase()
{
    if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(PhaseTimer);
    bPaused = false;
    PausedRemaining = 0.0f;
    PendingCompletion.Unbind();
}
