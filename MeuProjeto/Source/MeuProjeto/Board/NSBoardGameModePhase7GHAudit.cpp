#include "Board/NSBoardGameMode.h"

#include "Board/NSBoardPlayerController.h"
#include "Board/NSBoardHUD.h"
#include "Core/NSBoardPlayerState.h"
#include "Core/NSMatchGameState.h"
#include "HAL/PlatformTime.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "Strategy/NSDoctrineComponent.h"
#include "Telemetry/NSLocalTelemetrySubsystem.h"
#include "TimerManager.h"
#include "UI/NSBoardHUDWidget.h"
#include "UI/Match/NSMatchConclusionWidget.h"
#include "UnrealClient.h"
#include "EngineUtils.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "HAL/PlatformMemory.h"

namespace
{
    // Test-only process counter survives level travel; never used without the
    // explicit Phase75ReplayAudit flag and Phase7FullE2E automation.
    int32 Phase75CompletedReplayCycles = 0;
}

bool ANSBoardGameMode::RunPhase7GHContractTest(FString& OutDetails)
{
    if (!FParse::Param(FCommandLine::Get(), TEXT("Phase7GHTest")))
    {
        OutDetails = TEXT("fixture requires -Phase7GHTest");
        return false;
    }
    ANSMatchGameState* State = GetNSMatchGameState();
    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    if (!State || !Controller)
    {
        OutDetails = TEXT("authoritative board fixture unavailable");
        return false;
    }

    TArray<FString> Failures;
    int32 Checks = 0;
    const auto Expect = [&Checks, &Failures](const bool bCondition,
        const TCHAR* Label)
    {
        ++Checks;
        if (!bCondition) Failures.Add(Label);
    };

    State->ResetMatchRoster(100);
    State->SetMatchSeed(70407);
    State->SetSelectedDeck(ENSDeckTheme::LandsOfPharaoh);
    State->SetPlayerFaction(0, TEXT("pharaoh"));
    State->SetPlayerDoctrine(0, TEXT("doctrine.vanguard.human_shield"),
        TEXT("vanguard"), TEXT("Escudo Humano"));
    State->StartMatchClock();
    State->SetPhase(ENSMatchPhase::Preparation, 30.0f);
    InitializeBotBoards();
    PersistentBoards.Add(0, CaptureLiveLocalBoard());
    bLocalEliminationDecisionPending = false;
    bSpectatorMode = false;
    SpectatorPlayerIndex = INDEX_NONE;

    const int32 LocalDamage = State->ApplyDamage(0, 100);
    State->RegisterBaseDamage(1, 0, LocalDamage);
    FNSEliminationRecord LocalElimination;
    LocalElimination.VictimPlayerIndex = 0;
    LocalElimination.EliminatorPlayerIndex = 1;
    State->RegisterEliminationBatch({LocalElimination});
    bLocalEliminationDecisionPending = true;
    Expect(LocalDamage == 100 && !State->IsPlayerAlive(0),
        TEXT("eliminacao local autoritativa"));
    Expect(State->FindMatchPlayer(0) &&
        State->FindMatchPlayer(0)->RankingPosition == 8 &&
        State->FindMatchPlayer(0)->BaseDamageReceived == 100,
        TEXT("colocacao e dano preservados"));

    UNSMatchConclusionWidget* Widget = CreateWidget<UNSMatchConclusionWidget>(
        Controller, UNSMatchConclusionWidget::StaticClass());
    Expect(Widget != nullptr, TEXT("widget de conclusao criado"));
    if (Widget)
    {
        Widget->AddToViewport(900);
        Widget->Refresh(this, State);
        Expect(Widget->IsEliminationChoiceVisible(),
            TEXT("modal Assistir ou Sair visivel"));
    }

    Expect(ChooseSpectateAfterElimination(), TEXT("entrada no spectator"));
    Expect(bSpectatorMode && !CanLocalParticipantAct() && bScoutingActive &&
        State->IsPlayerAlive(SpectatorPlayerIndex),
        TEXT("spectator somente leitura em jogador vivo"));
    const int32 FirstTarget = SpectatorPlayerIndex;
    Expect(SpectateRelativePlayer(1) && SpectatorPlayerIndex != INDEX_NONE &&
        State->IsPlayerAlive(SpectatorPlayerIndex),
        TEXT("troca ciclica de arena"));
    Expect(FirstTarget != SpectatorPlayerIndex,
        TEXT("troca seleciona outra arena quando disponivel"));
    if (Widget)
    {
        Widget->Refresh(this, State);
        Expect(Widget->IsSpectatorBarVisible(),
            TEXT("barra de spectator visivel"));
    }

    ExitBoardScouting();
    for (int32 Victim = 1; Victim <= 6; ++Victim)
    {
        State->SetRoundNumber(Victim + 2);
        const int32 Damage = State->ApplyDamage(Victim, 100);
        State->RegisterBaseDamage(7, Victim, Damage);
        FNSEliminationRecord Record;
        Record.VictimPlayerIndex = Victim;
        Record.EliminatorPlayerIndex = 7;
        State->RegisterEliminationBatch({Record});
        State->RegisterResolvedRound();
    }
    Expect(State->FinalizeChampion() && State->GetChampionPlayerIndex() == 7,
        TEXT("campeao unico e ranking final"));
    CaptureFinalProgressStats();
    State->FinalizeMatchClock();
    State->SetPhase(ENSMatchPhase::MatchEnded, 0.0f);
    TSet<int32> Positions;
    for (const FNSMatchPlayerData& Player : State->GetMatchPlayers())
        Positions.Add(Player.RankingPosition);
    Expect(Positions.Num() == 8 && Positions.Contains(1) && Positions.Contains(8),
        TEXT("ranking final cobre primeiro ao oitavo"));
    Expect(State->GetEliminationHistory().Num() == 7,
        TEXT("historico completo de eliminacoes"));
    Expect(State->FindMatchPlayer(7) &&
        State->FindMatchPlayer(7)->BaseDamageDealt == 600,
        TEXT("dano de Base real acumulado"));
    if (Widget)
    {
        Widget->Refresh(this, State);
        Expect(Widget->IsFinalResultVisible() && Widget->IsResultContentReady(),
            TEXT("resultado final com ranking e stats reais"));
        Expect(Widget->GetRenderedResultText().Contains(
            TEXT("HISTORICO DE ELIMINACOES")),
            TEXT("historico renderizado"));
        Widget->RemoveFromParent();
    }

    State->ResetMatchRoster(100);
    bLocalEliminationDecisionPending = false;
    bSpectatorMode = false;
    SpectatorPlayerIndex = INDEX_NONE;
    Expect(State->GetMatchPlayers().Num() == 8 &&
        State->GetSelectedDeck() == ENSDeckTheme::None &&
        State->GetTotalRoundsResolved() == 0 && !State->HasDamageBeenApplied() &&
        State->GetEliminationHistory().IsEmpty() &&
        State->GetChampionPlayerIndex() == INDEX_NONE &&
        State->GetMatchDurationSeconds() == 0.0f,
        TEXT("reset sem vazamento de partida"));
    const FNSMatchPlayerData* FreshLocal = State->FindMatchPlayer(0);
    Expect(FreshLocal && FreshLocal->FactionId.IsNone() &&
        FreshLocal->DoctrineId.IsNone() && FreshLocal->RoundVictories == 0 &&
        FreshLocal->RoundDefeats == 0 && FreshLocal->BaseDamageDealt == 0 &&
        FreshLocal->BaseDamageReceived == 0,
        TEXT("reset limpa stats, faccao e Doutrina"));

    OutDetails = Failures.IsEmpty()
        ? FString::Printf(TEXT("Checks=%d Eliminacao=Assistir/Sair Spectator=ReadOnly/Arenas Resultado=Ranking1-8/Stats/Historico Reset=Clean"), Checks)
        : FString::Printf(TEXT("Checks=%d Failures=%d [%s]"), Checks,
            Failures.Num(), *FString::Join(Failures, TEXT("; ")));
    return Failures.IsEmpty();
}

