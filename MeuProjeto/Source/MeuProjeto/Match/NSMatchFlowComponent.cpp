#include "Match/NSMatchFlowComponent.h"

#include "Core/NSMatchGameState.h"
#include "TimerManager.h"

UNSMatchFlowComponent::UNSMatchFlowComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    WarCouncilRounds = { 3, 7, 11 };
    WarMarketRounds = { 5, 9, 13 };
}

void UNSMatchFlowComponent::Configure(const FNSGameplayBalance& Balance)
{
    PreparationDuration = Balance.PreparationDuration;
    CombatDuration = Balance.CombatDuration;
    ResolutionDuration = Balance.ResolutionDuration;
    MatchEndedDuration = Balance.MatchEndedDuration;
    WarCouncilDuration = Balance.WarCouncilDuration;
    WarMarketDuration = Balance.WarMarketDuration;
    if (!Balance.WarCouncilRounds.IsEmpty()) WarCouncilRounds = Balance.WarCouncilRounds;
    if (!Balance.WarMarketRounds.IsEmpty()) WarMarketRounds = Balance.WarMarketRounds;
    for (const int32 Round : WarCouncilRounds)
        ensureAlwaysMsgf(!WarMarketRounds.Contains(Round),
            TEXT("Conselho e Mercado nao podem compartilhar a rodada %d"), Round);
}

ENSStrategicEvent UNSMatchFlowComponent::GetEventAfterRound(const int32 CompletedRound) const
{
    if (WarCouncilRounds.Contains(CompletedRound)) return ENSStrategicEvent::WarCouncil;
    if (WarMarketRounds.Contains(CompletedRound)) return ENSStrategicEvent::WarMarket;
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
    case ENSMatchPhase::WarMarket: return WarMarketDuration;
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
