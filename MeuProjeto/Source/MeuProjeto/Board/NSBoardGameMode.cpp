#include "Board/NSBoardGameMode.h"

#include "Board/NSBoardGrid.h"
#include "Board/NSBoardHUD.h"
#include "Board/NSBoardPlayerController.h"
#include "Cards/NSDeckComponent.h"
#include "Core/NSMatchGameState.h"
#include "Core/NSBoardPlayerState.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "EngineUtils.h"
#include "Units/NSBoardUnit.h"

ANSBoardGameMode::ANSBoardGameMode()
{
    HUDClass = ANSBoardHUD::StaticClass();
    PlayerControllerClass = ANSBoardPlayerController::StaticClass();
    PlayerStateClass = ANSBoardPlayerState::StaticClass();
    GameStateClass = ANSMatchGameState::StaticClass();
    DefaultPawnClass = nullptr;
}

void ANSBoardGameMode::BeginPlay()
{
    Super::BeginPlay();
    bMatchLoopTest = FParse::Param(FCommandLine::Get(), TEXT("MatchLoopTest"));
    bBoardVisualTest = FParse::Param(FCommandLine::Get(), TEXT("BoardVisualTest"));
    bCardDragTest = FParse::Param(FCommandLine::Get(), TEXT("CardDragTest"));
    bUnitCombatTest = FParse::Param(FCommandLine::Get(), TEXT("UnitCombatTest"));
    bDeckSelectionScreenTest = FParse::Param(FCommandLine::Get(), TEXT("DeckSelectionScreenTest"));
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
        UE_LOG(LogTemp, Display, TEXT("DECK_SELECTION_READY: Options=2 MatchStarted=false"));
    }

    if (bDeckSelectionScreenTest)
    {
        FTimerHandle SelectionCaptureTimer;
        GetWorldTimerManager().SetTimer(SelectionCaptureTimer, this,
            &ANSBoardGameMode::CaptureDeckSelectionTest, 1.5f, false);
    }
    else if (bBoardVisualTest)
    {
        FTimerHandle CaptureTimer;
        GetWorldTimerManager().SetTimer(CaptureTimer, this, &ANSBoardGameMode::CaptureBoardTest, 2.0f, false);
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
        UE_LOG(LogTemp, Error, TEXT("DECK_SELECTION_FAILED: Invalid deck composition"));
        return false;
    }

    if (ANSBoardPlayerState* BoardPlayerState = BoardController->GetPlayerState<ANSBoardPlayerState>())
    {
        BoardPlayerState->ResetEconomy();
    }
    MatchState->SetSelectedDeck(DeckTheme);
    bMatchStarted = true;
    ResetBoardUnitsForMatch();
    StartPreparationPhase();
    UE_LOG(LogTemp, Display, TEXT("DECK_SELECTION_CONFIRMED: Deck=%s Base=%s MatchStarted=true"),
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
                BoardPlayerState->AddGold(5);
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
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        MatchState->SetPhase(ENSMatchPhase::Combat, CombatDuration);
        SpawnEnemySquad();
        BeginUnitCombat();
        UE_LOG(LogTemp, Display, TEXT("MATCH_PHASE: Round=%d Phase=Combat"), MatchState->GetRoundNumber());
        GetWorldTimerManager().SetTimer(PhaseTimer, this, &ANSBoardGameMode::ResolveRound,
            CombatDuration, false);
    }
}