void ANSBoardGameMode::StartPhase7GHVisualAudit()
{
    ANSMatchGameState* State = GetNSMatchGameState();
    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    if (!State || !Controller ||
        !(Phase7GHVisualStage.Equals(TEXT("Elimination"), ESearchCase::IgnoreCase) ||
          Phase7GHVisualStage.Equals(TEXT("Spectator"), ESearchCase::IgnoreCase) ||
          Phase7GHVisualStage.Equals(TEXT("Results"), ESearchCase::IgnoreCase)))
    {
        FinishPhase7GHVisualAudit(false, TEXT("invalid stage or runtime services"));
        return;
    }

    if (Controller->IsAwaitingDeckSelection() &&
        !Controller->SelectDeck(ENSDeckTheme::LandsOfPharaoh))
    {
        FinishPhase7GHVisualAudit(false, TEXT("faction selection rejected"));
        return;
    }
    if (State->GetMatchPhase() == ENSMatchPhase::Doctrine && Doctrine)
    {
        const TArray<FNSDoctrineDefinition>& Options = Doctrine->GetPendingOptions(0);
        FString Message;
        if (Options.IsEmpty() || !ChooseLocalDoctrine(Options[0].DoctrineId, Message))
        {
            FinishPhase7GHVisualAudit(false, TEXT("doctrine selection rejected"));
            return;
        }
    }
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    GetWorldTimerManager().ClearTimer(OpponentRevealTimer);

    State->SetRoundNumber(7);
    State->SetPhase(ENSMatchPhase::Preparation, 30.0f);
    const int32 LocalDamage = State->ApplyDamage(0, 100);
    State->RegisterBaseDamage(1, 0, LocalDamage);
    FNSEliminationRecord LocalRecord;
    LocalRecord.VictimPlayerIndex = 0;
    LocalRecord.EliminatorPlayerIndex = 1;
    State->RegisterEliminationBatch({LocalRecord});
    bLocalEliminationDecisionPending = true;
    bSpectatorMode = false;
    SpectatorPlayerIndex = INDEX_NONE;
    State->SetLastRoundMessage(TEXT("Base local destruida - colocacao preservada"));

    if (Phase7GHVisualStage.Equals(TEXT("Spectator"), ESearchCase::IgnoreCase))
    {
        if (!ChooseSpectateAfterElimination())
        {
            FinishPhase7GHVisualAudit(false, TEXT("spectator transition rejected"));
            return;
        }
    }
    else if (Phase7GHVisualStage.Equals(TEXT("Results"), ESearchCase::IgnoreCase))
    {
        bLocalEliminationDecisionPending = false;
        for (int32 Victim = 1; Victim <= 6; ++Victim)
        {
            State->SetRoundNumber(7 + Victim * 2);
            const int32 Damage = State->ApplyDamage(Victim, 100);
            State->RegisterBaseDamage(7, Victim, Damage);
            FNSEliminationRecord Record;
            Record.VictimPlayerIndex = Victim;
            Record.EliminatorPlayerIndex = 7;
            State->RegisterEliminationBatch({Record});
            State->RegisterResolvedRound();
        }
        while (State->GetTotalRoundsResolved() < State->GetRoundNumber())
        {
            State->RegisterResolvedRound();
        }
        if (!State->FinalizeChampion())
        {
            FinishPhase7GHVisualAudit(false, TEXT("champion finalization failed"));
            return;
        }
        CaptureFinalProgressStats();
        State->FinalizeMatchClock();
        State->SetLastRoundMessage(TEXT("Resultado final validado"));
        State->SetPhase(ENSMatchPhase::MatchEnded, 0.0f);
    }

    const FString Filename = FString::Printf(TEXT("Phase7_%s.png"),
        *Phase7GHVisualStage);
    Phase7GHVisualCapturePath = FPaths::Combine(FPaths::ProjectSavedDir(),
        TEXT("Screenshots"), Filename);
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Phase7GHVisualCapturePath), true);
    IFileManager::Get().Delete(*Phase7GHVisualCapturePath, false, true);
    Phase7GHVisualVerifyAttempts = 0;
    FTimerHandle CaptureTimer;
    GetWorldTimerManager().SetTimer(CaptureTimer, this,
        &ANSBoardGameMode::CapturePhase7GHVisualAudit, 0.8f, false);
}

