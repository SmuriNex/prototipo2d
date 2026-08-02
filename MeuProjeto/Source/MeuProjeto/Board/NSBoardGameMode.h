#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Board/NSPersistentBoardState.h"
#include "GameFramework/GameModeBase.h"
#include "NSBoardGameMode.generated.h"

class ANSMatchGameState;
class UNSBoardStateComponent;
class UNSCombatCoordinatorComponent;
class UNSBaseProgressionComponent;
class ANSBoardPlayerState;
class ANSBoardArenaActor;
class UNSMatchFlowComponent;
class UNSBotStrategyDirector;
class UNSWarCouncilComponent;
class UNSWarMarketComponent;
class UNSCombatSummaryComponent;

struct FNSRoundPairing
{
    int32 PlayerA = INDEX_NONE;
    int32 PlayerB = INDEX_NONE;
    bool bPlayerADefending = true;
};

// Estado persistente minimo de cada adversario. Assim os confrontos deixam de ser
// apenas sorteios e usam a base/exercito que cada bot comprou rodada a rodada.
struct FNSBotBoardState
{
    ENSDeckTheme Theme = ENSDeckTheme::LandsOfPharaoh;
    int32 Gold = 10;
    int32 BaseLevel = 1;
    int32 WarriorCount = 1;
    int32 FieldCount = 0;
    int32 LastPreparedRound = 0;
    int32 MarketWarriorUpgradeBonus = 0;
    FNSPersistentPlayerBoardState Board;
};

UCLASS()
class MEUPROJETO_API ANSBoardGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ANSBoardGameMode();
    virtual void BeginPlay() override;

    UFUNCTION(BlueprintPure, Category = "Base")
    int32 GetBaseLevel() const;

    UNSBoardStateComponent* GetBoardState() const { return BoardState; }
    UNSCombatCoordinatorComponent* GetCombatCoordinator() const { return CombatCoordinator; }
    UNSBaseProgressionComponent* GetBaseProgression() const { return BaseProgression; }
    UNSMatchFlowComponent* GetMatchFlow() const { return MatchFlow; }
    UNSBotStrategyDirector* GetBotStrategyDirector() const { return BotStrategyDirector; }
    UNSWarCouncilComponent* GetWarCouncil() const { return WarCouncil; }
    UNSWarMarketComponent* GetWarMarket() const { return WarMarket; }
    UNSCombatSummaryComponent* GetCombatSummary() const { return CombatSummary; }

    bool StartMatchWithSelectedDeck(ENSDeckTheme DeckTheme);
    bool TryUpgradeBase(ANSBoardPlayerState* PlayerState);
    ENSDeckTheme GetPresentedFaction() const { return PresentedFaction; }
    bool IsShowingLocalAttackBoard() const { return bCombatSnapshotActive; }
    bool IsScoutingBoard() const { return bScoutingActive; }
    int32 GetScoutedPlayerIndex() const { return ScoutedPlayerIndex; }
    int32 GetPresentedBaseLevel() const;
    bool EnterBoardScouting(int32 PlayerIndex);
    void ExitBoardScouting();
    bool BeginAttackBoardTransitionForVisualTest(int32 DefenderPlayerIndex);
    void EndAttackBoardTransitionForVisualTest();
    bool RunAttackBoardTransitionInvariantTest(int32 DefenderPlayerIndex);
    const TMap<int32, FNSPersistentPlayerBoardState>& GetPersistentBoards() const { return PersistentBoards; }
    void RefreshLocalPersistentBoardState();
    bool IsCombatStillContested() const;
    static bool IsCombatContested(const UNSCombatCoordinatorComponent* Coordinator);
    bool ChooseWarCouncilDirective(FName DirectiveId, const FGuid& TargetInstanceId,
        FString& OutMessage);
    bool SetLocalRecruitmentFocus(FName CardId, FString& OutMessage);
    bool ChooseWarMarketOffer(int32 OfferIndex, FString& OutMessage);

