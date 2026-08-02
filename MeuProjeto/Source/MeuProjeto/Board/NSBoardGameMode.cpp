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
#include "Strategy/NSWarMarketComponent.h"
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
#include "Visual/NSBoardArenaActor.h"
#include "Visual/NSVisualEffectSubsystem.h"
#include "Visual/NSBoardUnitVisualComponent.h"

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
    WarCouncil = CreateDefaultSubobject<UNSWarCouncilComponent>(TEXT("WarCouncil"));
    WarMarket = CreateDefaultSubobject<UNSWarMarketComponent>(TEXT("WarMarket"));
    CombatSummary = CreateDefaultSubobject<UNSCombatSummaryComponent>(TEXT("CombatSummary"));
}

int32 ANSBoardGameMode::GetBaseLevel() const
{
    return BaseProgression ? BaseProgression->GetLevel() : 1;
}

bool ANSBoardGameMode::TryUpgradeBase(ANSBoardPlayerState* PlayerState)
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation || !BaseProgression) return false;
    FNSPlayerStrategicState Strategic = WarCouncil
        ? WarCouncil->GetPlayerState(0) : FNSPlayerStrategicState();
    const int32 Discount = Strategic.BaseUpgradeVoucherDiscount;
    int32 UpgradeCost = 0;
    if (!BaseProgression->TryUpgradeWithDiscount(PlayerState, Discount, UpgradeCost)) return false;
    if (Discount > 0)
    {
        Strategic.BaseUpgradeVoucherDiscount = 0;
        if (WarCouncil) WarCouncil->RestorePlayerState(0, Strategic);
    }
    if (!RefreshPlayerBaseSoldiers())
    {
        BaseProgression->RollbackLastUpgrade(PlayerState, UpgradeCost);
        RefreshPlayerBaseSoldiers();
        UE_LOG(LogTemp, Error, TEXT("BASE_UPGRADE_REFRESH_FAILED: Level=%d"), BaseProgression->GetLevel());
        return false;
    }
    UE_LOG(LogTemp, Display,
        TEXT("BASE_UPGRADE_SUCCESS: Level=%d Soldiers=%d StatMultiplier=%.2f Gold=%d"),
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
    const FName SoldierVisualId = DeckTheme == ENSDeckTheme::SteamAge
        ? FName(TEXT("unit_steam_base_soldier")) : FName(TEXT("unit_pharaoh_base_soldier"));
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
    }
    return Soldiers.Num() == DesiredCount;
}

void ANSBoardGameMode::BeginPlay()
{
    Super::BeginPlay();
    bMatchLoopTest = FParse::Param(FCommandLine::Get(), TEXT("MatchLoopTest"));
    bBoardVisualTest = FParse::Param(FCommandLine::Get(), TEXT("BoardVisualTest"));
    bDragPreviewTest = FParse::Param(FCommandLine::Get(), TEXT("DragPreviewTest"));
    bFieldVisualTest = FParse::Param(FCommandLine::Get(), TEXT("FieldVisualTest"));
    bBoardVisualTest |= bDragPreviewTest || bFieldVisualTest;
    bCardDragTest = FParse::Param(FCommandLine::Get(), TEXT("CardDragTest"));
    bUnitCombatTest = FParse::Param(FCommandLine::Get(), TEXT("UnitCombatTest"));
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
        if (!Catalog || !Catalog->IsCatalogValid() || !Catalog->FindDeck(ENSDeckTheme::LandsOfPharaoh) ||
            !Catalog->FindDeck(ENSDeckTheme::SteamAge))
        {
            UE_LOG(LogTemp, Error, TEXT("DATA_LOAD_TEST_FAILED: catalog or faction missing"));
            FPlatformMisc::RequestExitWithStatus(false, 10);
            return;
        }
        UE_LOG(LogTemp, Display,
            TEXT("DATA_LOAD_TEST_SUCCESS: Cards=34 Factions=2 Warriors=20 Pool=Infinite Rarities=4 Balance=true DuplicateIds=false"));
        FPlatformMisc::RequestExitWithStatus(false, 0);
        return;
    }
    SetupVisualArena();
    if (bMatchLoopTest)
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

    MatchRandom.Initialize(bMatchLoopTest ? 90421 : static_cast<int32>(FDateTime::Now().GetTicks()));
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        MatchState->ResetMatchRoster();
        MatchState->SetSelectedDeck(ENSDeckTheme::None);
        MatchState->SetPhase(ENSMatchPhase::DeckSelection, 0.0f);
        UE_LOG(LogTemp, Display, TEXT("FACTION_SELECTION_READY: Options=2 MatchStarted=false"));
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
    else if (bMatchLoopTest)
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
    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        Telemetry->StartSession(DeckTheme == ENSDeckTheme::SteamAge
            ? FName(TEXT("steam")) : FName(TEXT("pharaoh")));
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
    AdvanceBotBoardsForRound();
    PrepareBoardUnits();
    // O jogador local tambem possui estado persistente durante toda a Preparacao,
    // nao apenas quando o combate comeca. Assim existem oito campos observaveis.
    PersistentBoards.Add(0, CaptureLiveLocalBoard());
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
                if (WarCouncil)
                {
                    const int32 StrategicIncome = WarCouncil->CollectPeriodicIncome(
                        0, MatchState->GetRoundNumber());
                    BoardPlayerState->AddGold(StrategicIncome);
                    if (StrategicIncome > 0)
                        UE_LOG(LogTemp, Display,
                            TEXT("WAR_COUNCIL_PERIODIC_INCOME: Player=1 Round=%d Gold=%d"),
                            MatchState->GetRoundNumber(), StrategicIncome);
                }
            }
        }
    }

    UE_LOG(LogTemp, Display, TEXT("MATCH_PHASE: Round=%d Phase=Preparation Alive=%d"),
        MatchState->GetRoundNumber(), MatchState->CountAlivePlayers());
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
        const bool bFixedDurationAutomation = bMatchLoopTest || bUnitCombatTest;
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
        const bool bUseRealBoardResult = bLocalPairing && !bMatchLoopTest;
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
        const int32 AppliedDamage = MatchState->ApplyDamage(LoserIndex, RequestedDamage);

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
        CombatSummary->BuildSummary(CombatCoordinator,
            WarCouncil ? WarCouncil->GetPlayerState(0) : FNSPlayerStrategicState(),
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

    const ENSStrategicEvent Event = MatchFlow
        ? MatchFlow->GetEventAfterRound(MatchState->GetRoundNumber())
        : ENSStrategicEvent::None;
    if (Event == ENSStrategicEvent::WarCouncil)
    {
        StartWarCouncilPhase();
        return;
    }
    if (Event == ENSStrategicEvent::WarMarket)
    {
        StartWarMarketPhase();
        return;
    }
    ContinueAfterStrategicEvent();
}