void ANSBoardGameMode::CapturePhase7GHVisualAudit()
{
    FScreenshotRequest::RequestScreenshot(Phase7GHVisualCapturePath, true, false);
    FTimerHandle VerifyTimer;
    GetWorldTimerManager().SetTimer(VerifyTimer, this,
        &ANSBoardGameMode::VerifyPhase7GHVisualAuditCapture, 0.8f, false);
}

void ANSBoardGameMode::VerifyPhase7GHVisualAuditCapture()
{
    ++Phase7GHVisualVerifyAttempts;
    const int64 Size = IFileManager::Get().FileSize(*Phase7GHVisualCapturePath);
    if (Size > 10000)
    {
        FinishPhase7GHVisualAudit(true, FString::Printf(
            TEXT("Stage=%s File=%s Bytes=%lld"), *Phase7GHVisualStage,
            *Phase7GHVisualCapturePath, Size));
        return;
    }
    if (Phase7GHVisualVerifyAttempts >= 5)
    {
        FinishPhase7GHVisualAudit(false, TEXT("screenshot was not persisted"));
        return;
    }
    FTimerHandle RetryTimer;
    GetWorldTimerManager().SetTimer(RetryTimer, this,
        &ANSBoardGameMode::VerifyPhase7GHVisualAuditCapture, 0.5f, false);
}

