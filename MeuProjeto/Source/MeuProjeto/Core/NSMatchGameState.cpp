#include "Core/NSMatchGameState.h"

#include "Net/UnrealNetwork.h"

ANSMatchGameState::ANSMatchGameState()
{
    bReplicates = true;
}

void ANSMatchGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ANSMatchGameState, MatchPlayers);
    DOREPLIFETIME(ANSMatchGameState, MatchPhase);
    DOREPLIFETIME(ANSMatchGameState, SelectedDeck);
    DOREPLIFETIME(ANSMatchGameState, MatchSeed);
    DOREPLIFETIME(ANSMatchGameState, CouncilPublicState);
    DOREPLIFETIME(ANSMatchGameState, LastRoundMilestone);
    DOREPLIFETIME(ANSMatchGameState, RoundNumber);
    DOREPLIFETIME(ANSMatchGameState, PhaseEndServerTime);
    DOREPLIFETIME(ANSMatchGameState, CurrentOpponentIndex);
    DOREPLIFETIME(ANSMatchGameState, bCurrentOpponentRevealed);
    DOREPLIFETIME(ANSMatchGameState, bCurrentOpponentGhost);
    DOREPLIFETIME(ANSMatchGameState, InitialBaseHealth);
    DOREPLIFETIME(ANSMatchGameState, EliminationHistory);
    DOREPLIFETIME(ANSMatchGameState, ChampionPlayerIndex);
    DOREPLIFETIME(ANSMatchGameState, LastRoundMessage);
    DOREPLIFETIME(ANSMatchGameState, TotalRoundsResolved);
    DOREPLIFETIME(ANSMatchGameState, bAnyDamageApplied);
    DOREPLIFETIME(ANSMatchGameState, CompletedMatches);
    DOREPLIFETIME(ANSMatchGameState, MatchRestartCount);
    DOREPLIFETIME(ANSMatchGameState, MatchStartedServerTime);
    DOREPLIFETIME(ANSMatchGameState, FinalMatchDurationSeconds);
}

void ANSMatchGameState::ResetMatchRoster(const int32 NewInitialBaseHealth)
{
    static const FColor PortraitColors[8] =
    {
        FColor(238, 193, 79), FColor(89, 170, 232), FColor(218, 92, 92), FColor(110, 204, 133),
        FColor(176, 112, 224), FColor(231, 139, 69), FColor(75, 198, 190), FColor(218, 108, 170)
    };

    InitialBaseHealth = FMath::Max(1, NewInitialBaseHealth);
    MatchPlayers.Reset(8);
    for (int32 PlayerIndex = 0; PlayerIndex < 8; ++PlayerIndex)
    {
        FNSMatchPlayerData& Player = MatchPlayers.Emplace_GetRef();
        Player.PlayerIndex = PlayerIndex;
        Player.DisplayName = PlayerIndex == 0
            ? FText::FromString(TEXT("VOCÊ"))
            : FText::FromString(FString::Printf(TEXT("JOGADOR %d"), PlayerIndex + 1));
        Player.Health = InitialBaseHealth;
        Player.bEliminated = false;
        Player.bLocalPlayer = PlayerIndex == 0;
        Player.PortraitColor = PortraitColors[PlayerIndex];
        Player.RankingPosition = 1;
    }

    MatchPhase = ENSMatchPhase::DeckSelection;
    SelectedDeck = ENSDeckTheme::None;
    MatchSeed = 0;
    CouncilPublicState = FNSCouncilPublicState();
    LastRoundMilestone = ENSRoundMilestone::None;
    RoundNumber = 1;
    PhaseEndServerTime = 0.0f;
    CurrentOpponentIndex = INDEX_NONE;
    bCurrentOpponentRevealed = false;
    bCurrentOpponentGhost = false;
    EliminationHistory.Reset();
    ChampionPlayerIndex = INDEX_NONE;
    NextEliminationBatchId = 0;
    TotalRoundsResolved = 0;
    bAnyDamageApplied = false;
    CompletedMatches = 0;
    MatchRestartCount = 0;
    MatchStartedServerTime = 0.0f;
    FinalMatchDurationSeconds = 0.0f;
    LastRoundMessage = TEXT("A partida começou");
}