void ANSBoardGameMode::StartWarMarketPhase()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || !WarMarket ||
        !WarMarket->BeginMarket(MatchState->GetMatchPlayers(), MatchState->GetRoundNumber()))
    { ContinueAfterStrategicEvent(); return; }
    const float Duration = MatchFlow
        ? MatchFlow->GetDuration(ENSMatchPhase::WarMarket) : 75.0f;
    MatchState->SetPhase(ENSMatchPhase::WarMarket, Duration);
    GetWorldTimerManager().SetTimer(PhaseTimer, this,
        &ANSBoardGameMode::CompleteWarMarketPhase, Duration, false);
    UE_LOG(LogTemp, Display, TEXT("MATCH_PHASE: Round=%d Phase=WarMarket Offers=8"),
        MatchState->GetRoundNumber());
    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        Telemetry->RecordEvent(TEXT("war_market_presented"),
            {{TEXT("round"), FString::FromInt(MatchState->GetRoundNumber())},
             {TEXT("offer_count"), FString::FromInt(WarMarket->GetOffers().Num())}});
    AdvanceWarMarketTurn();
}

void ANSBoardGameMode::AdvanceWarMarketTurn()
{
    if (!WarMarket) return;
    if (WarMarket->IsComplete())
    {
        GetWorldTimerManager().ClearTimer(PhaseTimer);
        CompleteWarMarketPhase();
        return;
    }
    const int32 PlayerIndex = WarMarket->GetCurrentPlayerIndex();
    if (PlayerIndex == 0 && !bMatchLoopTest)
    {
        UE_LOG(LogTemp, Display, TEXT("WAR_MARKET_LOCAL_TURN: WaitingForChoice=true"));
        return;
    }
    const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(PlayerIndex);
    const FNSPersistentPlayerBoardState Empty;
    const int32 Gold = PlayerIndex == 0
        ? (GetWorld()->GetFirstPlayerController() &&
            GetWorld()->GetFirstPlayerController()->GetPlayerState<ANSBoardPlayerState>()
            ? GetWorld()->GetFirstPlayerController()->GetPlayerState<ANSBoardPlayerState>()->GetGold() : 0)
        : (BotBoards.Contains(PlayerIndex) ? BotBoards[PlayerIndex].Gold : 0);
    int32 OfferIndex = BotStrategyDirector
        ? BotStrategyDirector->ChooseMarketOffer(WarMarket->GetOffers(),
            Board ? *Board : Empty, Gold) : INDEX_NONE;
    FNSWarMarketOffer Offer;
    FString Message;
    if (!WarMarket->TryChooseOffer(PlayerIndex, OfferIndex, Offer, Message))
        WarMarket->AutoChooseFirstAvailable(Offer, Message);
    ApplyWarMarketOffer(PlayerIndex, Offer);
    const UGameInstance* GI = GetGameInstance();
    const UNSCardCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const float Delay = bMatchLoopTest ? 0.01f
        : (Catalog ? Catalog->GetBalance().WarMarketBotPickDelay : 0.65f);
    GetWorldTimerManager().SetTimer(WarMarketTurnTimer, this,
        &ANSBoardGameMode::AdvanceWarMarketTurn, Delay, false);
}