void ANSBoardGameMode::FinishPhase7GHVisualAudit(const bool bSuccess,
    const FString& Reason)
{
    if (bSuccess)
    {
        UE_LOG(LogTemp, Display, TEXT("PHASE7_GH_VISUAL_SUCCESS: %s"), *Reason);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("PHASE7_GH_VISUAL_FAILED: %s"), *Reason);
    }
    FPlatformMisc::RequestExitWithStatus(false, bSuccess ? 0 : 47);
}

void ANSBoardGameMode::FailPhase7FullE2E(const FString& Reason)
{
    UE_LOG(LogTemp, Error,
        TEXT("PHASE7_FULL_E2E_FAILED: Mode=%s Reason=%s"),
        *Phase7FullE2EMode, *Reason);
    FPlatformMisc::RequestExitWithStatus(false, 49);
}

void ANSBoardGameMode::HandlePhase7FullE2EEliminationChoice()
{
    ANSMatchGameState* State = GetNSMatchGameState();
    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    ANSBoardHUD* HUD = Controller ? Cast<ANSBoardHUD>(Controller->GetHUD()) : nullptr;
    UNSBoardHUDWidget* BoardWidget = HUD ? HUD->GetVerticalSliceWidgetForTest() : nullptr;
    UNSMatchConclusionWidget* Conclusion = BoardWidget
        ? BoardWidget->GetMatchConclusionWidgetForTest() : nullptr;
    if (!bPhase7FullE2E || !State || !Controller || !Conclusion)
    {
        FailPhase7FullE2E(TEXT("elimination UI services unavailable"));
        return;
    }
    if (!bLocalEliminationDecisionPending || State->IsPlayerAlive(0))
    {
        if (State->GetMatchPhase() == ENSMatchPhase::MatchEnded)
        {
            FailPhase7FullE2E(TEXT("match ended before elimination choice"));
        }
        return;
    }

    Conclusion->Refresh(this, State);
    if (!Conclusion->IsEliminationChoiceVisible() ||
        Phase7E2EEliminationRank < 1 || Phase7E2EEliminationRank > 8)
    {
        FailPhase7FullE2E(TEXT("elimination choice or preserved rank invalid"));
        return;
    }

    if (Phase7FullE2EMode.Equals(TEXT("Exit"), ESearchCase::IgnoreCase))
    {
        UE_LOG(LogTemp, Display,
            TEXT("PHASE7_FULL_E2E_ELIMINATION_EXIT: Rank=%d UIIntent=true"),
            Phase7E2EEliminationRank);
        if (!Conclusion->TriggerExitForAutomation())
        {
            FailPhase7FullE2E(TEXT("exit intent rejected"));
        }
        return;
    }

    const ENSMatchPhase Phase = State->GetMatchPhase();
    if (Phase != ENSMatchPhase::Preparation && Phase != ENSMatchPhase::Combat)
    {
        GetWorldTimerManager().SetTimer(Phase7E2EDecisionTimer, this,
            &ANSBoardGameMode::HandlePhase7FullE2EEliminationChoice,
            0.03f, false);
        return;
    }

    const int32 AliveTargets = State->CountAlivePlayers();
    if (AliveTargets < 2 || !Conclusion->TriggerSpectateForAutomation())
    {
        FailPhase7FullE2E(TEXT("spectator could not enter with two live arenas"));
        return;
    }
    const int32 FirstTarget = SpectatorPlayerIndex;
    const bool bChangedArena = SpectateRelativePlayer(1) &&
        SpectatorPlayerIndex != FirstTarget;
    const FNSMatchPlayerData* Local = State->FindMatchPlayer(0);
    const bool bRankPreserved = Local &&
        Local->RankingPosition == Phase7E2EEliminationRank;
    bPhase7E2ESpectatorValidated = bSpectatorMode && bScoutingActive &&
        bChangedArena && !CanLocalParticipantAct() && bRankPreserved;
    if (!bPhase7E2ESpectatorValidated)
    {
        FailPhase7FullE2E(TEXT("spectator readonly, arena switch or rank invariant failed"));
        return;
    }
    UE_LOG(LogTemp, Display,
        TEXT("PHASE7_FULL_E2E_SPECTATOR_SUCCESS: Rank=%d From=P%d To=P%d AliveTargets=%d ReadOnly=true GameplayBlocked=true"),
        Phase7E2EEliminationRank, FirstTarget + 1,
        SpectatorPlayerIndex + 1, AliveTargets);
}

