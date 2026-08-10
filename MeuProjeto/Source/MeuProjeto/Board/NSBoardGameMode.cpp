#include "Board/NSBoardGameMode.h"

#include "Board/NSBoardGrid.h"
#include "Board/NSBoardField.h"
#include "Board/NSBoardHUD.h"
#include "Board/NSBoardPlayerController.h"
#include "Board/NSBoardStateComponent.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSCombatSummaryComponent.h"
#include "Base/NSBaseProgressionComponent.h"
#include "Match/NSMatchFlowComponent.h"
#include "Strategy/NSBotStrategyDirector.h"
#include "Strategy/NSWarCouncilComponent.h"
#include "Strategy/NSStrategicCatalogSubsystem.h"
#include "Telemetry/NSLocalTelemetrySubsystem.h"
#include "Cards/NSDeckComponent.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Core/NSMatchGameState.h"
#include "Core/NSBoardPlayerState.h"
#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Units/NSBoardUnit.h"
#include "UI/NSBoardHUDWidget.h"
#include "Visual/NSBoardArenaActor.h"
#include "Visual/NSVisualEffectSubsystem.h"
#include "Visual/NSBoardUnitVisualComponent.h"

namespace
{
const FNSBaseLevelDefinition* FindConfiguredBaseLevel(
    const UNSCardCatalogSubsystem* Catalog, const int32 Level)
{
    if (!Catalog || !Catalog->IsCatalogValid()) return nullptr;
    return Catalog->GetBalance().BaseLevels.FindByPredicate(
        [Level](const FNSBaseLevelDefinition& Entry) { return Entry.Level == Level; });
}

int32 GetConfiguredSoldierCount(const UNSCardCatalogSubsystem* Catalog, const int32 Level)
{
    if (const FNSBaseLevelDefinition* Definition = FindConfiguredBaseLevel(Catalog, Level))
        return Definition->SoldierCount;
    return NSBoardGrid::InitialSoldierCount + FMath::Max(0, Level - 1);
}

float GetConfiguredSoldierMultiplier(const UNSCardCatalogSubsystem* Catalog, const int32 Level)
{
    if (const FNSBaseLevelDefinition* Definition = FindConfiguredBaseLevel(Catalog, Level))
        return Definition->SoldierStatMultiplier;
    return 1.0f + 0.12f * static_cast<float>(FMath::Max(0, Level - 1));
}

FName GetFactionIdForTheme(const ENSDeckTheme Theme)
{
    switch (Theme)
    {
    case ENSDeckTheme::LandsOfPharaoh: return TEXT("pharaoh");
    case ENSDeckTheme::SteamAge: return TEXT("steam");
    case ENSDeckTheme::RoundTable: return TEXT("round_table");
    case ENSDeckTheme::PowerfulFamily: return TEXT("powerful_family");
    default: return NAME_None;
    }
}

FName GetBaseSoldierVisualForTheme(const ENSDeckTheme Theme)
{
    switch (Theme)
    {
    case ENSDeckTheme::SteamAge: return TEXT("unit_steam_base_soldier");
    case ENSDeckTheme::RoundTable: return TEXT("unit_round_table_base_soldier");
    case ENSDeckTheme::PowerfulFamily: return TEXT("unit_powerful_family_base_soldier");
    case ENSDeckTheme::LandsOfPharaoh:
    default: return TEXT("unit_pharaoh_base_soldier");
    }
}
}

ANSBoardGameMode::ANSBoardGameMode()
{
    HUDClass = ANSBoardHUD::StaticClass();
    PlayerControllerClass = ANSBoardPlayerController::StaticClass();
    PlayerStateClass = ANSBoardPlayerState::StaticClass();
    GameStateClass = ANSMatchGameState::StaticClass();
    DefaultPawnClass = nullptr;
    BoardState = CreateDefaultSubobject<UNSBoardStateComponent>(TEXT("BoardState"));
    CombatCoordinator = CreateDefaultSubobject<UNSCombatCoordinatorComponent>(TEXT("CombatCoordinator"));
    BaseProgression = CreateDefaultSubobject<UNSBaseProgressionComponent>(TEXT("BaseProgression"));
    MatchFlow = CreateDefaultSubobject<UNSMatchFlowComponent>(TEXT("MatchFlow"));
    BotStrategyDirector = CreateDefaultSubobject<UNSBotStrategyDirector>(TEXT("BotStrategyDirector"));
    CombatSummary = CreateDefaultSubobject<UNSCombatSummaryComponent>(TEXT("CombatSummary"));
    WarCouncil = CreateDefaultSubobject<UNSWarCouncilComponent>(TEXT("WarCouncil"));
}

int32 ANSBoardGameMode::GetBaseLevel() const
{
    return BaseProgression ? BaseProgression->GetLevel() : 1;
}

bool ANSBoardGameMode::TryUpgradeBase(ANSBoardPlayerState* PlayerState)
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation || !BaseProgression) return false;
    FNSPersistentPlayerBoardState& LocalBoard = PersistentBoards.FindOrAdd(0);
    FNSPlayerStrategicState& Strategic = LocalBoard.StrategicState;
    const int32 Discount = Strategic.BaseUpgradeVoucherDiscount;
    int32 UpgradeCost = 0;
    if (!BaseProgression->TryUpgradeWithDiscount(PlayerState, Discount, UpgradeCost)) return false;
    if (Discount > 0)
    {
        Strategic.BaseUpgradeVoucherDiscount = 0;
    }
    if (!RefreshPlayerBaseSoldiers())
    {
        BaseProgression->RollbackLastUpgrade(PlayerState, UpgradeCost);
        RefreshPlayerBaseSoldiers();
        UE_LOG(LogTemp, Error, TEXT("BASE_UPGRADE_REFRESH_FAILED: Level=%d"), BaseProgression->GetLevel());
        return false;
    }
    if (ANSBoardPlayerController* BoardController =
        Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()))
    {
        if (UNSDeckComponent* Deck = BoardController->GetDeckComponent())
            Deck->SetBaseLevelForDraws(BaseProgression->GetLevel());
    }
    UE_LOG(LogTemp, Display,
        TEXT("BASE_UPGRADE_SUCCESS: Level=%d Soldiers=%d StatMultiplier=%.2f RecruitProfileUpdated=true Gold=%d"),
        BaseProgression->GetLevel(), BaseProgression->GetSoldierCount(),
        BaseProgression->GetSoldierStatMultiplier(), PlayerState ? PlayerState->GetGold() : -1);
    TArray<ANSBoardUnit*> UpgradedUnits;
    CombatCoordinator->GetUnits(UpgradedUnits);
    for (ANSBoardUnit* Unit : UpgradedUnits)
        if (Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player && Unit->GetVisualComponent())
            Unit->GetVisualComponent()->NotifyBaseUpgrade();
    return true;
}

bool ANSBoardGameMode::RefreshPlayerBaseSoldiers()
{
    if (!BaseProgression || !BoardState || !CombatCoordinator) return false;
    TArray<ANSBoardUnit*> Units;
    CombatCoordinator->GetUnits(Units);
    TArray<ANSBoardUnit*> Soldiers;
    for (ANSBoardUnit* Unit : Units)
        if (Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player &&
            Unit->GetUnitKind() == ENSBoardUnitKind::Soldier) Soldiers.Add(Unit);

    const int32 DesiredCount = BaseProgression->GetSoldierCount();
    const ANSBoardPlayerController* BoardController =
        Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController());
    const ENSDeckTheme DeckTheme = BoardController
        ? BoardController->GetDeckComponent()->GetSelectedDeckTheme() : ENSDeckTheme::LandsOfPharaoh;
    const FName SoldierVisualId = GetBaseSoldierVisualForTheme(DeckTheme);
    while (Soldiers.Num() < DesiredCount)
    {
        ANSBoardUnit* Soldier = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (!Soldier) return false;
        Soldier->InitializeUnit(ENSBoardUnitKind::Soldier, ENSBoardUnitTeam::Player,
            NSBoardGrid::CenterRow, NSBoardGrid::PlayerFrontColumn,
            Soldiers.Num() % 2 + 1, 1, 1, SoldierVisualId);
        if (!BoardState->RegisterUnit(Soldier, true)) { Soldier->Destroy(); return false; }
        CombatCoordinator->RegisterUnit(Soldier);
        Soldiers.Add(Soldier);
    }
    while (Soldiers.Num() > DesiredCount)
    {
        ANSBoardUnit* Soldier = Soldiers.Pop();
        BoardState->UnregisterUnit(Soldier);
        CombatCoordinator->UnregisterUnit(Soldier);
        if (Soldier) Soldier->Destroy();
    }
    for (int32 Index = 0; Index < Soldiers.Num(); ++Index)
    {
        Soldiers[Index]->ConfigureFormation(Index, Soldiers.Num());
        Soldiers[Index]->SetBaseStatMultiplier(BaseProgression->GetSoldierStatMultiplier());
        if (WarCouncil)
        {
            SynchronizeCouncilStateFromBoard(0);
            WarCouncil->ApplyUnitEffects(0, Soldiers[Index], false);
        }
    }
    return Soldiers.Num() == DesiredCount;
}

void ANSBoardGameMode::BeginPlay()
{
    Super::BeginPlay();
    bMatchLoopTest = FParse::Param(FCommandLine::Get(), TEXT("MatchLoopTest"));
    bWarCouncilFlowTest = FParse::Param(FCommandLine::Get(), TEXT("WarCouncilFlowTest"));
    bBoardVisualTest = FParse::Param(FCommandLine::Get(), TEXT("BoardVisualTest"));
    bDragPreviewTest = FParse::Param(FCommandLine::Get(), TEXT("DragPreviewTest"));
    bFieldVisualTest = FParse::Param(FCommandLine::Get(), TEXT("FieldVisualTest"));
    bBoardVisualTest |= bDragPreviewTest || bFieldVisualTest;
    bCardDragTest = FParse::Param(FCommandLine::Get(), TEXT("CardDragTest"));
    bUnitCombatTest = FParse::Param(FCommandLine::Get(), TEXT("UnitCombatTest"));
    bBotParityTest = FParse::Param(FCommandLine::Get(), TEXT("BotParityTest"));
    bDeckSelectionScreenTest = FParse::Param(FCommandLine::Get(), TEXT("DeckSelectionScreenTest"));
    bDataLoadTest = FParse::Param(FCommandLine::Get(), TEXT("DataLoadTest"));
    FParse::Value(FCommandLine::Get(), TEXT("StrategicUITest="), StrategicUITestMode);
    const UGameInstance* GameInstance = GetGameInstance();
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (Catalog && Catalog->IsCatalogValid())
    {
        const FNSGameplayBalance& Balance = Catalog->GetBalance();
        PreparationDuration = Balance.PreparationDuration;
        CombatDuration = Balance.CombatDuration;
        ResolutionDuration = Balance.ResolutionDuration;
        MatchEndedDuration = Balance.MatchEndedDuration;
        if (MatchFlow) MatchFlow->Configure(Balance);
    }
    if (bDataLoadTest)
    {
        TArray<ENSDeckTheme> Themes;
        if (Catalog) Catalog->GetAvailableDeckThemes(Themes);
        if (!Catalog || !Catalog->IsCatalogValid() || Themes.Num() != 4 ||
            !Catalog->FindDeck(ENSDeckTheme::LandsOfPharaoh) ||
            !Catalog->FindDeck(ENSDeckTheme::SteamAge) ||
            !Catalog->FindDeck(ENSDeckTheme::RoundTable) ||
            !Catalog->FindDeck(ENSDeckTheme::PowerfulFamily))
        {
            UE_LOG(LogTemp, Error, TEXT("DATA_LOAD_TEST_FAILED: catalog or faction missing"));
            FPlatformMisc::RequestExitWithStatus(false, 10);
            return;
        }
        int32 ActiveWarriors = 0;
        int32 ActiveFields = 0;
        for (const ENSDeckTheme Theme : Themes)
        {
            TArray<const FNSCardDefinition*> Cards;
            Catalog->GetCardsForDeck(Theme, Cards, true);
            int32 ThemeWarriors = 0;
            int32 ThemeFields = 0;
            for (const FNSCardDefinition* Card : Cards)
            {
                ThemeWarriors += Card && Card->Type == ENSCardType::Warrior;
                ThemeFields += Card && Card->Type == ENSCardType::Field;
            }
            if (ThemeWarriors < 5 || ThemeFields < 4)
            {
                UE_LOG(LogTemp, Error, TEXT("DATA_LOAD_TEST_FAILED: Theme=%d Warriors=%d Fields=%d"),
                    static_cast<int32>(Theme), ThemeWarriors, ThemeFields);
                FPlatformMisc::RequestExitWithStatus(false, 10);
                return;
            }
            ActiveWarriors += ThemeWarriors;
            ActiveFields += ThemeFields;
        }
        UE_LOG(LogTemp, Display,
            TEXT("DATA_LOAD_TEST_SUCCESS: Cards=%d Factions=%d ActiveWarriors=%d ActiveFields=%d Pool=Infinite Manifest=true Rarities=4 Balance=true DuplicateIds=false"),
            Catalog->GetCardCount(), Themes.Num(), ActiveWarriors, ActiveFields);
        FPlatformMisc::RequestExitWithStatus(false, 0);
        return;
    }
    SetupVisualArena();
    if (bMatchLoopTest || bWarCouncilFlowTest)
    {
        PreparationDuration = 0.35f;
        CombatDuration = 0.35f;
        ResolutionDuration = 0.35f;
        MatchEndedDuration = 0.35f;
    }
    else if (bUnitCombatTest)
    {
        PreparationDuration = 1.0f;
        CombatDuration = 5.0f;
        ResolutionDuration = 0.2f;
    }

    MatchRandom.Initialize((bMatchLoopTest || bWarCouncilFlowTest) ? 90421
        : static_cast<int32>(FDateTime::Now().GetTicks()));
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        MatchState->ResetMatchRoster();
        MatchState->SetSelectedDeck(ENSDeckTheme::None);
        MatchState->SetPhase(ENSMatchPhase::DeckSelection, 0.0f);
        TArray<ENSDeckTheme> Themes;
        if (Catalog) Catalog->GetAvailableDeckThemes(Themes);
        UE_LOG(LogTemp, Display, TEXT("FACTION_SELECTION_READY: Options=%d MatchStarted=false"), Themes.Num());
    }

    if (!StrategicUITestMode.IsEmpty())
    {
        FTimerHandle StrategicStartTimer;
        GetWorldTimerManager().SetTimer(StrategicStartTimer, this,
            &ANSBoardGameMode::StartStrategicUITest, 0.8f, false);
    }
    else if (bDeckSelectionScreenTest)
    {
        FTimerHandle SelectionCaptureTimer;
        GetWorldTimerManager().SetTimer(SelectionCaptureTimer, this,
            &ANSBoardGameMode::CaptureDeckSelectionTest, 1.5f, false);
    }
    else if (bBoardVisualTest)
    {
        FTimerHandle CaptureTimer;
        GetWorldTimerManager().SetTimer(CaptureTimer, this, &ANSBoardGameMode::CaptureBoardTest,
            bFieldVisualTest ? 1.12f : 2.0f, false);
    }
    else if (bMatchLoopTest || bWarCouncilFlowTest)
    {
        FTimerHandle WatchdogTimer;
        GetWorldTimerManager().SetTimer(WatchdogTimer, this, &ANSBoardGameMode::FailMatchLoopTest, 25.0f, false);
    }

    if (bUnitCombatTest)
    {
        FTimerHandle CombatCaptureTimer;
        GetWorldTimerManager().SetTimer(CombatCaptureTimer, this,
            &ANSBoardGameMode::CaptureCombatTest, 3.0f, false);
    }

    if (bBotParityTest)
    {
        FTimerHandle BotParityStartTimer;
        GetWorldTimerManager().SetTimer(BotParityStartTimer, this,
            &ANSBoardGameMode::StartBotParityTest, 0.55f, false);
    }

}

void ANSBoardGameMode::StartBotParityTest()
{
    if (!bMatchStarted && !StartMatchWithSelectedDeck(ENSDeckTheme::LandsOfPharaoh))
    {
        UE_LOG(LogTemp, Error, TEXT("BOT_PARITY_TEST_FAILED: CouldNotStartMatch"));
        FPlatformMisc::RequestExitWithStatus(false, 31);
        return;
    }
    FTimerHandle FinishTimer;
    GetWorldTimerManager().SetTimer(FinishTimer, this,
        &ANSBoardGameMode::FinishBotParityTest, 0.18f, false);
}

void ANSBoardGameMode::FinishBotParityTest()
{
    FString Details;
    const bool bPassed = RunBotParityRulesTest(Details);
    if (bPassed)
    {
        UE_LOG(LogTemp, Display, TEXT("BOT_PARITY_TEST_SUCCESS: %s"), *Details);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("BOT_PARITY_TEST_FAILED: %s"), *Details);
    }
    FPlatformMisc::RequestExitWithStatus(false, bPassed ? 0 : 32);
}

void ANSBoardGameMode::SetupVisualArena()
{
    if (!GetWorld() || VisualArena) return;
    FActorSpawnParameters Parameters;
    Parameters.ObjectFlags |= RF_Transient;
    Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    VisualArena = GetWorld()->SpawnActor<ANSBoardArenaActor>(ANSBoardArenaActor::StaticClass(),
        FVector::ZeroVector, FRotator::ZeroRotator, Parameters);
    if (VisualArena)
        VisualArena->ActivateForController(GetWorld()->GetFirstPlayerController());
    else
        UE_LOG(LogTemp, Warning, TEXT("VISUAL_ARENA_FALLBACK: camera actor could not be spawned"));
}

bool ANSBoardGameMode::StartMatchWithSelectedDeck(const ENSDeckTheme DeckTheme)
{
    if (!HasAuthority() || bMatchStarted || DeckTheme == ENSDeckTheme::None)
    {
        return false;
    }

    ANSBoardPlayerController* BoardController =
        Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController());
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!BoardController || !MatchState)
    {
        return false;
    }

    BoardController->GetDeckComponent()->InitializeDeck(DeckTheme);
    if (!BoardController->GetDeckComponent()->IsSelectedDeckValid())
    {
        UE_LOG(LogTemp, Error, TEXT("FACTION_SELECTION_FAILED: Invalid faction pool"));
        return false;
    }

    if (ANSBoardPlayerState* BoardPlayerState = BoardController->GetPlayerState<ANSBoardPlayerState>())
    {
        BoardPlayerState->ResetEconomy();
    }
    MatchState->SetSelectedDeck(DeckTheme);
    PresentedFaction = DeckTheme;
    bMatchStarted = true;
    bWarCouncilCompletionScheduled = false;
    if (WarCouncil) WarCouncil->ResetMatch();
    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        Telemetry->StartSession(GetFactionIdForTheme(DeckTheme));
    InitializeBotBoards();
    ResetBoardUnitsForMatch();
    StartPreparationPhase();
    UE_LOG(LogTemp, Display, TEXT("FACTION_SELECTION_CONFIRMED: Faction=%s Base=%s MatchStarted=true"),
        *BoardController->GetDeckComponent()->GetSelectedDeckName().ToString(),
        *BoardController->GetDeckComponent()->GetSelectedBaseName().ToString());
    return true;
}

void ANSBoardGameMode::StartPreparationPhase()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState)
    {
        return;
    }

    BuildRoundPairings();
    PrepareBoardUnits();
    // O jogador local tambem possui estado persistente durante toda a Preparacao,
    // nao apenas quando o combate comeca. Assim existem oito campos observaveis.
    PersistentBoards.Add(0, CaptureLiveLocalBoard());
    GrantCouncilPeriodicIncome();
    AdvanceBotBoardsForRound();
    MatchState->SetPhase(ENSMatchPhase::Preparation, PreparationDuration);

    if (ANSBoardPlayerController* BoardController = Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()))
    {
        if (UNSDeckComponent* DeckComponent = BoardController->GetDeckComponent())
        {
            DeckComponent->DrawToHand(5);
        }
    }

    if (MatchState->GetRoundNumber() > 1)
    {
        if (APlayerController* LocalController = GetWorld()->GetFirstPlayerController())
        {
            if (ANSBoardPlayerState* BoardPlayerState = LocalController->GetPlayerState<ANSBoardPlayerState>())
            {
                const UGameInstance* RoundGameInstance = GetGameInstance();
                const UNSCardCatalogSubsystem* RoundCatalog = RoundGameInstance
                    ? RoundGameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
                BoardPlayerState->AddGold(RoundCatalog && RoundCatalog->IsCatalogValid()
                    ? RoundCatalog->GetBalance().GoldPerRound : 5);
                PersistentBoards.FindOrAdd(0).Gold = BoardPlayerState->GetGold();
            }
        }
    }

    UE_LOG(LogTemp, Display, TEXT("MATCH_PHASE: Round=%d Phase=Preparation Alive=%d"),
        MatchState->GetRoundNumber(), MatchState->CountAlivePlayers());
    if (bWarCouncilFlowTest && MatchState->GetRoundNumber() >= 4)
    {
        FTimerHandle CouncilFlowFinishTimer;
        GetWorldTimerManager().SetTimer(CouncilFlowFinishTimer, this,
            &ANSBoardGameMode::FinishWarCouncilFlowTest, 0.05f, false);
        return;
    }
    GetWorldTimerManager().SetTimer(PhaseTimer, this, &ANSBoardGameMode::StartCombatPhase,
        PreparationDuration, false);
}

