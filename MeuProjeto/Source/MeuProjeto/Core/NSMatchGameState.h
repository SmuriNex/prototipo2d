#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Core/NSMatchTypes.h"
#include "Cards/NSCardTypes.h"
#include "NSMatchGameState.generated.h"

UCLASS()
class MEUPROJETO_API ANSMatchGameState : public AGameStateBase
{
    GENERATED_BODY()

public:
    ANSMatchGameState();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void ResetMatchRoster();
    void SetRoundNumber(int32 NewRoundNumber);
    void SetPhase(ENSMatchPhase NewPhase, float DurationSeconds);
    void SetCurrentOpponent(int32 OpponentIndex, bool bPlayerDefending);
    void SetLastRoundMessage(const FString& Message);
    int32 ApplyDamage(int32 PlayerIndex, int32 Damage);
    void RegisterResolvedRound();
    void RegisterCompletedMatch();
    void RegisterMatchRestart();
    void SetSelectedDeck(ENSDeckTheme DeckTheme);

    const TArray<FNSMatchPlayerData>& GetMatchPlayers() const { return MatchPlayers; }
    ENSMatchPhase GetMatchPhase() const { return MatchPhase; }
    int32 GetRoundNumber() const { return RoundNumber; }
    int32 GetCurrentOpponentIndex() const { return CurrentOpponentIndex; }
    bool IsLocalPlayerDefending() const { return bLocalPlayerDefending; }
    const FString& GetLastRoundMessage() const { return LastRoundMessage; }
    float GetRemainingPhaseTime() const;
    int32 CountAlivePlayers() const;
    int32 GetTotalRoundsResolved() const { return TotalRoundsResolved; }
    bool HasDamageBeenApplied() const { return bAnyDamageApplied; }
    bool IsLoopStateValid() const;
    bool IsFullMatchLoopValid() const;
    ENSDeckTheme GetSelectedDeck() const { return SelectedDeck; }

private:
    UPROPERTY(Replicated)
    TArray<FNSMatchPlayerData> MatchPlayers;

    UPROPERTY(Replicated)
    ENSMatchPhase MatchPhase = ENSMatchPhase::DeckSelection;

    UPROPERTY(Replicated)
    ENSDeckTheme SelectedDeck = ENSDeckTheme::None;

    UPROPERTY(Replicated)
    int32 RoundNumber = 1;

    UPROPERTY(Replicated)
    float PhaseEndServerTime = 0.0f;

    UPROPERTY(Replicated)
    int32 CurrentOpponentIndex = INDEX_NONE;

    UPROPERTY(Replicated)
    bool bLocalPlayerDefending = true;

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
};