void ANSBoardGameMode::ResolveRound()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState)
    {
        return;
    }

    FString LocalResult = TEXT("Você não teve adversário nesta rodada");
    for (const FNSRoundPairing& Pairing : CurrentPairings)
    {
        const bool bLocalPairing = Pairing.PlayerA == 0 || Pairing.PlayerB == 0;
        const bool bUseRealBoardResult = bLocalPairing && !bMatchLoopTest;
        int32 UnitsA = bUseRealBoardResult ? CountAliveUnits(true) : MatchRandom.RandRange(0, 8);
        int32 UnitsB = bUseRealBoardResult ? CountAliveUnits(false) : MatchRandom.RandRange(0, 8);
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

    MatchState->SetRoundNumber(MatchState->GetRoundNumber() + 1);
    StartPreparationPhase();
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
    CurrentBaseLevel = NSBoardGrid::InitialBaseLevel;
    TArray<ANSBoardUnit*> ExistingUnits;
    for (TActorIterator<ANSBoardUnit> It(GetWorld()); It; ++It)
    {
        ExistingUnits.Add(*It);
    }
    for (ANSBoardUnit* Unit : ExistingUnits)
    {
        Unit->Destroy();
    }

    const ANSBoardPlayerController* BoardController =
        Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController());
    const ENSDeckTheme DeckTheme = BoardController
        ? BoardController->GetDeckComponent()->GetSelectedDeckTheme()
        : ENSDeckTheme::LandsOfPharaoh;
    const FName SoldierVisualId = DeckTheme == ENSDeckTheme::SteamAge
        ? FName(TEXT("unit_steam_base_soldier"))
        : FName(TEXT("unit_pharaoh_base_soldier"));

    int32 SpawnedSoldiers = 0;
    for (int32 SoldierIndex = 0; SoldierIndex < NSBoardGrid::InitialSoldierCount; ++SoldierIndex)
    {
        ANSBoardUnit* Soldier = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (Soldier)
        {
            Soldier->InitializeUnit(ENSBoardUnitKind::Soldier, ENSBoardUnitTeam::Player,
                NSBoardGrid::CenterRow, NSBoardGrid::PlayerFrontColumn,
                SoldierIndex % 2 + 1, 1, 1, SoldierVisualId);
            Soldier->ConfigureFormation(SoldierIndex, NSBoardGrid::InitialSoldierCount);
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
    TArray<ANSBoardUnit*> EnemyUnits;
    for (TActorIterator<ANSBoardUnit> It(GetWorld()); It; ++It)
    {
        ANSBoardUnit* Unit = *It;
        if (Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy)
        {
            EnemyUnits.Add(Unit);
        }
        else
        {
            Unit->ResetForPreparation();
        }
    }
    for (ANSBoardUnit* Enemy : EnemyUnits)
    {
        Enemy->Destroy();
    }
}

void ANSBoardGameMode::SpawnEnemySquad()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    const int32 RoundNumber = MatchState ? MatchState->GetRoundNumber() : 1;
    int32 SpawnedCommonSoldiers = 0;
    for (int32 SoldierIndex = 0; SoldierIndex < NSBoardGrid::InitialSoldierCount; ++SoldierIndex)
    {
        ANSBoardUnit* EnemySoldier = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (EnemySoldier)
        {
            EnemySoldier->InitializeUnit(ENSBoardUnitKind::Soldier, ENSBoardUnitTeam::Enemy,
                NSBoardGrid::CenterRow, NSBoardGrid::EnemyFrontColumn,
                SoldierIndex % 2 + 1, 1, 1, FName(TEXT("unit_enemy_common_soldier")));
            EnemySoldier->ConfigureFormation(SoldierIndex, NSBoardGrid::InitialSoldierCount);
            ++SpawnedCommonSoldiers;
        }
    }

    const int32 EnemyWarriorCount = FMath::Clamp(1 + RoundNumber / 3, 1, 3);
    for (int32 EnemyIndex = 0; EnemyIndex < EnemyWarriorCount; ++EnemyIndex)
    {
        ANSBoardUnit* EnemyWarrior = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (EnemyWarrior)
        {
            EnemyWarrior->InitializeUnit(ENSBoardUnitKind::Enemy, ENSBoardUnitTeam::Enemy,
                (EnemyIndex * 2) % NSBoardGrid::Rows, NSBoardGrid::EnemyEntryColumn,
                EnemyIndex % 5 + 1, 1);
        }
    }
    UE_LOG(LogTemp, Display,
        TEXT("ENEMY_ARMY_READY: CommonSoldiers=%d SharedSlot=true IndependentMovement=true Warriors=%d"),
        SpawnedCommonSoldiers, EnemyWarriorCount);
}

void ANSBoardGameMode::BeginUnitCombat()
{
    for (TActorIterator<ANSBoardUnit> It(GetWorld()); It; ++It)
    {
        It->BeginAutoCombat();
    }
}

int32 ANSBoardGameMode::CountAliveUnits(const bool bPlayerTeam) const
{
    int32 AliveCount = 0;
    const ENSBoardUnitTeam ExpectedTeam = bPlayerTeam ? ENSBoardUnitTeam::Player : ENSBoardUnitTeam::Enemy;
    for (TActorIterator<ANSBoardUnit> It(GetWorld()); It; ++It)
    {
        if (It->GetUnitTeam() == ExpectedTeam && It->IsUnitAlive())
        {
            AliveCount += It->GetCombatUnitCount();
        }
    }
    return AliveCount;
}