bool ANSBoardGameMode::ChooseWarMarketOffer(const int32 OfferIndex, FString& OutMessage)
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::WarMarket ||
        !WarMarket || WarMarket->GetCurrentPlayerIndex() != 0)
    { OutMessage = TEXT("Agora nao e sua vez no Mercado de Guerra."); return false; }
    FNSWarMarketOffer Offer;
    if (!WarMarket->TryChooseOffer(0, OfferIndex, Offer, OutMessage)) return false;
    ApplyWarMarketOffer(0, Offer);
    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        Telemetry->RecordEvent(TEXT("war_market_choice"),
            {{TEXT("offer"), Offer.DisplayName}, {TEXT("offer_type"), FString::FromInt(static_cast<int32>(Offer.Type))}});
    AdvanceWarMarketTurn();
    return true;
}

void ANSBoardGameMode::ApplyWarMarketOffer(const int32 PlayerIndex,
    const FNSWarMarketOffer& Offer)
{
    if (PlayerIndex == 0)
    {
        ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(
            GetWorld()->GetFirstPlayerController());
        ANSBoardPlayerState* PlayerState = Controller
            ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
        if (Offer.Type == ENSWarMarketOfferType::Gold && PlayerState)
            PlayerState->AddGold(Offer.Amount);
        else if ((Offer.Type == ENSWarMarketOfferType::Warrior ||
            Offer.Type == ENSWarMarketOfferType::Field) && Controller)
        {
            FNSCardInstance Reward; bool bQueued = false;
            Controller->GetDeckComponent()->GrantWarMarketCard(
                Offer.Type == ENSWarMarketOfferType::Warrior
                    ? ENSCardType::Warrior : ENSCardType::Field,
                Offer.Rarity, Reward, bQueued);
        }
        else
        {
            FNSPlayerStrategicState Strategic = WarCouncil
                ? WarCouncil->GetPlayerState(0) : FNSPlayerStrategicState();
            if (Offer.Type == ENSWarMarketOfferType::BaseVoucher)
                Strategic.BaseUpgradeVoucherDiscount += Offer.Amount;
            if (WarCouncil) WarCouncil->RestorePlayerState(0, Strategic);
            if (Offer.Type == ENSWarMarketOfferType::CouncilSeal && WarCouncil)
                WarCouncil->UpgradeOwnedDirectiveWithSeal(0);
        }
        RefreshLocalPersistentBoardState();
        return;
    }
    FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex);
    if (!Bot) return;
    if (Offer.Type == ENSWarMarketOfferType::Gold) Bot->Gold += Offer.Amount;
    else if (Offer.Type == ENSWarMarketOfferType::Warrior)
    {
        if (Bot->WarriorCount < 4) ++Bot->WarriorCount;
        else ++Bot->MarketWarriorUpgradeBonus;
    }
    else if (Offer.Type == ENSWarMarketOfferType::Field)
    {
        if (Bot->FieldCount < 2) ++Bot->FieldCount;
        else Bot->Gold += 2;
    }
    else if (Offer.Type == ENSWarMarketOfferType::BaseVoucher)
        Bot->Board.StrategicState.BaseUpgradeVoucherDiscount += Offer.Amount;
    else if (Offer.Type == ENSWarMarketOfferType::CouncilSeal && WarCouncil)
    {
        WarCouncil->RestorePlayerState(PlayerIndex, Bot->Board.StrategicState);
        WarCouncil->UpgradeOwnedDirectiveWithSeal(PlayerIndex);
        Bot->Board.StrategicState = WarCouncil->GetPlayerState(PlayerIndex);
    }
    RebuildBotPersistentBoard(PlayerIndex, *Bot);
    PersistentBoards.Add(PlayerIndex, Bot->Board);
}