void ANSBoardGameMode::FinishPhase7FullE2EMatch()
{
    ANSMatchGameState* State = GetNSMatchGameState();
    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    ANSBoardHUD* HUD = Controller ? Cast<ANSBoardHUD>(Controller->GetHUD()) : nullptr;
    UNSBoardHUDWidget* BoardWidget = HUD ? HUD->GetVerticalSliceWidgetForTest() : nullptr;
    UNSMatchConclusionWidget* Conclusion = BoardWidget
        ? BoardWidget->GetMatchConclusionWidgetForTest() : nullptr;
    if (!State || !Conclusion || State->GetMatchPhase() != ENSMatchPhase::MatchEnded)
    {
        FailPhase7FullE2E(TEXT("final result services unavailable"));
        return;
    }
    Conclusion->Refresh(this, State);

    TSet<int32> Positions;
    for (const FNSMatchPlayerData& Player : State->GetMatchPlayers())
    {
        Positions.Add(Player.RankingPosition);
    }
    int32 ActiveFractureBoards = 0;
    for (const TPair<int32, FNSPersistentPlayerBoardState>& Entry : PersistentBoards)
    {
        const FNSFracturePlayerState& FractureState =
            Entry.Value.StrategicState.Fracture;
        ActiveFractureBoards += FractureState.bActive &&
            FractureState.WarningRound == 10 &&
            FractureState.ActivationRound == 11 &&
            FractureState.Cells.Num() == 3 ? 1 : 0;
    }
    const FNSMatchPlayerData* Local = State->FindMatchPlayer(0);
    const bool bLocalJourneyValid = Local &&
        (!Local->bEliminated || bPhase7E2ESpectatorValidated);
    const bool bFinalValid = State->CountAlivePlayers() == 1 &&
        State->GetChampionPlayerIndex() != INDEX_NONE &&
        State->GetMatchPlayers().Num() == 8 && Positions.Num() == 8 &&
        Positions.Contains(1) && Positions.Contains(8) &&
        State->GetEliminationHistory().Num() == 7 &&
        State->GetTotalRoundsResolved() >= 20 && CompletedCouncils == 2 &&
        ActiveFractureBoards > 0 && bPhase7E2EGhostObserved &&
        Local && !Local->FactionId.IsNone() && !Local->DoctrineId.IsNone() &&
        bLocalJourneyValid && Conclusion->IsFinalResultVisible() &&
        Conclusion->IsResultContentReady();
    if (!bFinalValid)
    {
        FailPhase7FullE2E(FString::Printf(
            TEXT("final invariant failed Rounds=%d Alive=%d Champion=%d Ranks=%d History=%d Councils=%d Fractures=%d Ghost=%s Doctrine=%s Spectator=%s ResultUI=%s"),
            State->GetTotalRoundsResolved(), State->CountAlivePlayers(),
            State->GetChampionPlayerIndex(), Positions.Num(),
            State->GetEliminationHistory().Num(), CompletedCouncils,
            ActiveFractureBoards, bPhase7E2EGhostObserved ? TEXT("true") : TEXT("false"),
            Local && !Local->DoctrineId.IsNone() ? TEXT("true") : TEXT("false"),
            bPhase7E2ESpectatorValidated ? TEXT("true") : TEXT("false"),
            Conclusion->IsFinalResultVisible() ? TEXT("true") : TEXT("false")));
        return;
    }

    const FString SafeMode = Phase7FullE2EMode.IsEmpty()
        ? TEXT("Complete") : Phase7FullE2EMode;
    const bool bRepeatedAudit = FParse::Param(FCommandLine::Get(), TEXT("Phase75ReplayAudit"));
    const FString CaptureName = bRepeatedAudit
        ? FString::Printf(TEXT("Phase75_Replay_Result_%02d.png"), Phase75CompletedReplayCycles + 1)
        : FString::Printf(TEXT("Phase7_E2E_%s_Result.png"), *SafeMode);
    Phase7FullE2ECapturePath = FPaths::Combine(FPaths::ProjectSavedDir(),
        TEXT("Screenshots"), CaptureName);
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Phase7FullE2ECapturePath), true);
    IFileManager::Get().Delete(*Phase7FullE2ECapturePath, false, true);
    FScreenshotRequest::RequestScreenshot(Phase7FullE2ECapturePath, true, false);
    UE_LOG(LogTemp, Display,
        TEXT("PHASE7_FULL_E2E_MATCH_SUCCESS: Mode=%s Rounds=%d Champion=P%d Ranking=1-8 History=7 Councils=4,20 Fracture=10,11 Ghost=true Doctrine=true ResultUI=true Spectator=%s"),
        *Phase7FullE2EMode, State->GetTotalRoundsResolved(),
        State->GetChampionPlayerIndex() + 1,
        bPhase7E2ESpectatorValidated ? TEXT("true") : TEXT("not_required"));
    GetWorldTimerManager().SetTimer(PhaseTimer, this,
        &ANSBoardGameMode::CompletePhase7FullE2EResultCapture, 0.8f, false);
}

