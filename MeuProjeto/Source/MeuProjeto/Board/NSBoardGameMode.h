#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Board/NSPersistentBoardState.h"
#include "Core/NSMatchTypes.h"
#include "GameFramework/GameModeBase.h"
#include "NSBoardGameMode.generated.h"

class ANSMatchGameState;
class UNSBoardStateComponent;
class UNSCombatCoordinatorComponent;
class UNSBaseProgressionComponent;
class ANSBoardPlayerState;
class ANSBoardArenaActor;
class UNSMatchFlowComponent;
class UNSMatchEconomyComponent;
class UNSBotStrategyDirector;
class UNSCombatSummaryComponent;
class UNSWarCouncilComponent;
class UNSWarCouncilV2Component;
class UNSDoctrineComponent;
class UNSMatchRandomComponent;
class UNSGameplayV2CoordinatorComponent;
class ANSBoardUnit;

struct FNSRoundPairing
{
    int32 PlayerA = INDEX_NONE;
    int32 PlayerB = INDEX_NONE;
};

struct FNSPendingRoundOutcome
{
    int32 PlayerA = INDEX_NONE;
    int32 PlayerB = INDEX_NONE;
    int32 WinnerIndex = INDEX_NONE;
    int32 LoserIndex = INDEX_NONE;
    int32 SurvivingUnitDifference = 0;
    int32 RequestedBaseDamage = 0;
    bool bDraw = false;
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
    int32 HandMergesThisRound = 0;
    int32 DeployedMergesThisRound = 0;
    int32 BaseUpgradeClicksThisRound = 0;
    int32 LastRecruitmentBaseLevel = 1;
    float LastCommonRarityWeight = 55.0f;
    float LastUncommonRarityWeight = 28.0f;
    float LastRareRarityWeight = 17.0f;
    float LastEpicRarityWeight = 0.0f;
    bool bBaseUpgradeArmed = false;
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
    UNSMatchEconomyComponent* GetMatchEconomy() const { return MatchEconomy; }
    UNSBotStrategyDirector* GetBotStrategyDirector() const { return BotStrategyDirector; }
    UNSCombatSummaryComponent* GetCombatSummary() const { return CombatSummary; }
    UNSWarCouncilComponent* GetWarCouncil() const { return WarCouncil; }
    UNSWarCouncilV2Component* GetWarCouncilV2() const { return WarCouncilV2; }
    UNSDoctrineComponent* GetDoctrineComponent() const { return Doctrine; }
    UNSMatchRandomComponent* GetMatchRandom() const { return MatchRandom; }
    UNSGameplayV2CoordinatorComponent* GetGameplayV2Coordinator() const
        { return GameplayV2Coordinator; }
    /** Authoritative real wallet value for the local player or a live bot. */
    UFUNCTION(BlueprintPure, Category = "Gameplay V2|Economy")
    int32 GetGameplayGold(int32 PlayerIndex) const;
    /**
     * Transfers up to Amount without overdrawing the source. There is no
     * gameplay Gold cap; numeric overflow is rejected transactionally.
     */
    UFUNCTION(BlueprintCallable, Category = "Gameplay V2|Economy")
    bool TryTransferGameplayGold(int32 FromPlayerIndex, int32 ToPlayerIndex,
        int32 Amount, FString& OutReason);
    ANSBoardArenaActor* GetVisualArena() const { return VisualArena; }
    bool IsUsingFullscreen25DPresentation() const;