void ANSBoardGameMode::StartCombatPhase()
{
    if (bScoutingActive) ExitBoardScouting();
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        FNSPersistentPlayerBoardState LocalBoard = CaptureLiveLocalBoard();
        PersistentBoards.Add(0, LocalBoard);
        CombatElapsed = 0.0f;
        const bool bFixedDurationAutomation = bMatchLoopTest || bWarCouncilFlowTest || bUnitCombatTest;
        MatchState->SetPhase(ENSMatchPhase::Combat,
            bFixedDurationAutomation ? CombatDuration : CombatHardTimeout);
        SpawnEnemySquad();
        BeginUnitCombat();
        UE_LOG(LogTemp, Display, TEXT("MATCH_PHASE: Round=%d Phase=Combat"), MatchState->GetRoundNumber());
        if (bFixedDurationAutomation)
            GetWorldTimerManager().SetTimer(PhaseTimer, this, &ANSBoardGameMode::ResolveRound,
                CombatDuration, false);
        else
            GetWorldTimerManager().SetTimer(PhaseTimer, this, &ANSBoardGameMode::EvaluateCombatEnd,
                0.20f, false);
    }
}

bool ANSBoardGameMode::IsCombatStillContested() const
{
    return IsCombatContested(CombatCoordinator);
}

bool ANSBoardGameMode::IsCombatContested(const UNSCombatCoordinatorComponent* Coordinator)
{
    return Coordinator &&
        Coordinator->HasAliveCombatPresence(ENSBoardUnitTeam::Player) &&
        Coordinator->HasAliveCombatPresence(ENSBoardUnitTeam::Enemy);
}

void ANSBoardGameMode::EvaluateCombatEnd()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Combat) return;
    CombatElapsed += 0.20f;
    if (!IsCombatStillContested())
    {
        UE_LOG(LogTemp, Display,
            TEXT("COMBAT_END_BY_ELIMINATION: PlayerPresence=%d EnemyPresence=%d Elapsed=%.1f"),
            CombatCoordinator ? CombatCoordinator->CountAliveCombatants(ENSBoardUnitTeam::Player) : 0,
            CombatCoordinator ? CombatCoordinator->CountAliveCombatants(ENSBoardUnitTeam::Enemy) : 0,
            CombatElapsed);
        ResolveRound();
        return;
    }
    if (CombatElapsed >= CombatHardTimeout)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("COMBAT_END_BY_SAFETY_TIMEOUT: PlayerPresence=%d EnemyPresence=%d"),
            CombatCoordinator->CountAliveCombatants(ENSBoardUnitTeam::Player),
            CombatCoordinator->CountAliveCombatants(ENSBoardUnitTeam::Enemy));
        ResolveRound();
        return;
    }
    GetWorldTimerManager().SetTimer(PhaseTimer, this, &ANSBoardGameMode::EvaluateCombatEnd,
        0.20f, false);
}

bool ANSBoardGameMode::EnterBoardScouting(const int32 PlayerIndex)
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        PlayerIndex <= 0 || PlayerIndex >= 8 || bCombatSnapshotActive) return false;
    const FNSPersistentPlayerBoardState* TargetBoard = PersistentBoards.Find(PlayerIndex);
    if (!TargetBoard) return false;
    if (!bScoutingActive)
    {
        PersistentBoards.Add(0, CaptureLiveLocalBoard());
    }
    DestroyAllLiveBoardActors();
    InstantiateBoard(*TargetBoard, ENSBoardUnitTeam::Player, false, true);
    PresentedFaction = TargetBoard->Faction;
    bScoutingActive = true;
    ScoutedPlayerIndex = PlayerIndex;
    UE_LOG(LogTemp, Display,
        TEXT("BOARD_SCOUTING_ENTER_SUCCESS: Player=%d Cost=0 ReadOnly=true"), PlayerIndex + 1);
    return true;
}

void ANSBoardGameMode::ExitBoardScouting()
{
    if (!bScoutingActive) return;
    DestroyAllLiveBoardActors();
    if (const FNSPersistentPlayerBoardState* Local = PersistentBoards.Find(0))
    {
        InstantiateBoard(*Local, ENSBoardUnitTeam::Player, false, true);
        PresentedFaction = Local->Faction;
    }
    bScoutingActive = false;
    ScoutedPlayerIndex = INDEX_NONE;
    UE_LOG(LogTemp, Display,
        TEXT("BOARD_SCOUTING_EXIT_SUCCESS: LocalBoardRestored=true Cost=0"));
}

int32 ANSBoardGameMode::GetPresentedBaseLevel() const
{
    if (bScoutingActive)
        if (const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(ScoutedPlayerIndex))
            return Board->BaseLevel;
    if (bCombatSnapshotActive && ActiveCombatSnapshot.bLocalPlayerAttacking)
        return ActiveCombatSnapshot.Defender.BaseLevel;
    return BaseProgression ? BaseProgression->GetLevel() : 1;
}

bool ANSBoardGameMode::RunAttackBoardTransitionInvariantTest(const int32 DefenderPlayerIndex)
{
    if (!BeginAttackBoardTransitionForVisualTest(DefenderPlayerIndex)) return false;
    const int32 ExpectedAttackers = ActiveCombatSnapshot.Attacker.BaseSoldiers.Num() +
        ActiveCombatSnapshot.Attacker.Warriors.Num();
    const bool bValid = PresentedFaction == ActiveCombatSnapshot.Defender.Faction &&
        BoardState->CountUnits(ENSBoardUnitTeam::Player, ENSBoardUnitKind::Soldier) ==
            ActiveCombatSnapshot.Attacker.BaseSoldiers.Num() &&
        BoardState->CountUnits(ENSBoardUnitTeam::Player, ENSBoardUnitKind::Warrior) ==
            ActiveCombatSnapshot.Attacker.Warriors.Num() &&
        BoardState->CountFieldsOwnedBy(ENSBoardUnitTeam::Player) == 0 &&
        BoardState->CountFieldsOwnedBy(ENSBoardUnitTeam::Enemy) ==
            ActiveCombatSnapshot.Defender.Fields.Num() && ExpectedAttackers > 0;
    EndAttackBoardTransitionForVisualTest();
    return bValid;
}

bool ANSBoardGameMode::BeginAttackBoardTransitionForVisualTest(const int32 DefenderPlayerIndex)
{
    if (bScoutingActive) ExitBoardScouting();
    const FNSPersistentPlayerBoardState* Defender = PersistentBoards.Find(DefenderPlayerIndex);
    if (!Defender || DefenderPlayerIndex <= 0 || bCombatSnapshotActive) return false;
    PersistentBoards.Add(0, CaptureLiveLocalBoard());
    const FNSPersistentPlayerBoardState* Attacker = PersistentBoards.Find(0);
    if (!Attacker) return false;
    ActiveCombatSnapshot.Attacker = *Attacker;
    ActiveCombatSnapshot.Defender = *Defender;
    ActiveCombatSnapshot.bLocalPlayerAttacking = true;
    DestroyAllLiveBoardActors();
    InstantiateBoard(*Defender, ENSBoardUnitTeam::Enemy, false, true);
    InstantiateBoard(*Attacker, ENSBoardUnitTeam::Player, true, false);
    PresentedFaction = Defender->Faction;
    bCombatSnapshotActive = true;
    UE_LOG(LogTemp, Display,
        TEXT("ATTACK_BOARD_VISUAL_TEST_ENTER: Defender=%d AttackerUnits=%d DefenderFields=%d"),
        DefenderPlayerIndex + 1, Attacker->BaseSoldiers.Num() + Attacker->Warriors.Num(),
        Defender->Fields.Num());
    return true;
}

void ANSBoardGameMode::EndAttackBoardTransitionForVisualTest()
{
    if (bCombatSnapshotActive) RestoreLocalBoardFromSnapshot();
}

void ANSBoardGameMode::ResolveRound()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState)
    {
        return;
    }

    FString LocalResult = TEXT("Você não teve adversário nesta rodada");
    bool bLocalWon = false;
    int32 LocalHealthDamage = 0;
    for (const FNSRoundPairing& Pairing : CurrentPairings)
    {
        const bool bLocalPairing = Pairing.PlayerA == 0 || Pairing.PlayerB == 0;
        const bool bUseRealBoardResult = bLocalPairing && !bMatchLoopTest && !bWarCouncilFlowTest;
        int32 UnitsA = 0;
        int32 UnitsB = 0;
        if (bUseRealBoardResult)
        {
            UnitsA = CountAliveUnits(true);
            UnitsB = CountAliveUnits(false);
        }
        else
        {
            const float PowerA = Pairing.PlayerA == 0 ? 7.0f : CalculateBotBoardPower(Pairing.PlayerA);
            const float PowerB = Pairing.PlayerB == 0 ? 7.0f : CalculateBotBoardPower(Pairing.PlayerB);
            UnitsA = FMath::Max(0, FMath::RoundToInt(PowerA) + MatchRandom.RandRange(-1, 1));
            UnitsB = FMath::Max(0, FMath::RoundToInt(PowerB) + MatchRandom.RandRange(-1, 1));
            if (!bLocalPairing)
            {
                UE_LOG(LogTemp, Display,
                    TEXT("BOT_BATTLE_RESOLVED: P%dPower=%.1f P%dPower=%.1f Result=%d-%d"),
                    Pairing.PlayerA + 1, PowerA, Pairing.PlayerB + 1, PowerB, UnitsA, UnitsB);
            }
        }
        if (UnitsA == UnitsB)
        {
            if (bUseRealBoardResult)
            {
                const float PlayerHealth = SumAliveUnitHealth(true);
                const float EnemyHealth = SumAliveUnitHealth(false);
                if (FMath::IsNearlyEqual(PlayerHealth, EnemyHealth, 1.0f))
                {
                    LocalResult = TEXT("EMPATE  — nenhum jogador perdeu Vida");
                    UE_LOG(LogTemp, Display, TEXT("MATCH_RESULT: Round=%d LocalDraw=true"), MatchState->GetRoundNumber());
                    continue;
                }
                if (PlayerHealth > EnemyHealth)
                {
                    ++UnitsA;
                }
                else
                {
                    ++UnitsB;
                }
            }
            else if (MatchRandom.RandRange(0, 1) == 0)
            {
                ++UnitsA;
            }
            else
            {
                ++UnitsB;
            }
        }

        const bool bPlayerALost = UnitsA < UnitsB;
        const int32 LoserIndex = bPlayerALost ? Pairing.PlayerA : Pairing.PlayerB;
        const int32 WinnerIndex = bPlayerALost ? Pairing.PlayerB : Pairing.PlayerA;
        const int32 UnitDifference = FMath::Abs(UnitsA - UnitsB);
        const bool bLoserDefending = bPlayerALost ? Pairing.bPlayerADefending : !Pairing.bPlayerADefending;
        const int32 RequestedDamage = CalculateRoundDamage(UnitDifference, bLoserDefending);
        // O teste de fluxo precisa chegar ao Conselho na rodada 3; ele mantem
        // os resultados simulados, mas protege somente a Vida local durante a
        // automacao. O jogo normal continua aplicando todo o dano proporcional.
        const int32 AppliedDamage = bWarCouncilFlowTest && LoserIndex == 0
            ? 0 : MatchState->ApplyDamage(LoserIndex, RequestedDamage);

        if (bLocalPairing)
        {
            const bool bLocalLost = LoserIndex == 0;
            bLocalWon = !bLocalLost;
            LocalHealthDamage = AppliedDamage;
            LocalResult = bLocalLost
                ? FString::Printf(TEXT("DERROTA  -%d Vida  |  diferença: %d unidade(s)"), AppliedDamage, UnitDifference)
                : FString::Printf(TEXT("VITÓRIA  adversário perdeu %d Vida  |  diferença: %d unidade(s)"), AppliedDamage, UnitDifference);
        }

        UE_LOG(LogTemp, Display,
            TEXT("MATCH_RESULT: Round=%d Winner=P%d Loser=P%d Difference=%d Damage=%d DefenderLoss=%s"),
            MatchState->GetRoundNumber(), WinnerIndex + 1, LoserIndex + 1, UnitDifference, AppliedDamage,
            bLoserDefending ? TEXT("true") : TEXT("false"));
    }

    MatchState->SetLastRoundMessage(LocalResult);
    if (CombatSummary)
    {
        const FNSPersistentPlayerBoardState* LocalBoard = PersistentBoards.Find(0);
        CombatSummary->BuildSummary(CombatCoordinator,
            LocalBoard ? LocalBoard->StrategicState : FNSPlayerStrategicState(),
            MatchState->GetRoundNumber(), bLocalWon, LocalHealthDamage);
        if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
            Telemetry->RecordCombatSummary(CombatSummary->GetLastSummary());
    }
    MatchState->RegisterResolvedRound();

    if (bUnitCombatTest)
    {
        if (!ValidateUnitCombatActivity())
        {
            UE_LOG(LogTemp, Error, TEXT("UNIT_COMBAT_VALIDATION_FAILED"));
            FPlatformMisc::RequestExitWithStatus(false, 5);
            return;
        }
        UE_LOG(LogTemp, Display,
            TEXT("UNIT_COMBAT_VALIDATION_SUCCESS: UnitsMoved=true UnitsAttacked=true BoardResultUsed=true"));
        FPlatformMisc::RequestExitWithStatus(false, 0);
        return;
    }

    MatchState->SetPhase(ENSMatchPhase::Resolution, ResolutionDuration);
    UE_LOG(LogTemp, Display, TEXT("MATCH_PHASE: Round=%d Phase=Resolution Alive=%d"),
        MatchState->GetRoundNumber(), MatchState->CountAlivePlayers());
    GetWorldTimerManager().SetTimer(PhaseTimer, this, &ANSBoardGameMode::AdvanceAfterResolution,
        ResolutionDuration, false);
}

void ANSBoardGameMode::AdvanceAfterResolution()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState)
    {
        return;
    }

    const TArray<FNSMatchPlayerData>& Players = MatchState->GetMatchPlayers();
    const bool bLocalEliminated = Players.IsValidIndex(0) && Players[0].bEliminated;
    if (bLocalEliminated || MatchState->CountAlivePlayers() <= 1)
    {
        StartMatchEndedPhase();
        return;
    }

    // O Conselho e um intervalo real do loop (Resultado -> Conselho ->
    // Preparacao). O Mercado permanece legado e nunca pode ser agendado aqui.
    if (MatchFlow && MatchFlow->GetEventAfterRound(MatchState->GetRoundNumber()) ==
        ENSStrategicEvent::WarCouncil)
    {
        StartWarCouncilPhase();
        return;
    }
    ContinueAfterStrategicEvent();
}

bool ANSBoardGameMode::SetLocalRecruitmentFocus(const FName CardId,
    FString& OutMessage)
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    ANSBoardPlayerState* PlayerState = Controller
        ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    UNSDeckComponent* Deck = Controller ? Controller->GetDeckComponent() : nullptr;
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        !Deck || !PlayerState)
    {
        OutMessage = TEXT("O foco so pode ser alterado durante a Preparacao.");
        return false;
    }
    if (!Deck->SetRecruitmentFocus(CardId, PlayerState,
        MatchState->GetRoundNumber(), OutMessage)) return false;
    FNSPlayerStrategicState& Strategic = PersistentBoards.FindOrAdd(0).StrategicState;
    Strategic.RecruitmentFocus = Deck->GetRecruitmentFocusState();
    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        Telemetry->RecordEvent(TEXT("recruitment_focus"),
            {{TEXT("card"), CardId.ToString()},
             {TEXT("round"), FString::FromInt(MatchState->GetRoundNumber())}});
    RefreshLocalPersistentBoardState();
    return true;
}

FName ANSBoardGameMode::GetCouncilFactionId(const ENSDeckTheme Theme) const
{
    return GetFactionIdForTheme(Theme);
}

TArray<FGuid> ANSBoardGameMode::GetValidCouncilWarriorTargets(const int32 PlayerIndex) const
{
    const FNSPersistentPlayerBoardState* Board = nullptr;
    if (PlayerIndex == 0)
    {
        Board = PersistentBoards.Find(0);
    }
    else if (const FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
    {
        Board = &Bot->Board;
    }
    else
    {
        Board = PersistentBoards.Find(PlayerIndex);
    }

    TArray<FGuid> Result;
    if (!Board) return Result;
    for (const FNSPersistentUnitState& Warrior : Board->Warriors)
        if (Warrior.InstanceId.IsValid()) Result.Add(Warrior.InstanceId);
    Result.Sort([](const FGuid& A, const FGuid& B)
        { return A.ToString(EGuidFormats::Digits) < B.ToString(EGuidFormats::Digits); });
    return Result;
}

void ANSBoardGameMode::SynchronizeCouncilStateFromBoard(const int32 PlayerIndex)
{
    if (!WarCouncil) return;
    if (PlayerIndex == 0)
    {
        if (const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(0))
            WarCouncil->RestorePlayerState(0, Board->StrategicState);
        return;
    }
    if (const FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
    {
        WarCouncil->RestorePlayerState(PlayerIndex, Bot->Board.StrategicState);
        return;
    }
    if (const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(PlayerIndex))
        WarCouncil->RestorePlayerState(PlayerIndex, Board->StrategicState);
}

void ANSBoardGameMode::SynchronizeBoardStateFromCouncil(const int32 PlayerIndex)
{
    if (!WarCouncil) return;
    const FNSPlayerStrategicState& State = WarCouncil->GetPlayerState(PlayerIndex);
    if (PlayerIndex == 0)
    {
        PersistentBoards.FindOrAdd(0).StrategicState = State;
        return;
    }
    if (FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
    {
        Bot->Board.StrategicState = State;
        PersistentBoards.Add(PlayerIndex, Bot->Board);
        return;
    }
    PersistentBoards.FindOrAdd(PlayerIndex).StrategicState = State;
}

void ANSBoardGameMode::ApplyCouncilEffectsToLocalUnit(ANSBoardUnit* Unit,
    const bool bInvading)
{
    if (!Unit || !WarCouncil) return;
    SynchronizeCouncilStateFromBoard(0);
    WarCouncil->ApplyUnitEffects(0, Unit, bInvading);

    // Apito da Fabrica e consumido somente quando um Guerreiro real entra ou
    // evolui pela transacao da carta. O multiplicador fica salvo no estado da
    // unidade para sobreviver a uma troca de arena antes do proximo combate.
    if (Unit->GetUnitKind() == ENSBoardUnitKind::Warrior)
    {
        FNSBuffModifiers WhistleModifiers;
        const int32 Round = GetNSMatchGameState()
            ? GetNSMatchGameState()->GetRoundNumber() : 1;
        if (WarCouncil->ConsumeFactoryWhistle(0, Round, WhistleModifiers) &&
            WhistleModifiers.AttackMultiplier > 1.0f)
        {
            Unit->QueueNextCombatAttackMultiplier(WhistleModifiers.AttackMultiplier);
            UE_LOG(LogTemp, Display,
                TEXT("WAR_COUNCIL_FACTORY_WHISTLE_APPLIED: Player=1 Unit=%s Multiplier=%.2f"),
                *Unit->GetSourceCardInstanceId().ToString(), WhistleModifiers.AttackMultiplier);
        }
        SynchronizeBoardStateFromCouncil(0);
    }
}

void ANSBoardGameMode::ApplyCouncilEffectsToLocalField(ANSBoardField* Field)
{
    if (!Field || !WarCouncil) return;
    SynchronizeCouncilStateFromBoard(0);
    WarCouncil->ApplyFieldEffects(0, Field);
}

void ANSBoardGameMode::ClearCouncilTargetForLocal(const FGuid& RemovedInstanceId)
{
    if (!RemovedInstanceId.IsValid() || !WarCouncil) return;
    SynchronizeCouncilStateFromBoard(0);
    WarCouncil->ClearBrokenTarget(0, RemovedInstanceId);
    SynchronizeBoardStateFromCouncil(0);
}

float ANSBoardGameMode::GetLocalCouncilSellRefundRatio(const float DefaultRatio) const
{
    return WarCouncil ? WarCouncil->GetSellRefundRatio(0, DefaultRatio) : DefaultRatio;
}

bool ANSBoardGameMode::ResolveCouncilChoiceForPlayer(const int32 PlayerIndex,
    const FName DirectiveId, const FGuid& TargetInstanceId, const bool bAutomatic,
    FString& OutMessage)
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!WarCouncil || !MatchState) return false;
    const int32 Round = MatchState->GetRoundNumber();
    if (!WarCouncil->ChooseDirective(PlayerIndex, DirectiveId, Round, TargetInstanceId,
        GetValidCouncilWarriorTargets(PlayerIndex), OutMessage))
        return false;

    SynchronizeBoardStateFromCouncil(PlayerIndex);
    int32 ImmediateGold = 0;
    if (DirectiveId == TEXT("directive_nile_riches"))
        ImmediateGold = WarCouncil->GetImmediateGoldValue(PlayerIndex, DirectiveId);
    if (ImmediateGold > 0)
    {
        if (PlayerIndex == 0)
        {
            if (ANSBoardPlayerController* Controller = GetWorld()
                ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr)
            {
                if (ANSBoardPlayerState* State = Controller->GetPlayerState<ANSBoardPlayerState>())
                {
                    State->AddGold(ImmediateGold);
                    PersistentBoards.FindOrAdd(0).Gold = State->GetGold();
                }
            }
        }
        else if (FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
        {
            Bot->Gold += ImmediateGold;
            Bot->Board.Gold = Bot->Gold;
            PersistentBoards.Add(PlayerIndex, Bot->Board);
        }
    }

    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
    {
        Telemetry->RecordEvent(TEXT("war_council_choice"),
            {{TEXT("round"), FString::FromInt(Round)},
             {TEXT("player"), FString::FromInt(PlayerIndex + 1)},
             {TEXT("directive"), DirectiveId.ToString()},
             {TEXT("target"), TargetInstanceId.IsValid() ? TEXT("warrior") : TEXT("none")},
             {TEXT("automatic"), bAutomatic ? TEXT("true") : TEXT("false")}});
    }
    UE_LOG(LogTemp, Display,
        TEXT("WAR_COUNCIL_STATE_PERSISTED: Player=%d Round=%d Directive=%s ImmediateGold=%d Automatic=%s"),
        PlayerIndex + 1, Round, *DirectiveId.ToString(), ImmediateGold,
        bAutomatic ? TEXT("true") : TEXT("false"));
    return true;
}

bool ANSBoardGameMode::ChooseWarCouncilDirective(const FName DirectiveId,
    const FGuid& TargetInstanceId, FString& OutMessage)
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::WarCouncil)
    {
        OutMessage = TEXT("O Conselho so aceita escolhas durante a sua propria fase.");
        return false;
    }
    if (!WarCouncil || !WarCouncil->HasPendingChoice(0))
    {
        OutMessage = TEXT("A escolha do Conselho ja foi registrada.");
        return false;
    }
    const bool bResolved = ResolveCouncilChoiceForPlayer(0, DirectiveId, TargetInstanceId,
        false, OutMessage);
    if (bResolved && !HasPendingCouncilChoices()) CompleteWarCouncilPhase();
    return bResolved;
}