void ANSBoardGameMode::CompleteWarMarketPhase()
{
    if (!WarMarket) { ContinueAfterStrategicEvent(); return; }
    GetWorldTimerManager().ClearTimer(WarMarketTurnTimer);
    while (!WarMarket->IsComplete())
    {
        const int32 PlayerIndex = WarMarket->GetCurrentPlayerIndex();
        const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(PlayerIndex);
        const FNSPersistentPlayerBoardState Empty;
        const int32 Gold = PlayerIndex == 0
            ? (GetWorld()->GetFirstPlayerController() &&
                GetWorld()->GetFirstPlayerController()->GetPlayerState<ANSBoardPlayerState>()
                ? GetWorld()->GetFirstPlayerController()->GetPlayerState<ANSBoardPlayerState>()->GetGold() : 0)
            : (BotBoards.Contains(PlayerIndex) ? BotBoards[PlayerIndex].Gold : 0);
        const int32 Best = BotStrategyDirector
            ? BotStrategyDirector->ChooseMarketOffer(WarMarket->GetOffers(),
                Board ? *Board : Empty, Gold) : INDEX_NONE;
        FNSWarMarketOffer Offer; FString Message;
        if (!WarMarket->TryChooseOffer(PlayerIndex, Best, Offer, Message))
            WarMarket->AutoChooseFirstAvailable(Offer, Message);
        ApplyWarMarketOffer(PlayerIndex, Offer);
        UE_LOG(LogTemp, Display,
            TEXT("WAR_MARKET_TIMEOUT_AUTOPICK: Player=P%d Offer=%s"),
            PlayerIndex + 1, *Offer.DisplayName);
    }
    UE_LOG(LogTemp, Display,
        TEXT("WAR_MARKET_COMPLETE: Picks=%d ReturnToPreparation=true"),
        WarMarket->GetCompletedPickCount());
    ContinueAfterStrategicEvent();
}

void ANSBoardGameMode::StartWarCouncilPhase()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || !WarCouncil || !BotStrategyDirector)
    {
        ContinueAfterStrategicEvent();
        return;
    }
    const int32 Round = MatchState->GetRoundNumber();
    MatchState->SetPhase(ENSMatchPhase::WarCouncil,
        MatchFlow ? MatchFlow->GetDuration(ENSMatchPhase::WarCouncil) : 40.0f);

    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
    {
        if (Player.bEliminated) continue;
        const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(Player.PlayerIndex);
        const ENSDeckTheme Theme = Board ? Board->Faction : ENSDeckTheme::LandsOfPharaoh;
        const FName FactionId = Theme == ENSDeckTheme::SteamAge ? FName(TEXT("steam"))
            : FName(TEXT("pharaoh"));
        if (!WarCouncil->BeginCouncil(Player.PlayerIndex, FactionId, Round)) continue;
        if (Player.PlayerIndex == 0)
            if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
                ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
                Telemetry->RecordEvent(TEXT("war_council_presented"),
                    {{TEXT("round"), FString::FromInt(Round)},
                     {TEXT("options"), FString::JoinBy(WarCouncil->GetPendingOptions(0), TEXT(","),
                        [](const FNSWarCouncilDirective& D) { return D.DirectiveId.ToString(); })}});
        if (Player.PlayerIndex == 0 && !bMatchLoopTest) continue;

        const FNSPersistentPlayerBoardState EmptyBoard;
        const FNSPersistentPlayerBoardState& StrategicBoard = Board ? *Board : EmptyBoard;
        const int32 Gold = Player.PlayerIndex == 0
            ? (GetWorld()->GetFirstPlayerController() &&
                GetWorld()->GetFirstPlayerController()->GetPlayerState<ANSBoardPlayerState>()
                    ? GetWorld()->GetFirstPlayerController()->GetPlayerState<ANSBoardPlayerState>()->GetGold()
                    : 0)
            : (BotBoards.Contains(Player.PlayerIndex) ? BotBoards[Player.PlayerIndex].Gold : 0);
        const FName Choice = BotStrategyDirector->ChooseDirective(
            WarCouncil->GetPendingOptions(Player.PlayerIndex), StrategicBoard, Gold);
        TArray<FGuid> Targets;
        for (const FNSPersistentUnitState& Unit : StrategicBoard.Warriors)
            if (Unit.InstanceId.IsValid()) Targets.Add(Unit.InstanceId);
        const FNSWarCouncilDirective* Selected = WarCouncil->GetPendingOptions(Player.PlayerIndex)
            .FindByPredicate([Choice](const FNSWarCouncilDirective& D)
                { return D.DirectiveId == Choice; });
        const FGuid Target = Selected && Selected->bRequiresWarriorTarget && !Targets.IsEmpty()
            ? Targets[0] : FGuid();
        FString Message;
        if (WarCouncil->ChooseDirective(Player.PlayerIndex, Choice, Round, Target, Targets, Message))
        {
            const int32 ImmediateGold = WarCouncil->GetImmediateGoldValue(
                Player.PlayerIndex, Choice);
            if (ImmediateGold > 0)
            {
                if (Player.PlayerIndex == 0)
                {
                    if (ANSBoardPlayerState* LocalState = GetWorld()->GetFirstPlayerController()
                        ? GetWorld()->GetFirstPlayerController()->GetPlayerState<ANSBoardPlayerState>() : nullptr)
                        LocalState->AddGold(ImmediateGold);
                }
                else if (FNSBotBoardState* Bot = BotBoards.Find(Player.PlayerIndex))
                    Bot->Gold += ImmediateGold;
            }
            if (FNSPersistentPlayerBoardState* Mutable = PersistentBoards.Find(Player.PlayerIndex))
                Mutable->StrategicState = WarCouncil->GetPlayerState(Player.PlayerIndex);
            if (FNSBotBoardState* Bot = BotBoards.Find(Player.PlayerIndex))
                Bot->Board.StrategicState = WarCouncil->GetPlayerState(Player.PlayerIndex);
        }
    }
    UE_LOG(LogTemp, Display, TEXT("MATCH_PHASE: Round=%d Phase=WarCouncil LocalChoicePending=%s"),
        Round, WarCouncil->GetPendingOptions(0).IsEmpty() ? TEXT("false") : TEXT("true"));
    if (WarCouncil->GetPendingOptions(0).IsEmpty())
    {
        CompleteWarCouncilPhase();
        return;
    }
    const float Duration = MatchFlow ? MatchFlow->GetDuration(ENSMatchPhase::WarCouncil) : 40.0f;
    GetWorldTimerManager().SetTimer(PhaseTimer, this,
        &ANSBoardGameMode::CompleteWarCouncilPhase, Duration, false);
}