void ANSBoardGameMode::CompletePhase7FullE2EResultCapture()
{
    const int64 CaptureBytes = IFileManager::Get().FileSize(
        *Phase7FullE2ECapturePath);
    if (CaptureBytes < 10000)
    {
        FailPhase7FullE2E(TEXT("real result screenshot was not persisted"));
        return;
    }
    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    ANSBoardHUD* HUD = Controller ? Cast<ANSBoardHUD>(Controller->GetHUD()) : nullptr;
    UNSBoardHUDWidget* BoardWidget = HUD ? HUD->GetVerticalSliceWidgetForTest() : nullptr;
    UNSMatchConclusionWidget* Conclusion = BoardWidget
        ? BoardWidget->GetMatchConclusionWidgetForTest() : nullptr;
    if (!Conclusion)
    {
        FailPhase7FullE2E(TEXT("result UI disappeared before final action"));
        return;
    }

    if (Phase7FullE2EMode.Equals(TEXT("Replay"), ESearchCase::IgnoreCase))
    {
        if (!Conclusion->TriggerReplayForAutomation())
        {
            FailPhase7FullE2E(TEXT("Jogar Novamente UI intent rejected"));
        }
        return;
    }
    if (Phase7FullE2EMode.Equals(TEXT("Menu"), ESearchCase::IgnoreCase))
    {
        if (!Conclusion->TriggerMenuForAutomation())
        {
            FailPhase7FullE2E(TEXT("Voltar ao Menu UI intent rejected"));
        }
        return;
    }
    if (Phase7FullE2EMode.Equals(TEXT("Spectator"), ESearchCase::IgnoreCase))
    {
        UE_LOG(LogTemp, Display,
            TEXT("PHASE7_FULL_E2E_SPECTATOR_RESULT_SUCCESS: Screenshot=%s Bytes=%lld"),
            *Phase7FullE2ECapturePath, CaptureBytes);
        FPlatformMisc::RequestExitWithStatus(false, 0);
        return;
    }
    FailPhase7FullE2E(TEXT("unknown final action"));
}