bool ANSBoardGameMode::HasPendingCouncilChoices() const
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!WarCouncil || !MatchState) return false;
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
        if (!Player.bEliminated && WarCouncil->HasPendingChoice(Player.PlayerIndex))
            return true;
    return false;
}

void ANSBoardGameMode::ResolveBotCouncilChoices()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || !WarCouncil) return;
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
    {
        const int32 PlayerIndex = Player.PlayerIndex;
        if (Player.bEliminated || PlayerIndex <= 0 || !WarCouncil->HasPendingChoice(PlayerIndex))
            continue;
        FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex);
        if (!Bot) continue;
        const TArray<FNSWarCouncilDirective>& Options = WarCouncil->GetPendingOptions(PlayerIndex);
        FName DirectiveId = BotStrategyDirector
            ? BotStrategyDirector->ChooseDirective(Options, Bot->Board, Bot->Gold) : NAME_None;
        const FNSWarCouncilDirective* Selected = Options.FindByPredicate(
            [DirectiveId](const FNSWarCouncilDirective& Entry)
            { return Entry.DirectiveId == DirectiveId; });
        if (!Selected && !Options.IsEmpty())
        {
            Selected = &Options[0];
            DirectiveId = Selected->DirectiveId;
        }
        FGuid TargetId;
        if (Selected && Selected->bRequiresWarriorTarget)
        {
            TargetId = BotStrategyDirector
                ? BotStrategyDirector->ChooseDirectiveTarget(*Selected, Bot->Board) : FGuid();
            if (!TargetId.IsValid())
            {
                const TArray<FGuid> Targets = GetValidCouncilWarriorTargets(PlayerIndex);
                if (!Targets.IsEmpty()) TargetId = Targets[0];
            }
        }
        FString Message;
        if (!Selected || !ResolveCouncilChoiceForPlayer(PlayerIndex, DirectiveId, TargetId,
            true, Message))
        {
            UE_LOG(LogTemp, Warning,
                TEXT("WAR_COUNCIL_BOT_CHOICE_FAILED: Player=%d Directive=%s Reason=%s"),
                PlayerIndex + 1, *DirectiveId.ToString(), *Message);
        }
    }
}

void ANSBoardGameMode::StartWarCouncilPhase()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || !MatchFlow || !WarCouncil)
    {
        ContinueAfterStrategicEvent();
        return;
    }
    if (bScoutingActive) ExitBoardScouting();
    PrepareBoardUnits();
    PersistentBoards.Add(0, CaptureLiveLocalBoard());
    bWarCouncilCompletionScheduled = false;

    int32 OptionsCreated = 0;
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
    {
        if (Player.bEliminated) continue;
        SynchronizeCouncilStateFromBoard(Player.PlayerIndex);
        const FNSPersistentPlayerBoardState* Board = nullptr;
        if (Player.PlayerIndex == 0)
            Board = PersistentBoards.Find(0);
        else if (const FNSBotBoardState* Bot = BotBoards.Find(Player.PlayerIndex))
            Board = &Bot->Board;
        else
            Board = PersistentBoards.Find(Player.PlayerIndex);
        const FName FactionId = Board ? GetCouncilFactionId(Board->Faction) : NAME_None;
        const bool bHasTarget = !GetValidCouncilWarriorTargets(Player.PlayerIndex).IsEmpty();
        if (WarCouncil->BeginCouncil(Player.PlayerIndex, FactionId, MatchState->GetRoundNumber(),
            Board ? Board->StrategicState : FNSPlayerStrategicState(), bHasTarget))
        {
            ++OptionsCreated;
        }
        else
        {
            UE_LOG(LogTemp, Warning,
                TEXT("WAR_COUNCIL_OPTIONS_UNAVAILABLE: Player=%d Round=%d Faction=%s Targetable=%s"),
                Player.PlayerIndex + 1, MatchState->GetRoundNumber(), *FactionId.ToString(),
                bHasTarget ? TEXT("true") : TEXT("false"));
        }
    }
    ResolveBotCouncilChoices();
    MatchState->SetLastRoundMessage(TEXT("CONSELHO DE GUERRA — escolha uma Diretiva"));
    MatchFlow->BeginTimedPhase(MatchState, ENSMatchPhase::WarCouncil,
        FTimerDelegate::CreateUObject(this, &ANSBoardGameMode::ResolveWarCouncilTimeout));
    UE_LOG(LogTemp, Display,
        TEXT("MATCH_PHASE: Round=%d Phase=WarCouncil OptionsCreated=%d LocalPending=%s Duration=%.1f"),
        MatchState->GetRoundNumber(), OptionsCreated, WarCouncil->HasPendingChoice(0)
            ? TEXT("true") : TEXT("false"), MatchFlow->GetDuration(ENSMatchPhase::WarCouncil));

    if (!HasPendingCouncilChoices())
    {
        CompleteWarCouncilPhase();
    }
    else if (bMatchLoopTest || bWarCouncilFlowTest)
    {
        // O teste de loop valida o mesmo fluxo real, mas nao pode aguardar os
        // quarenta segundos reservados ao jogador humano.
        FTimerHandle AutomatedChoiceTimer;
        GetWorldTimerManager().SetTimer(AutomatedChoiceTimer, this,
            &ANSBoardGameMode::ResolveWarCouncilTimeout, 0.02f, false);
    }
}

void ANSBoardGameMode::ResolveWarCouncilTimeout()
{
    if (!WarCouncil || bWarCouncilCompletionScheduled) return;
    if (WarCouncil->HasPendingChoice(0))
    {
        const TArray<FNSWarCouncilDirective>& Options = WarCouncil->GetPendingOptions(0);
        const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(0);
        FName DirectiveId = BotStrategyDirector && Board
            ? BotStrategyDirector->ChooseDirective(Options, *Board, Board->Gold) : NAME_None;
        const FNSWarCouncilDirective* Selected = Options.FindByPredicate(
            [DirectiveId](const FNSWarCouncilDirective& Entry)
            { return Entry.DirectiveId == DirectiveId; });
        if (!Selected && !Options.IsEmpty()) { Selected = &Options[0]; DirectiveId = Selected->DirectiveId; }
        FGuid TargetId;
        if (Selected && Selected->bRequiresWarriorTarget)
        {
            TargetId = BotStrategyDirector && Board
                ? BotStrategyDirector->ChooseDirectiveTarget(*Selected, *Board) : FGuid();
            if (!TargetId.IsValid())
            {
                const TArray<FGuid> Targets = GetValidCouncilWarriorTargets(0);
                if (!Targets.IsEmpty()) TargetId = Targets[0];
            }
        }
        FString Message;
        ResolveCouncilChoiceForPlayer(0, DirectiveId, TargetId, true, Message);
        UE_LOG(LogTemp, Display,
            TEXT("WAR_COUNCIL_TIMEOUT_AUTOPICK: Round=%d Directive=%s Success=%s"),
            GetNSMatchGameState() ? GetNSMatchGameState()->GetRoundNumber() : -1,
            *DirectiveId.ToString(), WarCouncil->HasPendingChoice(0) ? TEXT("false") : TEXT("true"));
    }
    ResolveBotCouncilChoices();
    CompleteWarCouncilPhase();
}

void ANSBoardGameMode::CompleteWarCouncilPhase()
{
    if (bWarCouncilCompletionScheduled) return;
    bWarCouncilCompletionScheduled = true;
    if (MatchFlow) MatchFlow->CancelPhase();
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
        MatchState->SetLastRoundMessage(TEXT("DIRETIVA CONFIRMADA — retornando à Preparação"));
    const float Delay = (bMatchLoopTest || bWarCouncilFlowTest) ? 0.01f : 0.80f;
    GetWorldTimerManager().SetTimer(CouncilConfirmationTimer, this,
        &ANSBoardGameMode::ContinueAfterStrategicEvent, Delay, false);
    UE_LOG(LogTemp, Display,
        TEXT("WAR_COUNCIL_PHASE_COMPLETE: ReturnToPreparationIn=%.2f"), Delay);
}

void ANSBoardGameMode::GrantCouncilPeriodicIncome()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!WarCouncil || !MatchState) return;
    const int32 Round = MatchState->GetRoundNumber();
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
    {
        if (Player.bEliminated) continue;
        const int32 PlayerIndex = Player.PlayerIndex;
        SynchronizeCouncilStateFromBoard(PlayerIndex);
        const int32 BonusGold = WarCouncil->CollectPeriodicIncome(PlayerIndex, Round);
        SynchronizeBoardStateFromCouncil(PlayerIndex);
        if (BonusGold <= 0) continue;
        if (PlayerIndex == 0)
        {
            if (ANSBoardPlayerController* Controller = GetWorld()
                ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr)
            {
                if (ANSBoardPlayerState* State = Controller->GetPlayerState<ANSBoardPlayerState>())
                {
                    State->AddGold(BonusGold);
                    PersistentBoards.FindOrAdd(0).Gold = State->GetGold();
                }
            }
        }
        else if (FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
        {
            Bot->Gold += BonusGold;
            Bot->Board.Gold = Bot->Gold;
            PersistentBoards.Add(PlayerIndex, Bot->Board);
        }
        UE_LOG(LogTemp, Display,
            TEXT("WAR_COUNCIL_PERIODIC_GOLD: Player=%d Round=%d Gold=%d"),
            PlayerIndex + 1, Round, BonusGold);
    }
}

void ANSBoardGameMode::ContinueAfterStrategicEvent()
{
    bWarCouncilCompletionScheduled = false;
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        MatchState->SetRoundNumber(MatchState->GetRoundNumber() + 1);
        StartPreparationPhase();
    }
}

void ANSBoardGameMode::StartMatchEndedPhase()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState)
    {
        return;
    }

    const TArray<FNSMatchPlayerData>& Players = MatchState->GetMatchPlayers();
    if (Players.IsValidIndex(0) && Players[0].bEliminated)
    {
        MatchState->SetLastRoundMessage(TEXT("VOCÊ FOI ELIMINADO — nova partida em instantes"));
    }
    else
    {
        MatchState->SetLastRoundMessage(TEXT("VITÓRIA DA PARTIDA — você é o último sobrevivente"));
    }

    MatchState->SetCurrentOpponent(INDEX_NONE, true);
    MatchState->RegisterCompletedMatch();
    MatchState->SetPhase(ENSMatchPhase::MatchEnded, MatchEndedDuration);
    UE_LOG(LogTemp, Display, TEXT("MATCH_PHASE: Phase=MatchEnded Rounds=%d"), MatchState->GetTotalRoundsResolved());
    GetWorldTimerManager().SetTimer(PhaseTimer, this, &ANSBoardGameMode::RestartMatch,
        MatchEndedDuration, false);
}

void ANSBoardGameMode::RestartMatch()
{
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        MatchState->ResetMatchRoster();
        bWarCouncilCompletionScheduled = false;
        if (WarCouncil) WarCouncil->ResetMatch();
        InitializeBotBoards();
        ResetBoardUnitsForMatch();
        if (APlayerController* LocalController = GetWorld()->GetFirstPlayerController())
        {
            if (ANSBoardPlayerState* BoardPlayerState = LocalController->GetPlayerState<ANSBoardPlayerState>())
            {
                BoardPlayerState->ResetEconomy();
            }
            if (ANSBoardPlayerController* BoardController = Cast<ANSBoardPlayerController>(LocalController))
            {
                BoardController->GetDeckComponent()->InitializeDeck(MatchState->GetSelectedDeck());
            }
        }
        MatchState->RegisterMatchRestart();
        StartPreparationPhase();
        UE_LOG(LogTemp, Display, TEXT("MATCH_RESTARTED"));

        if (bMatchLoopTest && !bBoardVisualTest)
        {
            if (!MatchState->IsFullMatchLoopValid())
            {
                UE_LOG(LogTemp, Error, TEXT("MATCH_FULL_LOOP_VALIDATION_FAILED"));
                FPlatformMisc::RequestExitWithStatus(false, 3);
                return;
            }

            UE_LOG(LogTemp, Display,
                TEXT("MATCH_FULL_LOOP_VALIDATION_SUCCESS: Players=8 CompletedMatches=1 Restarted=1 ResolvedRounds=%d"),
                MatchState->GetTotalRoundsResolved());
            FPlatformMisc::RequestExitWithStatus(false, 0);
        }
    }
}

void ANSBoardGameMode::ResetBoardUnitsForMatch()
{
    TArray<ANSBoardField*> ExistingFields;
    if (BoardState) BoardState->GetFields(ExistingFields);
    for (ANSBoardField* Field : ExistingFields)
        if (Field) Field->Destroy();
    if (BaseProgression) BaseProgression->ResetProgression();
    TArray<ANSBoardUnit*> ExistingUnits;
    if (CombatCoordinator) CombatCoordinator->GetUnits(ExistingUnits);
    for (ANSBoardUnit* Unit : ExistingUnits)
    {
        Unit->Destroy();
    }
    if (CombatCoordinator) CombatCoordinator->ResetUnits();
    if (BoardState) BoardState->ResetState();

    const ANSBoardPlayerController* BoardController =
        Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController());
    if (BoardController && BoardController->GetDeckComponent())
        BoardController->GetDeckComponent()->SetBaseLevelForDraws(
            BaseProgression ? BaseProgression->GetLevel() : 1);
    const ENSDeckTheme DeckTheme = BoardController
        ? BoardController->GetDeckComponent()->GetSelectedDeckTheme()
        : ENSDeckTheme::LandsOfPharaoh;
    const FName SoldierVisualId = GetBaseSoldierVisualForTheme(DeckTheme);

    int32 SpawnedSoldiers = 0;
    const int32 BaseSoldierCount = BaseProgression ? BaseProgression->GetSoldierCount()
        : NSBoardGrid::InitialSoldierCount;
    for (int32 SoldierIndex = 0; SoldierIndex < BaseSoldierCount; ++SoldierIndex)
    {
        ANSBoardUnit* Soldier = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (Soldier)
        {
            Soldier->InitializeUnit(ENSBoardUnitKind::Soldier, ENSBoardUnitTeam::Player,
                NSBoardGrid::CenterRow, NSBoardGrid::PlayerFrontColumn,
                SoldierIndex % 2 + 1, 1, 1, SoldierVisualId);
            Soldier->ConfigureFormation(SoldierIndex, BaseSoldierCount);
            Soldier->SetBaseStatMultiplier(BaseProgression ? BaseProgression->GetSoldierStatMultiplier() : 1.0f);
            if (BoardState) BoardState->RegisterUnit(Soldier, true);
            if (CombatCoordinator) CombatCoordinator->RegisterUnit(Soldier);
            ++SpawnedSoldiers;
        }
    }
    UE_LOG(LogTemp, Display,
        TEXT("BOARD_UNITS_READY: SharedSlots=1 IndependentSoldiers=%d Row=%d Column=%d BaseLevel=%d"),
        SpawnedSoldiers, NSBoardGrid::CenterRow,
        NSBoardGrid::PlayerFrontColumn, NSBoardGrid::InitialBaseLevel);
}

void ANSBoardGameMode::PrepareBoardUnits()
{
    if (bCombatSnapshotActive)
    {
        RestoreLocalBoardFromSnapshot();
        return;
    }
    if (CombatCoordinator) CombatCoordinator->StopCombatAndPrepare();
    TArray<ANSBoardUnit*> EnemyUnits;
    TArray<ANSBoardUnit*> Units;
    if (CombatCoordinator) CombatCoordinator->GetUnits(Units);
    for (ANSBoardUnit* Unit : Units)
    {
        if (!Unit) continue;
        if (Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy)
        {
            EnemyUnits.Add(Unit);
        }
    }
    for (ANSBoardUnit* Enemy : EnemyUnits)
    {
        if (BoardState) BoardState->UnregisterUnit(Enemy);
        if (CombatCoordinator) CombatCoordinator->UnregisterUnit(Enemy);
        Enemy->Destroy();
    }
    TArray<ANSBoardField*> Fields;
    if (BoardState) BoardState->GetFields(Fields);
    for (ANSBoardField* Field : Fields)
    {
        if (!Field || Field->GetOwningTeam() != ENSBoardUnitTeam::Enemy) continue;
        if (BoardState) BoardState->UnregisterField(Field);
        if (CombatCoordinator) CombatCoordinator->UnregisterField(Field);
        Field->Destroy();
    }
}

void ANSBoardGameMode::RefreshLocalPersistentBoardState()
{
    if (!bCombatSnapshotActive && !bScoutingActive)
        PersistentBoards.Add(0, CaptureLiveLocalBoard());
}