float ANSBoardGameMode::SumAliveUnitHealth(const bool bPlayerTeam) const
{
    float TotalHealth = 0.0f;
    const ENSBoardUnitTeam ExpectedTeam = bPlayerTeam ? ENSBoardUnitTeam::Player : ENSBoardUnitTeam::Enemy;
    for (TActorIterator<ANSBoardUnit> It(GetWorld()); It; ++It)
    {
        if (It->GetUnitTeam() == ExpectedTeam && It->IsUnitAlive())
        {
            TotalHealth += It->GetHealth();
        }
    }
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
    for (TActorIterator<ANSBoardUnit> It(GetWorld()); It; ++It)
    {
        bAnyMoved |= It->HasMovedDuringCombat();
        bAnyAttacked |= It->HasAttackedDuringCombat();
        const int32 ConfiguredUnitCount = It->GetUnitKind() == ENSBoardUnitKind::Soldier
            ? It->GetStackCount()
            : 1;
        PlayerUnits += It->GetUnitTeam() == ENSBoardUnitTeam::Player ? ConfiguredUnitCount : 0;
        EnemyUnits += It->GetUnitTeam() == ENSBoardUnitTeam::Enemy ? ConfiguredUnitCount : 0;
        if (It->GetUnitKind() == ENSBoardUnitKind::Soldier)
        {
            if (It->GetUnitTeam() == ENSBoardUnitTeam::Player)
            {
                ++PlayerCommonSoldiers;
                PlayerFormationIndices.Add(It->GetFormationIndex());
            }
            else
            {
                ++EnemyCommonSoldiers;
                EnemyFormationIndices.Add(It->GetFormationIndex());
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

    int32 IndependentSoldierActors = 0;
    TSet<int32> FormationIndices;
    for (TActorIterator<ANSBoardUnit> It(GetWorld()); It; ++It)
    {
        if (It->GetUnitTeam() != ENSBoardUnitTeam::Player ||
            It->GetUnitKind() != ENSBoardUnitKind::Soldier)
        {
            continue;
        }

        ++IndependentSoldierActors;
        FormationIndices.Add(It->GetFormationIndex());
        if (It->GetGridRow() != NSBoardGrid::CenterRow ||
            It->GetGridColumn() != NSBoardGrid::PlayerFrontColumn ||
            It->GetStackCount() != 1 ||
            It->GetFormationCount() != NSBoardGrid::InitialSoldierCount)
        {
            return false;
        }
    }
    return IndependentSoldierActors == NSBoardGrid::InitialSoldierCount &&
        FormationIndices.Num() == NSBoardGrid::InitialSoldierCount;
}

void ANSBoardGameMode::FailMatchLoopTest()
{
    UE_LOG(LogTemp, Error, TEXT("MATCH_FULL_LOOP_VALIDATION_TIMEOUT"));
    FPlatformMisc::RequestExitWithStatus(false, 4);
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
    const FString ScreenshotPath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Screenshots"), TEXT("Board2D.png"));
    FScreenshotRequest::RequestScreenshot(ScreenshotPath, false, false);
    UE_LOG(LogTemp, Display, TEXT("BOARD_2D_VISUAL_TEST_CAPTURED: %s"), *ScreenshotPath);

    FTimerHandle FinishTimer;
    GetWorldTimerManager().SetTimer(FinishTimer, this, &ANSBoardGameMode::FinishBoardTest, 1.0f, false);
}

void ANSBoardGameMode::CaptureCombatTest()
{
    const FString ScreenshotPath = FPaths::Combine(FPaths::ProjectSavedDir(),
        TEXT("Screenshots"), TEXT("UnitCombat.png"));
    FScreenshotRequest::RequestScreenshot(ScreenshotPath, false, false);
    UE_LOG(LogTemp, Display, TEXT("UNIT_COMBAT_TEST_CAPTURED: %s"), *ScreenshotPath);
}

void ANSBoardGameMode::CaptureDeckSelectionTest()
{
    const FString ScreenshotPath = FPaths::Combine(FPaths::ProjectSavedDir(),
        TEXT("Screenshots"), TEXT("DeckSelection.png"));
    FScreenshotRequest::RequestScreenshot(ScreenshotPath, false, false);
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
        TEXT("BOARD_GRID_20_SOLDIER_SQUAD_VALIDATION_SUCCESS: Rows=5 ColumnsPerSide=4 SlotsPerSide=20 SharedSoldierSlots=1 IndependentSoldiers=5 FrontRow=2 FrontColumn=3 BaseLevel=1"));

    if (!DeckComponent || !DeckComponent->IsSelectedDeckValid())
    {
        UE_LOG(LogTemp, Error, TEXT("TEST_DECK_VALIDATION_FAILED"));
        FPlatformMisc::RequestExitWithStatus(false, 1);
        return;
    }

    UE_LOG(LogTemp, Display, TEXT("SELECTED_DECK_VALIDATION_SUCCESS: Deck=%s Base=%s Total=102"),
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