private:
    void StartPreparationPhase();
    void StartCombatPhase();
    void ResolveRound();
    void EvaluateCombatEnd();
    void AdvanceAfterResolution();
    void StartWarCouncilPhase();
    void CompleteWarCouncilPhase();
    void StartWarMarketPhase();
    void AdvanceWarMarketTurn();
    void CompleteWarMarketPhase();
    void ApplyWarMarketOffer(int32 PlayerIndex, const FNSWarMarketOffer& Offer);
    void ContinueAfterStrategicEvent();
    void StartMatchEndedPhase();
    void RestartMatch();
    void FailMatchLoopTest();
    void BuildRoundPairings();
    void InitializeBotBoards();
    void AdvanceBotBoardsForRound();
    float CalculateBotBoardPower(int32 PlayerIndex) const;
    void RebuildBotPersistentBoard(int32 PlayerIndex, FNSBotBoardState& Bot);
    FNSPersistentPlayerBoardState CaptureLiveLocalBoard() const;
    void DestroyAllLiveBoardActors();
    void InstantiateBoard(const FNSPersistentPlayerBoardState& Board,
        ENSBoardUnitTeam Team, bool bAsAttacker, bool bIncludeFields);
    void RestoreLocalBoardFromSnapshot();
    void ResetBoardUnitsForMatch();
    void PrepareBoardUnits();
    void SpawnEnemySquad();
    void BeginUnitCombat();
    bool RefreshPlayerBaseSoldiers();
    int32 CountAliveUnits(bool bPlayerTeam) const;
    float SumAliveUnitHealth(bool bPlayerTeam) const;
    bool ValidateUnitCombatActivity() const;
    bool ValidateBoardLayoutAndSoldierSquad() const;
    int32 CalculateRoundDamage(int32 SurvivingUnitDifference, bool bLoserDefending) const;
    ANSMatchGameState* GetNSMatchGameState() const;
    void SetupVisualArena();

    void CaptureBoardTest();
    void CaptureCombatTest();
    void CaptureDeckSelectionTest();
    void FinishDeckSelectionTest();
    void FinishBoardTest();
    void StartStrategicUITest();
    void CaptureStrategicUITest();
    void FinishStrategicUITest();

    FTimerHandle PhaseTimer;
    FTimerHandle WarMarketTurnTimer;
    TArray<FNSRoundPairing> CurrentPairings;
    TMap<int32, FNSBotBoardState> BotBoards;
    TMap<int32, FNSPersistentPlayerBoardState> PersistentBoards;
    FNSCombatBoardSnapshot ActiveCombatSnapshot;
    FRandomStream MatchRandom;

    float PreparationDuration = 30.0f;
    float CombatDuration = 8.0f;
    float ResolutionDuration = 4.0f;
    float MatchEndedDuration = 8.0f;
    float CombatElapsed = 0.0f;
    float CombatHardTimeout = 60.0f;
    bool bMatchLoopTest = false;
    bool bBoardVisualTest = false;
    bool bDragPreviewTest = false;
    bool bFieldVisualTest = false;
    bool bCardDragTest = false;
    bool bUnitCombatTest = false;
    bool bDeckSelectionScreenTest = false;
    bool bDataLoadTest = false;
    FString StrategicUITestMode;
    bool bMatchStarted = false;
    bool bCombatSnapshotActive = false;
    bool bScoutingActive = false;
    int32 ScoutedPlayerIndex = INDEX_NONE;
    ENSDeckTheme PresentedFaction = ENSDeckTheme::LandsOfPharaoh;

    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSBoardStateComponent> BoardState;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSCombatCoordinatorComponent> CombatCoordinator;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSBaseProgressionComponent> BaseProgression;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSMatchFlowComponent> MatchFlow;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSBotStrategyDirector> BotStrategyDirector;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSWarCouncilComponent> WarCouncil;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSWarMarketComponent> WarMarket;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSCombatSummaryComponent> CombatSummary;
    UPROPERTY(Transient) TObjectPtr<ANSBoardArenaActor> VisualArena;
};