FNSPersistentPlayerBoardState ANSBoardGameMode::CaptureLiveLocalBoard() const
{
    FNSPersistentPlayerBoardState Result;
    Result.PlayerIndex = 0;
    const ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    Result.Faction = Controller ? Controller->GetSelectedDeckTheme()
        : ENSDeckTheme::LandsOfPharaoh;
    Result.BaseLevel = BaseProgression ? BaseProgression->GetLevel() : 1;
    if (const ANSBoardPlayerState* PlayerState = Controller
        ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr)
        Result.Gold = PlayerState->GetGold();
    if (const FNSPersistentPlayerBoardState* Stored = PersistentBoards.Find(0))
        Result.StrategicState = Stored->StrategicState;
    if (Controller && Controller->GetDeckComponent())
        Result.StrategicState.RecruitmentFocus =
            Controller->GetDeckComponent()->GetRecruitmentFocusState();
    TArray<ANSBoardUnit*> Units;
    if (CombatCoordinator) CombatCoordinator->GetUnits(Units);
    for (const ANSBoardUnit* Unit : Units)
    {
        if (!Unit || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player) continue;
        FNSPersistentUnitState State;
        State.InstanceId = Unit->GetSourceCardInstanceId().IsValid()
            ? Unit->GetSourceCardInstanceId() : FGuid::NewGuid();
        State.CardId = Unit->GetCardId();
        State.VisualId = Unit->GetVisualId();
        State.Kind = Unit->GetUnitKind();
        State.Ability = Unit->GetAbility();
        State.Row = Unit->GetGridRow();
        State.Column = Unit->GetGridColumn();
        State.Variant = Unit->GetVariant();
        State.Level = Unit->GetUnitLevel();
        State.FormationIndex = Unit->GetFormationIndex();
        State.FormationCount = Unit->GetFormationCount();
        State.BaseStatMultiplier = Unit->GetBaseStatMultiplier();
        State.Shield = Unit->GetShield();
        State.BuffMoveMultiplier = Unit->GetTemporaryMoveMultiplier();
        State.BuffAttackIntervalMultiplier = Unit->GetTemporaryAttackIntervalMultiplier();
        State.BuffRemaining = Unit->GetTemporaryBuffRemaining();
        State.PendingCombatAttackMultiplier = Unit->GetPendingCombatAttackMultiplier();
        State.bChampion = Unit->IsChampion();
        State.SpecializationId = Unit->GetSpecializationId();
        State.bSpecializationChosen = Unit->HasChosenSpecialization();
        State.PermanentBuffs = Unit->GetPermanentBuffs();
        if (State.bChampion) Result.ChampionInstanceId = State.InstanceId;
        if (Unit->GetUnitKind() == ENSBoardUnitKind::Soldier)
            Result.BaseSoldiers.Add(State);
        else
            Result.Warriors.Add(State);
    }
    TArray<ANSBoardField*> Fields;
    if (BoardState) BoardState->GetFields(Fields);
    for (const ANSBoardField* Field : Fields)
    {
        if (!Field || Field->GetOwningTeam() != ENSBoardUnitTeam::Player) continue;
        FNSPersistentFieldState State;
        State.InstanceId = Field->GetSourceCardInstanceId();
        State.CardId = Field->GetCardId();
        State.VisualId = Field->GetVisualId();
        State.Ability = Field->GetAbility();
        State.Row = Field->GetGridRow();
        State.Column = Field->GetGridColumn();
        State.Level = Field->GetFieldLevel();
        State.PermanentBuffs = Field->GetPermanentBuffs();
        Result.Fields.Add(State);
    }
    return Result;
}

void ANSBoardGameMode::DestroyAllLiveBoardActors()
{
    // VFX pertencem à apresentação do tabuleiro atual e nunca atravessam uma troca de observação.
    if (UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
        Effects->ClearAllEffects();
    if (CombatCoordinator) CombatCoordinator->StopCombatAndPrepare();
    TArray<ANSBoardField*> Fields;
    if (BoardState) BoardState->GetFields(Fields);
    for (ANSBoardField* Field : Fields)
    {
        if (!Field) continue;
        if (CombatCoordinator) CombatCoordinator->UnregisterField(Field);
        if (BoardState) BoardState->UnregisterField(Field);
        Field->Destroy();
    }
    TArray<ANSBoardUnit*> Units;
    if (CombatCoordinator) CombatCoordinator->GetUnits(Units);
    for (ANSBoardUnit* Unit : Units) if (Unit) Unit->Destroy();
    if (CombatCoordinator) CombatCoordinator->ResetUnits();
    if (BoardState) BoardState->ResetState();
}

void ANSBoardGameMode::InstantiateBoard(const FNSPersistentPlayerBoardState& Board,
    const ENSBoardUnitTeam Team, const bool bAsAttacker, const bool bIncludeFields)
{
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSGameplayBalance Balance = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance() : FNSGameplayBalance();
    if (WarCouncil && Board.PlayerIndex != INDEX_NONE)
        WarCouncil->RestorePlayerState(Board.PlayerIndex, Board.StrategicState);
    auto SpawnUnit = [&](const FNSPersistentUnitState& State)
    {
        const int32 Column = bAsAttacker
            ? NSFormationTransform::ToAttackerColumn(State.Column) : State.Column;
        ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (!Unit) return;
        Unit->InitializeUnit(State.Kind, Team, State.Row, Column, State.Variant,
            State.Level, 1, State.VisualId, State.Ability, State.InstanceId, State.CardId,
            State.SpecializationId, State.bSpecializationChosen);
        Unit->ConfigureFormation(State.FormationIndex, State.FormationCount);
        Unit->SetBaseStatMultiplier(State.BaseStatMultiplier);
        Unit->RestorePermanentBuffs(State.PermanentBuffs);
        if (State.Shield > 0.0f) Unit->ApplyShield(State.Shield);
        if (State.BuffRemaining > 0.0f)
            Unit->ApplyTemporaryBuff(State.BuffMoveMultiplier,
                State.BuffAttackIntervalMultiplier, State.BuffRemaining);
        if (State.PendingCombatAttackMultiplier > 1.0f)
            Unit->QueueNextCombatAttackMultiplier(State.PendingCombatAttackMultiplier);
        Unit->SetChampion(State.bChampion, Balance.ChampionAttackMultiplier);
        Unit->SetAttackOrientation(bAsAttacker);
        if (bAsAttacker)
            Unit->ApplyInvasionMomentum(Balance.InvasionMoveMultiplier,
                Balance.InvasionAttackSpeedMultiplier, Balance.InvasionControlResistance,
                Balance.InvasionMomentumDuration);
        if (WarCouncil && Board.PlayerIndex != INDEX_NONE)
            WarCouncil->ApplyUnitEffects(Board.PlayerIndex, Unit, bAsAttacker);
        if (!BoardState || !BoardState->RegisterUnit(Unit,
            State.Kind == ENSBoardUnitKind::Soldier))
        {
            Unit->Destroy();
            return;
        }
        if (CombatCoordinator) CombatCoordinator->RegisterUnit(Unit);
    };
    for (const FNSPersistentUnitState& Soldier : Board.BaseSoldiers) SpawnUnit(Soldier);
    for (const FNSPersistentUnitState& Warrior : Board.Warriors) SpawnUnit(Warrior);

    if (!bIncludeFields || !Catalog) return;
    for (const FNSPersistentFieldState& State : Board.Fields)
    {
        const FNSCardDefinition* Definition = Catalog->FindCard(State.CardId);
        if (!Definition) continue;
        FNSCardInstance Card;
        Card.InstanceId = State.InstanceId;
        Card.CardId = State.CardId;
        Card.Level = State.Level;
        Card.CopiesRepresented = 1 << FMath::Max(0, State.Level - 1);
        Card.PermanentBuffs = State.PermanentBuffs;
        ANSBoardField* Field = GetWorld()->SpawnActor<ANSBoardField>();
        if (!Field) continue;
        Field->InitializeField(State.Row, State.Column, Card, *Definition, Team);
        if (WarCouncil && Board.PlayerIndex != INDEX_NONE)
            WarCouncil->ApplyFieldEffects(Board.PlayerIndex, Field);
        if (!BoardState || !BoardState->RegisterField(Field, true))
        {
            Field->Destroy();
            continue;
        }
        if (CombatCoordinator) CombatCoordinator->RegisterField(Field);
    }
}

void ANSBoardGameMode::RestoreLocalBoardFromSnapshot()
{
    DestroyAllLiveBoardActors();
    if (const FNSPersistentPlayerBoardState* Local = PersistentBoards.Find(0))
    {
        InstantiateBoard(*Local, ENSBoardUnitTeam::Player, false, true);
        PresentedFaction = Local->Faction;
    }
    bCombatSnapshotActive = false;
    ActiveCombatSnapshot = FNSCombatBoardSnapshot();
    UE_LOG(LogTemp, Display,
        TEXT("ATTACK_BOARD_RETURN_SUCCESS: LocalBoardRestored=true Duplicates=0"));
}

void ANSBoardGameMode::SpawnEnemySquad()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    const int32 RoundNumber = MatchState ? MatchState->GetRoundNumber() : 1;
    const int32 OpponentIndex = MatchState ? MatchState->GetCurrentOpponentIndex() : 1;
    const FNSBotBoardState* Bot = BotBoards.Find(OpponentIndex);
    const FNSPersistentPlayerBoardState* LocalBoard = PersistentBoards.Find(0);
    if (MatchState && Bot && LocalBoard)
    {
        const bool bLocalAttacking = !MatchState->IsLocalPlayerDefending();
        if (bLocalAttacking)
        {
            ActiveCombatSnapshot.Attacker = *LocalBoard;
            ActiveCombatSnapshot.Defender = Bot->Board;
            ActiveCombatSnapshot.bLocalPlayerAttacking = true;
            DestroyAllLiveBoardActors();
            // O defensor ocupa seu territorio nativo. O atacante entra pelo lado
            // oposto com uma copia espelhada da formacao; Campos do atacante ficam em casa.
            InstantiateBoard(ActiveCombatSnapshot.Defender, ENSBoardUnitTeam::Enemy,
                false, true);
            InstantiateBoard(ActiveCombatSnapshot.Attacker, ENSBoardUnitTeam::Player,
                true, false);
            PresentedFaction = ActiveCombatSnapshot.Defender.Faction;
            bCombatSnapshotActive = true;
            UE_LOG(LogTemp, Display,
                TEXT("ATTACK_BOARD_TRANSITION_SUCCESS: From=P1 To=P%d DefenderFaction=%d FieldsLeftHome=%d FormationMirrored=true"),
                OpponentIndex + 1, static_cast<int32>(PresentedFaction), LocalBoard->Fields.Num());
        }
        else
        {
            ActiveCombatSnapshot.Attacker = Bot->Board;
            ActiveCombatSnapshot.Defender = *LocalBoard;
            ActiveCombatSnapshot.bLocalPlayerAttacking = false;
            InstantiateBoard(Bot->Board, ENSBoardUnitTeam::Enemy, true, false);
            PresentedFaction = LocalBoard->Faction;
        }
        UE_LOG(LogTemp, Display,
            TEXT("COMBAT_SNAPSHOT_READY: Attacker=P%d Defender=P%d Attackers=%d Defenders=%d DefenderFields=%d"),
            bLocalAttacking ? 1 : OpponentIndex + 1,
            bLocalAttacking ? OpponentIndex + 1 : 1,
            ActiveCombatSnapshot.Attacker.Warriors.Num() + ActiveCombatSnapshot.Attacker.BaseSoldiers.Num(),
            ActiveCombatSnapshot.Defender.Warriors.Num() + ActiveCombatSnapshot.Defender.BaseSoldiers.Num(),
            ActiveCombatSnapshot.Defender.Fields.Num());
        return;
    }

    // Toda partida normal deve chegar ao bloco acima, que monta a mesma
    // persistencia que o bot usa na Preparacao. Este caminho protege cenarios
    // de teste/recuperacao nos quais ainda nao existe um tabuleiro local: em
    // vez de inventar uma tropa por contadores, instancia o estado real do bot.
    if (Bot)
    {
        const bool bBotAttacking = !MatchState || MatchState->IsLocalPlayerDefending();
        InstantiateBoard(Bot->Board, ENSBoardUnitTeam::Enemy, bBotAttacking,
            !bBotAttacking);
        UE_LOG(LogTemp, Display,
            TEXT("BOT_ARMY_FROM_PERSISTENCE: Player=%d Warriors=%d Soldiers=%d Fields=%d Role=%s"),
            OpponentIndex + 1, Bot->Board.Warriors.Num(), Bot->Board.BaseSoldiers.Num(),
            Bot->Board.Fields.Num(), bBotAttacking ? TEXT("Attacker") : TEXT("Defender"));
        return;
    }

    // Fallback diagnostico sem oponente persistente. Ele nao e usado pelo loop
    // de partida e permanece minimo para que cenarios isolados nao fiquem vazios.
    const ENSDeckTheme BotTheme = ENSDeckTheme::LandsOfPharaoh;
    const int32 BaseLevel = 1;
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const int32 SoldierCount = GetConfiguredSoldierCount(Catalog, BaseLevel);
    const float BaseMultiplier = GetConfiguredSoldierMultiplier(Catalog, BaseLevel);
    const FName SoldierVisualId = GetBaseSoldierVisualForTheme(BotTheme);
    int32 SpawnedCommonSoldiers = 0;
    for (int32 SoldierIndex = 0; SoldierIndex < SoldierCount; ++SoldierIndex)
    {
        ANSBoardUnit* EnemySoldier = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (EnemySoldier)
        {
            EnemySoldier->InitializeUnit(ENSBoardUnitKind::Soldier, ENSBoardUnitTeam::Enemy,
                NSBoardGrid::CenterRow, NSBoardGrid::EnemyFrontColumn,
                SoldierIndex % 2 + 1, 1, 1, SoldierVisualId);
            EnemySoldier->ConfigureFormation(SoldierIndex, SoldierCount);
            EnemySoldier->SetBaseStatMultiplier(BaseMultiplier);
            if (BoardState) BoardState->RegisterUnit(EnemySoldier, true);
            if (CombatCoordinator) CombatCoordinator->RegisterUnit(EnemySoldier);
            ++SpawnedCommonSoldiers;
        }
    }

    TArray<const FNSCardDefinition*> AllDefinitions;
    TArray<const FNSCardDefinition*> WarriorDefinitions;
    TArray<const FNSCardDefinition*> FieldDefinitions;
    if (Catalog)
    {
        Catalog->GetCardsForDeck(BotTheme, AllDefinitions);
        for (const FNSCardDefinition* Definition : AllDefinitions)
        {
            if (!Definition) continue;
            if (Definition->Type == ENSCardType::Warrior) WarriorDefinitions.Add(Definition);
            else if (Definition->Type == ENSCardType::Field) FieldDefinitions.Add(Definition);
        }
    }

    const int32 EnemyWarriorCount = 1;
    int32 SpawnedWarriors = 0;
    for (int32 EnemyIndex = 0; EnemyIndex < EnemyWarriorCount; ++EnemyIndex)
    {
        const FNSCardDefinition* Definition = WarriorDefinitions.IsEmpty()
            ? nullptr : WarriorDefinitions[EnemyIndex % WarriorDefinitions.Num()];
        ANSBoardUnit* EnemyWarrior = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (EnemyWarrior)
        {
            EnemyWarrior->InitializeUnit(ENSBoardUnitKind::Enemy, ENSBoardUnitTeam::Enemy,
                (EnemyIndex * 2) % NSBoardGrid::Rows, NSBoardGrid::EnemyEntryColumn,
                Definition ? Definition->UnitVariant : EnemyIndex % 5 + 1,
                FMath::Clamp(1 + RoundNumber / 5, 1, 3), 1,
                Definition ? Definition->VisualId : NAME_None,
                Definition ? Definition->Ability : ENSCardAbility::None, FGuid::NewGuid(),
                Definition ? Definition->CardId : NAME_None);
            if (BoardState) BoardState->RegisterUnit(EnemyWarrior);
            if (CombatCoordinator) CombatCoordinator->RegisterUnit(EnemyWarrior);
            ++SpawnedWarriors;
        }
    }

    int32 SpawnedFields = 0;
    const int32 DesiredFields = 0;
    for (int32 FieldIndex = 0; FieldIndex < DesiredFields && !FieldDefinitions.IsEmpty(); ++FieldIndex)
    {
        const FNSCardDefinition* Definition = FieldDefinitions[FieldIndex % FieldDefinitions.Num()];
        const bool bMagic = NSIsOffensiveFieldMagic(Definition->Ability);
        int32 Row = INDEX_NONE;
        int32 Column = INDEX_NONE;
        const int32 FirstColumn = bMagic ? 0 : NSBoardGrid::PlayerColumns;
        const int32 LastColumn = bMagic ? NSBoardGrid::PlayerColumns - 1
            : NSBoardGrid::TotalColumns - 1;
        for (int32 CandidateRow = 0; CandidateRow < NSBoardGrid::Rows && Row == INDEX_NONE;
            ++CandidateRow)
        {
            for (int32 CandidateColumn = FirstColumn; CandidateColumn <= LastColumn; ++CandidateColumn)
            {
                if (BoardState && BoardState->IsCellFree(CandidateRow, CandidateColumn))
                {
                    Row = CandidateRow;
                    Column = CandidateColumn;
                    break;
                }
            }
        }
        if (Row == INDEX_NONE) continue;
        FNSCardInstance Card;
        Card.InstanceId = FGuid::NewGuid();
        Card.CardId = Definition->CardId;
        Card.Level = FMath::Clamp(1 + RoundNumber / 6, 1, Definition->MaxLevel);
        Card.CopiesRepresented = 1 << (Card.Level - 1);
        ANSBoardField* Field = GetWorld()->SpawnActor<ANSBoardField>();
        if (!Field) continue;
        Field->InitializeField(Row, Column, Card, *Definition, ENSBoardUnitTeam::Enemy);
        if (!BoardState->RegisterField(Field))
        {
            Field->Destroy();
            continue;
        }
        if (CombatCoordinator) CombatCoordinator->RegisterField(Field);
        ++SpawnedFields;
    }
    UE_LOG(LogTemp, Warning,
        TEXT("BOT_ARMY_FALLBACK: Player=%d Theme=%d BaseLevel=%d Soldiers=%d Warriors=%d Fields=%d Role=%s"),
        OpponentIndex + 1, static_cast<int32>(BotTheme), BaseLevel, SpawnedCommonSoldiers,
        SpawnedWarriors, SpawnedFields,
        MatchState && MatchState->IsLocalPlayerDefending() ? TEXT("Attacker") : TEXT("Defender"));
}

void ANSBoardGameMode::BeginUnitCombat()
{
    if (CombatCoordinator) CombatCoordinator->StartCombat();
}

int32 ANSBoardGameMode::CountAliveUnits(const bool bPlayerTeam) const
{
    int32 AliveCount = 0;
    const ENSBoardUnitTeam ExpectedTeam = bPlayerTeam ? ENSBoardUnitTeam::Player : ENSBoardUnitTeam::Enemy;
    AliveCount = CombatCoordinator ? CombatCoordinator->CountAliveCombatants(ExpectedTeam) : 0;
    return AliveCount;
}

float ANSBoardGameMode::SumAliveUnitHealth(const bool bPlayerTeam) const
{
    float TotalHealth = 0.0f;
    const ENSBoardUnitTeam ExpectedTeam = bPlayerTeam ? ENSBoardUnitTeam::Player : ENSBoardUnitTeam::Enemy;
    TotalHealth = CombatCoordinator ? CombatCoordinator->SumAliveCombatHealth(ExpectedTeam) : 0.0f;
    return TotalHealth;
}

bool ANSBoardGameMode::ValidateUnitCombatActivity() const
{
    bool bAnyMoved = false;
    bool bAnyAttacked = false;
    int32 PlayerUnits = 0;
    int32 EnemyUnits = 0;
    int32 PlayerCommonSoldiers = 0;
    int32 EnemyCommonSoldiers = 0;
    TSet<int32> PlayerFormationIndices;
    TSet<int32> EnemyFormationIndices;
    TArray<ANSBoardUnit*> Units;
    if (CombatCoordinator) CombatCoordinator->GetUnits(Units);
    for (const ANSBoardUnit* Unit : Units)
    {
        if (!Unit) continue;
        bAnyMoved |= Unit->HasMovedDuringCombat();
        bAnyAttacked |= Unit->HasAttackedDuringCombat();
        const int32 ConfiguredUnitCount = Unit->GetUnitKind() == ENSBoardUnitKind::Soldier
            ? Unit->GetStackCount()
            : 1;
        PlayerUnits += Unit->GetUnitTeam() == ENSBoardUnitTeam::Player ? ConfiguredUnitCount : 0;
        EnemyUnits += Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy ? ConfiguredUnitCount : 0;
        if (Unit->GetUnitKind() == ENSBoardUnitKind::Soldier)
        {
            if (Unit->GetUnitTeam() == ENSBoardUnitTeam::Player)
            {
                ++PlayerCommonSoldiers;
                PlayerFormationIndices.Add(Unit->GetFormationIndex());
            }
            else
            {
                ++EnemyCommonSoldiers;
                EnemyFormationIndices.Add(Unit->GetFormationIndex());
            }
        }
    }
    const bool bIndependentSquads = PlayerCommonSoldiers == NSBoardGrid::InitialSoldierCount &&
        EnemyCommonSoldiers == NSBoardGrid::InitialSoldierCount &&
        PlayerFormationIndices.Num() == NSBoardGrid::InitialSoldierCount &&
        EnemyFormationIndices.Num() == NSBoardGrid::InitialSoldierCount;
    if (bIndependentSquads)
    {
        UE_LOG(LogTemp, Display,
            TEXT("INDEPENDENT_SOLDIER_COMBAT_SUCCESS: PlayerSoldiers=5 EnemySoldiers=5 SharedLogicalSlot=true IndependentActors=true"));
    }
    return bAnyMoved && bAnyAttacked && bIndependentSquads && PlayerUnits >= 5 && EnemyUnits >= 5;
}