void ANSBoardGameMode::CapturePhase7ReplayArrival()
{
    ANSMatchGameState* State = GetNSMatchGameState();
    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    ANSBoardPlayerState* PlayerState = Controller
        ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    const bool bCleanSelection = State && Controller && PlayerState &&
        Controller->IsAwaitingDeckSelection() &&
        Controller->GetSelectedDeckTheme() == ENSDeckTheme::None &&
        State->GetMatchPhase() == ENSMatchPhase::DeckSelection &&
        State->GetSelectedDeck() == ENSDeckTheme::None &&
        State->GetMatchPlayers().Num() == 8 &&
        State->GetTotalRoundsResolved() == 0 &&
        State->GetEliminationHistory().IsEmpty() &&
        State->GetChampionPlayerIndex() == INDEX_NONE &&
        !State->HasDamageBeenApplied() && PlayerState->GetGold() == 10 &&
        (!Doctrine || Doctrine->GetSelectedDoctrineId(0).IsNone()) &&
        PersistentBoards.IsEmpty() && CurrentPairingRound.Pairings.IsEmpty() &&
        LiveRoundCombats.IsEmpty() && !bSpectatorMode && !bScoutingActive;
    if (!bCleanSelection)
    {
        FailPhase7FullE2E(TEXT("replay did not arrive at a clean faction selection"));
        return;
    }
    const FString ReplayCaptureName = FParse::Param(FCommandLine::Get(), TEXT("Phase75ReplayAudit"))
        ? FString::Printf(TEXT("Phase75_Replay_Selection_%02d.png"), Phase75CompletedReplayCycles + 1)
        : TEXT("Phase7_PlayAgain_FactionSelection.png");
    Phase7ReplayCapturePath = FPaths::Combine(FPaths::ProjectSavedDir(),
        TEXT("Screenshots"), ReplayCaptureName);
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Phase7ReplayCapturePath), true);
    IFileManager::Get().Delete(*Phase7ReplayCapturePath, false, true);
    FScreenshotRequest::RequestScreenshot(Phase7ReplayCapturePath, true, false);
    GetWorldTimerManager().SetTimer(PhaseTimer, this,
        &ANSBoardGameMode::FinishPhase7ReplayArrival, 0.8f, false);
}