    bool StartMatchWithSelectedDeck(ENSDeckTheme DeckTheme);
    bool TryUpgradeBase(ANSBoardPlayerState* PlayerState);
    ENSDeckTheme GetPresentedFaction() const { return PresentedFaction; }
    bool IsShowingOpponentBoardSnapshot() const { return bCombatSnapshotActive; }
    // Compatibilidade com chamadas de UI anteriores; o snapshot é apenas uma
    // visão temporária de oponente e não tem papel de ataque/defesa.
    bool IsShowingLocalAttackBoard() const { return IsShowingOpponentBoardSnapshot(); }
    bool IsScoutingBoard() const { return bScoutingActive; }
    int32 GetScoutedPlayerIndex() const { return ScoutedPlayerIndex; }
    int32 GetPresentedBaseLevel() const;
    bool EnterBoardScouting(int32 PlayerIndex);
    void ExitBoardScouting();
    bool BeginOpponentBoardTransitionForVisualTest(int32 OpponentPlayerIndex);
    void EndOpponentBoardTransitionForVisualTest();
    bool RunOpponentBoardTransitionInvariantTest(int32 OpponentPlayerIndex);
    // Gancho estritamente protegido pelo comando -FactionE2ETest. Ele permite
    // que a automação atravesse a mesma transição privada de combate que a
    // partida usa, sem encurtar temporizadores ou alterar regras normais.
    bool StartFactionE2ECombatForTest();
    bool ResolveFactionE2ERoundForTest();
    /** Holds the live E2E combat long enough to render a verified transient state. */
    bool HoldFactionE2ECombatForVisualCapture();
    // Adaptadores de compatibilidade para comandos de fixture já existentes.
    // O fluxo principal usa exclusivamente a nomenclatura neutra acima.
    bool BeginAttackBoardTransitionForVisualTest(int32 OpponentPlayerIndex)
    {
        return BeginOpponentBoardTransitionForVisualTest(OpponentPlayerIndex);
    }
    void EndAttackBoardTransitionForVisualTest()
    {
        EndOpponentBoardTransitionForVisualTest();
    }
    bool RunAttackBoardTransitionInvariantTest(int32 OpponentPlayerIndex)
    {
        return RunOpponentBoardTransitionInvariantTest(OpponentPlayerIndex);
    }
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
    // Escolhas estrategicas validam sempre a fase, as duas opcoes sorteadas e
    // a autoridade do GameMode. A UI nunca escolhe ids arbitrarios.
    bool ChooseLocalDoctrine(FName DoctrineId, FString& OutMessage);
    bool ChooseCouncilReward(int32 OptionIndex, FString& OutMessage);
    // A interface do Conselho nunca recebe indices de actor: os efeitos
    // individuais sao vinculados ao InstanceId persistente do Guerreiro.
    TArray<FGuid> GetValidCouncilWarriorTargets(int32 PlayerIndex) const;
    bool ChooseWarCouncilDirective(FName DirectiveId, const FGuid& TargetInstanceId,
        FString& OutMessage);
    /** Minimal Phase 6C UI facade; faction rules remain inside the coordinator. */
    bool TrySelectLocalFactionPowerTarget(ANSBoardUnit* SelectedUnit,
        FString& OutMessage);

    // Pontos de integracao das transacoes de carta. Eles mantem a Diretiva
    // no componente estrategico e o tabuleiro persistente como fonte de verdade.
    void ApplyCouncilEffectsToLocalUnit(ANSBoardUnit* Unit, bool bInvading = false);
    void ClearCouncilTargetForLocal(const FGuid& RemovedInstanceId);
    float GetLocalCouncilSellRefundRatio(float DefaultRatio) const;
    int32 GetLocalNextCardCostDiscount(int32 CardBaseCost) const;
    /** Consome o desconto estrategico da proxima carta do jogador local. */
    int32 ConsumeLocalNextCardCostDiscount(int32 CardBaseCost);

private:
    void StartDoctrinePhase();
    void ResolveDoctrineTimeout();
    void CompleteDoctrinePhase();
    bool ResolveDoctrineChoiceForPlayer(int32 PlayerIndex, FName DoctrineId,
        bool bAutomatic, FString& OutMessage);
    void ResolveBotDoctrineChoices();
    bool HasPendingDoctrineChoices() const;
    void ApplyStrategicEffect(int32 PlayerIndex, FName SourceId,
        const FNSStrategicEffectDefinition& Effect, bool bImmediateOnly);
    void ApplyPendingRoundEffects();
    void ConsumeCombatScopedEffects();
    void ApplyStrategicEffectsToCombatUnit(int32 PlayerIndex, ANSBoardUnit* Unit);
    bool DoesStrategicEffectApplyToUnit(const FNSStrategicEffectDefinition& Effect,
        int32 PlayerIndex, const ANSBoardUnit* Unit) const;
    void StartCouncilV2Picking();
    void ResolveCouncilV2Timeout();
    bool ResolveCouncilV2Choice(int32 PlayerIndex, int32 OptionIndex,
        bool bAutomatic, FString& OutMessage);
    void ResolveBotCouncilV2Choice();
    void CompleteCouncilV2Phase();
    void StartPreparationPhase();
    void StartPreCombatPhase();
    void StartCombatPhase();
    void ResolveRound();
    void ResolveBaseAndRankingPhase();
    void EnterPostRoundPhase();
    void ApplyPendingRoundIncome();
    bool TransitionMatchPhase(ENSMatchPhase NewPhase, float DurationSeconds,
        const TCHAR* Reason);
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
    bool IsBotCellFree(const FNSBotBoardState& Bot, int32 Row, int32 Column) const;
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
    // As formações persistentes são sempre gravadas no lado de origem do
    // participante. O espelhamento é apenas uma conversão espacial para
    // apresentar o oponente no outro lado da mesma arena; não representa um
    // papel de ataque/defesa e não concede regra ou bônus algum.
    void InstantiateBoard(const FNSPersistentPlayerBoardState& Board,
        ENSBoardUnitTeam Team, bool bMirrorFormationToOppositeSide);
    void RestoreLocalBoardFromSnapshot();
    void ResetBoardUnitsForMatch();
    void PrepareBoardUnits();
    void SynchronizeGameplayV2Units();
    void RegisterGameplayV2Players();
    void RestoreGameplayV2Selections();
    void HandleLocalGoldChanged(int32 NewGold);
    void CommitBotGold(FNSBotBoardState& Bot, int32 NewGold, const TCHAR* Reason);
    void SpawnEnemySquad();
    void BeginUnitCombat();
    bool RefreshPlayerBaseSoldiers();
    int32 CountAliveUnits(bool bPlayerTeam) const;
    float SumAliveUnitHealth(bool bPlayerTeam) const;
    bool ValidateUnitCombatActivity() const;
    bool ValidateBoardLayoutAndSoldierSquad() const;
    int32 CalculateRoundDamage(int32 SurvivingUnitDifference) const;
    ANSMatchGameState* GetNSMatchGameState() const;
    void SetupVisualArena();