void ANSMatchGameState::SetSelectedDeck(const ENSDeckTheme DeckTheme)
{
    SelectedDeck = DeckTheme;
}

void ANSMatchGameState::SetMatchSeed(const int32 NewMatchSeed)
{
    MatchSeed = FMath::Max(1, NewMatchSeed);
}

void ANSMatchGameState::SetPlayerDoctrine(const int32 PlayerIndex,
    const FName DoctrineId, const FName CategoryId, const FString& DisplayName)
{
    if (!MatchPlayers.IsValidIndex(PlayerIndex)) return;
    FNSMatchPlayerData& Player = MatchPlayers[PlayerIndex];
    Player.DoctrineId = DoctrineId;
    Player.DoctrineCategoryId = CategoryId;
    Player.DoctrineDisplayName = DisplayName;
}

void ANSMatchGameState::SetPlayerFaction(const int32 PlayerIndex,
    const FName FactionId)
{
    if (MatchPlayers.IsValidIndex(PlayerIndex))
    {
        MatchPlayers[PlayerIndex].FactionId = FactionId;
    }
}

void ANSMatchGameState::RegisterBaseDamage(const int32 DealerPlayerIndex,
    const int32 ReceiverPlayerIndex, const int32 AppliedDamage)
{
    if (AppliedDamage <= 0 || !MatchPlayers.IsValidIndex(ReceiverPlayerIndex))
    {
        return;
    }
    MatchPlayers[ReceiverPlayerIndex].BaseDamageReceived += AppliedDamage;
    if (MatchPlayers.IsValidIndex(DealerPlayerIndex) &&
        DealerPlayerIndex != ReceiverPlayerIndex)
    {
        MatchPlayers[DealerPlayerIndex].BaseDamageDealt += AppliedDamage;
    }
}

void ANSMatchGameState::SetPlayerProgressStats(const int32 PlayerIndex,
    const int32 BaseLevel, const int32 HighestWarriorLevel)
{
    if (!MatchPlayers.IsValidIndex(PlayerIndex)) return;
    MatchPlayers[PlayerIndex].FinalBaseLevel = FMath::Max(1, BaseLevel);
    MatchPlayers[PlayerIndex].HighestWarriorLevel =
        FMath::Max(0, HighestWarriorLevel);
}

void ANSMatchGameState::StartMatchClock()
{
    MatchStartedServerTime = GetServerWorldTimeSeconds();
    FinalMatchDurationSeconds = 0.0f;
}

void ANSMatchGameState::FinalizeMatchClock()
{
    if (MatchStartedServerTime > 0.0f && FinalMatchDurationSeconds <= 0.0f)
    {
        FinalMatchDurationSeconds = FMath::Max(0.0f,
            GetServerWorldTimeSeconds() - MatchStartedServerTime);
    }
}

float ANSMatchGameState::GetMatchDurationSeconds() const
{
    if (FinalMatchDurationSeconds > 0.0f) return FinalMatchDurationSeconds;
    return MatchStartedServerTime > 0.0f
        ? FMath::Max(0.0f, GetServerWorldTimeSeconds() - MatchStartedServerTime)
        : 0.0f;
}

void ANSMatchGameState::SetPlayerCouncilReward(const int32 PlayerIndex,
    const FName RewardId)
{
    if (MatchPlayers.IsValidIndex(PlayerIndex))
    {
        MatchPlayers[PlayerIndex].LastCouncilRewardId = RewardId;
    }
}

void ANSMatchGameState::SetCouncilPublicState(const FNSCouncilPublicState& NewState)
{
    CouncilPublicState = NewState;
}

void ANSMatchGameState::SetLastRoundMilestone(const ENSRoundMilestone Milestone)
{
    LastRoundMilestone = Milestone;
}

