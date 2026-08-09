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
class UNSCombatSummaryComponent;
class UNSWarCouncilComponent;
class ANSBoardUnit;
class ANSBoardField;

struct FNSRoundPairing
{
    int32 PlayerA = INDEX_NONE;
    int32 PlayerB = INDEX_NONE;
    bool bPlayerADefending = true;
};

// Estado persistente de cada adversario. A IA nao recebe um exercito pronto:
// ela mantem a propria mao, descarte, Ouro e Base e usa
// as mesmas regras de compra/posicionamento/evolucao do participante local.
struct FNSBotBoardState
{
    ENSDeckTheme Theme = ENSDeckTheme::LandsOfPharaoh;
    int32 Gold = 10;
    int32 BaseLevel = 1;
    int32 LastPreparedRound = 0;
    int32 CardsDrawnThisRound = 0;
    int32 IncomeGrantedThisRound = 0;
    // Livro-caixa da Preparacao: evita que o bot ganhe ou perca Ouro fora das
    // mesmas compras, fusoes, vendas e upgrades que o jogador usa.
    int32 GoldBeforeActionsThisRound = 10;
    int32 GoldSpentThisRound = 0;
    int32 GoldRefundedThisRound = 0;
    int32 WarriorsPlacedThisRound = 0;
    int32 FieldsPlacedThisRound = 0;
    int32 HandMergesThisRound = 0;
    int32 DeployedMergesThisRound = 0;
    int32 BaseUpgradeClicksThisRound = 0;
    int32 LastRecruitmentBaseLevel = 1;
    float LastCommonRarityWeight = 55.0f;
    float LastUncommonRarityWeight = 28.0f;
    float LastRareRarityWeight = 13.0f;
    float LastEpicRarityWeight = 4.0f;
    bool bBaseUpgradeArmed = false;
    bool bChampionTokenAvailable = true;
    FRandomStream DeckRandom;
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
    UNSCombatSummaryComponent* GetCombatSummary() const { return CombatSummary; }
    UNSWarCouncilComponent* GetWarCouncil() const { return WarCouncil; }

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
    const FNSBotBoardState* GetBotBoardState(int32 PlayerIndex) const
        { return BotBoards.Find(PlayerIndex); }
    // Executa uma bateria isolada do modelo de preparacao dos bots sem Actors
    // de combate; usada pelo comando -BotParityTest.
    bool RunBotParityRulesTest(FString& OutDetails);
    void RefreshLocalPersistentBoardState();
    bool IsCombatStillContested() const;
    static bool IsCombatContested(const UNSCombatCoordinatorComponent* Coordinator);
    bool SetLocalRecruitmentFocus(FName CardId, FString& OutMessage);
    // A interface do Conselho nunca recebe indices de actor: os efeitos
    // individuais sao vinculados ao InstanceId persistente do Guerreiro.
    TArray<FGuid> GetValidCouncilWarriorTargets(int32 PlayerIndex) const;
    bool ChooseWarCouncilDirective(FName DirectiveId, const FGuid& TargetInstanceId,
        FString& OutMessage);