    void CaptureBoardTest();
    void CaptureCombatTest();
    void CaptureDeckSelectionTest();
    void FinishDeckSelectionTest();
    void FinishMainMenuPlayTransitionTest();
    void FinishBoardTest();
    void StartStrategicUITest();
    void CaptureStrategicUITest();
    void FinishStrategicUITest();
    // Galeria transitória da Fase 3. Todo o fluxo fica protegido por
    // -Phase3VisualAudit e usa as mesmas unidades/dados do runtime.
    void StartPhase3VisualAudit();
    void PreparePhase3VisualAuditStep();
    void CapturePhase3VisualAuditStep();
    void VerifyPhase3VisualAuditCapture();
    void FinishPhase3VisualAudit(bool bSuccess, const FString& Reason);
    // Galeria espacial transitória da Fase 4. As dez cenas usam o runtime
    // real do tabuleiro e ficam completamente protegidas por -Phase4VisualAudit.
    void StartPhase4VisualAudit();
    void PreparePhase4VisualAuditStep();
    void CompletePhase4PostCombatPreparation();
    void CapturePhase4VisualAuditStep();
    void VerifyPhase4VisualAuditCapture();
    void FinishPhase4VisualAudit(bool bSuccess, const FString& Reason);
    // Galeria funcional da Fase 5. As onze cenas atravessam o coordenador de
    // combate real e usam exclusivamente a apresentacao PrototypePrimitive3D.
    void StartPhase5VisualAudit();
    void PreparePhase5VisualAuditStep();
    void TriggerPhase5VisualAuditMoment();
    void CapturePhase5VisualAuditStep();
    void VerifyPhase5VisualAuditCapture();
    bool ValidatePhase5VisualAuditStep(FString& OutReason) const;
    bool CompletePhase5SecondCombatLifecycle(FString& OutReason);
    void FinishPhase5VisualAudit(bool bSuccess, const FString& Reason);
    // Evidencias atuais da Fase 7A/7B. Cada processo monta um marco usando o
    // runtime real, captura a viewport com HUD e termina somente apos validar
    // que o arquivo foi gravado.
    void StartPhase7VisualAudit();
    void CapturePhase7VisualAudit();
    void VerifyPhase7VisualAuditCapture();
    void FinishPhase7VisualAudit(bool bSuccess, const FString& Reason);

