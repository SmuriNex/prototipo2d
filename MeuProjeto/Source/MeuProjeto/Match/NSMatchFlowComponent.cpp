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

void UNSMatchFlowComponent::ResetMatch()
{
    CancelPhase();
    ConsumedMilestones.Reset();
    TransitionHistory.Reset();
    ActivePhase = ENSMatchPhase::DeckSelection;
    LastAdvancedCompletedRound = INDEX_NONE;
    bRoundAdvanceConsumed = false;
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
    if (WarCouncilRounds.Num() != 2 || WarCouncilRounds[0] == WarCouncilRounds[1])
    {
        WarCouncilRounds = {4, 20};
    }
    FractureWarningRound = FMath::Max(1, Balance.FractureWarningRound);
    FractureActivationRound = FMath::Max(FractureWarningRound + 1,
        Balance.FractureActivationRound);
    // O enum de fase permanece apenas para compatibilidade de artefatos
    // antigos. Nenhuma partida agenda Mercado.
    WarMarketRounds.Reset();
}

bool UNSMatchFlowComponent::CanTransition(const ENSMatchPhase From,
    const ENSMatchPhase To) const
{
    if (From == To)
    {
        return From == ENSMatchPhase::WarCouncil;
    }
    switch (From)
    {
    case ENSMatchPhase::DeckSelection:
        return To == ENSMatchPhase::MatchSetup;
    case ENSMatchPhase::MatchSetup:
        return To == ENSMatchPhase::Doctrine;
    case ENSMatchPhase::Doctrine:
        return To == ENSMatchPhase::Preparation;
    case ENSMatchPhase::Preparation:
        return To == ENSMatchPhase::PreCombat;
    case ENSMatchPhase::PreCombat:
        return To == ENSMatchPhase::Combat;
    case ENSMatchPhase::Combat:
        return To == ENSMatchPhase::Resolution;
    case ENSMatchPhase::Resolution:
        return To == ENSMatchPhase::BaseRankingResolution;
    case ENSMatchPhase::BaseRankingResolution:
        return To == ENSMatchPhase::PostRound;
    case ENSMatchPhase::PostRound:
        return To == ENSMatchPhase::Preparation || To == ENSMatchPhase::WarCouncil ||
            To == ENSMatchPhase::MatchEnded;
    case ENSMatchPhase::WarCouncil:
        return To == ENSMatchPhase::Preparation || To == ENSMatchPhase::MatchEnded;
    case ENSMatchPhase::MatchEnded:
        return To == ENSMatchPhase::MatchSetup || To == ENSMatchPhase::DeckSelection;
    default:
        return false;
    }
}

bool UNSMatchFlowComponent::TransitionTo(ANSMatchGameState* State,
    const ENSMatchPhase NewPhase, const float DurationSeconds, const TCHAR* Reason)
{
    if (!State || !CanTransition(State->GetMatchPhase(), NewPhase) ||
        (NewPhase == ENSMatchPhase::MatchEnded && State->CountAlivePlayers() != 1))
    {
        UE_LOG(LogTemp, Error,
            TEXT("MATCH_TRANSITION_REJECTED: From=%d To=%d Round=%d Reason=%s"),
            State ? static_cast<int32>(State->GetMatchPhase()) : INDEX_NONE,
            static_cast<int32>(NewPhase), State ? State->GetRoundNumber() : INDEX_NONE,
            Reason ? Reason : TEXT("unspecified"));
        return false;
    }
    ActivePhase = NewPhase;
    if (NewPhase == ENSMatchPhase::PostRound)
    {
        bRoundAdvanceConsumed = false;
    }
    State->SetPhase(NewPhase, DurationSeconds);
    TransitionHistory.Add(NewPhase);
    UE_LOG(LogTemp, Display,
        TEXT("MATCH_TRANSITION_ACCEPTED: Phase=%d Round=%d Reason=%s"),
        static_cast<int32>(NewPhase), State->GetRoundNumber(),
        Reason ? Reason : TEXT("unspecified"));
    return true;
}

bool UNSMatchFlowComponent::TryAdvanceToNextRound(ANSMatchGameState* State)
{
    if (!State || State->CountAlivePlayers() <= 1 ||
        (State->GetMatchPhase() != ENSMatchPhase::PostRound &&
        State->GetMatchPhase() != ENSMatchPhase::WarCouncil))
    {
        return false;
    }
    const int32 CompletedRound = State->GetRoundNumber();
    if (bRoundAdvanceConsumed)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("ROUND_INCREMENT_DUPLICATE_BLOCKED: CompletedRound=%d"), CompletedRound);
        return false;
    }
    bRoundAdvanceConsumed = true;
    LastAdvancedCompletedRound = CompletedRound;
    State->SetRoundNumber(CompletedRound + 1);
    UE_LOG(LogTemp, Display, TEXT("ROUND_INCREMENTED_ONCE: From=%d To=%d"),
        CompletedRound, State->GetRoundNumber());
    return true;
}

ENSRoundMilestone UNSMatchFlowComponent::PeekMilestoneAfterRound(
    const int32 CompletedRound) const
{
    if (WarCouncilRounds.IsValidIndex(0) && CompletedRound == WarCouncilRounds[0])
        return ENSRoundMilestone::CouncilI;
    if (CompletedRound == FractureWarningRound)
        return ENSRoundMilestone::FractureWarning;
    if (CompletedRound == FractureActivationRound)
        return ENSRoundMilestone::FractureActivation;
    if (WarCouncilRounds.IsValidIndex(1) && CompletedRound == WarCouncilRounds[1])
        return ENSRoundMilestone::CouncilII;
    return ENSRoundMilestone::None;
}

ENSRoundMilestone UNSMatchFlowComponent::ConsumeMilestoneAfterRound(
    const int32 CompletedRound)
{
    const ENSRoundMilestone Milestone = PeekMilestoneAfterRound(CompletedRound);
    if (Milestone == ENSRoundMilestone::None || ConsumedMilestones.Contains(Milestone))
    {
        return ENSRoundMilestone::None;
    }
    ConsumedMilestones.Add(Milestone);
    UE_LOG(LogTemp, Display,
        TEXT("ROUND_MILESTONE_CONSUMED_ONCE: Round=%d Milestone=%d"),
        CompletedRound, static_cast<int32>(Milestone));
    return Milestone;
}

bool UNSMatchFlowComponent::IsMilestoneConsumed(const ENSRoundMilestone Milestone) const
{
    return ConsumedMilestones.Contains(Milestone);
}

ENSStrategicEvent UNSMatchFlowComponent::GetEventAfterRound(const int32 CompletedRound) const
{
    const ENSRoundMilestone Milestone = PeekMilestoneAfterRound(CompletedRound);
    if (Milestone == ENSRoundMilestone::CouncilI ||
        Milestone == ENSRoundMilestone::CouncilII)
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