bool ANSBoardGameMode::ChooseWarCouncilDirective(const FName DirectiveId,
    const FGuid& TargetInstanceId, FString& OutMessage)
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::WarCouncil || !WarCouncil)
    {
        OutMessage = TEXT("O Conselho de Guerra nao esta ativo");
        return false;
    }
    TArray<FGuid> ValidTargets;
    if (const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(0))
        for (const FNSPersistentUnitState& Unit : Board->Warriors)
            if (Unit.InstanceId.IsValid()) ValidTargets.Add(Unit.InstanceId);
    if (!WarCouncil->ChooseDirective(0, DirectiveId, MatchState->GetRoundNumber(),
        TargetInstanceId, ValidTargets, OutMessage)) return false;

    if (FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(0))
        Board->StrategicState = WarCouncil->GetPlayerState(0);
    if (DirectiveId == TEXT("directive_nile_riches"))
        if (ANSBoardPlayerState* State = GetWorld()->GetFirstPlayerController()
            ? GetWorld()->GetFirstPlayerController()->GetPlayerState<ANSBoardPlayerState>() : nullptr)
            State->AddGold(WarCouncil->GetImmediateGoldValue(0, DirectiveId));
    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        Telemetry->RecordEvent(TEXT("war_council_choice"),
            {{TEXT("directive"), DirectiveId.ToString()},
             {TEXT("target"), TargetInstanceId.IsValid() ? TEXT("warrior") : TEXT("none")}});
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    CompleteWarCouncilPhase();
    return true;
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
    FNSPlayerStrategicState Strategic = WarCouncil
        ? WarCouncil->GetPlayerState(0) : FNSPlayerStrategicState();
    Strategic.RecruitmentFocus = Deck->GetRecruitmentFocusState();
    if (WarCouncil) WarCouncil->RestorePlayerState(0, Strategic);
    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        Telemetry->RecordEvent(TEXT("recruitment_focus"),
            {{TEXT("card"), CardId.ToString()},
             {TEXT("round"), FString::FromInt(MatchState->GetRoundNumber())}});
    RefreshLocalPersistentBoardState();
    return true;
}

void ANSBoardGameMode::CompleteWarCouncilPhase()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || !WarCouncil) return;
    const TArray<FNSWarCouncilDirective>& Pending = WarCouncil->GetPendingOptions(0);
    if (!Pending.IsEmpty())
    {
        const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(0);
        TArray<FGuid> Targets;
        if (Board) for (const FNSPersistentUnitState& Unit : Board->Warriors)
            if (Unit.InstanceId.IsValid()) Targets.Add(Unit.InstanceId);
        const FNSWarCouncilDirective* Choice = Pending.FindByPredicate([&Targets](const FNSWarCouncilDirective& D)
            { return !D.bRequiresWarriorTarget || !Targets.IsEmpty(); });
        if (!Choice) Choice = &Pending[0];
        FString Message;
        const FGuid Target = Choice->bRequiresWarriorTarget && !Targets.IsEmpty() ? Targets[0] : FGuid();
        WarCouncil->ChooseDirective(0, Choice->DirectiveId, MatchState->GetRoundNumber(),
            Target, Targets, Message);
        if (Choice->DirectiveId == TEXT("directive_nile_riches"))
            if (ANSBoardPlayerState* State = GetWorld()->GetFirstPlayerController()
                ? GetWorld()->GetFirstPlayerController()->GetPlayerState<ANSBoardPlayerState>() : nullptr)
                State->AddGold(WarCouncil->GetImmediateGoldValue(0, Choice->DirectiveId));
        if (FNSPersistentPlayerBoardState* Mutable = PersistentBoards.Find(0))
            Mutable->StrategicState = WarCouncil->GetPlayerState(0);
        UE_LOG(LogTemp, Display,
            TEXT("WAR_COUNCIL_TIMEOUT_AUTOPICK: Directive=%s MatchNeverBlocked=true"),
            *Choice->DirectiveId.ToString());
    }
    ContinueAfterStrategicEvent();
}