    FTimerHandle PhaseTimer;
    FTimerHandle CouncilConfirmationTimer;
    TArray<FNSRoundPairing> CurrentPairings;
    TArray<FNSPendingRoundOutcome> PendingRoundOutcomes;
    TMap<int32, FNSBotBoardState> BotBoards;
    TMap<int32, FNSPersistentPlayerBoardState> PersistentBoards;
    FNSCombatBoardSnapshot ActiveCombatSnapshot;
    // Seed central de todas as decisoes da partida. Streams internos de bot
    // recebem sementes derivadas daqui em vez de valores magicos locais.
    int32 CompletedCouncils = 0;
    float DoctrineDuration = 20.0f;
    float CouncilAnalysisDuration = 5.0f;
    float CouncilPickDuration = 20.0f;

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
    bool bCardDragTest = false;
    bool bUnitCombatTest = false;
    bool bBotParityTest = false;
    bool bDeckSelectionScreenTest = false;
    bool bMainMenuPlayTransitionTest = false;
    bool bDataLoadTest = false;
    bool bPhase3VisualAudit = false;
    bool bPhase4VisualAudit = false;
    bool bPhase5VisualAudit = false;
    bool bPhase7VisualAudit = false;
    FString StrategicUITestMode;
    float StrategicUITestCaptureDelay = 1.2f;
    FString StrategicUITestCapturePath;
    int32 Phase3VisualAuditStep = 0;
    int32 Phase3VisualAuditSingleStep = INDEX_NONE;
    int32 Phase3VisualAuditVerifyAttempts = 0;
    float Phase3VisualAuditCaptureDelay = 0.9f;
    FString Phase3VisualAuditOutputDirectory;
    FString Phase3VisualAuditCapturePath;
    int32 Phase4VisualAuditStep = 0;
    int32 Phase4VisualAuditSingleStep = INDEX_NONE;
    int32 Phase4VisualAuditVerifyAttempts = 0;
    float Phase4VisualAuditCaptureDelay = 0.9f;
    FString Phase4VisualAuditOutputDirectory;
    FString Phase4VisualAuditCapturePath;
    int32 Phase5VisualAuditStep = 0;
    int32 Phase5VisualAuditSingleStep = INDEX_NONE;
    int32 Phase5VisualAuditVerifyAttempts = 0;
    int32 Phase5VisualAuditExpectedUnitCount = 0;
    int32 Phase5VisualAuditCombatGeneration = 0;
    int32 Phase5VisualAuditArenaPoolCapacity = 0;
    int32 Phase5VisualAuditEffectPoolCapacity = 0;
    bool bPhase5VisualAuditSecondCombatLifecycleComplete = false;
    float Phase5VisualAuditCaptureDelay = 1.2f;
    float Phase5VisualAuditSecondaryInitialHealth = 0.0f;
    FVector2D Phase5VisualAuditSecondaryInitialPosition = FVector2D::ZeroVector;
    FString Phase5VisualAuditOutputDirectory;
    FString Phase5VisualAuditCapturePath;
    TWeakObjectPtr<ANSBoardUnit> Phase5VisualAuditPrimaryUnit;
    TWeakObjectPtr<ANSBoardUnit> Phase5VisualAuditSecondaryUnit;
    FString Phase7VisualAuditStage;
    FString Phase7VisualAuditOutputDirectory;
    FString Phase7VisualAuditCapturePath;
    FString Phase7VisualAuditEvidence;
    int32 Phase7VisualAuditVerifyAttempts = 0;
    bool bMatchStarted = false;
    bool bWarCouncilCompletionScheduled = false;
    bool bPendingLocalWon = false;
    bool bPendingLocalDraw = false;
    int32 PendingLocalHealthDamage = 0;
    FString PendingLocalResult;
    bool bCombatSnapshotActive = false;
    bool bScoutingActive = false;
    int32 ScoutedPlayerIndex = INDEX_NONE;
    ENSDeckTheme PresentedFaction = ENSDeckTheme::LandsOfPharaoh;

    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSBoardStateComponent> BoardState;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSCombatCoordinatorComponent> CombatCoordinator;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSBaseProgressionComponent> BaseProgression;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSMatchFlowComponent> MatchFlow;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSMatchEconomyComponent> MatchEconomy;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSBotStrategyDirector> BotStrategyDirector;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSCombatSummaryComponent> CombatSummary;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSMatchRandomComponent> MatchRandom;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSDoctrineComponent> Doctrine;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSWarCouncilV2Component> WarCouncilV2;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSWarCouncilComponent> WarCouncil;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNSGameplayV2CoordinatorComponent>
        GameplayV2Coordinator;
    UPROPERTY(Transient) TObjectPtr<ANSBoardArenaActor> VisualArena;
};