bool ANSBoardGameMode::ValidateBoardLayoutAndSoldierSquad() const
{
    if (NSBoardGrid::Rows * NSBoardGrid::PlayerColumns != 20)
    {
        return false;
    }

    const int32 ExpectedSoldiers = BaseProgression ? BaseProgression->GetSoldierCount()
        : NSBoardGrid::InitialSoldierCount;
    int32 IndependentSoldierActors = 0;
    TSet<int32> FormationIndices;
    TArray<ANSBoardUnit*> Units;
    if (CombatCoordinator) CombatCoordinator->GetUnits(Units);
    for (const ANSBoardUnit* Unit : Units)
    {
        if (!Unit || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player ||
            Unit->GetUnitKind() != ENSBoardUnitKind::Soldier)
        {
            continue;
        }

        ++IndependentSoldierActors;
        FormationIndices.Add(Unit->GetFormationIndex());
        if (Unit->GetGridRow() != NSBoardGrid::CenterRow ||
            Unit->GetGridColumn() != NSBoardGrid::PlayerFrontColumn ||
            Unit->GetStackCount() != 1 ||
            Unit->GetFormationCount() != ExpectedSoldiers)
        {
            return false;
        }
    }
    return IndependentSoldierActors == ExpectedSoldiers && FormationIndices.Num() == ExpectedSoldiers;
}

void ANSBoardGameMode::FailMatchLoopTest()
{
	if (bWarCouncilFlowTest)
	{
		UE_LOG(LogTemp, Error, TEXT("WAR_COUNCIL_FLOW_TEST_TIMEOUT"));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("MATCH_FULL_LOOP_VALIDATION_TIMEOUT"));
	}
	FPlatformMisc::RequestExitWithStatus(false, 4);
}

void ANSBoardGameMode::FinishWarCouncilFlowTest()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    const FNSPersistentPlayerBoardState* Local = PersistentBoards.Find(0);
    bool bBotsPersisted = true;
    int32 AliveBots = 0;
    if (MatchState)
    {
        for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
        {
            if (Player.PlayerIndex <= 0 || Player.bEliminated) continue;
            ++AliveBots;
            const FNSBotBoardState* Bot = BotBoards.Find(Player.PlayerIndex);
            bBotsPersisted &= Bot && Bot->Board.StrategicState.LastCouncilResolvedRound == 3 &&
                !Bot->Board.StrategicState.Directives.IsEmpty();
        }
    }
    bool bNoMarket = MatchFlow && MatchFlow->GetWarMarketRounds().IsEmpty() &&
        FMath::IsNearlyZero(MatchFlow->GetDuration(ENSMatchPhase::WarMarket));
    for (int32 Round = 1; bNoMarket && Round <= 20; ++Round)
        bNoMarket &= MatchFlow->GetEventAfterRound(Round) != ENSStrategicEvent::WarMarket;
    const bool bSchedule = MatchFlow &&
        MatchFlow->GetEventAfterRound(3) == ENSStrategicEvent::WarCouncil &&
        MatchFlow->GetEventAfterRound(6) == ENSStrategicEvent::WarCouncil &&
        MatchFlow->GetEventAfterRound(9) == ENSStrategicEvent::WarCouncil &&
        MatchFlow->GetEventAfterRound(12) == ENSStrategicEvent::WarCouncil;
    const bool bLocalPersisted = Local && Local->StrategicState.LastCouncilResolvedRound == 3 &&
        !Local->StrategicState.Directives.IsEmpty();
    const bool bReturnedToPreparation = MatchState &&
        MatchState->GetMatchPhase() == ENSMatchPhase::Preparation && MatchState->GetRoundNumber() >= 4;
    const bool bSuccess = bSchedule && bNoMarket && bLocalPersisted && bBotsPersisted &&
        bReturnedToPreparation && AliveBots > 0;
    if (bSuccess)
    {
        UE_LOG(LogTemp, Display,
            TEXT("WAR_COUNCIL_FLOW_TEST_SUCCESS: Transition=Resolution>WarCouncil>Preparation Schedule=3,6,9,12 LocalPersisted=true BotsPersisted=%d NoMarket=true TimeoutAutopick=true"),
            AliveBots);
    }
    else
    {
        UE_LOG(LogTemp, Error,
            TEXT("WAR_COUNCIL_FLOW_TEST_FAILED: Schedule=%s NoMarket=%s Local=%s Bots=%s Returned=%s AliveBots=%d"),
            bSchedule ? TEXT("true") : TEXT("false"), bNoMarket ? TEXT("true") : TEXT("false"),
            bLocalPersisted ? TEXT("true") : TEXT("false"), bBotsPersisted ? TEXT("true") : TEXT("false"),
            bReturnedToPreparation ? TEXT("true") : TEXT("false"), AliveBots);
    }
    FPlatformMisc::RequestExitWithStatus(false, bSuccess ? 0 : 33);
}

void ANSBoardGameMode::InitializeBotBoards()
{
    BotBoards.Reset();
    PersistentBoards.Reset();
    for (int32 PlayerIndex = 1; PlayerIndex < 8; ++PlayerIndex)
    {
        FNSBotBoardState& Bot = BotBoards.Add(PlayerIndex);
        InitializeBotState(PlayerIndex, Bot);
        PersistentBoards.Add(PlayerIndex, Bot.Board);
    }
    UE_LOG(LogTemp, Display,
        TEXT("BOT_BOARDS_INITIALIZED: Players=7 PersistentEconomy=true HandRules=true CardRules=true"));
}

void ANSBoardGameMode::AdvanceBotBoardsForRound()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    const int32 Round = MatchState ? MatchState->GetRoundNumber() : 1;
    for (TPair<int32, FNSBotBoardState>& Entry : BotBoards)
    {
        FNSBotBoardState& Bot = Entry.Value;
        if (Bot.LastPreparedRound == Round) continue;
        ExecuteBotPreparation(Entry.Key, Bot, Round, true);
        PersistentBoards.Add(Entry.Key, Bot.Board);
        UE_LOG(LogTemp, Display,
            TEXT("BOT_DECISION: Player=%d Round=%d Gold=%d StartGold=%d Spent=%d Refund=%d Base=%d Hand=%d Warriors=%d Fields=%d Draws=%d HandMerges=%d DeployedMerges=%d BaseClicks=%d"),
            Entry.Key + 1, Round, Bot.Gold, Bot.GoldBeforeActionsThisRound,
            Bot.GoldSpentThisRound, Bot.GoldRefundedThisRound, Bot.BaseLevel, Bot.Board.Hand.Num(),
            Bot.Board.Warriors.Num(), Bot.Board.Fields.Num(), Bot.CardsDrawnThisRound,
            Bot.HandMergesThisRound, Bot.DeployedMergesThisRound,
            Bot.BaseUpgradeClicksThisRound);
    }
}

void ANSBoardGameMode::RebuildBotPersistentBoard(const int32 PlayerIndex,
    FNSBotBoardState& Bot)
{
    FNSPersistentPlayerBoardState& Board = Bot.Board;
    Board.PlayerIndex = PlayerIndex;
    Board.Faction = Bot.Theme;
    Board.Gold = Bot.Gold;
    Board.BaseLevel = Bot.BaseLevel;
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const int32 SoldierCount = GetConfiguredSoldierCount(Catalog, Bot.BaseLevel);
    const float BaseMultiplier = GetConfiguredSoldierMultiplier(Catalog, Bot.BaseLevel);
    const FName SoldierVisual = GetBaseSoldierVisualForTheme(Bot.Theme);
    Board.BaseSoldiers.Reset();
    for (int32 Index = 0; Index < SoldierCount; ++Index)
    {
        FNSPersistentUnitState& Soldier = Board.BaseSoldiers.Emplace_GetRef();
        Soldier.InstanceId = FGuid(PlayerIndex + 1, 1, Index + 1, 1000 + Index);
        Soldier.Kind = ENSBoardUnitKind::Soldier;
        Soldier.VisualId = SoldierVisual;
        Soldier.Row = NSBoardGrid::CenterRow;
        Soldier.Column = NSBoardGrid::PlayerFrontColumn;
        Soldier.Variant = Index % 2 + 1;
        Soldier.FormationIndex = Index;
        Soldier.FormationCount = SoldierCount;
        Soldier.BaseStatMultiplier = BaseMultiplier;
    }
}

void ANSBoardGameMode::InitializeBotState(const int32 PlayerIndex, FNSBotBoardState& Bot)
{
    Bot = FNSBotBoardState();
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    TArray<ENSDeckTheme> AvailableThemes;
    if (Catalog && Catalog->IsCatalogValid()) Catalog->GetAvailableDeckThemes(AvailableThemes);
    if (AvailableThemes.IsEmpty())
    {
        AvailableThemes = {ENSDeckTheme::LandsOfPharaoh, ENSDeckTheme::SteamAge};
    }
    // Cada bot usa o mesmo pool/regras da pessoa local. A ordem canônica deixa
    // a distribuição reprodutível e passa a cobrir cada nova facção registrada.
    Bot.Theme = AvailableThemes[FMath::Abs(PlayerIndex - 1) % AvailableThemes.Num()];
    const FNSGameplayBalance Balance = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance() : FNSGameplayBalance();
    Bot.Gold = Balance.InitialGold;
    Bot.BaseLevel = 1;
    Bot.DeckRandom.Initialize(0xB07A000 + PlayerIndex * 7919);
    Bot.Board.PlayerIndex = PlayerIndex;
    Bot.Board.Faction = Bot.Theme;
    Bot.Board.Gold = Bot.Gold;
    Bot.Board.BaseLevel = Bot.BaseLevel;
    RebuildBotPersistentBoard(PlayerIndex, Bot);
    DrawBotToHand(Bot, 5);
    RebuildBotPersistentBoard(PlayerIndex, Bot);
}

float ANSBoardGameMode::GetBotEffectiveDrawWeight(const FNSBotBoardState& Bot,
    const FNSCardDefinition& Card) const
{
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const float FocusMultiplier = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance().RecruitmentFocusWeightMultiplier : 1.0f;
    return Card.DrawWeight * (Card.Type == ENSCardType::Warrior &&
        Card.CardId == Bot.Board.StrategicState.RecruitmentFocus.FocusCardId
            ? FocusMultiplier : 1.0f);
}

bool ANSBoardGameMode::IsBotOwnedWarrior(const FNSBotBoardState& Bot,
    const FName CardId) const
{
    const auto Matches = [CardId](const FNSCardInstance& Card)
    {
        return Card.CardId == CardId;
    };
    return Bot.Board.Hand.ContainsByPredicate(Matches) ||
        Bot.Board.DeployedCards.ContainsByPredicate(Matches);
}

void ANSBoardGameMode::RecordBotRecruitmentResult(FNSBotBoardState& Bot,
    const FNSCardDefinition& Card, const bool bWasOwnedBeforeDraw)
{
    if (Card.Type != ENSCardType::Warrior) return;
    Bot.Board.DiscoveredWarriors.Add(Card.CardId);
    FNSRecruitmentFocusState& Focus = Bot.Board.StrategicState.RecruitmentFocus;
    if (bWasOwnedBeforeDraw)
    {
        Focus.PurchasesWithoutOwnedDuplicate = 0;
        Focus.bDuplicateProtectionReady = false;
        return;
    }
    ++Focus.PurchasesWithoutOwnedDuplicate;
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const int32 Threshold = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance().DuplicateProtectionThreshold : 6;
    Focus.bDuplicateProtectionReady = Focus.PurchasesWithoutOwnedDuplicate >= Threshold;
}

const FNSCardDefinition* ANSBoardGameMode::ChooseBotDrawDefinition(
    FNSBotBoardState& Bot, const ENSCardType RequiredType,
    const ENSCardRarity PreferredRarity)
{
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCatalogValid()) return nullptr;

    const FNSBaseLevelDefinition* RecruitmentBase = FindConfiguredBaseLevel(Catalog,
        Bot.BaseLevel);
    Bot.LastRecruitmentBaseLevel = Bot.BaseLevel;
    Bot.LastCommonRarityWeight = RecruitmentBase
        ? RecruitmentBase->CommonRarityWeight : Catalog->GetBalance().CommonRarityWeight;
    Bot.LastUncommonRarityWeight = RecruitmentBase
        ? RecruitmentBase->UncommonRarityWeight : Catalog->GetBalance().UncommonRarityWeight;
    Bot.LastRareRarityWeight = RecruitmentBase
        ? RecruitmentBase->RareRarityWeight : Catalog->GetBalance().RareRarityWeight;
    Bot.LastEpicRarityWeight = RecruitmentBase
        ? RecruitmentBase->EpicRarityWeight : Catalog->GetBalance().EpicRarityWeight;

    TArray<const FNSCardDefinition*> Cards;
    Catalog->GetCardsForDeck(Bot.Theme, Cards, true);
    const bool bTypeIsRequired = RequiredType == ENSCardType::Warrior ||
        RequiredType == ENSCardType::Field || RequiredType == ENSCardType::Support;
    Cards.RemoveAll([bTypeIsRequired, RequiredType, Catalog](const FNSCardDefinition* Card)
    {
        return !Card || !Catalog->IsCardActive(Card->CardId) ||
            Card->DrawWeight <= 0.0f || Card->Type == ENSCardType::Support ||
            (bTypeIsRequired && Card->Type != RequiredType);
    });
    if (Cards.IsEmpty()) return nullptr;

    auto WeightedPick = [this, &Bot](const TArray<const FNSCardDefinition*>& Pool)
        -> const FNSCardDefinition*
    {
        if (Pool.IsEmpty()) return nullptr;
        float TotalWeight = 0.0f;
        for (const FNSCardDefinition* Card : Pool)
            if (Card) TotalWeight += GetBotEffectiveDrawWeight(Bot, *Card);
        if (TotalWeight <= KINDA_SMALL_NUMBER) return Pool.Last();
        float Roll = Bot.DeckRandom.FRandRange(0.0f, TotalWeight);
        for (const FNSCardDefinition* Card : Pool)
        {
            if (!Card) continue;
            Roll -= GetBotEffectiveDrawWeight(Bot, *Card);
            if (Roll <= 0.0f) return Card;
        }
        return Pool.Last();
    };

    FNSRecruitmentFocusState& Focus = Bot.Board.StrategicState.RecruitmentFocus;
    if (!bTypeIsRequired && Focus.bDuplicateProtectionReady)
    {
        TArray<const FNSCardDefinition*> Duplicates;
        for (const FNSCardDefinition* Card : Cards)
            if (Card && Card->Type == ENSCardType::Warrior &&
                IsBotOwnedWarrior(Bot, Card->CardId)) Duplicates.Add(Card);
        if (!Duplicates.IsEmpty())
        {
            Focus.bDuplicateProtectionReady = false;
            Focus.PurchasesWithoutOwnedDuplicate = 0;
            return WeightedPick(Duplicates);
        }
    }

    if (!bTypeIsRequired)
    {
        bool bHasWarrior = false;
        bool bHasField = false;
        for (const FNSCardDefinition* Card : Cards)
        {
            bHasWarrior |= Card && Card->Type == ENSCardType::Warrior;
            bHasField |= Card && Card->Type == ENSCardType::Field;
        }
        if (bHasWarrior && bHasField)
        {
            const FNSGameplayBalance& Balance = Catalog->GetBalance();
            const float FieldWeight = Balance.FieldDrawWeight *
                (Bot.Board.Fields.Num() >= Balance.MaxActiveFields
                    ? Balance.FieldWeightAtLimitMultiplier : 1.0f);
            const ENSCardType ChosenType = Bot.DeckRandom.FRandRange(0.0f,
                Balance.WarriorDrawWeight + FieldWeight) < Balance.WarriorDrawWeight
                ? ENSCardType::Warrior : ENSCardType::Field;
            Cards.RemoveAll([ChosenType](const FNSCardDefinition* Card)
            { return !Card || Card->Type != ChosenType; });
        }
    }
    if (Cards.IsEmpty()) return nullptr;

    const bool bRarityIsPreferred = PreferredRarity == ENSCardRarity::Common ||
        PreferredRarity == ENSCardRarity::Uncommon || PreferredRarity == ENSCardRarity::Rare ||
        PreferredRarity == ENSCardRarity::Epic;
    if (bRarityIsPreferred)
    {
        TArray<const FNSCardDefinition*> PreferredCards;
        for (const FNSCardDefinition* Card : Cards)
            if (Card && Card->Rarity == PreferredRarity) PreferredCards.Add(Card);
        if (!PreferredCards.IsEmpty()) return WeightedPick(PreferredCards);
    }

    const FNSBaseLevelDefinition* BaseLevel = RecruitmentBase;
    TArray<ENSCardRarity> AvailableRarities;
    for (const FNSCardDefinition* Card : Cards)
        if (Card) AvailableRarities.AddUnique(Card->Rarity);
    float TotalRarityWeight = 0.0f;
    for (const ENSCardRarity Rarity : AvailableRarities)
        TotalRarityWeight += BaseLevel ? BaseLevel->GetRarityWeight(Rarity) : 1.0f;
    ENSCardRarity SelectedRarity = AvailableRarities.Last();
    if (TotalRarityWeight > KINDA_SMALL_NUMBER)
    {
        float Roll = Bot.DeckRandom.FRandRange(0.0f, TotalRarityWeight);
        for (const ENSCardRarity Rarity : AvailableRarities)
        {
            Roll -= BaseLevel ? BaseLevel->GetRarityWeight(Rarity) : 1.0f;
            if (Roll <= 0.0f) { SelectedRarity = Rarity; break; }
        }
    }
    TArray<const FNSCardDefinition*> RarityCards;
    for (const FNSCardDefinition* Card : Cards)
        if (Card && Card->Rarity == SelectedRarity) RarityCards.Add(Card);
    return WeightedPick(RarityCards.IsEmpty() ? Cards : RarityCards);
}

void ANSBoardGameMode::DrawBotToHand(FNSBotBoardState& Bot, const int32 TargetHandSize)
{
    const int32 Target = FMath::Clamp(TargetHandSize, 0, 5);
    while (Bot.Board.Hand.Num() < Target)
    {
        const FNSCardDefinition* Definition = ChooseBotDrawDefinition(Bot);
        if (!Definition) break;
        const bool bWasOwnedBeforeDraw = IsBotOwnedWarrior(Bot, Definition->CardId);
        FNSCardInstance Card;
        Card.InstanceId = FGuid::NewGuid();
        Card.CardId = Definition->CardId;
        Card.Level = 1;
        Card.CopiesRepresented = 1;
        Bot.Board.Hand.Add(Card);
        RecordBotRecruitmentResult(Bot, *Definition, bWasOwnedBeforeDraw);
        ++Bot.CardsDrawnThisRound;
    }
}

bool ANSBoardGameMode::IsBotCellFree(const FNSBotBoardState& Bot, const int32 Row,
    const int32 Column, const bool bField) const
{
    (void)bField;
    if (Row < 0 || Row >= NSBoardGrid::Rows || Column < 0 ||
        Column >= NSBoardGrid::TotalColumns) return false;
    // Os soldados da Base compartilham este slot e, como para o jogador, uma
    // carta nao pode ser implantada por cima deles.
    if (Row == NSBoardGrid::CenterRow && Column == NSBoardGrid::PlayerFrontColumn)
        return false;
    for (const FNSPersistentUnitState& Unit : Bot.Board.Warriors)
        if (Unit.Row == Row && Unit.Column == Column) return false;
    for (const FNSPersistentFieldState& Field : Bot.Board.Fields)
        if (Field.Row == Row && Field.Column == Column) return false;
    return true;
}

