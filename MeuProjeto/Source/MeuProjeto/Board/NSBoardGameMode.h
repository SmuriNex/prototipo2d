#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "GameFramework/GameModeBase.h"
#include "NSBoardGameMode.generated.h"

class ANSMatchGameState;

struct FNSRoundPairing
{
    int32 PlayerA = INDEX_NONE;
    int32 PlayerB = INDEX_NONE;
    bool bPlayerADefending = true;
};

UCLASS()
class MEUPROJETO_API ANSBoardGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ANSBoardGameMode();
    virtual void BeginPlay() override;

    UFUNCTION(BlueprintPure, Category = "Base")
    int32 GetBaseLevel() const { return CurrentBaseLevel; }

    bool StartMatchWithSelectedDeck(ENSDeckTheme DeckTheme);

private:
    void StartPreparationPhase();
    void StartCombatPhase();
    void ResolveRound();
    void AdvanceAfterResolution();
    void StartMatchEndedPhase();
    void RestartMatch();
    void FailMatchLoopTest();
    void BuildRoundPairings();
    void ResetBoardUnitsForMatch();
    void PrepareBoardUnits();
    void SpawnEnemySquad();
    void BeginUnitCombat();
    int32 CountAliveUnits(bool bPlayerTeam) const;
    float SumAliveUnitHealth(bool bPlayerTeam) const;
    bool ValidateUnitCombatActivity() const;
    bool ValidateBoardLayoutAndSoldierSquad() const;
    int32 CalculateRoundDamage(int32 SurvivingUnitDifference, bool bLoserDefending) const;
    ANSMatchGameState* GetNSMatchGameState() const;

    void CaptureBoardTest();
    void CaptureCombatTest();
    void CaptureDeckSelectionTest();
    void FinishDeckSelectionTest();
    void FinishBoardTest();

    FTimerHandle PhaseTimer;
    TArray<FNSRoundPairing> CurrentPairings;
    FRandomStream MatchRandom;

    float PreparationDuration = 30.0f;
    float CombatDuration = 8.0f;
    float ResolutionDuration = 4.0f;
    float MatchEndedDuration = 8.0f;
    bool bMatchLoopTest = false;
    bool bBoardVisualTest = false;
    bool bCardDragTest = false;
    bool bUnitCombatTest = false;
    bool bDeckSelectionScreenTest = false;
    bool bMatchStarted = false;
    int32 CurrentBaseLevel = 1;
};