const FNSMatchPlayerData* ANSMatchGameState::FindMatchPlayer(const int32 PlayerIndex) const
{
    return MatchPlayers.IsValidIndex(PlayerIndex) ? &MatchPlayers[PlayerIndex] : nullptr;
}

bool ANSMatchGameState::SetPlayerRoundEconomy(const int32 PlayerIndex,
    const ENSRoundResult Result, const int32 ConsecutiveLosses,
    const bool bProtectionActive, const int32 Income)
{
    if (!MatchPlayers.IsValidIndex(PlayerIndex) || Income < 0)
    {
        return false;
    }
    FNSMatchPlayerData& Player = MatchPlayers[PlayerIndex];
    Player.LastRoundResult = Result;
    Player.ConsecutiveLosses = FMath::Max(0, ConsecutiveLosses);
    Player.bLossProtectionActive = bProtectionActive;
    Player.LastRoundIncome = Income;
    Player.PendingRoundIncome += Income;
    if (Result == ENSRoundResult::Victory) ++Player.RoundVictories;
    else if (Result == ENSRoundResult::Defeat) ++Player.RoundDefeats;
    return true;
}

int32 ANSMatchGameState::ConsumePendingRoundIncome(const int32 PlayerIndex)
{
    if (!MatchPlayers.IsValidIndex(PlayerIndex))
    {
        return 0;
    }
    FNSMatchPlayerData& Player = MatchPlayers[PlayerIndex];
    const int32 Income = FMath::Max(0, Player.PendingRoundIncome);
    Player.PendingRoundIncome = 0;
    return Income;
}

void ANSMatchGameState::RefreshProvisionalRanking()
{
    // Compatibilidade para chamadores legados: qualquer participante já
    // eliminado, mas ainda sem ordem explícita, entra num único lote técnico.
    TArray<FNSEliminationRecord> MissingEliminations;
    for (const FNSMatchPlayerData& Player : MatchPlayers)
    {
        if (Player.bEliminated && Player.EliminationOrdinal == INDEX_NONE)
        {
            FNSEliminationRecord& Record = MissingEliminations.Emplace_GetRef();
            Record.VictimPlayerIndex = Player.PlayerIndex;
        }
    }
    if (!MissingEliminations.IsEmpty())
    {
        RegisterEliminationBatch(MissingEliminations);
        return;
    }

    TArray<int32> AliveOrder;
    for (int32 Index = 0; Index < MatchPlayers.Num(); ++Index)
    {
        FNSMatchPlayerData& Player = MatchPlayers[Index];
        if (Player.bEliminated)
        {
            Player.RankingPosition = Player.EliminationOrdinal == INDEX_NONE
                ? MatchPlayers.Num()
                : FMath::Clamp(MatchPlayers.Num() - Player.EliminationOrdinal,
                    2, MatchPlayers.Num());
        }
        else
        {
            AliveOrder.Add(Index);
        }
    }

    AliveOrder.StableSort([this](const int32 A, const int32 B)
    {
        const FNSMatchPlayerData& Left = MatchPlayers[A];
        const FNSMatchPlayerData& Right = MatchPlayers[B];
        return Left.Health != Right.Health
            ? Left.Health > Right.Health
            : Left.PlayerIndex < Right.PlayerIndex;
    });
    int32 PreviousHealth = INDEX_NONE;
    int32 PreviousRank = 1;
    for (int32 Position = 0; Position < AliveOrder.Num(); ++Position)
    {
        FNSMatchPlayerData& Player = MatchPlayers[AliveOrder[Position]];
        if (Position == 0 || Player.Health != PreviousHealth)
        {
            PreviousRank = Position + 1;
            PreviousHealth = Player.Health;
        }
        Player.RankingPosition = PreviousRank;
    }
}