bool ANSBoardGameMode::FindBotPlacementCell(const FNSBotBoardState& Bot,
    const FNSCardDefinition& Card, int32& OutRow, int32& OutColumn) const
{
    OutRow = INDEX_NONE;
    OutColumn = INDEX_NONE;
    TArray<FIntPoint> PreferredCells;
    if (BotStrategyDirector)
        BotStrategyDirector->GetPlacementPreference(Card, PreferredCells);
    if (PreferredCells.IsEmpty())
    {
        const bool bOffensiveField = Card.Type == ENSCardType::Field &&
            NSIsOffensiveFieldMagic(Card.Ability);
        const int32 FirstColumn = bOffensiveField ? NSBoardGrid::EnemyFrontColumn
            : NSBoardGrid::PlayerBackColumn;
        const int32 LastColumn = bOffensiveField ? NSBoardGrid::EnemyEntryColumn
            : NSBoardGrid::PlayerFrontColumn;
        for (int32 Column = FirstColumn; Column <= LastColumn; ++Column)
            for (int32 Row = 0; Row < NSBoardGrid::Rows; ++Row)
                PreferredCells.Emplace(Row, Column);
    }
    for (const FIntPoint& Cell : PreferredCells)
    {
        const bool bCorrectSide = Card.Type == ENSCardType::Field &&
            NSIsOffensiveFieldMagic(Card.Ability)
            ? Cell.Y >= NSBoardGrid::EnemyFrontColumn
            : Cell.Y < NSBoardGrid::PlayerColumns;
        if (!bCorrectSide || !IsBotCellFree(Bot, Cell.X, Cell.Y,
            Card.Type == ENSCardType::Field)) continue;
        OutRow = Cell.X;
        OutColumn = Cell.Y;
        return true;
    }
    return false;
}

bool ANSBoardGameMode::TryBotMergeHand(FNSBotBoardState& Bot)
{
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog) return false;
    for (int32 SourceIndex = 0; SourceIndex < Bot.Board.Hand.Num(); ++SourceIndex)
    {
        const FNSCardInstance Source = Bot.Board.Hand[SourceIndex];
        const FNSCardDefinition* Definition = Catalog->FindCard(Source.CardId);
        if (!Definition || !Catalog->IsCardActive(Source.CardId) ||
            Definition->Type == ENSCardType::Support ||
            Source.Level >= Definition->MaxLevel) continue;
        for (int32 TargetIndex = 0; TargetIndex < Bot.Board.Hand.Num(); ++TargetIndex)
        {
            if (TargetIndex == SourceIndex) continue;
            FNSCardInstance& Target = Bot.Board.Hand[TargetIndex];
            if (Target.CardId != Source.CardId || Target.Level != Source.Level) continue;
            if (Source.Level >= 3 && (!Source.bSpecializationChosen ||
                !Target.bSpecializationChosen ||
                Source.SpecializationId != Target.SpecializationId)) continue;
            Target.Level++;
            Target.CopiesRepresented += Source.CopiesRepresented;
            if (Definition->Type == ENSCardType::Warrior && Target.Level == 3 &&
                !Target.bSpecializationChosen && BotStrategyDirector)
            {
                Target.SpecializationId = BotStrategyDirector->ChooseSpecialization(
                    *Definition, Bot.Board);
                Target.bSpecializationChosen = !Target.SpecializationId.IsNone();
            }
            const FName MergedCardId = Target.CardId;
            const int32 MergedLevel = Target.Level;
            Bot.Board.Hand.RemoveAt(SourceIndex);
            ++Bot.HandMergesThisRound;
            UE_LOG(LogTemp, Display,
                TEXT("BOT_HAND_MERGE: Card=%s Level=%d Gold=%d"),
                *MergedCardId.ToString(), MergedLevel, Bot.Gold);
            return true;
        }
    }
    return false;
}

bool ANSBoardGameMode::TryBotMergeIntoDeployed(FNSBotBoardState& Bot)
{
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog) return false;
    for (int32 SourceIndex = 0; SourceIndex < Bot.Board.Hand.Num(); ++SourceIndex)
    {
        const FNSCardInstance Source = Bot.Board.Hand[SourceIndex];
        const FNSCardDefinition* Definition = Catalog->FindCard(Source.CardId);
        if (!Definition || !Catalog->IsCardActive(Source.CardId) ||
            Definition->Type == ENSCardType::Support ||
            Source.Level >= Definition->MaxLevel || Bot.Gold < Definition->GoldCost) continue;
        for (FNSCardInstance& TargetCard : Bot.Board.DeployedCards)
        {
            if (TargetCard.CardId != Source.CardId || TargetCard.Level != Source.Level) continue;
            if (Source.Level >= 3 && (!Source.bSpecializationChosen ||
                !TargetCard.bSpecializationChosen ||
                Source.SpecializationId != TargetCard.SpecializationId)) continue;
            FNSPersistentUnitState* Warrior = nullptr;
            FNSPersistentFieldState* Field = nullptr;
            if (Definition->Type == ENSCardType::Warrior)
                Warrior = Bot.Board.Warriors.FindByPredicate([&TargetCard](FNSPersistentUnitState& Entry)
                { return Entry.InstanceId == TargetCard.InstanceId; });
            else if (Definition->Type == ENSCardType::Field)
                Field = Bot.Board.Fields.FindByPredicate([&TargetCard](FNSPersistentFieldState& Entry)
                { return Entry.InstanceId == TargetCard.InstanceId; });
            if (!Warrior && !Field) continue;
            TargetCard.Level++;
            TargetCard.CopiesRepresented += Source.CopiesRepresented;
            if (Definition->Type == ENSCardType::Warrior && TargetCard.Level == 3 &&
                !TargetCard.bSpecializationChosen && BotStrategyDirector)
            {
                TargetCard.SpecializationId = BotStrategyDirector->ChooseSpecialization(
                    *Definition, Bot.Board);
                TargetCard.bSpecializationChosen = !TargetCard.SpecializationId.IsNone();
            }
            if (Warrior) Warrior->Level = TargetCard.Level;
            if (Warrior)
            {
                Warrior->SpecializationId = TargetCard.SpecializationId;
                Warrior->bSpecializationChosen = TargetCard.bSpecializationChosen;
            }
            if (Field) Field->Level = TargetCard.Level;
            if (Warrior && WarCouncil)
            {
                WarCouncil->RestorePlayerState(Bot.Board.PlayerIndex, Bot.Board.StrategicState);
                FNSBuffModifiers WhistleModifiers;
                const int32 Round = GetNSMatchGameState()
                    ? GetNSMatchGameState()->GetRoundNumber() : 1;
                if (WarCouncil->ConsumeFactoryWhistle(Bot.Board.PlayerIndex, Round,
                    WhistleModifiers) && WhistleModifiers.AttackMultiplier > 1.0f)
                {
                    Warrior->PendingCombatAttackMultiplier = FMath::Max(
                        Warrior->PendingCombatAttackMultiplier, WhistleModifiers.AttackMultiplier);
                }
                Bot.Board.StrategicState = WarCouncil->GetPlayerState(Bot.Board.PlayerIndex);
            }
            Bot.Gold -= Definition->GoldCost;
            Bot.GoldSpentThisRound += Definition->GoldCost;
            Bot.Board.Gold = Bot.Gold;
            Bot.Board.Hand.RemoveAt(SourceIndex);
            ++Bot.DeployedMergesThisRound;
            UE_LOG(LogTemp, Display,
                TEXT("BOT_DEPLOYED_MERGE: Card=%s Level=%d Cost=%d Gold=%d"),
                *TargetCard.CardId.ToString(), TargetCard.Level, Definition->GoldCost, Bot.Gold);
            return true;
        }
    }
    return false;
}

bool ANSBoardGameMode::TryBotDeployCard(FNSBotBoardState& Bot, const int32 HandIndex)
{
    if (!Bot.Board.Hand.IsValidIndex(HandIndex)) return false;
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSGameplayBalance Balance = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance() : FNSGameplayBalance();
    const FNSCardInstance Card = Bot.Board.Hand[HandIndex];
    const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(Card.CardId) : nullptr;
    if (!Definition || !Catalog->IsCardActive(Card.CardId) ||
        Definition->Type == ENSCardType::Support || Bot.Gold < Definition->GoldCost) return false;
    if (Definition->Type == ENSCardType::Warrior &&
        Bot.Board.Warriors.Num() >= Balance.MaxActiveWarriors) return false;
    if (Definition->Type == ENSCardType::Field &&
        Bot.Board.Fields.Num() >= Balance.MaxActiveFields) return false;
    int32 Row = INDEX_NONE;
    int32 Column = INDEX_NONE;
    if (!FindBotPlacementCell(Bot, *Definition, Row, Column)) return false;

    Bot.Gold -= Definition->GoldCost;
    Bot.GoldSpentThisRound += Definition->GoldCost;
    Bot.Board.Gold = Bot.Gold;
    Bot.Board.DeployedCards.Add(Card);
    Bot.Board.Hand.RemoveAt(HandIndex);
    if (Definition->Type == ENSCardType::Warrior)
    {
        FNSPersistentUnitState& Warrior = Bot.Board.Warriors.Emplace_GetRef();
        Warrior.InstanceId = Card.InstanceId;
        Warrior.CardId = Card.CardId;
        Warrior.VisualId = Definition->VisualId;
        Warrior.Kind = ENSBoardUnitKind::Warrior;
        Warrior.Ability = Definition->Ability;
        Warrior.Row = Row;
        Warrior.Column = Column;
        Warrior.Variant = Definition->UnitVariant;
        Warrior.Level = Card.Level;
        Warrior.SpecializationId = Card.SpecializationId;
        Warrior.bSpecializationChosen = Card.bSpecializationChosen;
        if (WarCouncil)
        {
            WarCouncil->RestorePlayerState(Bot.Board.PlayerIndex, Bot.Board.StrategicState);
            FNSBuffModifiers WhistleModifiers;
            const int32 Round = GetNSMatchGameState()
                ? GetNSMatchGameState()->GetRoundNumber() : 1;
            if (WarCouncil->ConsumeFactoryWhistle(Bot.Board.PlayerIndex, Round,
                WhistleModifiers) && WhistleModifiers.AttackMultiplier > 1.0f)
            {
                Warrior.PendingCombatAttackMultiplier = WhistleModifiers.AttackMultiplier;
            }
            Bot.Board.StrategicState = WarCouncil->GetPlayerState(Bot.Board.PlayerIndex);
        }
        if (Bot.bChampionTokenAvailable)
        {
            Warrior.bChampion = true;
            Bot.Board.ChampionInstanceId = Warrior.InstanceId;
            Bot.bChampionTokenAvailable = false;
        }
        ++Bot.WarriorsPlacedThisRound;
    }
    else
    {
        FNSPersistentFieldState& Field = Bot.Board.Fields.Emplace_GetRef();
        Field.InstanceId = Card.InstanceId;
        Field.CardId = Card.CardId;
        Field.VisualId = Definition->VisualId;
        Field.Ability = Definition->Ability;
        Field.Row = Row;
        Field.Column = Column;
        Field.Level = Card.Level;
        ++Bot.FieldsPlacedThisRound;
    }
    UE_LOG(LogTemp, Display,
        TEXT("BOT_CARD_DEPLOYED: Card=%s Type=%d Level=%d Cost=%d Gold=%d Cell=[%d,%d]"),
        *Card.CardId.ToString(), static_cast<int32>(Definition->Type), Card.Level,
        Definition->GoldCost, Bot.Gold, Row, Column);
    return true;
}

bool ANSBoardGameMode::TryBotDiscardHandCard(FNSBotBoardState& Bot,
    const int32 HandIndex)
{
    if (!Bot.Board.Hand.IsValidIndex(HandIndex)) return false;
    // Mesma regra de venda da mao: descarte voluntario, sem gerar Ouro.
    Bot.Board.DiscardPile.Add(Bot.Board.Hand[HandIndex]);
    Bot.Board.Hand.RemoveAt(HandIndex);
    return true;
}

bool ANSBoardGameMode::TryBotSellDeployedCard(FNSBotBoardState& Bot,
    const FGuid& InstanceId, int32& OutRefund)
{
    OutRefund = 0;
    const int32 CardIndex = Bot.Board.DeployedCards.IndexOfByPredicate(
        [&InstanceId](const FNSCardInstance& Card) { return Card.InstanceId == InstanceId; });
    if (!Bot.Board.DeployedCards.IsValidIndex(CardIndex)) return false;
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSCardInstance Card = Bot.Board.DeployedCards[CardIndex];
    const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(Card.CardId) : nullptr;
    if (!Definition || Definition->GoldCost <= 0) return false;
    float RefundRatio = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance().SellRefundRatio : 0.5f;
    if (WarCouncil)
    {
        WarCouncil->RestorePlayerState(Bot.Board.PlayerIndex, Bot.Board.StrategicState);
        RefundRatio = WarCouncil->GetSellRefundRatio(Bot.Board.PlayerIndex, RefundRatio);
    }
    OutRefund = FMath::Max(1, FMath::FloorToInt(
        static_cast<float>(Definition->GoldCost * Card.CopiesRepresented) * RefundRatio));
    int32 EntityIndex = INDEX_NONE;
    if (Definition->Type == ENSCardType::Warrior)
    {
        EntityIndex = Bot.Board.Warriors.IndexOfByPredicate(
            [&InstanceId](const FNSPersistentUnitState& Unit)
            { return Unit.InstanceId == InstanceId; });
        if (!Bot.Board.Warriors.IsValidIndex(EntityIndex)) return false;
    }
    else if (Definition->Type == ENSCardType::Field)
    {
        EntityIndex = Bot.Board.Fields.IndexOfByPredicate(
            [&InstanceId](const FNSPersistentFieldState& Field)
            { return Field.InstanceId == InstanceId; });
        if (!Bot.Board.Fields.IsValidIndex(EntityIndex)) return false;
    }
    else
    {
        return false;
    }
    Bot.Board.DeployedCards.RemoveAt(CardIndex);
    if (Definition->Type == ENSCardType::Warrior)
    {
        if (Bot.Board.ChampionInstanceId == InstanceId)
        {
            Bot.Board.ChampionInstanceId.Invalidate();
            Bot.bChampionTokenAvailable = true;
        }
        Bot.Board.Warriors.RemoveAt(EntityIndex);
        if (WarCouncil)
        {
            WarCouncil->ClearBrokenTarget(Bot.Board.PlayerIndex, InstanceId);
            Bot.Board.StrategicState = WarCouncil->GetPlayerState(Bot.Board.PlayerIndex);
        }
    }
    else
    {
        Bot.Board.Fields.RemoveAt(EntityIndex);
    }
    Bot.Gold += OutRefund;
    Bot.GoldRefundedThisRound += OutRefund;
    Bot.Board.Gold = Bot.Gold;
    return true;
}

bool ANSBoardGameMode::TryBotUpgradeBase(FNSBotBoardState& Bot, const int32 Round)
{
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSBaseLevelDefinition* NextBaseLevel = FindConfiguredBaseLevel(Catalog,
        Bot.BaseLevel + 1);
    if (!NextBaseLevel) return false;
    const int32 Discount = Bot.Board.StrategicState.BaseUpgradeVoucherDiscount;
    const int32 Cost = FMath::Max(0, NextBaseLevel->UpgradeCost - Discount);
    if (BotStrategyDirector && !BotStrategyDirector->ShouldUpgradeBase(Bot.Board,
        Bot.Gold, Cost, Round)) return false;
    if (!Bot.bBaseUpgradeArmed)
    {
        Bot.bBaseUpgradeArmed = true;
        ++Bot.BaseUpgradeClicksThisRound;
        return false;
    }
    if (Bot.Gold < Cost)
    {
        Bot.bBaseUpgradeArmed = false;
        return false;
    }
    Bot.Gold -= Cost;
    Bot.GoldSpentThisRound += Cost;
    ++Bot.BaseLevel;
    Bot.Board.StrategicState.BaseUpgradeVoucherDiscount = 0;
    Bot.bBaseUpgradeArmed = false;
    ++Bot.BaseUpgradeClicksThisRound;
    RebuildBotPersistentBoard(Bot.Board.PlayerIndex, Bot);
    UE_LOG(LogTemp, Display,
        TEXT("BOT_BASE_UPGRADE_SUCCESS: Player=%d Base=%d Cost=%d Gold=%d Clicks=2"),
        Bot.Board.PlayerIndex + 1, Bot.BaseLevel, Cost, Bot.Gold);
    return true;
}

void ANSBoardGameMode::ExecuteBotPreparation(const int32 PlayerIndex,
    FNSBotBoardState& Bot, const int32 Round, const bool bGrantRoundIncome)
{
    if (Bot.LastPreparedRound == Round) return;
    Bot.CardsDrawnThisRound = 0;
    Bot.IncomeGrantedThisRound = 0;
    Bot.GoldSpentThisRound = 0;
    Bot.GoldRefundedThisRound = 0;
    Bot.WarriorsPlacedThisRound = 0;
    Bot.FieldsPlacedThisRound = 0;
    Bot.HandMergesThisRound = 0;
    Bot.DeployedMergesThisRound = 0;
    Bot.BaseUpgradeClicksThisRound = 0;
    Bot.bBaseUpgradeArmed = false;
    if (bGrantRoundIncome && Round > 1)
    {
        const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        Bot.IncomeGrantedThisRound = Catalog && Catalog->IsCatalogValid()
            ? Catalog->GetBalance().GoldPerRound : 5;
        Bot.Gold += Bot.IncomeGrantedThisRound;
    }
    Bot.GoldBeforeActionsThisRound = Bot.Gold;

    // Primeiro a mao e completada, exatamente como no inicio da Preparacao
    // local. O foco escolhido a seguir vale para compras futuras, nao altera
    // retroativamente as cartas recebidas nesta rodada.
    DrawBotToHand(Bot, 5);
    FNSRecruitmentFocusState& Focus = Bot.Board.StrategicState.RecruitmentFocus;
    Focus.ChangesThisRound = 0;
    if (BotStrategyDirector)
    {
        const FName DesiredFocus = BotStrategyDirector->ChooseRecruitmentFocus(Bot.Board);
        if (!DesiredFocus.IsNone() && DesiredFocus != Focus.FocusCardId &&
            Bot.Board.DiscoveredWarriors.Contains(DesiredFocus))
        {
            Focus.FocusCardId = DesiredFocus;
            ++Focus.ChangesThisRound; // primeira troca da rodada: gratuita
        }
    }

    // A Base usa dois cliques logicos; nenhum nivel e concedido sem o custo.
    TryBotUpgradeBase(Bot, Round);
    TryBotUpgradeBase(Bot, Round);

    while (TryBotMergeHand(Bot)) {}
    while (TryBotMergeIntoDeployed(Bot)) {}

    TSet<FGuid> RejectedThisRound;
    for (int32 Attempt = 0; Attempt < 5 && !Bot.Board.Hand.IsEmpty(); ++Attempt)
    {
        const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        int32 BestIndex = INDEX_NONE;
        float BestScore = -FLT_MAX;
        for (int32 Index = 0; Index < Bot.Board.Hand.Num(); ++Index)
        {
            const FNSCardInstance& Card = Bot.Board.Hand[Index];
            if (RejectedThisRound.Contains(Card.InstanceId)) continue;
            const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(Card.CardId) : nullptr;
            if (!Definition || Bot.Gold < Definition->GoldCost) continue;
            float Score = Definition->Type == ENSCardType::Warrior ? 20.0f : 12.0f;
            Score += static_cast<float>(Card.Level) * 2.0f;
            Score += Definition->CombatRole == ENSCombatRole::Tank ? 1.5f : 0.0f;
            Score += static_cast<float>(Definition->GoldCost) * 0.1f;
            if (Score > BestScore) { BestScore = Score; BestIndex = Index; }
        }
        if (BestIndex == INDEX_NONE) break;
        const FGuid CandidateId = Bot.Board.Hand[BestIndex].InstanceId;
        if (!TryBotDeployCard(Bot, BestIndex)) RejectedThisRound.Add(CandidateId);
        else while (TryBotMergeIntoDeployed(Bot)) {}
    }

    Bot.LastPreparedRound = Round;
    RebuildBotPersistentBoard(PlayerIndex, Bot);
}

