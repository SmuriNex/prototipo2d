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
    DOREPLIFETIME(ANSMatchGameState, LastRoundMessage);
    DOREPLIFETIME(ANSMatchGameState, TotalRoundsResolved);
    DOREPLIFETIME(ANSMatchGameState, bAnyDamageApplied);
    DOREPLIFETIME(ANSMatchGameState, CompletedMatches);
    DOREPLIFETIME(ANSMatchGameState, MatchRestartCount);
}

void ANSMatchGameState::ResetMatchRoster()
{
    static const FColor PortraitColors[8] =
    {
        FColor(238, 193, 79), FColor(89, 170, 232), FColor(218, 92, 92), FColor(110, 204, 133),
        FColor(176, 112, 224), FColor(231, 139, 69), FColor(75, 198, 190), FColor(218, 108, 170)
    };

    MatchPlayers.Reset(8);
    for (int32 PlayerIndex = 0; PlayerIndex < 8; ++PlayerIndex)
    {
        FNSMatchPlayerData& Player = MatchPlayers.Emplace_GetRef();
        Player.PlayerIndex = PlayerIndex;
        Player.DisplayName = PlayerIndex == 0
            ? FText::FromString(TEXT("VOCÊ"))
            : FText::FromString(FString::Printf(TEXT("JOGADOR %d"), PlayerIndex + 1));
        Player.Health = 100;
        Player.bEliminated = false;
        Player.bLocalPlayer = PlayerIndex == 0;
        Player.PortraitColor = PortraitColors[PlayerIndex];
        Player.RankingPosition = PlayerIndex + 1;
    }

    MatchPhase = ENSMatchPhase::DeckSelection;
    MatchSeed = 0;
    CouncilPublicState = FNSCouncilPublicState();
    LastRoundMilestone = ENSRoundMilestone::None;
    RoundNumber = 1;
    PhaseEndServerTime = 0.0f;
    CurrentOpponentIndex = INDEX_NONE;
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
    TArray<int32> Order;
    Order.Reserve(MatchPlayers.Num());
    for (int32 Index = 0; Index < MatchPlayers.Num(); ++Index)
    {
        Order.Add(Index);
    }
    Order.StableSort([this](const int32 A, const int32 B)
    {
        const FNSMatchPlayerData& Left = MatchPlayers[A];
        const FNSMatchPlayerData& Right = MatchPlayers[B];
        if (Left.bEliminated != Right.bEliminated)
        {
            return !Left.bEliminated;
        }
        if (!Left.bEliminated && Left.Health != Right.Health)
        {
            return Left.Health > Right.Health;
        }
        if (Left.bEliminated && Left.EliminatedAtRound != Right.EliminatedAtRound)
        {
            return Left.EliminatedAtRound > Right.EliminatedAtRound;
        }
        return Left.PlayerIndex < Right.PlayerIndex;
    });
    for (int32 Position = 0; Position < Order.Num(); ++Position)
    {
        MatchPlayers[Order[Position]].RankingPosition = Position + 1;
    }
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
    CurrentOpponentIndex = OpponentIndex;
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
    Player.Health = FMath::Clamp(Player.Health - Damage, 0, 100);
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
    Player.Health = FMath::Clamp(Player.Health + Amount, 0, 100);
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

bool ANSMatchGameState::IsLoopStateValid() const
{
    if (MatchPlayers.Num() != 8 || TotalRoundsResolved < 2 || !bAnyDamageApplied)
    {
        return false;
    }

    for (int32 PlayerIndex = 0; PlayerIndex < MatchPlayers.Num(); ++PlayerIndex)
    {
        const FNSMatchPlayerData& Player = MatchPlayers[PlayerIndex];
        if (Player.PlayerIndex != PlayerIndex || Player.Health < 0 || Player.Health > 100)
        {
            return false;
        }
    }
    return true;
}

bool ANSMatchGameState::IsFullMatchLoopValid() const
{
    return IsLoopStateValid() && CompletedMatches >= 1 && MatchRestartCount >= 1 && MatchPlayers.Num() == 8;
}