    // Pontos de integracao das transacoes de carta. Eles mantem a Diretiva
    // no componente estrategico e o tabuleiro persistente como fonte de verdade.
    void ApplyCouncilEffectsToLocalUnit(ANSBoardUnit* Unit, bool bInvading = false);
    void ApplyCouncilEffectsToLocalField(ANSBoardField* Field);
    void ClearCouncilTargetForLocal(const FGuid& RemovedInstanceId);
    float GetLocalCouncilSellRefundRatio(float DefaultRatio) const;

private:
    void StartPreparationPhase();
    void StartCombatPhase();
    void ResolveRound();
    void EvaluateCombatEnd();
    void AdvanceAfterResolution();
    void StartWarCouncilPhase();
    void ResolveBotCouncilChoices();
    void ResolveWarCouncilTimeout();
    void CompleteWarCouncilPhase();
    bool ResolveCouncilChoiceForPlayer(int32 PlayerIndex, FName DirectiveId,
        const FGuid& TargetInstanceId, bool bAutomatic, FString& OutMessage);
    bool HasPendingCouncilChoices() const;
    void SynchronizeCouncilStateFromBoard(int32 PlayerIndex);
    void SynchronizeBoardStateFromCouncil(int32 PlayerIndex);
    void GrantCouncilPeriodicIncome();
    FName GetCouncilFactionId(ENSDeckTheme Theme) const;
    void ContinueAfterStrategicEvent();
    void StartMatchEndedPhase();
    void RestartMatch();
    void FailMatchLoopTest();
    void FinishWarCouncilFlowTest();
    void BuildRoundPairings();
    void InitializeBotBoards();
    void AdvanceBotBoardsForRound();
    float CalculateBotBoardPower(int32 PlayerIndex) const;
    void RebuildBotPersistentBoard(int32 PlayerIndex, FNSBotBoardState& Bot);
    void InitializeBotState(int32 PlayerIndex, FNSBotBoardState& Bot);
    void DrawBotToHand(FNSBotBoardState& Bot, int32 TargetHandSize = 5);
    const FNSCardDefinition* ChooseBotDrawDefinition(FNSBotBoardState& Bot,
        ENSCardType RequiredType = static_cast<ENSCardType>(255),
        ENSCardRarity PreferredRarity = static_cast<ENSCardRarity>(255));
    void ExecuteBotPreparation(int32 PlayerIndex, FNSBotBoardState& Bot, int32 Round,
        bool bGrantRoundIncome);
    bool TryBotUpgradeBase(FNSBotBoardState& Bot, int32 Round);
    bool TryBotMergeHand(FNSBotBoardState& Bot);
    bool TryBotMergeIntoDeployed(FNSBotBoardState& Bot);
    bool TryBotDeployCard(FNSBotBoardState& Bot, int32 HandIndex);
    bool TryBotDiscardHandCard(FNSBotBoardState& Bot, int32 HandIndex);
    bool TryBotSellDeployedCard(FNSBotBoardState& Bot, const FGuid& InstanceId,
        int32& OutRefund);
    bool FindBotPlacementCell(const FNSBotBoardState& Bot, const FNSCardDefinition& Card,
        int32& OutRow, int32& OutColumn) const;
    bool IsBotCellFree(const FNSBotBoardState& Bot, int32 Row, int32 Column,
        bool bField) const;
    bool IsBotOwnedWarrior(const FNSBotBoardState& Bot, FName CardId) const;
    float GetBotEffectiveDrawWeight(const FNSBotBoardState& Bot,
        const FNSCardDefinition& Card) const;
    void RecordBotRecruitmentResult(FNSBotBoardState& Bot,
        const FNSCardDefinition& Card, bool bWasOwnedBeforeDraw);
    bool ValidateBotState(const FNSBotBoardState& Bot, FString* OutFailure = nullptr) const;
    void StartBotParityTest();
    void FinishBotParityTest();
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
    FTimerHandle CouncilConfirmationTimer;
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
    bool bWarCouncilFlowTest = false;
    bool bBoardVisualTest = false;
    bool bDragPreviewTest = false;
    bool bFieldVisualTest = false;
    bool bCardDragTest = false;
    bool bUnitCombatTest = false;
    bool bBotParityTest = false;
    bool bDeckSelectionScreenTest = false;
    bool bDataLoadTest = false;
    FString StrategicUITestMode;
    bool bMatchStarted = false;
    bool bWarCouncilCompletionScheduled = false;
    bool bCombatSnapshotActive = false;
    bool bScoutingActive = false;
    int32 ScoutedPlayerIndex = INDEX_NONE;
    ENSDeckTheme PresentedFaction = ENSDeckTheme::LandsOfPharaoh;

    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSBoardStateComponent> BoardState;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSCombatCoordinatorComponent> CombatCoordinator;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSBaseProgressionComponent> BaseProgression;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSMatchFlowComponent> MatchFlow;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSBotStrategyDirector> BotStrategyDirector;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSCombatSummaryComponent> CombatSummary;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSWarCouncilComponent> WarCouncil;
    UPROPERTY(Transient) TObjectPtr<ANSBoardArenaActor> VisualArena;
};