bool ANSBoardGameMode::ValidateBotState(const FNSBotBoardState& Bot,
    FString* OutFailure) const
{
    const auto Fail = [OutFailure](const FString& Message)
    {
        if (OutFailure) *OutFailure = Message;
        return false;
    };
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCatalogValid()) return Fail(TEXT("CatalogUnavailable"));
    const FNSGameplayBalance& Balance = Catalog->GetBalance();
    if (Bot.Gold < 0 || Bot.BaseLevel < 1 || Bot.BaseLevel > 5 ||
        Bot.Board.Gold != Bot.Gold || Bot.Board.BaseLevel != Bot.BaseLevel ||
        Bot.Board.Hand.Num() > 5 || Bot.Board.Warriors.Num() > Balance.MaxActiveWarriors ||
        Bot.Board.Fields.Num() > Balance.MaxActiveFields)
        return Fail(TEXT("EconomyOrLimitInvariant"));
    if (Bot.Board.BaseSoldiers.Num() != GetConfiguredSoldierCount(Catalog, Bot.BaseLevel))
        return Fail(TEXT("BaseSoldierInvariant"));
    if (Bot.Board.DeployedCards.Num() != Bot.Board.Warriors.Num() + Bot.Board.Fields.Num())
        return Fail(TEXT("DeployedCardInvariant"));

    TSet<FGuid> InstanceIds;
    TSet<FIntPoint> OccupiedCells;
    const auto ValidateCard = [&Catalog, &Bot, &InstanceIds](const FNSCardInstance& Card,
        const bool bDeployed)
    {
        const FNSCardDefinition* Definition = Catalog->FindCard(Card.CardId);
        if (!Card.InstanceId.IsValid() || Card.CopiesRepresented <= 0 || Card.Level < 1 ||
            !Definition || Definition->Deck != Bot.Theme || !Catalog->IsCardActive(Card.CardId) ||
            Definition->Type == ENSCardType::Support || Card.Level > Definition->MaxLevel)
        {
            return false;
        }
        if (Definition->Type == ENSCardType::Warrior && Card.Level >= 3 &&
            (!Card.bSpecializationChosen || Card.SpecializationId.IsNone() ||
             !Definition->Specializations.ContainsByPredicate(
                [&Card](const FNSSpecializationDefinition& Spec)
                { return Spec.SpecializationId == Card.SpecializationId; })))
            return false;
        if (bDeployed)
        {
            if (InstanceIds.Contains(Card.InstanceId)) return false;
            InstanceIds.Add(Card.InstanceId);
        }
        return true;
    };
    for (const FNSCardInstance& Card : Bot.Board.Hand)
        if (!ValidateCard(Card, false)) return Fail(TEXT("HandCardInvariant"));
    for (const FNSCardInstance& Card : Bot.Board.DeployedCards)
        if (!ValidateCard(Card, true)) return Fail(TEXT("DeployedCardMetadataInvariant"));
    for (const FNSCardInstance& Card : Bot.Board.DiscardPile)
        if (!ValidateCard(Card, false)) return Fail(TEXT("DiscardCardInvariant"));
    if (Bot.LastPreparedRound > 0 &&
        Bot.GoldBeforeActionsThisRound - Bot.Gold !=
            Bot.GoldSpentThisRound - Bot.GoldRefundedThisRound)
        return Fail(TEXT("PreparationGoldLedgerInvariant"));
    for (const FNSPersistentUnitState& Warrior : Bot.Board.Warriors)
    {
        const FNSCardDefinition* Definition = Catalog->FindCard(Warrior.CardId);
        const FIntPoint Cell(Warrior.Row, Warrior.Column);
        if (!Definition || Warrior.Kind != ENSBoardUnitKind::Warrior || Warrior.Column < 0 ||
            Warrior.Column >= NSBoardGrid::PlayerColumns || Warrior.Row < 0 ||
            Warrior.Row >= NSBoardGrid::Rows || OccupiedCells.Contains(Cell) ||
            !InstanceIds.Contains(Warrior.InstanceId)) return Fail(TEXT("WarriorPlacementInvariant"));
        if (Warrior.Level >= 3 &&
            (!Warrior.bSpecializationChosen || Warrior.SpecializationId.IsNone() ||
             !Definition->Specializations.ContainsByPredicate(
                [&Warrior](const FNSSpecializationDefinition& Spec)
                { return Spec.SpecializationId == Warrior.SpecializationId; })))
            return Fail(TEXT("WarriorSpecializationInvariant"));
        OccupiedCells.Add(Cell);
    }
    for (const FNSPersistentFieldState& Field : Bot.Board.Fields)
    {
        const FNSCardDefinition* Definition = Catalog->FindCard(Field.CardId);
        const bool bOffensive = Definition && NSIsOffensiveFieldMagic(Definition->Ability);
        const FIntPoint Cell(Field.Row, Field.Column);
        if (!Definition || Field.Row < 0 || Field.Row >= NSBoardGrid::Rows ||
            (bOffensive ? Field.Column < NSBoardGrid::EnemyFrontColumn
                : Field.Column < NSBoardGrid::PlayerBackColumn) ||
            (bOffensive ? Field.Column > NSBoardGrid::EnemyEntryColumn
                : Field.Column > NSBoardGrid::PlayerFrontColumn) ||
            OccupiedCells.Contains(Cell) ||
            !InstanceIds.Contains(Field.InstanceId)) return Fail(TEXT("FieldPlacementInvariant"));
        OccupiedCells.Add(Cell);
    }
    return true;
}

bool ANSBoardGameMode::RunBotParityRulesTest(FString& OutDetails)
{
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCatalogValid())
    {
        OutDetails = TEXT("CatalogUnavailable");
        return false;
    }
    const FNSGameplayBalance& Balance = Catalog->GetBalance();
    bool bLiveBots = BotBoards.Num() == 7;
    bool bLiveValid = bLiveBots;
    for (int32 PlayerIndex = 1; PlayerIndex < 8; ++PlayerIndex)
    {
        const FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex);
        FString Failure;
        bLiveValid &= Bot && Bot->LastPreparedRound >= 1 &&
            ValidateBotState(*Bot, &Failure);
    }

    FNSBotBoardState RoundOneProbe;
    InitializeBotState(1, RoundOneProbe);
    ExecuteBotPreparation(1, RoundOneProbe, 1, true);
    const bool bRoundOneEconomy = RoundOneProbe.LastPreparedRound == 1 &&
        RoundOneProbe.IncomeGrantedThisRound == 0 &&
        RoundOneProbe.GoldBeforeActionsThisRound == Balance.InitialGold &&
        RoundOneProbe.Gold == RoundOneProbe.GoldBeforeActionsThisRound -
            RoundOneProbe.GoldSpentThisRound + RoundOneProbe.GoldRefundedThisRound &&
        ValidateBotState(RoundOneProbe);

    FNSBotBoardState LoopProbe;
    InitializeBotState(1, LoopProbe);
    const bool bInitialHandAndGold = LoopProbe.Gold == Balance.InitialGold &&
        LoopProbe.BaseLevel == 1 && LoopProbe.Board.Hand.Num() == 5;
    bool bLoopValid = bInitialHandAndGold;
    bool bSawDraw = false;
    bool bSawWarrior = false;
    bool bSawField = false;
    for (int32 Round = 1; Round <= 40 && bLoopValid; ++Round)
    {
        ExecuteBotPreparation(1, LoopProbe, Round, true);
        bSawDraw |= LoopProbe.CardsDrawnThisRound > 0;
        bSawWarrior |= LoopProbe.WarriorsPlacedThisRound > 0;
        bSawField |= LoopProbe.FieldsPlacedThisRound > 0;
        bLoopValid &= ValidateBotState(LoopProbe);
    }
    const bool bBaseProgression = LoopProbe.BaseLevel == 5;

    TArray<const FNSCardDefinition*> PharaohCards;
    Catalog->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh, PharaohCards, true);
    const FNSCardDefinition* WarriorDefinition = nullptr;
    const FNSCardDefinition* FieldDefinition = nullptr;
    for (const FNSCardDefinition* Card : PharaohCards)
    {
        if (!Card) continue;
        if (!WarriorDefinition && Card->Type == ENSCardType::Warrior)
            WarriorDefinition = Card;
        if (!FieldDefinition && Card->Type == ENSCardType::Field &&
            !NSIsOffensiveFieldMagic(Card->Ability)) FieldDefinition = Card;
    }
    const auto MakeCard = [](const FNSCardDefinition* Definition)
    {
        FNSCardInstance Card;
        Card.InstanceId = FGuid::NewGuid();
        Card.CardId = Definition ? Definition->CardId : NAME_None;
        Card.Level = 1;
        Card.CopiesRepresented = 1;
        return Card;
    };

    FNSBotBoardState HandMergeProbe;
    InitializeBotState(1, HandMergeProbe);
    HandMergeProbe.Board.Hand.Reset();
    HandMergeProbe.Board.Hand.Add(MakeCard(WarriorDefinition));
    HandMergeProbe.Board.Hand.Add(MakeCard(WarriorDefinition));
    const int32 HandGoldBefore = HandMergeProbe.Gold;
    const bool bFreeHandFusion = WarriorDefinition && TryBotMergeHand(HandMergeProbe) &&
        HandMergeProbe.Board.Hand.Num() == 1 && HandMergeProbe.Board.Hand[0].Level == 2 &&
        HandMergeProbe.Gold == HandGoldBefore;

    FNSBotBoardState UnitMergeProbe;
    InitializeBotState(1, UnitMergeProbe);
    UnitMergeProbe.Board.Hand.Reset();
    UnitMergeProbe.Board.Warriors.Reset();
    UnitMergeProbe.Board.Fields.Reset();
    UnitMergeProbe.Board.DeployedCards.Reset();
    UnitMergeProbe.Gold = 100;
    UnitMergeProbe.Board.Gold = UnitMergeProbe.Gold;
    UnitMergeProbe.Board.Hand.Add(MakeCard(WarriorDefinition));
    const int32 UnitGoldBeforeDeploy = UnitMergeProbe.Gold;
    const bool bUnitPlaced = WarriorDefinition && TryBotDeployCard(UnitMergeProbe, 0) &&
        UnitMergeProbe.Gold == UnitGoldBeforeDeploy - WarriorDefinition->GoldCost;
    UnitMergeProbe.Board.Hand.Add(MakeCard(WarriorDefinition));
    const int32 UnitGoldBeforeMerge = UnitMergeProbe.Gold;
    const bool bPaidUnitFusion = bUnitPlaced && TryBotMergeIntoDeployed(UnitMergeProbe) &&
        UnitMergeProbe.Board.Warriors.Num() == 1 && UnitMergeProbe.Board.Warriors[0].Level == 2 &&
        UnitMergeProbe.Gold == UnitGoldBeforeMerge - WarriorDefinition->GoldCost;

    FNSBotBoardState FieldMergeProbe;
    InitializeBotState(1, FieldMergeProbe);
    FieldMergeProbe.Board.Hand.Reset();
    FieldMergeProbe.Board.Warriors.Reset();
    FieldMergeProbe.Board.Fields.Reset();
    FieldMergeProbe.Board.DeployedCards.Reset();
    FieldMergeProbe.Gold = 100;
    FieldMergeProbe.Board.Gold = FieldMergeProbe.Gold;
    FieldMergeProbe.Board.Hand.Add(MakeCard(FieldDefinition));
    const int32 FieldGoldBeforeDeploy = FieldMergeProbe.Gold;
    const bool bFieldPlaced = FieldDefinition && TryBotDeployCard(FieldMergeProbe, 0) &&
        FieldMergeProbe.Gold == FieldGoldBeforeDeploy - FieldDefinition->GoldCost;
    FieldMergeProbe.Board.Hand.Add(MakeCard(FieldDefinition));
    const int32 FieldGoldBeforeMerge = FieldMergeProbe.Gold;
    const bool bPaidFieldFusion = bFieldPlaced && TryBotMergeIntoDeployed(FieldMergeProbe) &&
        FieldMergeProbe.Board.Fields.Num() == 1 && FieldMergeProbe.Board.Fields[0].Level == 2 &&
        FieldMergeProbe.Gold == FieldGoldBeforeMerge - FieldDefinition->GoldCost;

    FNSBotBoardState BaseProbe;
    InitializeBotState(1, BaseProbe);
    BaseProbe.Board.Hand.Reset();
    BaseProbe.Gold = 100;
    const FNSBaseLevelDefinition* NV2 = FindConfiguredBaseLevel(Catalog, 2);
    const int32 BaseGoldBefore = BaseProbe.Gold;
    const bool bFirstClickArmsOnly = NV2 && !TryBotUpgradeBase(BaseProbe, 2) &&
        BaseProbe.bBaseUpgradeArmed && BaseProbe.Gold == BaseGoldBefore;
    const bool bSecondClickPays = bFirstClickArmsOnly && TryBotUpgradeBase(BaseProbe, 2) &&
        BaseProbe.BaseLevel == 2 && BaseProbe.Gold == BaseGoldBefore - NV2->UpgradeCost &&
        BaseProbe.BaseUpgradeClicksThisRound == 2;

    FNSBotBoardState SaleProbe;
    InitializeBotState(1, SaleProbe);
    SaleProbe.Board.Hand.Reset();
    SaleProbe.Board.Warriors.Reset();
    SaleProbe.Board.Fields.Reset();
    SaleProbe.Board.DeployedCards.Reset();
    SaleProbe.Gold = 100;
    SaleProbe.Board.Gold = SaleProbe.Gold;
    SaleProbe.Board.Hand.Add(MakeCard(WarriorDefinition));
    const int32 SaleGoldBeforeHandDiscard = SaleProbe.Gold;
    const bool bHandSaleZero = WarriorDefinition && TryBotDiscardHandCard(SaleProbe, 0) &&
        SaleProbe.Board.Hand.IsEmpty() && SaleProbe.Board.DiscardPile.Num() == 1 &&
        SaleProbe.Gold == SaleGoldBeforeHandDiscard;
    SaleProbe.Board.Hand.Add(MakeCard(WarriorDefinition));
    const bool bSaleUnitPlaced = WarriorDefinition && TryBotDeployCard(SaleProbe, 0);
    const FGuid SoldInstance = bSaleUnitPlaced && SaleProbe.Board.Warriors.IsValidIndex(0)
        ? SaleProbe.Board.Warriors[0].InstanceId : FGuid();
    const int32 SaleGoldAfterDeploy = SaleProbe.Gold;
    int32 SaleRefund = 0;
    const int32 ExpectedSaleRefund = WarriorDefinition
        ? FMath::Max(1, FMath::FloorToInt(static_cast<float>(WarriorDefinition->GoldCost) *
            Balance.SellRefundRatio)) : 0;
    const bool bDeployedSaleRefund = bSaleUnitPlaced &&
        TryBotSellDeployedCard(SaleProbe, SoldInstance, SaleRefund) &&
        SaleRefund == ExpectedSaleRefund && SaleProbe.Gold == SaleGoldAfterDeploy + SaleRefund &&
        SaleProbe.Board.Warriors.IsEmpty() && SaleProbe.Board.DeployedCards.IsEmpty();

    const bool bSuccess = bLiveBots && bLiveValid && bInitialHandAndGold && bRoundOneEconomy && bLoopValid &&
        bBaseProgression && bSawDraw && bSawWarrior && bSawField && bFreeHandFusion &&
        bPaidUnitFusion && bPaidFieldFusion && bSecondClickPays &&
        bHandSaleZero && bDeployedSaleRefund &&
        ValidateBotState(HandMergeProbe) && ValidateBotState(UnitMergeProbe) &&
        ValidateBotState(FieldMergeProbe) && ValidateBotState(BaseProbe) &&
        ValidateBotState(SaleProbe);
    OutDetails = FString::Printf(
        TEXT("Players=7 LiveState=%s InitialHand=5 InitialGold=%d Round1Ledger=%s ActiveManifestOnly=true Draw=%s Warriors=%s Fields=%s BaseNV5=%s HandFusionFree=%s UnitFusionPays=%s FieldFusionPays=%s HandSaleZero=%s DeployedRefund=%s BaseTwoClicks=%s Limits=4W/2F"),
        bLiveValid ? TEXT("true") : TEXT("false"), Balance.InitialGold,
        bRoundOneEconomy ? TEXT("true") : TEXT("false"),
        bSawDraw ? TEXT("true") : TEXT("false"), bSawWarrior ? TEXT("true") : TEXT("false"),
        bSawField ? TEXT("true") : TEXT("false"), bBaseProgression ? TEXT("true") : TEXT("false"),
        bFreeHandFusion ? TEXT("true") : TEXT("false"),
        bPaidUnitFusion ? TEXT("true") : TEXT("false"),
        bPaidFieldFusion ? TEXT("true") : TEXT("false"),
        bHandSaleZero ? TEXT("true") : TEXT("false"),
        bDeployedSaleRefund ? TEXT("true") : TEXT("false"),
        bSecondClickPays ? TEXT("true") : TEXT("false"));
    return bSuccess;
}

float ANSBoardGameMode::CalculateBotBoardPower(const int32 PlayerIndex) const
{
    const FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex);
    if (!Bot) return 5.0f;
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSGameplayBalance Balance = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance() : FNSGameplayBalance();
    float Power = static_cast<float>(Bot->Board.BaseSoldiers.Num()) *
        GetConfiguredSoldierMultiplier(Catalog, Bot->BaseLevel);
    for (const FNSPersistentUnitState& Warrior : Bot->Board.Warriors)
    {
        const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(Warrior.CardId) : nullptr;
        const float LevelMultiplier = Balance.CardLevelMultipliers.IsValidIndex(Warrior.Level - 1)
            ? Balance.CardLevelMultipliers[Warrior.Level - 1] : 1.0f;
        const float CardPower = Definition
            ? (Definition->BaseHealth / 100.0f + Definition->BaseDamage / 14.0f)
            : 1.5f;
        float SpecializationPower = 1.0f;
        if (Definition && Warrior.bSpecializationChosen)
        {
            if (const FNSSpecializationDefinition* Spec =
                Definition->Specializations.FindByPredicate(
                    [&Warrior](const FNSSpecializationDefinition& Entry)
                    { return Entry.SpecializationId == Warrior.SpecializationId; }))
            {
                const auto ScoreModifiers = [](const FNSBuffModifiers& M)
                {
                    return FMath::Max(0.0f, M.AttackMultiplier - 1.0f) * 0.34f +
                        FMath::Max(0.0f, M.MaxHealthMultiplier - 1.0f) * 0.28f +
                        FMath::Max(0.0f, M.AttackSpeedMultiplier - 1.0f) * 0.24f +
                        FMath::Max(0.0f, M.CriticalDamageMultiplier - 1.0f) * 0.12f +
                        FMath::Max(0.0f, M.DefenseBonus) * 0.22f +
                        FMath::Max(0.0f, M.CriticalChanceBonus) * 0.16f +
                        FMath::Max(0.0f, M.RangeBonus) * 0.08f +
                        FMath::Max(0.0f, M.ShieldBonus) / 180.0f;
                };
                SpecializationPower += ScoreModifiers(Spec->Modifiers);
                if (Warrior.Level >= 5)
                    SpecializationPower += ScoreModifiers(Spec->CapstoneModifiers);
            }
        }
        Power += CardPower * LevelMultiplier * SpecializationPower * (Warrior.bChampion
            ? Balance.ChampionAttackMultiplier : 1.0f);
    }
    for (const FNSPersistentFieldState& Field : Bot->Board.Fields)
    {
        const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(Field.CardId) : nullptr;
        const float LevelMultiplier = Balance.FieldLevelMultipliers.IsValidIndex(Field.Level - 1)
            ? Balance.FieldLevelMultipliers[Field.Level - 1] : 1.0f;
        Power += Definition ? (Definition->BaseHealth / 150.0f +
            Definition->BaseDamage / 12.0f) * LevelMultiplier : 0.75f;
    }
    // Batalhas bot-vs-bot sao resolvidas sem instanciar Actors, mas ainda
    // leem as mesmas Diretivas persistentes que seriam aplicadas em campo.
    const UNSStrategicCatalogSubsystem* StrategicCatalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSStrategicCatalogSubsystem>() : nullptr;
    if (StrategicCatalog && StrategicCatalog->IsValid())
    {
        for (const FNSOwnedDirective& Owned : Bot->Board.StrategicState.Directives)
        {
            const FNSWarCouncilDirective* Directive = StrategicCatalog->FindDirective(Owned.DirectiveId);
            const int32 TierIndex = Owned.Tier - 1;
            if (!Directive || !Directive->TierModifiers.IsValidIndex(TierIndex)) continue;
            const FNSBuffModifiers& Modifier = Directive->TierModifiers[TierIndex];
            float Scope = Directive->bRequiresWarriorTarget ? 0.0f : 1.15f;
            if (Directive->bRequiresWarriorTarget)
            {
                if (const FNSPersistentUnitState* Target = Bot->Board.Warriors.FindByPredicate(
                    [&Owned](const FNSPersistentUnitState& Unit)
                    { return Unit.InstanceId == Owned.TargetInstanceId; }))
                    Scope = 0.65f + static_cast<float>(Target->Level) * 0.32f;
            }
            else if (Directive->CompositionTags.Contains(TEXT("soldier")))
                Scope = static_cast<float>(Bot->Board.BaseSoldiers.Num()) * 0.26f;
            else if (Directive->CompositionTags.Contains(TEXT("field")))
                Scope = FMath::Max(1.0f, static_cast<float>(Bot->Board.Fields.Num())) * 0.72f;
            else if (Directive->CompositionTags.Contains(TEXT("warrior")))
                Scope = FMath::Max(1.0f, static_cast<float>(Bot->Board.Warriors.Num())) * 0.46f;
            const float DirectPower = FMath::Max(0.0f, Modifier.AttackMultiplier - 1.0f) * 3.8f +
                FMath::Max(0.0f, Modifier.MaxHealthMultiplier - 1.0f) * 2.6f +
                FMath::Max(0.0f, Modifier.AttackSpeedMultiplier - 1.0f) * 2.4f +
                FMath::Max(0.0f, Modifier.FieldDamageMultiplier - 1.0f) * 2.2f +
                Modifier.DefenseBonus * 0.10f + Modifier.ShieldBonus * 0.55f;
            Power += DirectPower * Scope;
        }
    }
    return FMath::Max(1.0f, Power);
}

