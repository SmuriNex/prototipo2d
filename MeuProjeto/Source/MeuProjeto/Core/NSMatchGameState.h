#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Core/NSMatchTypes.h"
#include "Cards/NSCardTypes.h"
#include "Strategy/NSStrategicGameplayTypes.h"
#include "NSMatchGameState.generated.h"

UCLASS()
class MEUPROJETO_API ANSMatchGameState : public AGameStateBase
{
    GENERATED_BODY()

public:
    ANSMatchGameState();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void ResetMatchRoster(int32 NewInitialBaseHealth = 100);
    void SetRoundNumber(int32 NewRoundNumber);
    void SetPhase(ENSMatchPhase NewPhase, float DurationSeconds);
    // O confronto não possui mais estado estratégico de atacante/defensor.
    // Cada cliente recebe apenas o próximo oponente público.
    void SetCurrentOpponent(int32 OpponentIndex);
    void HideCurrentOpponent();
    bool RevealCurrentOpponent(int32 OpponentIndex, bool bGhost);
    void SetLastRoundMessage(const FString& Message);
    int32 ApplyDamage(int32 PlayerIndex, int32 Damage);
    int32 HealPlayer(int32 PlayerIndex, int32 Amount);
    void RegisterResolvedRound();
    void RegisterCompletedMatch();
    void RegisterMatchRestart();
    void SetSelectedDeck(ENSDeckTheme DeckTheme);
    void SetMatchSeed(int32 NewMatchSeed);
    void SetPlayerDoctrine(int32 PlayerIndex, FName DoctrineId, FName CategoryId,
        const FString& DisplayName);
    void SetPlayerFaction(int32 PlayerIndex, FName FactionId);
    void RegisterBaseDamage(int32 DealerPlayerIndex, int32 ReceiverPlayerIndex,
        int32 AppliedDamage);
    void SetPlayerProgressStats(int32 PlayerIndex, int32 BaseLevel,
        int32 HighestWarriorLevel);
    void StartMatchClock();
    void FinalizeMatchClock();
    void SetPlayerCouncilReward(int32 PlayerIndex, FName RewardId);
    void SetCouncilPublicState(const FNSCouncilPublicState& NewState);
    void SetLastRoundMilestone(ENSRoundMilestone Milestone);
    bool SetPlayerRoundEconomy(int32 PlayerIndex, ENSRoundResult Result,
        int32 ConsecutiveLosses, bool bProtectionActive, int32 Income);
    int32 ConsumePendingRoundIncome(int32 PlayerIndex);
    int32 RegisterEliminationBatch(const TArray<FNSEliminationRecord>& Eliminations);
    void RefreshProvisionalRanking();
    bool FinalizeChampion();

    const TArray<FNSMatchPlayerData>& GetMatchPlayers() const { return MatchPlayers; }
    ENSMatchPhase GetMatchPhase() const { return MatchPhase; }
    int32 GetRoundNumber() const { return RoundNumber; }
    int32 GetCurrentOpponentIndex() const { return CurrentOpponentIndex; }
    bool IsCurrentOpponentRevealed() const { return bCurrentOpponentRevealed; }
    bool IsCurrentOpponentGhost() const
        { return bCurrentOpponentRevealed && bCurrentOpponentGhost; }
    // Compatibilidade temporária para telas legadas fora do fluxo principal.
    // Não há papel de defesa no estado da partida.
    bool IsLocalPlayerDefending() const { return false; }
    const FString& GetLastRoundMessage() const { return LastRoundMessage; }
    float GetRemainingPhaseTime() const;
    int32 CountAlivePlayers() const;
    int32 GetTotalRoundsResolved() const { return TotalRoundsResolved; }
    bool HasDamageBeenApplied() const { return bAnyDamageApplied; }
    bool IsLoopStateValid() const;
    bool IsFullMatchLoopValid() const;
    ENSDeckTheme GetSelectedDeck() const { return SelectedDeck; }
    int32 GetMatchSeed() const { return MatchSeed; }
    const FNSCouncilPublicState& GetCouncilPublicState() const { return CouncilPublicState; }
    ENSRoundMilestone GetLastRoundMilestone() const { return LastRoundMilestone; }
    const FNSMatchPlayerData* FindMatchPlayer(int32 PlayerIndex) const;
    bool IsPlayerAlive(int32 PlayerIndex) const;
    int32 GetInitialBaseHealth() const { return InitialBaseHealth; }
    int32 GetChampionPlayerIndex() const { return ChampionPlayerIndex; }
    float GetMatchDurationSeconds() const;
    const TArray<FNSEliminationRecord>& GetEliminationHistory() const
        { return EliminationHistory; }

private:
    UPROPERTY(Replicated)
    TArray<FNSMatchPlayerData> MatchPlayers;

    UPROPERTY(Replicated)
    ENSMatchPhase MatchPhase = ENSMatchPhase::DeckSelection;

    UPROPERTY(Replicated)
    ENSDeckTheme SelectedDeck = ENSDeckTheme::None;

    UPROPERTY(Replicated)
    int32 MatchSeed = 0;

    UPROPERTY(Replicated)
    FNSCouncilPublicState CouncilPublicState;

    UPROPERTY(Replicated)
    ENSRoundMilestone LastRoundMilestone = ENSRoundMilestone::None;

    UPROPERTY(Replicated)
    int32 RoundNumber = 1;

    UPROPERTY(Replicated)
    float PhaseEndServerTime = 0.0f;

    UPROPERTY(Replicated)
    int32 CurrentOpponentIndex = INDEX_NONE;

    UPROPERTY(Replicated)
    bool bCurrentOpponentRevealed = false;

    UPROPERTY(Replicated)
    bool bCurrentOpponentGhost = false;

    UPROPERTY(Replicated)
    int32 InitialBaseHealth = 100;

    UPROPERTY(Replicated)
    TArray<FNSEliminationRecord> EliminationHistory;

    UPROPERTY(Replicated)
    int32 ChampionPlayerIndex = INDEX_NONE;

    UPROPERTY(Replicated)
    FString LastRoundMessage;

    UPROPERTY(Replicated)
    int32 TotalRoundsResolved = 0;

    UPROPERTY(Replicated)
    bool bAnyDamageApplied = false;

    UPROPERTY(Replicated)
    int32 CompletedMatches = 0;

    UPROPERTY(Replicated)
    int32 MatchRestartCount = 0;

    UPROPERTY(Replicated)
    float MatchStartedServerTime = 0.0f;

    UPROPERTY(Replicated)
    float FinalMatchDurationSeconds = 0.0f;

    int32 NextEliminationBatchId = 0;
};