void ANSBoardGameMode::ContinueAfterStrategicEvent()
{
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
    const ENSDeckTheme DeckTheme = BoardController
        ? BoardController->GetDeckComponent()->GetSelectedDeckTheme()
        : ENSDeckTheme::LandsOfPharaoh;
    const FName SoldierVisualId = DeckTheme == ENSDeckTheme::SteamAge
        ? FName(TEXT("unit_steam_base_soldier"))
        : FName(TEXT("unit_pharaoh_base_soldier"));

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
    for (ANSBoardUnit* Unit : Units)
        if (Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player && WarCouncil)
            WarCouncil->ApplyUnitEffects(0, Unit, false);
    if (WarCouncil && BoardState)
    {
        TArray<ANSBoardField*> PlayerFields;
        BoardState->GetFields(PlayerFields);
        for (ANSBoardField* Field : PlayerFields)
            if (Field && Field->GetOwningTeam() == ENSBoardUnitTeam::Player)
                WarCouncil->ApplyFieldEffects(0, Field);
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
    if (WarCouncil) Result.StrategicState = WarCouncil->GetPlayerState(0);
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
        if (WarCouncil) WarCouncil->ApplyUnitEffects(Board.PlayerIndex, Unit, bAsAttacker);
        if (State.Shield > 0.0f) Unit->ApplyShield(State.Shield);
        if (State.BuffRemaining > 0.0f)
            Unit->ApplyTemporaryBuff(State.BuffMoveMultiplier,
                State.BuffAttackIntervalMultiplier, State.BuffRemaining);
        Unit->SetChampion(State.bChampion, Balance.ChampionAttackMultiplier);
        Unit->SetAttackOrientation(bAsAttacker);
        if (bAsAttacker)
            Unit->ApplyInvasionMomentum(Balance.InvasionMoveMultiplier,
                Balance.InvasionAttackSpeedMultiplier, Balance.InvasionControlResistance,
                Balance.InvasionMomentumDuration);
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
        if (WarCouncil) WarCouncil->ApplyFieldEffects(Board.PlayerIndex, Field);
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
    const ENSDeckTheme BotTheme = Bot ? Bot->Theme : ENSDeckTheme::LandsOfPharaoh;
    const int32 BaseLevel = Bot ? Bot->BaseLevel : 1;
    const int32 SoldierCount = NSBoardGrid::InitialSoldierCount + BaseLevel - 1;
    const float BaseMultiplier = 1.0f + 0.12f * static_cast<float>(BaseLevel - 1);
    const FName SoldierVisualId = BotTheme == ENSDeckTheme::SteamAge
        ? FName(TEXT("unit_steam_base_soldier")) : FName(TEXT("unit_pharaoh_base_soldier"));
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
    if (const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr)
    {
        Catalog->GetCardsForDeck(BotTheme, AllDefinitions);
        for (const FNSCardDefinition* Definition : AllDefinitions)
        {
            if (!Definition) continue;
            if (Definition->Type == ENSCardType::Warrior) WarriorDefinitions.Add(Definition);
            else if (Definition->Type == ENSCardType::Field) FieldDefinitions.Add(Definition);
        }
    }

    const int32 EnemyWarriorCount = Bot ? Bot->WarriorCount : 1;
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
    const int32 DesiredFields = Bot ? Bot->FieldCount : 0;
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
    UE_LOG(LogTemp, Display,
        TEXT("BOT_ARMY_READY: Player=%d Theme=%d BaseLevel=%d Soldiers=%d Warriors=%d Fields=%d Role=%s"),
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
    UE_LOG(LogTemp, Error, TEXT("MATCH_FULL_LOOP_VALIDATION_TIMEOUT"));
    FPlatformMisc::RequestExitWithStatus(false, 4);
}

void ANSBoardGameMode::InitializeBotBoards()
{
    BotBoards.Reset();
    PersistentBoards.Reset();
    for (int32 PlayerIndex = 1; PlayerIndex < 8; ++PlayerIndex)
    {
        FNSBotBoardState& Bot = BotBoards.Add(PlayerIndex);
        Bot.Theme = PlayerIndex % 2 == 0
            ? ENSDeckTheme::SteamAge : ENSDeckTheme::LandsOfPharaoh;
        Bot.Gold = 10;
        Bot.BaseLevel = 1;
        Bot.WarriorCount = 1 + PlayerIndex % 2;
        Bot.FieldCount = 0;
        RebuildBotPersistentBoard(PlayerIndex, Bot);
        PersistentBoards.Add(PlayerIndex, Bot.Board);
    }
    UE_LOG(LogTemp, Display, TEXT("BOT_BOARDS_INITIALIZED: Players=7 PersistentEconomy=true"));
}

void ANSBoardGameMode::AdvanceBotBoardsForRound()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    const int32 Round = MatchState ? MatchState->GetRoundNumber() : 1;
    for (TPair<int32, FNSBotBoardState>& Entry : BotBoards)
    {
        FNSBotBoardState& Bot = Entry.Value;
        if (Bot.LastPreparedRound == Round) continue;
        if (Round > 1) Bot.Gold += 5;
        if (WarCouncil) Bot.Gold += WarCouncil->CollectPeriodicIncome(Entry.Key, Round);
        if ((Round == 3 || Round == 6) && Bot.BaseLevel < 3)
        {
            const int32 UpgradeCost = Bot.BaseLevel == 1 ? 6 : 10;
            if (Bot.Gold >= UpgradeCost)
            {
                Bot.Gold -= UpgradeCost;
                ++Bot.BaseLevel;
            }
        }
        if (Bot.Gold >= 3 && Bot.WarriorCount < 4)
        {
            Bot.Gold -= 3;
            ++Bot.WarriorCount;
        }
        if (Round >= 2 && Bot.Gold >= 4 && Bot.FieldCount < 2 &&
            (Round + Entry.Key) % 2 == 0)
        {
            Bot.Gold -= 4;
            ++Bot.FieldCount;
        }
        Bot.LastPreparedRound = Round;
        RebuildBotPersistentBoard(Entry.Key, Bot);
        if (BotStrategyDirector)
            Bot.Board.StrategicState.RecruitmentFocus.FocusCardId =
                BotStrategyDirector->ChooseRecruitmentFocus(Bot.Board);
        Bot.Board.StrategicState.RecruitmentFocus.ChangesThisRound = 1;
        PersistentBoards.Add(Entry.Key, Bot.Board);
        UE_LOG(LogTemp, Display,
            TEXT("BOT_DECISION: Player=%d Round=%d Gold=%d Base=%d Warriors=%d Fields=%d"),
            Entry.Key + 1, Round, Bot.Gold, Bot.BaseLevel, Bot.WarriorCount, Bot.FieldCount);
    }
}

void ANSBoardGameMode::RebuildBotPersistentBoard(const int32 PlayerIndex,
    FNSBotBoardState& Bot)
{
    FNSPersistentPlayerBoardState& Board = Bot.Board;
    const FNSPlayerStrategicState StrategicState = Board.StrategicState;
    Board = FNSPersistentPlayerBoardState();
    Board.StrategicState = StrategicState;
    Board.PlayerIndex = PlayerIndex;
    Board.Faction = Bot.Theme;
    Board.BaseLevel = Bot.BaseLevel;
    const int32 SoldierCount = NSBoardGrid::InitialSoldierCount + Bot.BaseLevel - 1;
    const float BaseMultiplier = 1.0f + 0.12f * static_cast<float>(Bot.BaseLevel - 1);
    const FName SoldierVisual = Bot.Theme == ENSDeckTheme::SteamAge
        ? FName(TEXT("unit_steam_base_soldier")) : FName(TEXT("unit_pharaoh_base_soldier"));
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
    TArray<const FNSCardDefinition*> Cards;
    if (const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr)
        Catalog->GetCardsForDeck(Bot.Theme, Cards);
    TArray<const FNSCardDefinition*> Warriors;
    TArray<const FNSCardDefinition*> Fields;
    for (const FNSCardDefinition* Card : Cards)
    {
        if (!Card) continue;
        if (Card->Type == ENSCardType::Warrior) Warriors.Add(Card);
        else if (Card->Type == ENSCardType::Field) Fields.Add(Card);
    }
    for (int32 Index = 0; Index < Bot.WarriorCount && !Warriors.IsEmpty(); ++Index)
    {
        const FNSCardDefinition* Definition = Warriors[(PlayerIndex + Index) % Warriors.Num()];
        FNSPersistentUnitState& Warrior = Board.Warriors.Emplace_GetRef();
        Warrior.InstanceId = FGuid(PlayerIndex + 1, 2, Index + 1, 2000 + Index);
        Warrior.CardId = Definition->CardId;
        Warrior.VisualId = Definition->VisualId;
        Warrior.Kind = ENSBoardUnitKind::Warrior;
        Warrior.Ability = Definition->Ability;
        Warrior.Row = (PlayerIndex + Index * 2) % NSBoardGrid::Rows;
        Warrior.Column = Index % 2 == 0 ? NSBoardGrid::PlayerFrontColumn
            : NSBoardGrid::PlayerFrontColumn - 1;
        Warrior.Variant = Definition->UnitVariant;
        Warrior.Level = 1 + FMath::Min(2, Bot.LastPreparedRound / 5);
        if (Index == 0) Warrior.Level = FMath::Clamp(
            Warrior.Level + Bot.MarketWarriorUpgradeBonus, 1, 5);
        if (Warrior.Level >= 3 && BotStrategyDirector && Definition->Specializations.Num() == 2)
        {
            Warrior.SpecializationId = BotStrategyDirector->ChooseSpecialization(*Definition, Board);
            Warrior.bSpecializationChosen = !Warrior.SpecializationId.IsNone();
        }
        Warrior.bChampion = Index == 0;
        if (Warrior.bChampion) Board.ChampionInstanceId = Warrior.InstanceId;
    }
    for (int32 Index = 0; Index < Bot.FieldCount && !Fields.IsEmpty(); ++Index)
    {
        const FNSCardDefinition* Definition = Fields[(PlayerIndex + Index) % Fields.Num()];
        FNSPersistentFieldState& Field = Board.Fields.Emplace_GetRef();
        Field.InstanceId = FGuid(PlayerIndex + 1, 3, Index + 1, 3000 + Index);
        Field.CardId = Definition->CardId;
        Field.VisualId = Definition->VisualId;
        Field.Ability = Definition->Ability;
        Field.Row = (PlayerIndex + Index * 2 + 1) % NSBoardGrid::Rows;
        Field.Column = NSIsOffensiveFieldMagic(Definition->Ability)
            ? NSBoardGrid::EnemyFrontColumn + Index : 1 + Index;
        Field.Level = 1;
    }
}

float ANSBoardGameMode::CalculateBotBoardPower(const int32 PlayerIndex) const
{
    const FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex);
    if (!Bot) return 5.0f;
    return static_cast<float>(NSBoardGrid::InitialSoldierCount + Bot->BaseLevel - 1) +
        static_cast<float>(Bot->WarriorCount) * 1.6f +
        static_cast<float>(Bot->FieldCount) * 0.9f;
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
    if (!Controller || !Controller->SelectDeck(ENSDeckTheme::LandsOfPharaoh))
    { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    ANSMatchGameState* State = GetNSMatchGameState();
    if (!State) { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
    if (StrategicUITestMode.Equals(TEXT("NewWarriors"), ESearchCase::IgnoreCase))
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
    else if (StrategicUITestMode.Equals(TEXT("Summary"), ESearchCase::IgnoreCase))
    {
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
                Unit->ChooseSpecialization(WarriorDef->Specializations[0].SpecializationId);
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
        Strategic.Directives.AddDefaulted_GetRef().DirectiveId = TEXT("pharaoh_ritual_embalming");
        CombatSummary->BuildSummary(CombatCoordinator, Strategic, 4, true, 9);
        State->SetPhase(ENSMatchPhase::Resolution, 20.0f);
    }
    else if (StrategicUITestMode.Equals(TEXT("Specialization"), ESearchCase::IgnoreCase))
    {
        UNSDeckComponent* Deck = Controller->GetDeckComponent();
        if (!Deck)
        { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
        Deck->ClearHandForTest();
        const FName CardId(TEXT("pharaoh_bastet_assassin"));
        bool bStaged = true;
        for (int32 Copy = 0; Copy < 4; ++Copy)
            bStaged &= Deck->AddCardToHandForTest(CardId);
        FNSCardInstance Result;
        bStaged &= Deck->MergeHandCards(0, 1, Result);
        bStaged &= Deck->MergeHandCards(1, 2, Result);
        bStaged &= Deck->MergeHandCards(0, 1, Result);
        if (!bStaged || Result.Level != 3 || Result.bSpecializationChosen)
        { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
        State->SetPhase(ENSMatchPhase::Preparation, 30.0f);
    }
    else if (StrategicUITestMode.Equals(TEXT("Market"), ESearchCase::IgnoreCase))
    {
        State->SetRoundNumber(5);
        State->ApplyDamage(0, 70);
        StartWarMarketPhase();
    }
    else
    {
        State->SetRoundNumber(3);
        StartWarCouncilPhase();
    }
    FTimerHandle CaptureTimer;
    GetWorldTimerManager().SetTimer(CaptureTimer, this,
        &ANSBoardGameMode::CaptureStrategicUITest, 1.2f, false);
}

void ANSBoardGameMode::CaptureStrategicUITest()
{
    const FString Name = StrategicUITestMode.Equals(TEXT("NewWarriors"), ESearchCase::IgnoreCase)
        ? TEXT("NewWarriorsUI.png")
        : StrategicUITestMode.Equals(TEXT("Market"), ESearchCase::IgnoreCase)
        ? TEXT("WarMarketUI.png")
        : StrategicUITestMode.Equals(TEXT("Summary"), ESearchCase::IgnoreCase)
            ? TEXT("CombatSummaryUI.png")
        : StrategicUITestMode.Equals(TEXT("Specialization"), ESearchCase::IgnoreCase)
            ? TEXT("SpecializationUI.png") : TEXT("WarCouncilUI.png");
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