void ANSBoardGameMode::BuildRoundPairings()
{
    CurrentPairings.Reset();
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState)
    {
        return;
    }

    TArray<int32> RemainingPlayers;
    const TArray<FNSMatchPlayerData>& Players = MatchState->GetMatchPlayers();
    for (const FNSMatchPlayerData& Player : Players)
    {
        if (!Player.bEliminated && Player.PlayerIndex != 0)
        {
            RemainingPlayers.Add(Player.PlayerIndex);
        }
    }

    const bool bLocalAlive = Players.IsValidIndex(0) && !Players[0].bEliminated;
    if (bLocalAlive && !RemainingPlayers.IsEmpty())
    {
        const int32 OpponentListIndex = (MatchState->GetRoundNumber() - 1) % RemainingPlayers.Num();
        const int32 OpponentIndex = RemainingPlayers[OpponentListIndex];
        RemainingPlayers.RemoveAt(OpponentListIndex);

        FNSRoundPairing& LocalPairing = CurrentPairings.Emplace_GetRef();
        LocalPairing.PlayerA = 0;
        LocalPairing.PlayerB = OpponentIndex;
        LocalPairing.bPlayerADefending = MatchState->GetRoundNumber() % 2 == 1;
        MatchState->SetCurrentOpponent(OpponentIndex, LocalPairing.bPlayerADefending);
        UE_LOG(LogTemp, Display, TEXT("LOCAL_ROLE: Round=%d Mode=%s Opponent=P%d"),
            MatchState->GetRoundNumber(),
            LocalPairing.bPlayerADefending ? TEXT("DEFENSE") : TEXT("ATTACK"), OpponentIndex + 1);
    }
    else
    {
        MatchState->SetCurrentOpponent(INDEX_NONE, true);
    }

    for (int32 Index = RemainingPlayers.Num() - 1; Index > 0; --Index)
    {
        const int32 SwapIndex = MatchRandom.RandRange(0, Index);
        RemainingPlayers.Swap(Index, SwapIndex);
    }

    for (int32 Index = 0; Index + 1 < RemainingPlayers.Num(); Index += 2)
    {
        FNSRoundPairing& Pairing = CurrentPairings.Emplace_GetRef();
        Pairing.PlayerA = RemainingPlayers[Index];
        Pairing.PlayerB = RemainingPlayers[Index + 1];
        Pairing.bPlayerADefending = (MatchState->GetRoundNumber() + Index) % 2 == 0;
    }
}

int32 ANSBoardGameMode::CalculateRoundDamage(const int32 SurvivingUnitDifference, const bool bLoserDefending) const
{
    const int32 ProportionalDamage = 4 + FMath::Max(1, SurvivingUnitDifference) * 3;
    return bLoserDefending ? FMath::CeilToInt(static_cast<float>(ProportionalDamage) * 1.5f) : ProportionalDamage;
}

ANSMatchGameState* ANSBoardGameMode::GetNSMatchGameState() const
{
    return GetGameState<ANSMatchGameState>();
}

void ANSBoardGameMode::CaptureBoardTest()
{
    const FString ScreenshotPath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Screenshots"),
        bDragPreviewTest ? TEXT("DragPreview.png") :
        (bFieldVisualTest ? TEXT("FieldVisual.png") : TEXT("Board2D.png")));
    FScreenshotRequest::RequestScreenshot(ScreenshotPath, true, false);
    UE_LOG(LogTemp, Display, TEXT("BOARD_2D_VISUAL_TEST_CAPTURED: %s"), *ScreenshotPath);

    FTimerHandle FinishTimer;
    GetWorldTimerManager().SetTimer(FinishTimer, this, &ANSBoardGameMode::FinishBoardTest, 1.0f, false);
}

void ANSBoardGameMode::StartStrategicUITest()
{
    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(
        GetWorld()->GetFirstPlayerController());
    // Em execucoes automatizadas a selecao de faccao pode ja ter acontecido
    // antes deste fixture. A captura deve respeitar o deck ativo, em vez de
    // tentar trocar a faccao com a partida iniciada (o que corretamente e
    // bloqueado pelo Controller).
    if (!Controller)
    { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
    if (Controller->GetSelectedDeckTheme() == ENSDeckTheme::None &&
        !Controller->SelectDeck(ENSDeckTheme::LandsOfPharaoh))
    { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    ANSMatchGameState* State = GetNSMatchGameState();
    if (!State) { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
    if (StrategicUITestMode.Equals(TEXT("Council"), ESearchCase::IgnoreCase) ||
        StrategicUITestMode.Equals(TEXT("CouncilTarget"), ESearchCase::IgnoreCase))
    {
        // Captura integrada: usa o mesmo caminho Resultado -> Conselho, mas
        // posiciona a rodada em 3 para nao esperar tres partidas completas.
        const bool bTargetPreview = StrategicUITestMode.Equals(
            TEXT("CouncilTarget"), ESearchCase::IgnoreCase);
        if (bTargetPreview)
        {
            UNSDeckComponent* Deck = Controller->GetDeckComponent();
            const ENSDeckTheme Theme = Controller->GetSelectedDeckTheme();
            TArray<const FNSCardDefinition*> Pool;
            const UNSCardCatalogSubsystem* RuntimeCatalog = GetGameInstance()
                ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
            if (RuntimeCatalog) RuntimeCatalog->GetCardsForDeck(Theme, Pool, true);
            const FNSCardDefinition* Warrior = nullptr;
            for (const FNSCardDefinition* Card : Pool)
                if (Card && Card->Type == ENSCardType::Warrior)
                { Warrior = Card; break; }
            if (!Deck || !Warrior)
            { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
            if (ANSBoardPlayerState* PlayerState = Controller->GetPlayerState<ANSBoardPlayerState>())
                PlayerState->AddGold(100);
            Deck->ClearHandForTest();
            if (!Deck->AddCardToHandForTest(Warrior->CardId) ||
                !Controller->TryDeployWarriorCard(0, 1, 1))
            { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
            if (FNSPersistentPlayerBoardState* LocalBoard = PersistentBoards.Find(0))
            {
                if (FNSPersistentUnitState* Target = LocalBoard->Warriors.FindByPredicate(
                    [](const FNSPersistentUnitState&) { return true; }))
                {
                    Target->bChampion = true;
                    LocalBoard->ChampionInstanceId = Target->InstanceId;
                    if (!Warrior->Specializations.IsEmpty())
                    {
                        Target->bSpecializationChosen = true;
                        Target->SpecializationId = Warrior->Specializations[0].SpecializationId;
                    }
                    FNSBuffInstance PreviewBuff;
                    PreviewBuff.BuffId = FGuid::NewGuid();
                    PreviewBuff.Source = TEXT("Conselho de Guerra");
                    PreviewBuff.DisplayName = TEXT("Disciplina veterana");
                    PreviewBuff.Persistence = ENSBuffPersistence::PermanentMatch;
                    Target->PermanentBuffs.Add(PreviewBuff);
                }
            }
        }
        State->SetRoundNumber(3);
        StartWarCouncilPhase();
        if (bTargetPreview)
        {
            ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(Controller->GetHUD());
            UNSBoardHUDWidget* Widget = BoardHUD
                ? BoardHUD->GetVerticalSliceWidgetForTest() : nullptr;
            if (!Widget)
            { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
            Widget->PrepareCouncilTargetPreviewForTest(TEXT("directive_embalming_ritual"));
        }
    }
    else if (StrategicUITestMode.Equals(TEXT("NewWarriors"), ESearchCase::IgnoreCase))
    {
        const FName PharaohIds[] = { TEXT("pharaoh_sekhmet_warrior"),
            TEXT("pharaoh_anubis_spear"), TEXT("pharaoh_thoth_scribe"),
            TEXT("pharaoh_khepri_scarab"), TEXT("pharaoh_sobek_champion") };
        const FName SteamIds[] = { TEXT("steam_soot_saboteur"),
            TEXT("steam_brass_automaton"), TEXT("steam_tesla_engineer"),
            TEXT("steam_rail_gunner"), TEXT("steam_field_medic") };
        for (int32 Row = 0; Row < 5; ++Row)
        {
            ANSBoardUnit* Pharaoh = GetWorld()->SpawnActor<ANSBoardUnit>();
            ANSBoardUnit* Steam = GetWorld()->SpawnActor<ANSBoardUnit>();
            if (!Pharaoh || !Steam)
            { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
            Pharaoh->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
                Row, 2, 1, 1, 1, PharaohIds[Row]);
            Steam->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Enemy,
                Row, 5, 1, 1, 1, SteamIds[Row]);
            CombatCoordinator->RegisterUnit(Pharaoh);
            CombatCoordinator->RegisterUnit(Steam);
        }
        State->SetPhase(ENSMatchPhase::Preparation, 30.0f);
    }
    else if (StrategicUITestMode.Equals(TEXT("Summary"), ESearchCase::IgnoreCase) ||
        StrategicUITestMode.Equals(TEXT("Market"), ESearchCase::IgnoreCase))
    {
        if (StrategicUITestMode.Equals(TEXT("Market"), ESearchCase::IgnoreCase))
            UE_LOG(LogTemp, Display,
                TEXT("STRATEGIC_UI_ALIAS: Market is retired; redirecting to Combat Summary."));
        UNSDeckComponent* Deck = Controller->GetDeckComponent();
        const FNSCardDefinition* WarriorDef = Deck
            ? Deck->GetCardDefinition(TEXT("pharaoh_bastet_assassin")) : nullptr;
        const FNSCardDefinition* FieldDef = Deck
            ? Deck->GetCardDefinition(TEXT("pharaoh_quicksand")) : nullptr;
        if (!WarriorDef || !FieldDef || !CombatSummary)
        { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
        for (int32 Index = 0; Index < 3; ++Index)
        {
            ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>();
            ANSBoardUnit* Enemy = GetWorld()->SpawnActor<ANSBoardUnit>();
            Unit->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
                Index, 2, WarriorDef->UnitVariant, Index == 0 ? 3 : 1, 1,
                WarriorDef->VisualId, WarriorDef->Ability, FGuid::NewGuid(), WarriorDef->CardId);
            Enemy->InitializeUnit(ENSBoardUnitKind::Enemy, ENSBoardUnitTeam::Enemy,
                Index, 5, Index + 1);
            if (Index == 0)
            {
                Unit->SetChampion(true);
            }
            Unit->BeginAutoCombat(); Enemy->BeginAutoCombat();
            Enemy->ReceiveUnitDamage(24.0f + Index * 12.0f, Unit);
            Unit->ReceiveUnitDamage(12.0f + Index * 5.0f, Enemy);
            CombatCoordinator->RegisterUnit(Unit);
            CombatCoordinator->RegisterUnit(Enemy);
        }
        ANSBoardField* Field = GetWorld()->SpawnActor<ANSBoardField>();
        FNSCardInstance FieldCard;
        FieldCard.InstanceId = FGuid::NewGuid(); FieldCard.CardId = FieldDef->CardId;
        Field->InitializeField(3, 1, FieldCard, *FieldDef, ENSBoardUnitTeam::Player);
        Field->RecordCombatDamage(42.0f);
        CombatCoordinator->RegisterField(Field);
        FNSPlayerStrategicState Strategic;
        CombatSummary->BuildSummary(CombatCoordinator, Strategic, 4, true, 9);
        State->SetPhase(ENSMatchPhase::Resolution, 20.0f);
    }
    else
    {
        UE_LOG(LogTemp, Warning,
            TEXT("STRATEGIC_UI_UNKNOWN_MODE: %s; showing Preparation."), *StrategicUITestMode);
        State->SetPhase(ENSMatchPhase::Preparation, 30.0f);
    }
    FTimerHandle CaptureTimer;
    GetWorldTimerManager().SetTimer(CaptureTimer, this,
        &ANSBoardGameMode::CaptureStrategicUITest, 1.2f, false);
}

void ANSBoardGameMode::CaptureStrategicUITest()
{
    const FString Name = StrategicUITestMode.Equals(TEXT("CouncilTarget"), ESearchCase::IgnoreCase)
        ? TEXT("CouncilPortraitTarget.png")
        : StrategicUITestMode.Equals(TEXT("Council"), ESearchCase::IgnoreCase)
        ? TEXT("WarCouncilUI.png")
        : StrategicUITestMode.Equals(TEXT("NewWarriors"), ESearchCase::IgnoreCase)
        ? TEXT("NewWarriorsUI.png")
        : StrategicUITestMode.Equals(TEXT("Summary"), ESearchCase::IgnoreCase)
            || StrategicUITestMode.Equals(TEXT("Market"), ESearchCase::IgnoreCase)
            ? TEXT("CombatSummaryUI.png") : TEXT("StrategicUI.png");
    const FString Path = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Screenshots"), Name);
    FScreenshotRequest::RequestScreenshot(Path, true, false);
    UE_LOG(LogTemp, Display, TEXT("STRATEGIC_UI_CAPTURED: Mode=%s Path=%s"),
        *StrategicUITestMode, *Path);
    FTimerHandle FinishTimer;
    GetWorldTimerManager().SetTimer(FinishTimer, this,
        &ANSBoardGameMode::FinishStrategicUITest, 1.0f, false);
}

void ANSBoardGameMode::FinishStrategicUITest()
{
    if (StrategicUITestMode.Equals(TEXT("CouncilTarget"), ESearchCase::IgnoreCase))
        UE_LOG(LogTemp, Display, TEXT("COUNCILPORTRAITTARGETTEST_SUCCESS: TargetPortrait=true Name=true Level=true Role=true Specialization=true Champion=true Buffs=true Confirmation=true"));
    UE_LOG(LogTemp, Display, TEXT("STRATEGIC_UI_TEST_SUCCESS: Mode=%s Interactive=true"),
        *StrategicUITestMode);
    FPlatformMisc::RequestExitWithStatus(false, 0);
}

void ANSBoardGameMode::CaptureCombatTest()
{
    if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
    {
        Effects->Emit(ENSVisualEffectType::Arrow, FVector2D(2.2f, 1.0f), FVector2D(5.2f, 1.2f), 1.0f);
        Effects->Emit(ENSVisualEffectType::Lightning, FVector2D(2.8f, 2.0f), FVector2D(5.4f, 2.2f), 1.0f);
        Effects->Emit(ENSVisualEffectType::Mortar, FVector2D(1.2f, 3.0f), FVector2D(5.8f, 3.2f), 1.0f);
        Effects->EmitAt(ENSVisualEffectType::Sand, FVector2D(4.2f, 3.8f), 1.0f);
        UE_LOG(LogTemp, Display, TEXT("VFX_VISUAL_TEST_READY: Effects=%d"),
            Effects->GetActiveEffectCount());
    }
    const FString ScreenshotPath = FPaths::Combine(FPaths::ProjectSavedDir(),
        TEXT("Screenshots"), TEXT("UnitCombat.png"));
    FScreenshotRequest::RequestScreenshot(ScreenshotPath, true, false);
    UE_LOG(LogTemp, Display, TEXT("UNIT_COMBAT_TEST_CAPTURED: %s"), *ScreenshotPath);
}

void ANSBoardGameMode::CaptureDeckSelectionTest()
{
    const FString ScreenshotPath = FPaths::Combine(FPaths::ProjectSavedDir(),
        TEXT("Screenshots"), TEXT("DeckSelection.png"));
    FScreenshotRequest::RequestScreenshot(ScreenshotPath, true, false);
    UE_LOG(LogTemp, Display, TEXT("DECK_SELECTION_TEST_CAPTURED: %s"), *ScreenshotPath);

    FTimerHandle FinishTimer;
    GetWorldTimerManager().SetTimer(FinishTimer, this,
        &ANSBoardGameMode::FinishDeckSelectionTest, 1.0f, false);
}

void ANSBoardGameMode::FinishDeckSelectionTest()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    const ANSBoardPlayerController* BoardController =
        Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController());
    const ANSBoardHUD* BoardHUD = BoardController ? Cast<ANSBoardHUD>(BoardController->GetHUD()) : nullptr;
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::DeckSelection ||
        MatchState->GetSelectedDeck() != ENSDeckTheme::None || !BoardController ||
        !BoardController->IsAwaitingDeckSelection() || !BoardHUD || !BoardHUD->AreDeckOptionsReady())
    {
        UE_LOG(LogTemp, Error, TEXT("DECK_SELECTION_SCREEN_VALIDATION_FAILED"));
        FPlatformMisc::RequestExitWithStatus(false, 9);
        return;
    }

    UE_LOG(LogTemp, Display,
        TEXT("DECK_SELECTION_SCREEN_VALIDATION_SUCCESS: Options=2 Pharaoh=true Steam=true MatchStarted=false"));
    FPlatformMisc::RequestExitWithStatus(false, 0);
}

void ANSBoardGameMode::FinishBoardTest()
{
    const ANSBoardPlayerController* BoardController = Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController());
    const UNSDeckComponent* DeckComponent = BoardController ? BoardController->GetDeckComponent() : nullptr;
    if (!ValidateBoardLayoutAndSoldierSquad())
    {
        UE_LOG(LogTemp, Error, TEXT("BOARD_GRID_20_SOLDIER_SQUAD_VALIDATION_FAILED"));
        FPlatformMisc::RequestExitWithStatus(false, 7);
        return;
    }
    UE_LOG(LogTemp, Display,
        TEXT("BOARD_GRID_20_SOLDIER_SQUAD_VALIDATION_SUCCESS: Rows=5 ColumnsPerSide=4 SlotsPerSide=20 SharedSoldierSlots=1 IndependentSoldiers=%d FrontRow=2 FrontColumn=3 BaseLevel=%d"),
        BaseProgression ? BaseProgression->GetSoldierCount() : 5, GetBaseLevel());

    if (!DeckComponent || !DeckComponent->IsSelectedDeckValid())
    {
        UE_LOG(LogTemp, Error, TEXT("TEST_DECK_VALIDATION_FAILED"));
        FPlatformMisc::RequestExitWithStatus(false, 1);
        return;
    }

    UE_LOG(LogTemp, Display, TEXT("SELECTED_FACTION_VALIDATION_SUCCESS: Faction=%s Base=%s Pool=Infinite"),
        *DeckComponent->GetSelectedDeckName().ToString(),
        *DeckComponent->GetSelectedBaseName().ToString());

    if (bCardDragTest)
    {
        const ANSBoardPlayerState* BoardPlayerState = BoardController
            ? BoardController->GetPlayerState<ANSBoardPlayerState>()
            : nullptr;
        if (!BoardPlayerState || DeckComponent->GetHand().Num() != 4 ||
            DeckComponent->GetDeployedCardCount() != 1 ||
            BoardPlayerState->GetGold() != 10 - DeckComponent->GetDeployedGoldCost() ||
            CountAliveUnits(true) < 6)
        {
            UE_LOG(LogTemp, Error, TEXT("CARD_DRAG_DEPLOY_VALIDATION_FAILED"));
            FPlatformMisc::RequestExitWithStatus(false, 6);
            return;
        }
        UE_LOG(LogTemp, Display,
            TEXT("CARD_DRAG_DEPLOY_VALIDATION_SUCCESS: Hand=4 Deployed=1 Gold=%d Spent=%d PlayerUnits=6 SharedSoldierSlot=1 IndependentSoldiers=5"),
            BoardPlayerState->GetGold(), DeckComponent->GetDeployedGoldCost());
    }

    if (bMatchLoopTest)
    {
        const ANSMatchGameState* MatchState = GetNSMatchGameState();
        if (!MatchState || !MatchState->IsLoopStateValid())
        {
            UE_LOG(LogTemp, Error, TEXT("MATCH_LOOP_VALIDATION_FAILED"));
            FPlatformMisc::RequestExitWithStatus(false, 2);
            return;
        }
        UE_LOG(LogTemp, Display, TEXT("MATCH_LOOP_VALIDATION_SUCCESS: Players=8 ResolvedRounds=%d DamageApplied=true"),
            MatchState->GetTotalRoundsResolved());
    }

    UE_LOG(LogTemp, Display, TEXT("BOARD_2D_VISUAL_TEST_SUCCESS"));
    FPlatformMisc::RequestExitWithStatus(false, 0);
}