int32 ANSMatchGameState::RegisterEliminationBatch(
    const TArray<FNSEliminationRecord>& Eliminations)
{
    TArray<FNSEliminationRecord> ValidEliminations;
    for (const FNSEliminationRecord& Candidate : Eliminations)
    {
        const FNSMatchPlayerData* Player = FindMatchPlayer(Candidate.VictimPlayerIndex);
        if (Player && Player->bEliminated && Player->EliminationOrdinal == INDEX_NONE &&
            !ValidEliminations.ContainsByPredicate(
                [&Candidate](const FNSEliminationRecord& Existing)
                { return Existing.VictimPlayerIndex == Candidate.VictimPlayerIndex; }))
        {
            ValidEliminations.Add(Candidate);
        }
    }
    ValidEliminations.Sort([](const FNSEliminationRecord& A,
        const FNSEliminationRecord& B)
    {
        return A.VictimPlayerIndex < B.VictimPlayerIndex;
    });
    if (ValidEliminations.IsEmpty())
    {
        return 0;
    }

    const int32 BatchId = NextEliminationBatchId++;
    const bool bProvisionalOrder = ValidEliminations.Num() > 1;
    for (FNSEliminationRecord& Record : ValidEliminations)
    {
        Record.RoundNumber = MatchPlayers[Record.VictimPlayerIndex].EliminatedAtRound;
        Record.EliminationOrdinal = EliminationHistory.Num();
        Record.EliminationBatchId = BatchId;
        Record.bProvisionalSimultaneousOrder = bProvisionalOrder;

        FNSMatchPlayerData& Player = MatchPlayers[Record.VictimPlayerIndex];
        Player.EliminatedAtRound = Record.RoundNumber;
        Player.EliminationOrdinal = Record.EliminationOrdinal;
        Player.EliminationBatchId = BatchId;
        Player.EliminatedByPlayerIndex = Record.EliminatorPlayerIndex;
        Player.bEliminatedByGhost = Record.bGhostCombat;
        EliminationHistory.Add(Record);
        UE_LOG(LogTemp, Display,
            TEXT("ELIMINATION_RECORDED: Round=%d Player=%d Eliminator=%d Kind=%s Ordinal=%d Batch=%d Policy=%s"),
            Record.RoundNumber, Record.VictimPlayerIndex, Record.EliminatorPlayerIndex,
            Record.bGhostCombat ? TEXT("GhostCombat") : TEXT("RealCombat"),
            Record.EliminationOrdinal, Record.EliminationBatchId,
            bProvisionalOrder ? TEXT("PROVISIONAL_DESIGN_PENDING") : TEXT("Chronological"));
    }

    RefreshProvisionalRanking();
    return ValidEliminations.Num();
}

bool ANSMatchGameState::FinalizeChampion()
{
    ChampionPlayerIndex = INDEX_NONE;
    if (CountAlivePlayers() != 1)
    {
        return false;
    }
    for (FNSMatchPlayerData& Player : MatchPlayers)
    {
        if (!Player.bEliminated)
        {
            Player.RankingPosition = 1;
            ChampionPlayerIndex = Player.PlayerIndex;
            return true;
        }
    }
    return false;
}

void ANSMatchGameState::SetRoundNumber(const int32 NewRoundNumber)
{
    RoundNumber = FMath::Max(1, NewRoundNumber);
}

void ANSMatchGameState::SetPhase(const ENSMatchPhase NewPhase, const float DurationSeconds)
{
    MatchPhase = NewPhase;
    PhaseEndServerTime = GetServerWorldTimeSeconds() + FMath::Max(0.0f, DurationSeconds);
}

void ANSMatchGameState::SetCurrentOpponent(const int32 OpponentIndex)
{
    if (OpponentIndex == INDEX_NONE)
    {
        HideCurrentOpponent();
        return;
    }
    RevealCurrentOpponent(OpponentIndex, false);
}

void ANSMatchGameState::HideCurrentOpponent()
{
    CurrentOpponentIndex = INDEX_NONE;
    bCurrentOpponentRevealed = false;
    bCurrentOpponentGhost = false;
}