void ANSBoardGameMode::FinishPhase7ReplayArrival()
{
    const int64 CaptureBytes = IFileManager::Get().FileSize(
        *Phase7ReplayCapturePath);
    ANSMatchGameState* State = GetNSMatchGameState();
    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    ANSBoardPlayerState* PlayerState = Controller
        ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    if (CaptureBytes < 10000 || !State || !Controller || !PlayerState ||
        !Controller->IsAwaitingDeckSelection())
    {
        FailPhase7FullE2E(TEXT("replay selection screenshot or clean state invalid"));
        return;
    }

    const bool bStartedDifferentFaction = Controller->SelectDeck(
        ENSDeckTheme::SteamAge);
    UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr;
    const FNSMatchPlayerData* NewLocal = State->FindMatchPlayer(0);
    const bool bNewSessionClean = bStartedDifferentFaction &&
        State->GetSelectedDeck() == ENSDeckTheme::SteamAge &&
        State->GetTotalRoundsResolved() == 0 &&
        State->GetEliminationHistory().IsEmpty() &&
        State->GetChampionPlayerIndex() == INDEX_NONE &&
        !State->HasDamageBeenApplied() && PlayerState->GetGold() == 10 &&
        !bSpectatorMode && CurrentPairingRound.Pairings.IsEmpty() &&
        NewLocal && !NewLocal->FactionId.IsNone() &&
        Telemetry && Telemetry->GetEventCount() >= 1 &&
        Telemetry->GetLastEventField(TEXT("match_started"), TEXT("faction")) ==
            NewLocal->FactionId.ToString() &&
        Telemetry->GetLastEventField(TEXT("match_conclusion"), TEXT("reason")).IsEmpty();
    if (!bNewSessionClean)
    {
        FailPhase7FullE2E(TEXT("new match leaked previous faction, ranking, Gold or telemetry"));
        return;
    }
    UE_LOG(LogTemp, Display,
        TEXT("PHASE7_FULL_E2E_REPLAY_SUCCESS: SelectionScreen=true AutomaticPreviousFaction=false NewFaction=SteamAge Rounds=0 RankingClean=true Gold=10 DoctrineClean=true FractureClean=true GhostClean=true SpectatorClean=true TelemetryNewSession=true Screenshot=%s Bytes=%lld"),
        *Phase7ReplayCapturePath, CaptureBytes);
    if (FParse::Param(FCommandLine::Get(), TEXT("Phase75ReplayAudit")))
    {
        ++Phase75CompletedReplayCycles;
        int32 ActorCount = 0;
        for (TActorIterator<AActor> It(GetWorld()); It; ++It) ++ActorCount;
        TArray<UUserWidget*> TopLevelWidgets;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, TopLevelWidgets,
            UUserWidget::StaticClass(), true);
        const FPlatformMemoryStats Memory = FPlatformMemory::GetStats();
        UE_LOG(LogTemp, Display,
            TEXT("PHASE75_REPLAY_CYCLE: Cycle=%d Actors=%d TopLevelWidgets=%d WorkingSetMB=%.2f CleanSelection=true CleanNewMatch=true"),
            Phase75CompletedReplayCycles, ActorCount, TopLevelWidgets.Num(),
            static_cast<double>(Memory.UsedPhysical) / (1024.0 * 1024.0));
        if (Phase75CompletedReplayCycles < 3) return;
        UE_LOG(LogTemp, Display, TEXT("PHASE75_REPLAY_AUDIT_SUCCESS: CompletedMatches=3 ReplayTransitions=3 SameProcess=true"));
    }
    FPlatformMisc::RequestExitWithStatus(false, 0);
}