bool ANSMatchGameState::RevealCurrentOpponent(const int32 OpponentIndex,
    const bool bGhost)
{
    if (bCurrentOpponentRevealed || OpponentIndex == 0 ||
        !IsPlayerAlive(0) || !MatchPlayers.IsValidIndex(OpponentIndex) ||
        MatchPlayers[OpponentIndex].bEliminated)
    {
        return false;
    }
    CurrentOpponentIndex = OpponentIndex;
    bCurrentOpponentGhost = bGhost;
    bCurrentOpponentRevealed = true;
    return true;
}

void ANSMatchGameState::SetLastRoundMessage(const FString& Message)
{
    LastRoundMessage = Message;
}

int32 ANSMatchGameState::ApplyDamage(const int32 PlayerIndex, const int32 Damage)
{
    if (!MatchPlayers.IsValidIndex(PlayerIndex) || Damage <= 0 || MatchPlayers[PlayerIndex].bEliminated)
    {
        return 0;
    }

    FNSMatchPlayerData& Player = MatchPlayers[PlayerIndex];
    const int32 PreviousHealth = Player.Health;
    Player.Health = FMath::Clamp(Player.Health - Damage, 0, InitialBaseHealth);
    Player.bEliminated = Player.Health == 0;
    if (Player.bEliminated && Player.EliminatedAtRound == INDEX_NONE)
    {
        Player.EliminatedAtRound = RoundNumber;
    }
    const int32 AppliedDamage = PreviousHealth - Player.Health;
    bAnyDamageApplied |= AppliedDamage > 0;
    return AppliedDamage;
}

int32 ANSMatchGameState::HealPlayer(const int32 PlayerIndex, const int32 Amount)
{
    if (!MatchPlayers.IsValidIndex(PlayerIndex) || Amount <= 0 ||
        MatchPlayers[PlayerIndex].bEliminated)
    {
        return 0;
    }
    FNSMatchPlayerData& Player = MatchPlayers[PlayerIndex];
    const int32 PreviousHealth = Player.Health;
    Player.Health += FMath::Min(Amount, InitialBaseHealth - Player.Health);
    return Player.Health - PreviousHealth;
}

void ANSMatchGameState::RegisterResolvedRound()
{
    ++TotalRoundsResolved;
}

void ANSMatchGameState::RegisterCompletedMatch()
{
    ++CompletedMatches;
}

void ANSMatchGameState::RegisterMatchRestart()
{
    ++MatchRestartCount;
}

float ANSMatchGameState::GetRemainingPhaseTime() const
{
    return FMath::Max(0.0f, PhaseEndServerTime - GetServerWorldTimeSeconds());
}

int32 ANSMatchGameState::CountAlivePlayers() const
{
    int32 AliveCount = 0;
    for (const FNSMatchPlayerData& Player : MatchPlayers)
    {
        AliveCount += Player.bEliminated ? 0 : 1;
    }
    return AliveCount;
}

bool ANSMatchGameState::IsPlayerAlive(const int32 PlayerIndex) const
{
    const FNSMatchPlayerData* Player = FindMatchPlayer(PlayerIndex);
    return Player && !Player->bEliminated;
}

bool ANSMatchGameState::IsLoopStateValid() const
{
    if (MatchPlayers.Num() != 8 || TotalRoundsResolved < 2 || !bAnyDamageApplied)
    {
        return false;
    }

    for (int32 PlayerIndex = 0; PlayerIndex < MatchPlayers.Num(); ++PlayerIndex)
    {
        const FNSMatchPlayerData& Player = MatchPlayers[PlayerIndex];
        if (Player.PlayerIndex != PlayerIndex || Player.Health < 0 ||
            Player.Health > InitialBaseHealth)
        {
            return false;
        }
    }
    return true;
}

bool ANSMatchGameState::IsFullMatchLoopValid() const
{
    return MatchPlayers.Num() == 8 && TotalRoundsResolved == 0 &&
        !bAnyDamageApplied && EliminationHistory.IsEmpty() &&
        ChampionPlayerIndex == INDEX_NONE && MatchRestartCount >= 1;
}
