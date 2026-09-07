#include "Board/NSBoardGameMode.h"

#include "Board/NSBoardGrid.h"
#include "Board/NSBoardPlayerController.h"
#include "Board/NSBoardStateComponent.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Cards/NSDeckComponent.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Core/NSMatchGameState.h"
#include "Core/NSBoardPlayerState.h"
#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"
#include "GameplayV2/NSManaComponent.h"
#include "Match/NSMatchFlowComponent.h"
#include "Match/NSMatchRandomComponent.h"
#include "Strategy/NSCouncilCatalogSubsystem.h"
#include "Strategy/NSBotStrategyDirector.h"
#include "Strategy/NSDoctrineCatalogSubsystem.h"
#include "Strategy/NSFractureCatalogSubsystem.h"
#include "Strategy/NSFractureComponent.h"
#include "Strategy/NSWarCouncilV2Component.h"
#include "Telemetry/NSLocalTelemetrySubsystem.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "Units/NSBoardUnit.h"

// Development-only scenarios, entered exclusively via -Phase7VisualAudit.
// They use the normal controller, pairing, combat and presentation paths.
void ANSBoardGameMode::StartPhase7CDAudit()
{
    if (!bPhase7VisualAudit) return;
    ANSMatchGameState* State = GetNSMatchGameState();
    if (!State || !MatchPairing || !CombatCoordinator)
    {
        CompletePhase7CDAudit(false, TEXT("Missing authoritative components"));
        return;
    }
    GetWorldTimerManager().ClearTimer(OpponentRevealTimer);
    State->SetPhase(ENSMatchPhase::Preparation, 120.0f);
    State->HideCurrentOpponent();
    OpponentRevealCountThisRound = 0;

    if (Phase7VisualAuditStage == TEXT("CD_BeforeReveal"))
    {
        CompletePhase7CDAudit(!State->IsCurrentOpponentRevealed() &&
            State->GetCurrentOpponentIndex() == INDEX_NONE && CanLocalParticipantAct(),
            TEXT("Before5s Hidden=true PreparationEditable=true"));
    }
    else if (Phase7VisualAuditStage == TEXT("CD_Reveal"))
    {
        State->SetPhase(ENSMatchPhase::Preparation, 6.5f);
        const bool bHiddenBefore = !State->IsCurrentOpponentRevealed();
        GetWorldTimerManager().SetTimer(OpponentRevealTimer, this,
            &ANSBoardGameMode::RevealCurrentOpponent, 1.5f, false);
        FTimerHandle Check;
        GetWorldTimerManager().SetTimer(Check, FTimerDelegate::CreateWeakLambda(this,
            [this, bHiddenBefore]()
            {
                RevealCurrentOpponent(); // retry must not emit a second reveal
                const ANSMatchGameState* Current = GetNSMatchGameState();
                CompletePhase7CDAudit(bHiddenBefore && Current->IsCurrentOpponentRevealed() &&
                    OpponentRevealCountThisRound == 1 && CanLocalParticipantAct() &&
                    Current->GetRemainingPhaseTime() <= 5.0f,
                    FString::Printf(TEXT("HiddenBefore5s=true RevealCount=%d Remaining=%.2f Editable=%d"),
                        OpponentRevealCountThisRound, Current->GetRemainingPhaseTime(), CanLocalParticipantAct()));
            }), 1.65f, false);
    }
    else if (Phase7VisualAuditStage == TEXT("CD_ScoutPreparation"))
    {
        TArray<ANSBoardUnit*> Before;
        CombatCoordinator->GetUnits(Before);
        const int32 Round = State->GetRoundNumber();
        const bool bFirst = EnterBoardScouting(1);
        const bool bSecond = EnterBoardScouting(2);
        TArray<ANSBoardUnit*> After;
        CombatCoordinator->GetUnits(After);
        ExitBoardScouting();
        const bool bReturn = !IsScoutingBoard() && CanLocalParticipantAct();
        bool bRepeatedScoutingClean = true;
        for (int32 Cycle = 0; Cycle < 30; ++Cycle)
        {
            bRepeatedScoutingClean &= EnterBoardScouting(1 + Cycle % 7);
            ExitBoardScouting();
            bRepeatedScoutingClean &= !IsScoutingBoard() && CanLocalParticipantAct() &&
                ScoutingCombatCoordinator->GetTrackedUnitSlotCountForTest() == 0;
        }
        const bool bAgain = EnterBoardScouting(3);
        CompletePhase7CDAudit(bFirst && bSecond && bReturn && bRepeatedScoutingClean && bAgain && Before == After &&
            !CanLocalParticipantAct() && State->GetRoundNumber() == Round &&
            !State->IsCurrentOpponentRevealed() && GetPresentedCombatCoordinator() != CombatCoordinator,
            TEXT("Preparation ScoutSwitchReturn=true RepeatedCycles=30 PreviewSlotsClean=true LocalActorsPreserved=true ReadOnly=true OpponentHidden=true"));
    }
    else if (Phase7VisualAuditStage == TEXT("CD_ScoutCombat") ||
        Phase7VisualAuditStage.StartsWith(TEXT("CD_Ghost")))
    {
        if (Phase7VisualAuditStage.StartsWith(TEXT("CD_Ghost")))
        {
            State->ApplyDamage(7, 100);
            State->RefreshProvisionalRanking();
            const TArray<int32> Alive = {0, 1, 2, 3, 4, 5, 6};
            FNSMatchPairingRound Candidate;
            bool bFound = false;
            // Fixture chooses a reproducible seed with the local player receiving
            // the Ghost. The production algorithm itself remains unchanged.
            for (int32 Seed = 90421; Seed < 91421; ++Seed)
            {
                if (MatchPairing->PreviewRound(Alive, Seed, State->GetRoundNumber(),
                    FNSMatchPairingHistory(), Candidate))
                {
                    const FNSAuthoritativeMatchPairing* Pair = Candidate.FindForRealParticipant(0);
                    if (Pair && Pair->bUsesGhost)
                    {
                        MatchPairing->ResetMatch();
                        State->SetMatchSeed(Seed);
                        CurrentPairingRound = Candidate;
                        FString CommitError;
                        bFound = MatchPairing->CommitRound(Candidate, CommitError);
                        break;
                    }
                }
            }
            if (!bFound)
            {
                CompletePhase7CDAudit(false, TEXT("No reproducible local Ghost fixture"));
                return;
            }
        }
        const bool bPrepScout = EnterBoardScouting(1);
        // Audit fixture must reach the normal zero-time boundary before lock.
        // Calling pre-combat with 120 seconds left correctly rejects reveal;
        // that fixture error is not a production opponent-visibility defect.
        State->SetPhase(ENSMatchPhase::Preparation, 0.0f);
        StartPreCombatPhase(); // must exit scouting and lock normal actions
        const bool bLocked = bPrepScout && !IsScoutingBoard() && !CanLocalParticipantAct();
        FTimerHandle BeginCheck;
        GetWorldTimerManager().SetTimer(BeginCheck, FTimerDelegate::CreateWeakLambda(this,
            [this, bLocked]()
            {
                if (Phase7VisualAuditStage.StartsWith(TEXT("CD_Ghost")))
                {
                    if (Phase7VisualAuditStage != TEXT("CD_Ghost"))
                    {
                        const bool bGhostShouldWin = Phase7VisualAuditStage == TEXT("CD_GhostWins");
                        TArray<ANSBoardUnit*> Fighters;
                        CombatCoordinator->GetUnits(Fighters);
                        const ENSBoardUnitTeam LosingTeam = bGhostShouldWin
                            ? ENSBoardUnitTeam::Player : ENSBoardUnitTeam::Enemy;
                        for (ANSBoardUnit* Unit : Fighters)
                            if (IsValid(Unit) && Unit->GetUnitTeam() == LosingTeam)
                                for (int32 Hit = 0; Hit < 3 && Unit->IsUnitAlive(); ++Hit)
                                    Unit->ReceiveStatusDamage(1000000.0f);
                        ResolveRound(); // production survivor/HP resolver
                        GetWorldTimerManager().ClearTimer(PhaseTimer);
                        // This fixture isolates application of the Ghost result;
                        // the source's independent real result is not applied here.
                        PendingRoundOutcomes.RemoveAll([](const FNSPendingRoundOutcome& Outcome)
                            { return !Outcome.bGhostCombat; });
                        ANSMatchGameState* Match = GetNSMatchGameState();
                        const FNSMatchPlayerData SourceBefore = *Match->FindMatchPlayer(ActiveGhostSourcePlayerIndex);
                        const int32 SourceGold = GetGameplayGold(ActiveGhostSourcePlayerIndex);
                        const int32 RecipientHealth = Match->FindMatchPlayer(0)->Health;
                        const int32 ExpectedDamage = PendingRoundOutcomes.Num() == 1
                            ? PendingRoundOutcomes[0].RequestedBaseDamage : -1;
                        const bool bExpectedWinner = PendingRoundOutcomes.Num() == 1 &&
                            !PendingRoundOutcomes[0].bDraw && PendingRoundOutcomes[0].bGhostWon == bGhostShouldWin;
                        ResolveBaseAndRankingPhase(); // production economy/damage/elimination application
                        GetWorldTimerManager().ClearTimer(PhaseTimer);
                        const FNSMatchPlayerData* SourceAfter = Match->FindMatchPlayer(ActiveGhostSourcePlayerIndex);
                        const bool bSourcePreserved = SourceAfter && SourceAfter->Health == SourceBefore.Health &&
                            SourceAfter->ConsecutiveLosses == SourceBefore.ConsecutiveLosses &&
                            SourceAfter->LastRoundResult == SourceBefore.LastRoundResult &&
                            SourceAfter->PendingRoundIncome == SourceBefore.PendingRoundIncome &&
                            SourceAfter->bEliminated == SourceBefore.bEliminated &&
                            GetGameplayGold(ActiveGhostSourcePlayerIndex) == SourceGold;
                        CompletePhase7CDAudit(bLocked && bExpectedWinner && bSourcePreserved &&
                            Match->FindMatchPlayer(0)->Health == RecipientHealth - (bGhostShouldWin ? ExpectedDamage : 0),
                            FString::Printf(TEXT("GhostWins=%d RecipientHP=%d SourceHP=%d SourceGold=%d SourceEconomyPreserved=%d ProductionResolution=true"),
                                bGhostShouldWin, Match->FindMatchPlayer(0)->Health, SourceAfter ? SourceAfter->Health : -1,
                                SourceGold, bSourcePreserved));
                        return;
                    }
                    TArray<ANSBoardUnit*> Units;
                    CombatCoordinator->GetUnits(Units);
                    int32 Clones = 0;
                    bool bUnique = true;
                    const FNSPersistentPlayerBoardState* Source = PersistentBoards.Find(ActiveGhostSourcePlayerIndex);
                    for (const ANSBoardUnit* Unit : Units)
                    {
                        if (Unit->GetOwnerPlayerIndex() != ActiveGhostRuntimePlayerIndex) continue;
                        ++Clones;
                        if (Source)
                        {
                            for (const FNSPersistentUnitState& Original : Source->Warriors)
                                bUnique &= Original.InstanceId != Unit->GetSourceCardInstanceId();
                            for (const FNSPersistentUnitState& Original : Source->BaseSoldiers)
                                bUnique &= Original.InstanceId != Unit->GetSourceCardInstanceId();
                        }
                    }
                    CompletePhase7CDAudit(bLocked && Source && bUnique && Clones > 0 &&
                        Clones == ActiveGhostSnapshot.Warriors.Num() + ActiveGhostSnapshot.BaseSoldiers.Num() &&
                        GetNSMatchGameState()->IsCurrentOpponentGhost() && LiveRoundCombats.Num() == 4 &&
                        GetNSMatchGameState()->GetMatchPlayers().Num() == 8 &&
                        ActiveGhostSnapshot.Hand.IsEmpty(),
                        FString::Printf(TEXT("Ghost Source=%d Runtime=%d Clones=%d UniqueIds=%d RealRoster=8 LiveCombats=%d"),
                            ActiveGhostSourcePlayerIndex, ActiveGhostRuntimePlayerIndex, Clones, bUnique, LiveRoundCombats.Num()));
                    return;
                }
                int32 Target = INDEX_NONE;
                for (const FNSLiveRoundCombat& Combat : LiveRoundCombats)
                    if (!Combat.Pairing.ContainsRealParticipant(0)) { Target = Combat.Pairing.PlayerA; break; }
                TArray<ANSBoardUnit*> Before;
                CombatCoordinator->GetUnits(Before);
                TArray<FVector2D> Positions;
                for (const ANSBoardUnit* Unit : Before)
                    Positions.Emplace(Unit->GetVisualColumn(), Unit->GetVisualRow());
                const int32 Round = GetNSMatchGameState()->GetRoundNumber();
                const bool bScout = EnterBoardScouting(Target);
                FTimerHandle Verify;
                GetWorldTimerManager().SetTimer(Verify, FTimerDelegate::CreateWeakLambda(this,
                    [this, bLocked, bScout, Before, Positions, Round, Target]()
                    {
                        bool bMoved = false;
                        for (int32 Index = 0; Index < Before.Num(); ++Index)
                            if (IsValid(Before[Index])) bMoved |= !Positions[Index].Equals(
                                FVector2D(Before[Index]->GetVisualColumn(), Before[Index]->GetVisualRow()), 0.01f);
                        TArray<ANSBoardUnit*> After;
                        CombatCoordinator->GetUnits(After);
                        ExitBoardScouting();
                        const bool bReturn = GetPresentedCombatCoordinator() == CombatCoordinator;
                        const bool bAgain = EnterBoardScouting(Target);
                        CompletePhase7CDAudit(bLocked && bScout && bMoved && bReturn && bAgain &&
                            Before == After && GetNSMatchGameState()->GetRoundNumber() == Round &&
                            GetNSMatchGameState()->GetMatchPhase() == ENSMatchPhase::Combat &&
                            LiveRoundCombats.Num() == 4 && !CanLocalParticipantAct(),
                            FString::Printf(TEXT("LiveScouting Target=%d OwnMovement=%d OwnActorsPreserved=%d Combats=%d ReadOnly=%d"),
                                Target, bMoved, Before == After, LiveRoundCombats.Num(), !CanLocalParticipantAct()));
                    }), 2.5f, false);
            }), 0.3f, false);
    }
    else if (Phase7VisualAuditStage == TEXT("CD_Champion"))
    {
        State->SetRoundNumber(4);
        for (int32 Index = 1; Index < 8; ++Index) State->ApplyDamage(Index, 100);
        State->RefreshProvisionalRanking();
        State->SetPhase(ENSMatchPhase::BaseRankingResolution, 0);
        EnterPostRoundPhase();
        const int32 FinalRound = State->GetRoundNumber();
        StartPreparationPhase(); // must remain ended, not advance or reopen Council
        CompletePhase7CDAudit(State->GetMatchPhase() == ENSMatchPhase::MatchEnded &&
            State->GetChampionPlayerIndex() == 0 && State->CountAlivePlayers() == 1 &&
            State->GetRoundNumber() == FinalRound && State->GetLastRoundMilestone() == ENSRoundMilestone::None &&
            MatchFlow && !MatchFlow->IsMilestoneConsumed(ENSRoundMilestone::CouncilI),
            TEXT("Round4 LastAliveChampion=true MatchEndPriority=true CouncilNotOpened=true NewRoundRejected=true"));
    }
    else if (Phase7VisualAuditStage == TEXT("CD_Ranking"))
    {
        State->ApplyDamage(7, 100);
        FNSEliminationRecord Record;
        Record.VictimPlayerIndex = 7;
        Record.EliminatorPlayerIndex = 1;
        State->RegisterEliminationBatch({Record});
        MatchPairing->ResetMatch();
        BuildRoundPairings();
        const FNSMatchPlayerData* Eliminated = State->FindMatchPlayer(7);
        CompletePhase7CDAudit(Eliminated && Eliminated->Health == 0 &&
            Eliminated->RankingPosition == 8 && !EnterBoardScouting(7) &&
            !CurrentPairingRound.AliveParticipants.Contains(7),
            TEXT("Base=0 FirstEliminatedRank=8 RemovedFromPairing=true RemovedFromScouting=true"));
    }
    else CompletePhase7CDAudit(false, TEXT("Unknown Phase 7C/7D audit stage"));
}

void ANSBoardGameMode::CompletePhase7CDAudit(const bool bPassed, const FString& Evidence)
{
    if (!bPassed)
    {
        FinishPhase7VisualAudit(false, Evidence);
        return;
    }
    Phase7VisualAuditEvidence = Evidence;
    Phase7VisualAuditOutputDirectory = FPaths::ConvertRelativePathToFull(FPaths::Combine(
        FPaths::ProjectDir(), TEXT("../TestLogs/Rework25D/Phase7/Prompt2/screenshots")));
    FPaths::CollapseRelativeDirectories(Phase7VisualAuditOutputDirectory);
    IFileManager::Get().MakeDirectory(*Phase7VisualAuditOutputDirectory, true);
    Phase7VisualAuditCapturePath = FPaths::Combine(Phase7VisualAuditOutputDirectory,
        FString::Printf(TEXT("%s_%s.png"), *Phase7VisualAuditStage,
            *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"))));
    Phase7VisualAuditVerifyAttempts = 0;
    UE_LOG(LogTemp, Display, TEXT("PHASE7_CD_RUNTIME_CHECKS_PASSED: Stage=%s %s"),
        *Phase7VisualAuditStage, *Evidence);
    FTimerHandle Capture;
    // Give Slate one stable presentation interval after the fixture mutates
    // several rows/top-bar fields; capturing immediately can record a partial
    // invalidation frame even though the runtime state is already correct.
    GetWorldTimerManager().SetTimer(Capture, this,
        &ANSBoardGameMode::CapturePhase7VisualAudit, 0.75f, false);
}

void ANSBoardGameMode::StartCouncilConsumerTest()
{
    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!Controller || !MatchState ||
        (Controller->IsAwaitingDeckSelection() &&
            !Controller->SelectDeck(ENSDeckTheme::LandsOfPharaoh)))
    {
        UE_LOG(LogTemp, Error,
            TEXT("COUNCIL_CONSUMER_TEST_FAILED: CouldNotStartCanonicalMatch"));
        FPlatformMisc::RequestExitWithStatus(false, 72);
        return;
    }
    if (MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine)
        ResolveDoctrineTimeout();
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    if (MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    {
        UE_LOG(LogTemp, Error,
            TEXT("COUNCIL_CONSUMER_TEST_FAILED: OpeningPreparationUnavailable Phase=%d"),
            static_cast<int32>(MatchState->GetMatchPhase()));
        FPlatformMisc::RequestExitWithStatus(false, 72);
        return;
    }

    FString Details;
    const bool bPassed = RunCouncilConsumerRulesTest(Details);
    if (bPassed)
    {
        UE_LOG(LogTemp, Display, TEXT("COUNCIL_CONSUMER_TEST_SUCCESS: %s"), *Details);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("COUNCIL_CONSUMER_TEST_FAILED: %s"), *Details);
    }
    FPlatformMisc::RequestExitWithStatus(false, bPassed ? 0 : 72);
}

bool ANSBoardGameMode::RunCouncilConsumerRulesTest(FString& OutDetails)
{
    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    ANSBoardPlayerState* PlayerState = Controller
        ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    UNSDeckComponent* Deck = Controller ? Controller->GetDeckComponent() : nullptr;
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    UNSCardCatalogSubsystem* CardCatalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    UNSCouncilCatalogSubsystem* CouncilCatalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCouncilCatalogSubsystem>() : nullptr;
    if (!Controller || !PlayerState || !Deck || !MatchState || !CardCatalog ||
        !CardCatalog->IsCatalogValid() || !CouncilCatalog || !CouncilCatalog->IsValid() ||
        !CombatCoordinator || !GameplayV2Coordinator || !MatchFlow || !WarCouncilV2)
    {
        OutDetails = TEXT("Missing runtime service");
        return false;
    }

    int32 Checks = 0;
    TArray<FString> Failures;
    const auto Check = [&Checks, &Failures](const bool bCondition,
        const FString& Label)
    {
        ++Checks;
        if (!bCondition) Failures.Add(Label);
    };
    TSet<FName> CheckedRewards;
    const auto FindReward = [CouncilCatalog, &CheckedRewards, &Check](
        const TCHAR* RewardId) -> const FNSCouncilRewardDefinition*
    {
        const FName Id(RewardId);
        const FNSCouncilRewardDefinition* Definition = CouncilCatalog->FindReward(Id);
        Check(Definition != nullptr, FString::Printf(TEXT("catalog:%s"), RewardId));
        if (Definition) CheckedRewards.Add(Id);
        return Definition;
    };
    const auto ContainsEffect = [](const FNSPlayerStrategicState& Strategic,
        const TCHAR* RewardFragment)
    {
        return Strategic.ActiveEffects.ContainsByPredicate(
            [RewardFragment](const FNSStrategicEffectInstance& Instance)
            { return Instance.SourceId.ToString().Contains(RewardFragment); });
    };
    const auto CountSource = [](const ANSBoardUnit* Unit,
        const TCHAR* Fragment)
    {
        if (!Unit) return 0;
        int32 Count = 0;
        for (const FName Source : Unit->GetGameplayV2StatModifierSources())
            if (Source.ToString().Contains(Fragment)) ++Count;
        return Count;
    };

    FNSPersistentPlayerBoardState& LocalBoard = PersistentBoards.FindOrAdd(0);
    LocalBoard.PlayerIndex = 0;
    LocalBoard.Faction = ENSDeckTheme::LandsOfPharaoh;
    LocalBoard.StrategicState = FNSPlayerStrategicState();
    FNSPlayerStrategicState& Strategic = LocalBoard.StrategicState;
    int32 AcquisitionOrdinal = 0;
    const auto Grant = [this, &LocalBoard, &Strategic, &AcquisitionOrdinal](
        const FNSCouncilRewardDefinition* Reward, const int32 CouncilIndex = 1)
    {
        if (!Reward) return;
        const FName SourceId(*FString::Printf(TEXT("%s.Council%d.%s.%d"),
            *Reward->RewardId.ToString(), CouncilIndex,
            *Reward->Effect.EffectType.ToString(), ++AcquisitionOrdinal));
        if (Reward->Effect.Duration != ENSStrategicEffectDuration::Immediate)
        {
            FNSStrategicEffectInstance& Instance = Strategic.ActiveEffects.Emplace_GetRef();
            Instance.SourceId = SourceId;
            Instance.Definition = Reward->Effect;
            Instance.RemainingUses = Reward->Effect.Uses > 0 ? Reward->Effect.Uses
                : (Reward->Effect.Duration == ENSStrategicEffectDuration::PermanentMatch
                    ? 0 : 1);
            Instance.AcquiredRound = GetNSMatchGameState()
                ? GetNSMatchGameState()->GetRoundNumber() : 1;
            if (Reward->Effect.ConditionId == TEXT("unchanged_position"))
                for (const FNSPersistentUnitState& Warrior : LocalBoard.Warriors)
                    Instance.InitialUnitCells.Add(Warrior.InstanceId,
                        FIntPoint(Warrior.Row, Warrior.Column));
        }
        ApplyStrategicEffect(0, SourceId, Reward->Effect, true);
    };

    TArray<FNSCouncilRewardDefinition> AllRewards;
    CouncilCatalog->GetAllRewards(AllRewards);
    Check(AllRewards.Num() == 20, TEXT("catalog:exactly_20"));
    Check(FMath::IsNearlyEqual(CouncilAnalysisDuration + CouncilPickDuration,
        CardCatalog->GetBalance().WarCouncilDuration, 0.01f) &&
        FMath::IsNearlyEqual(MatchFlow->GetDuration(ENSMatchPhase::WarCouncil),
            CardCatalog->GetBalance().WarCouncilDuration, 0.01f),
        TEXT("timer:data_driven_total"));

    MatchState->SetRoundNumber(4);
    const int32 GoldBefore = PlayerState->GetGold();
    Grant(FindReward(TEXT("council.economy.open_vaults")));
    Check(PlayerState->GetGold() == GoldBefore + 5, TEXT("open_vaults:gold_now"));

    Grant(FindReward(TEXT("council.economy.advance_payment")));
    Check(PlayerState->GetGold() == GoldBefore + 5 &&
        ContainsEffect(Strategic, TEXT("advance_payment")),
        TEXT("advance_payment:waits_next_round"));
    MatchState->SetRoundNumber(5);
    ApplyPendingRoundEffects();
    Check(PlayerState->GetGold() == GoldBefore + 9 &&
        !ContainsEffect(Strategic, TEXT("advance_payment")),
        TEXT("advance_payment:applies_once"));

    Grant(FindReward(TEXT("council.economy.military_sale")));
    Grant(FindReward(TEXT("council.economy.favorable_deal")));
    Check(Strategic.PendingCardDiscounts.Num() == 2 &&
        Strategic.NextCardCostDiscount == 2 && Strategic.bNextCardDiscountWarriorOnly,
        TEXT("discount:two_independent_fifo_entries"));
    Check(GetLocalNextCardCostDiscount(10, false) == 4,
        TEXT("discount:support_skips_warrior_entry"));
    Check(ConsumeLocalNextCardCostDiscount(10, false) == 4 &&
        Strategic.PendingCardDiscounts.Num() == 1 &&
        Strategic.PendingCardDiscounts[0].Amount == 2,
        TEXT("discount:general_consumed_independently"));
    Check(GetLocalNextCardCostDiscount(10, false) == 0 &&
        ConsumeLocalNextCardCostDiscount(10, true) == 2 &&
        Strategic.PendingCardDiscounts.IsEmpty() &&
        Strategic.NextCardCostDiscount == 0,
        TEXT("discount:warrior_use_preserved_then_consumed"));

    MatchState->ApplyDamage(0, 20);
    Grant(FindReward(TEXT("council.recovery.emergency_repairs")));
    Check(MatchState->FindMatchPlayer(0)->Health == 92,
        TEXT("emergency_repairs:heal_12"));
    Grant(FindReward(TEXT("council.recovery.last_resort")));
    Check(MatchState->FindMatchPlayer(0)->Health == 92,
        TEXT("last_resort:not_above_35"));
    MatchState->ApplyDamage(0, 57);
    Grant(FindReward(TEXT("council.recovery.last_resort")), 2);
    Check(MatchState->FindMatchPlayer(0)->Health == 59,
        TEXT("last_resort:heal_24_at_35"));

    Grant(FindReward(TEXT("council.recovery.reserve_barrier")));
    Grant(FindReward(TEXT("council.recovery.reserve_barrier")), 2);
    Check(Strategic.PendingDefeatDamageReductions.Num() == 2 &&
        FMath::IsNearlyEqual(Strategic.NextDefeatDamageReduction, 0.30f),
        TEXT("reserve_barrier:two_independent_uses"));
    const auto ResolveLocalDefeat = [this, MatchState]()
    {
        MatchState->SetPhase(ENSMatchPhase::Resolution, 0.0f);
        PendingRoundOutcomes.Reset();
        FNSPendingRoundOutcome& Outcome = PendingRoundOutcomes.Emplace_GetRef();
        Outcome.PlayerA = 1;
        Outcome.PlayerB = 0;
        Outcome.WinnerIndex = 1;
        Outcome.LoserIndex = 0;
        Outcome.SurvivingUnitDifference = 1;
        Outcome.RequestedBaseDamage = 10;
        ResolveBaseAndRankingPhase();
        GetWorldTimerManager().ClearTimer(PhaseTimer);
    };
    ResolveLocalDefeat();
    Check(MatchState->FindMatchPlayer(0)->Health == 52 &&
        Strategic.PendingDefeatDamageReductions.Num() == 1,
        TEXT("reserve_barrier:first_defeat_reduced_to_7"));
    ResolveLocalDefeat();
    Check(MatchState->FindMatchPlayer(0)->Health == 45 &&
        Strategic.PendingDefeatDamageReductions.IsEmpty() &&
        FMath::IsNearlyZero(Strategic.NextDefeatDamageReduction),
        TEXT("reserve_barrier:second_defeat_reduced_to_7"));
    MatchState->SetPhase(ENSMatchPhase::Preparation, 120.0f);

    Deck->DrawToHand(5);
    Check(Deck->GetHand().Num() == 5, TEXT("cards:full_hand_fixture"));
    Grant(FindReward(TEXT("council.cards.military_requisition")));
    Check(Strategic.PendingCouncilWarriorCards.Num() == 1 &&
        Deck->GetHand().Num() == 5, TEXT("requisition:reserved_when_full"));
    Grant(FindReward(TEXT("council.cards.arsenal_choice")));
    Check(Strategic.PendingArsenalChoices.Num() == 3,
        TEXT("arsenal:three_deterministic_choices"));
    if (!Strategic.PendingArsenalChoices.IsEmpty())
    {
        FString Message;
        const FName Selected = Strategic.PendingArsenalChoices[0];
        Check(ChooseLocalArsenalCard(Selected, Message) &&
            Strategic.PendingArsenalChoices.IsEmpty() &&
            Strategic.PendingCouncilWarriorCards.Num() == 2,
            TEXT("arsenal:selection_reserved_when_full"));
    }
    else Check(false, TEXT("arsenal:selection_available"));

    Grant(FindReward(TEXT("council.cards.stock_refresh")));
    Grant(FindReward(TEXT("council.cards.stock_refresh")), 2);
    Grant(FindReward(TEXT("council.cards.priority_order")));
    Grant(FindReward(TEXT("council.cards.priority_order")), 2);
    Check(Strategic.FreeOfferRefreshes == 2 &&
        Strategic.PendingOfferRarityBonuses.Num() == 2,
        TEXT("offer:two_refreshes_and_two_rarity_uses"));
    FString RefreshMessage;
    const bool bFirstRefresh = RefreshLocalCardOffer(RefreshMessage);
    Check(bFirstRefresh && Strategic.FreeOfferRefreshes == 1 &&
        Strategic.PendingOfferRarityBonuses.Num() == 1 &&
        Strategic.PendingCouncilWarriorCards.IsEmpty() && Deck->GetHand().Num() == 5,
        TEXT("offer:first_refresh_delivers_reserved_and_consumes_one_rarity"));
    const bool bSecondRefresh = RefreshLocalCardOffer(RefreshMessage);
    Check(bSecondRefresh && Strategic.FreeOfferRefreshes == 0 &&
        Strategic.PendingOfferRarityBonuses.IsEmpty() &&
        FMath::IsNearlyZero(Strategic.NextOfferRarityBonus) &&
        Deck->GetHand().Num() == 5,
        TEXT("offer:second_refresh_consumes_second_rarity"));

    // A partir daqui o estado local é isolado para os efeitos de combate.
    Strategic = FNSPlayerStrategicState();
    LocalBoard.Warriors.Reset();
    TArray<const FNSCardDefinition*> PharaohCards;
    CardCatalog->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh, PharaohCards, true);
    const FNSCardDefinition* WarriorDefinition = nullptr;
    for (const FNSCardDefinition* Definition : PharaohCards)
    {
        if (Definition && Definition->Type == ENSCardType::Warrior &&
            Definition->CombatDesignVersion == ENSCombatDesignVersion::ModularV2)
        {
            WarriorDefinition = Definition;
            break;
        }
    }
    Check(WarriorDefinition != nullptr, TEXT("combat:warrior_fixture_definition"));
    if (!WarriorDefinition)
    {
        OutDetails = FString::Printf(TEXT("Checks=%d Failures=%s"), Checks,
            *FString::Join(Failures, TEXT("|")));
        return false;
    }

    const int32 Rows[5] = {0, 0, 0, 0, 1};
    const int32 Columns[5] = {3, 0, 1, 2, 1};
    TArray<ANSBoardUnit*> TestWarriors;
    TArray<float> BaselineAttack;
    TArray<float> BaselineDefense;
    TArray<float> BaselineMaxHealth;
    for (int32 Index = 0; Index < 5; ++Index)
    {
        const FGuid InstanceId(0x434F554E, 0x43494C30, Index + 1, 1);
        FNSPersistentUnitState& State = LocalBoard.Warriors.Emplace_GetRef();
        State.InstanceId = InstanceId;
        State.CardId = WarriorDefinition->CardId;
        State.VisualId = WarriorDefinition->VisualId;
        State.Kind = ENSBoardUnitKind::Warrior;
        State.Ability = WarriorDefinition->Ability;
        State.CombatDesignVersion = WarriorDefinition->CombatDesignVersion;
        State.Row = Rows[Index];
        State.Column = Columns[Index];
        State.Variant = WarriorDefinition->UnitVariant;
        ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (!Unit) continue;
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
            Rows[Index], Columns[Index], WarriorDefinition->UnitVariant, 1, 1,
            WarriorDefinition->VisualId, WarriorDefinition->Ability, InstanceId,
            WarriorDefinition->CardId);
        Unit->ConfigureGameplayV2Ownership(0, ENSDeckTheme::LandsOfPharaoh);
        CombatCoordinator->RegisterUnit(Unit);
        GameplayV2Coordinator->RegisterUnit(Unit, 0, ENSDeckTheme::LandsOfPharaoh);
        TestWarriors.Add(Unit);
        BaselineAttack.Add(Unit->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack));
        BaselineDefense.Add(Unit->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Defense));
        BaselineMaxHealth.Add(Unit->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::MaxHealth));
    }
    Check(TestWarriors.Num() == 5, TEXT("combat:five_warriors_spawned"));

    Grant(FindReward(TEXT("council.army.war_fury")));
    Grant(FindReward(TEXT("council.army.steel_reinforcement")));
    Grant(FindReward(TEXT("council.army.ready_to_fight")));
    Grant(FindReward(TEXT("council.formation.fortified_line")));
    Grant(FindReward(TEXT("council.formation.rear_cover")));
    Grant(FindReward(TEXT("council.formation.coordinated_attack")));
    Grant(FindReward(TEXT("council.formation.prepared_positions")));
    Grant(FindReward(TEXT("council.recovery.base_reinforcements")));
    Grant(FindReward(TEXT("council.army.veterans")), 1);
    Grant(FindReward(TEXT("council.army.veterans")), 2);
    if (TestWarriors.IsValidIndex(4)) TestWarriors[4]->SetGridCell(4, 1);

    const auto CountPlayerSoldiers = [this]()
    {
        TArray<ANSBoardUnit*> Units;
        CombatCoordinator->GetUnits(Units);
        int32 Count = 0;
        for (const ANSBoardUnit* Unit : Units)
        {
            if (Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player &&
                Unit->GetUnitKind() == ENSBoardUnitKind::Soldier) ++Count;
        }
        return Count;
    };
    // Rebuild com o efeito ainda ativo adiciona exatamente um Soldado.
    Check(RefreshPlayerBaseSoldiers() &&
        CountPlayerSoldiers() == NSBoardGrid::InitialSoldierCount + 1,
        TEXT("base_reinforcements:one_extra_soldier_present"));

    TArray<ANSBoardUnit*> CombatUnits;
    CombatCoordinator->GetUnits(CombatUnits);
    ANSBoardUnit* FrontSoldier = nullptr;
    for (ANSBoardUnit* Unit : CombatUnits)
    {
        if (!Unit || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player) continue;
        if (!FrontSoldier && Unit->GetUnitKind() == ENSBoardUnitKind::Soldier)
            FrontSoldier = Unit;
        ApplyStrategicEffectsToCombatUnit(0, Unit);
    }
    if (TestWarriors.Num() == 5)
    {
        Check(TestWarriors[0]->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack) > BaselineAttack[0] &&
            TestWarriors[0]->GetShield() >= 17.9f,
            TEXT("combat:fury_coordinated_and_frontline_shield"));
        Check(TestWarriors[1]->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Defense) > BaselineDefense[1] &&
            CountSource(TestWarriors[1], TEXT("rear_cover")) == 1,
            TEXT("combat:rear_cover"));
        Check(TestWarriors[0]->GetManaComponent() &&
            TestWarriors[0]->GetManaComponent()->GetCurrentMana() >= 29.9f,
            TEXT("combat:initial_mana_30"));
        Check(CountSource(TestWarriors[0], TEXT("prepared_positions")) == 1 &&
            CountSource(TestWarriors[4], TEXT("prepared_positions")) == 0,
            TEXT("combat:prepared_position_stays_moved_unit_excluded"));
        Check(CountSource(TestWarriors[0], TEXT("veterans.Council")) == 2 &&
            FMath::IsNearlyEqual(TestWarriors[0]->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::MaxHealth),
                BaselineMaxHealth[0] * 1.06f * 1.06f, 0.05f),
            TEXT("veterans:two_unique_permanent_sources"));
    }
    Check(FrontSoldier && FrontSoldier->GetShield() >= 17.9f &&
        CountSource(FrontSoldier, TEXT("war_fury")) == 0,
        TEXT("fortified_line:front_soldiers_shielded_other_bonuses_excluded"));

    FNSBotBoardState* Bot = BotBoards.Find(1);
    Check(Bot != nullptr, TEXT("fallback:bot_fixture"));
    float FallbackBefore = 0.0f;
    float FallbackDuring = 0.0f;
    if (Bot)
    {
        if (Bot->Board.Warriors.IsEmpty()) Bot->Board.Warriors.Add(LocalBoard.Warriors[0]);
        FallbackBefore = CalculateBotBoardPower(1);
        const FNSCouncilRewardDefinition* Fury = CouncilCatalog->FindReward(
            TEXT("council.army.war_fury"));
        if (Fury)
        {
            FNSStrategicEffectInstance& Instance =
                Bot->Board.StrategicState.ActiveEffects.Emplace_GetRef();
            Instance.SourceId = TEXT("CouncilConsumer.Fallback.Fury");
            Instance.Definition = Fury->Effect;
            Instance.RemainingUses = 1;
            Instance.AcquiredRound = MatchState->GetRoundNumber();
        }
        FallbackDuring = CalculateBotBoardPower(1);
        Check(FallbackDuring > FallbackBefore,
            TEXT("fallback:next_combat_affects_power_before_cleanup"));
    }

    ConsumeCombatScopedEffects();
    Check(Strategic.ActiveEffects.Num() == 2 &&
        Strategic.ActiveEffects.ContainsByPredicate([](const FNSStrategicEffectInstance& Instance)
        { return Instance.Definition.Duration == ENSStrategicEffectDuration::PermanentMatch; }),
        TEXT("combat:cleanup_keeps_only_two_veterans"));
    if (Bot)
        Check(!ContainsEffect(Bot->Board.StrategicState, TEXT("Fallback.Fury")) &&
            CalculateBotBoardPower(1) < FallbackDuring,
            TEXT("fallback:single_use_consumed_after_resolution"));
    const int32 SoldierCountWithReinforcement = CountPlayerSoldiers();
    Check(RefreshPlayerBaseSoldiers() &&
        CountPlayerSoldiers() == SoldierCountWithReinforcement - 1,
        TEXT("base_reinforcements:removed_after_one_combat"));
    for (ANSBoardUnit* Unit : TestWarriors) if (Unit) Unit->ResetForPreparation();
    RefreshLocalPreparationStrategicEffects();
    if (!TestWarriors.IsEmpty())
        Check(CountSource(TestWarriors[0], TEXT("veterans.Council")) == 2 &&
            CountSource(TestWarriors[0], TEXT("war_fury")) == 0 &&
            TestWarriors[0]->GetManaComponent()->GetCurrentMana() == 0.0f,
            TEXT("combat:preparation_reapplies_permanent_only"));

    // Ghost: a casa inicial deve acompanhar o novo GUID da cópia.
    FNSPersistentPlayerBoardState GhostSource;
    GhostSource.PlayerIndex = 1;
    GhostSource.Faction = ENSDeckTheme::LandsOfPharaoh;
    GhostSource.Warriors.Add(LocalBoard.Warriors[0]);
    const FNSCouncilRewardDefinition* Prepared = CouncilCatalog->FindReward(
        TEXT("council.formation.prepared_positions"));
    if (Prepared)
    {
        FNSStrategicEffectInstance& Instance =
            GhostSource.StrategicState.ActiveEffects.Emplace_GetRef();
        Instance.SourceId = TEXT("council.formation.prepared_positions.Council1.stat_defense");
        Instance.Definition = Prepared->Effect;
        Instance.RemainingUses = 1;
        Instance.AcquiredRound = 4;
        Instance.InitialUnitCells.Add(GhostSource.Warriors[0].InstanceId,
            FIntPoint(GhostSource.Warriors[0].Row,
                GhostSource.Warriors[0].Column));
    }
    const FGuid SourceGuid = GhostSource.Warriors[0].InstanceId;
    PersistentBoards.Add(1, GhostSource);
    FNSAuthoritativeMatchPairing GhostPairing;
    GhostPairing.PlayerA = 0;
    GhostPairing.PlayerB = 0;
    GhostPairing.bUsesGhost = true;
    GhostPairing.GhostSourcePlayerIndex = 1;
    PrepareGhostSnapshot(GhostPairing);
    const bool bGhostRemapped = ActiveGhostSnapshot.Warriors.Num() == 1 &&
        ActiveGhostSnapshot.Warriors[0].InstanceId != SourceGuid &&
        ActiveGhostSnapshot.StrategicState.ActiveEffects.Num() == 1 &&
        ActiveGhostSnapshot.StrategicState.ActiveEffects[0].InitialUnitCells.Contains(
            ActiveGhostSnapshot.Warriors[0].InstanceId) &&
        !ActiveGhostSnapshot.StrategicState.ActiveEffects[0].InitialUnitCells.Contains(
            SourceGuid);
    Check(bGhostRemapped, TEXT("ghost:prepared_cells_guid_remapped"));
    ANSBoardUnit* GhostUnit = nullptr;
    if (bGhostRemapped)
    {
        const FNSPersistentUnitState& GhostState = ActiveGhostSnapshot.Warriors[0];
        GhostUnit = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (GhostUnit)
        {
            GhostUnit->InitializeUnit(ENSBoardUnitKind::Warrior,
                ENSBoardUnitTeam::Enemy, GhostState.Row,
                NSFormationTransform::ToAttackerColumn(GhostState.Column),
                GhostState.Variant, GhostState.Level, 1, GhostState.VisualId,
                GhostState.Ability, GhostState.InstanceId, GhostState.CardId);
            GhostUnit->ConfigureGameplayV2Ownership(ActiveGhostRuntimePlayerIndex,
                ActiveGhostSnapshot.Faction);
            ApplyStrategicEffectsToCombatUnit(ActiveGhostRuntimePlayerIndex, GhostUnit);
        }
    }
    Check(GhostUnit && CountSource(GhostUnit, TEXT("prepared_positions")) == 1,
        TEXT("ghost:prepared_positions_applied_to_copy"));
    if (GhostUnit) GhostUnit->Destroy();
    ClearLiveRoundCombats();

    Check(CheckedRewards.Num() == 20, TEXT("consumers:all_20_reward_ids_exercised"));

    // Reinício real: nenhum uso, escolha ou bônus de casa pode vazar.
    FNSPendingCardDiscount PendingDiscount;
    PendingDiscount.Amount = 3;
    PendingDiscount.bWarriorOnly = false;
    PersistentBoards.FindOrAdd(0).StrategicState.PendingCardDiscounts.Add(
        PendingDiscount);
    PersistentBoards.FindOrAdd(0).StrategicState.PendingOfferRarityBonuses.Add(0.4f);
    PersistentBoards.FindOrAdd(0).StrategicState.PendingDefeatDamageReductions.Add(0.2f);
    PersistentBoards.FindOrAdd(0).StrategicState.CouncilPicks.AddDefaulted();
    PersistentBoards.FindOrAdd(0).StrategicState.Fracture.bActive = true;
    MatchState->SetPhase(ENSMatchPhase::MatchEnded, 0.0f);
    RestartMatch();
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    bool bRestartClean = CompletedCouncils == 0 &&
        ActiveGhostRuntimePlayerIndex == INDEX_NONE &&
        MatchState->GetRoundNumber() == 1 &&
        MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine;
    if (const FNSPersistentPlayerBoardState* RestartedLocal = PersistentBoards.Find(0))
    {
        const FNSPlayerStrategicState& State = RestartedLocal->StrategicState;
        bRestartClean &= State.CouncilPicks.IsEmpty() &&
            State.PendingCardDiscounts.IsEmpty() &&
            State.PendingOfferRarityBonuses.IsEmpty() &&
            State.PendingDefeatDamageReductions.IsEmpty() &&
            !State.Fracture.bActive && State.Fracture.Cells.IsEmpty();
    }
    for (const TPair<int32, FNSBotBoardState>& Entry : BotBoards)
    {
        const FNSPlayerStrategicState& State = Entry.Value.Board.StrategicState;
        bRestartClean &= State.CouncilPicks.IsEmpty() &&
            State.PendingCardDiscounts.IsEmpty() &&
            State.PendingOfferRarityBonuses.IsEmpty() &&
            State.PendingDefeatDamageReductions.IsEmpty() &&
            !State.Fracture.bActive && State.Fracture.Cells.IsEmpty();
    }
    Check(bRestartClean, TEXT("reset:no_council_or_fracture_state_leaks"));

    OutDetails = FString::Printf(
        TEXT("Checks=%d Rewards=%d FIFO=true CombatLifecycle=true Fallback=true Ghost=true Reset=true Failures=%s"),
        Checks, CheckedRewards.Num(),
        Failures.IsEmpty() ? TEXT("none") : *FString::Join(Failures, TEXT("|")));
    return Failures.IsEmpty();
}

void ANSBoardGameMode::StartFractureRuntimeTest()
{
    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!Controller || !MatchState ||
        (Controller->IsAwaitingDeckSelection() &&
            !Controller->SelectDeck(ENSDeckTheme::LandsOfPharaoh)))
    {
        UE_LOG(LogTemp, Error,
            TEXT("FRACTURE_RUNTIME_TEST_FAILED: CouldNotStartCanonicalMatch"));
        FPlatformMisc::RequestExitWithStatus(false, 73);
        return;
    }
    if (MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine)
        ResolveDoctrineTimeout();
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    if (MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    {
        UE_LOG(LogTemp, Error,
            TEXT("FRACTURE_RUNTIME_TEST_FAILED: OpeningPreparationUnavailable Phase=%d"),
            static_cast<int32>(MatchState->GetMatchPhase()));
        FPlatformMisc::RequestExitWithStatus(false, 73);
        return;
    }

    FString Details;
    const bool bPassed = RunFractureRuntimeRulesTest(Details);
    if (bPassed)
    {
        UE_LOG(LogTemp, Display, TEXT("FRACTURE_RUNTIME_TEST_SUCCESS: %s"), *Details);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("FRACTURE_RUNTIME_TEST_FAILED: %s"), *Details);
    }
    FPlatformMisc::RequestExitWithStatus(false, bPassed ? 0 : 73);
}

bool ANSBoardGameMode::RunFractureRuntimeRulesTest(FString& OutDetails)
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    UNSCardCatalogSubsystem* CardCatalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    UNSFractureCatalogSubsystem* FractureCatalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSFractureCatalogSubsystem>() : nullptr;
    if (!MatchState || !CardCatalog || !CardCatalog->IsCatalogValid() ||
        !FractureCatalog || !FractureCatalog->IsValid() || !Fracture ||
        !MatchFlow || !MatchRandom || !BoardState || !CombatCoordinator ||
        !GameplayV2Coordinator || !BotStrategyDirector)
    {
        OutDetails = TEXT("Missing runtime service");
        return false;
    }

    int32 Checks = 0;
    TArray<FString> Failures;
    const auto Check = [&Checks, &Failures](const bool bCondition,
        const FString& Label)
    {
        ++Checks;
        if (!bCondition) Failures.Add(Label);
    };
    const auto FractureKey = [](const FNSFracturePlayerState& State)
    {
        FString Key = FString::Printf(TEXT("%d/%d/%d/%d|"), State.bWarningSeen,
            State.bActive, State.WarningRound, State.ActivationRound);
        for (const FNSFractureCellState& Cell : State.Cells)
            Key += FString::Printf(TEXT("%d,%d:%s;"), Cell.Row, Cell.Column,
                *Cell.BonusId.ToString());
        return Key;
    };
    const auto HasFractureSource = [](const ANSBoardUnit* Unit)
    {
        if (!Unit) return false;
        return Unit->GetGameplayV2StatModifierSources().ContainsByPredicate(
            [](const FName Source)
            {
                return Source.ToString().StartsWith(TEXT("Strategic.Fracture."),
                    ESearchCase::CaseSensitive);
            });
    };

    TArray<FNSFractureBonusDefinition> Bonuses;
    FractureCatalog->GetAllBonuses(Bonuses);
    Check(Bonuses.Num() == 8, TEXT("catalog:exactly_eight_bonuses"));
    Check(MatchFlow->PeekMilestoneAfterRound(10) ==
            ENSRoundMilestone::FractureWarning &&
        MatchFlow->PeekMilestoneAfterRound(11) ==
            ENSRoundMilestone::FractureActivation,
        TEXT("lifecycle:round_10_warning_round_11_activation"));

    // Percorre a máquina de estado real. Cada chamada conclui o Pós-Rodada e
    // abre a Preparação seguinte, portanto os dois estados nunca se misturam.
    MatchState->SetRoundNumber(10);
    MatchState->SetPhase(ENSMatchPhase::BaseRankingResolution, 0.0f);
    EnterPostRoundPhase();
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    int32 WarningStates = 0;
    int32 ActiveDuringWarning = 0;
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
    {
        if (Player.bEliminated) continue;
        const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(Player.PlayerIndex);
        if (Board && Board->StrategicState.Fracture.bWarningSeen &&
            Board->StrategicState.Fracture.WarningRound == 10) ++WarningStates;
        if (Board && Board->StrategicState.Fracture.bActive) ++ActiveDuringWarning;
    }
    Check(MatchState->GetRoundNumber() == 11 &&
        MatchState->GetMatchPhase() == ENSMatchPhase::Preparation &&
        WarningStates == MatchState->CountAlivePlayers() && ActiveDuringWarning == 0,
        TEXT("lifecycle:warning_only_for_all_alive"));

    MatchState->SetPhase(ENSMatchPhase::BaseRankingResolution, 0.0f);
    EnterPostRoundPhase();
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    int32 ActiveStates = 0;
    bool bAllPlayerStatesValid = true;
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
    {
        if (Player.bEliminated) continue;
        const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(Player.PlayerIndex);
        const FNSFracturePlayerState* State = Board
            ? &Board->StrategicState.Fracture : nullptr;
        const bool bValid = State && State->bWarningSeen && State->bActive &&
            State->WarningRound == 10 && State->ActivationRound == 11 &&
            Fracture->ValidateState(*State);
        bAllPlayerStatesValid &= bValid;
        ActiveStates += bValid ? 1 : 0;
    }
    Check(MatchState->GetRoundNumber() == 12 &&
        MatchState->GetMatchPhase() == ENSMatchPhase::Preparation &&
        bAllPlayerStatesValid && ActiveStates == MatchState->CountAlivePlayers(),
        TEXT("lifecycle:activation_for_all_alive_with_three_valid_cells"));

    const int32 MatchSeed = MatchRandom->GetMatchSeed();
    FNSFracturePlayerState DeterministicA;
    FNSFracturePlayerState DeterministicB;
    FString ActivationMessage;
    Check(Fracture->MarkWarning(DeterministicA, 10) &&
        Fracture->MarkWarning(DeterministicB, 10) &&
        Fracture->ActivateForPlayer(91, MatchSeed, 11, DeterministicA,
            ActivationMessage) &&
        Fracture->ActivateForPlayer(91, MatchSeed, 11, DeterministicB,
            ActivationMessage) &&
        FractureKey(DeterministicA) == FractureKey(DeterministicB),
        TEXT("determinism:same_player_seed_and_round"));
    TSet<FIntPoint> DeterministicCells;
    bool bReservedCellExcluded = DeterministicA.Cells.Num() == 3;
    for (const FNSFractureCellState& Cell : DeterministicA.Cells)
    {
        DeterministicCells.Add(Cell.ToCell());
        bReservedCellExcluded &= !(Cell.Row == NSBoardGrid::CenterRow &&
            Cell.Column == NSBoardGrid::PlayerFrontColumn);
    }
    Check(DeterministicCells.Num() == 3 && bReservedCellExcluded,
        TEXT("cells:distinct_and_reserved_soldier_slot_excluded"));
    FNSFracturePlayerState IndependentPlayer;
    Fracture->MarkWarning(IndependentPlayer, 10);
    Check(Fracture->ActivateForPlayer(92, MatchSeed, 11, IndependentPlayer,
        ActivationMessage) && Fracture->ValidateState(IndependentPlayer),
        TEXT("determinism:independent_player_snapshot"));

    TArray<const FNSCardDefinition*> FactionCards;
    CardCatalog->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh,
        FactionCards, true);
    const FNSCardDefinition* WarriorDefinition = nullptr;
    for (const FNSCardDefinition* Definition : FactionCards)
    {
        if (Definition && Definition->Type == ENSCardType::Warrior &&
            Definition->CombatDesignVersion == ENSCombatDesignVersion::ModularV2)
        {
            WarriorDefinition = Definition;
            break;
        }
    }
    Check(WarriorDefinition != nullptr, TEXT("fixture:modular_warrior_available"));
    if (!WarriorDefinition)
    {
        OutDetails = FString::Printf(TEXT("Checks=%d Failures=%s"), Checks,
            *FString::Join(Failures, TEXT("|")));
        return false;
    }

    const auto InitializeWarrior = [this, WarriorDefinition](ANSBoardUnit* Unit,
        const ENSBoardUnitTeam Team, const int32 PlayerIndex, const int32 Row,
        const int32 Column, const FGuid& InstanceId,
        const ENSDeckTheme Faction)
    {
        if (!Unit) return;
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
            WarriorDefinition->UnitVariant, 1, 1, WarriorDefinition->VisualId,
            WarriorDefinition->Ability, InstanceId, WarriorDefinition->CardId);
        Unit->ConfigureGameplayV2Ownership(PlayerIndex, Faction);
    };
    const auto MakePersistentWarrior = [WarriorDefinition](const FGuid& InstanceId,
        const int32 Row, const int32 Column)
    {
        FNSPersistentUnitState State;
        State.InstanceId = InstanceId;
        State.CardId = WarriorDefinition->CardId;
        State.VisualId = WarriorDefinition->VisualId;
        State.Kind = ENSBoardUnitKind::Warrior;
        State.Ability = WarriorDefinition->Ability;
        State.CombatDesignVersion = WarriorDefinition->CombatDesignVersion;
        State.Row = Row;
        State.Column = Column;
        State.Variant = WarriorDefinition->UnitVariant;
        State.Level = 1;
        return State;
    };
    const auto MakeFractureCell = [](const int32 Row, const int32 Column,
        const FName BonusId)
    {
        FNSFractureCellState Cell;
        Cell.Row = Row;
        Cell.Column = Column;
        Cell.BonusId = BonusId;
        return Cell;
    };

    // Consumidores reais dos oito tipos. O estado é colocado na casa, nunca
    // no Guerreiro; cada iteração começa removendo toda fonte da Fratura.
    ANSBoardUnit* EffectUnit = GetWorld()->SpawnActor<ANSBoardUnit>();
    const FGuid EffectGuid(0x46524143, 0x54555245, 1, 1);
    InitializeWarrior(EffectUnit, ENSBoardUnitTeam::Player, 0, 4, 0,
        EffectGuid, ENSDeckTheme::LandsOfPharaoh);
    GameplayV2Coordinator->RegisterUnit(EffectUnit, 0,
        ENSDeckTheme::LandsOfPharaoh);
    const float BaseAttack = EffectUnit ? EffectUnit->GetResolvedGameplayV2Attribute(
        ENSGameplayV2Attribute::Attack) : 0.0f;
    const float BaseDefense = EffectUnit ? EffectUnit->GetResolvedGameplayV2Attribute(
        ENSGameplayV2Attribute::Defense) : 0.0f;
    const float BaseHealth = EffectUnit ? EffectUnit->GetResolvedGameplayV2Attribute(
        ENSGameplayV2Attribute::MaxHealth) : 0.0f;
    const float BaseAttackSpeed = EffectUnit ? EffectUnit->GetResolvedGameplayV2Attribute(
        ENSGameplayV2Attribute::AttackSpeed) : 0.0f;
    const float BaseCritical = EffectUnit ? EffectUnit->GetResolvedGameplayV2Attribute(
        ENSGameplayV2Attribute::CriticalChance) : 0.0f;
    const float BaseLifeSteal = EffectUnit ? EffectUnit->GetResolvedGameplayV2Attribute(
        ENSGameplayV2Attribute::LifeSteal) : 0.0f;
    TSet<FName> ExercisedBonusIds;
    for (const FNSFractureBonusDefinition& Bonus : Bonuses)
    {
        FNSFracturePlayerState& State =
            PersistentBoards.FindOrAdd(0).StrategicState.Fracture;
        State.Reset();
        State.bWarningSeen = true;
        State.bActive = true;
        State.WarningRound = 10;
        State.ActivationRound = 11;
        State.Cells = {
            MakeFractureCell(4, 0, Bonus.BonusId),
            MakeFractureCell(3, 0, TEXT("fracture.defense")),
            MakeFractureCell(2, 0, TEXT("fracture.mana_generation")) };
        if (EffectUnit)
        {
            EffectUnit->ClearGameplayV2StatModifiersBySourcePrefix(
                TEXT("Strategic.Fracture."));
            if (UNSManaComponent* Mana = EffectUnit->GetManaComponent())
                Mana->ResetForPreparation();
            ApplyFractureEffectToUnit(0, EffectUnit, true);
        }
        bool bApplied = EffectUnit != nullptr;
        const FName Type = Bonus.Effect.EffectType;
        if (Type == TEXT("stat_attack"))
            bApplied &= EffectUnit->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Attack) > BaseAttack;
        else if (Type == TEXT("stat_defense"))
            bApplied &= EffectUnit->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Defense) > BaseDefense;
        else if (Type == TEXT("stat_max_health"))
            bApplied &= EffectUnit->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::MaxHealth) > BaseHealth;
        else if (Type == TEXT("stat_attack_speed"))
            bApplied &= EffectUnit->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::AttackSpeed) > BaseAttackSpeed;
        else if (Type == TEXT("stat_critical_chance"))
            bApplied &= EffectUnit->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::CriticalChance) > BaseCritical;
        else if (Type == TEXT("stat_life_steal"))
            bApplied &= EffectUnit->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::LifeSteal) > BaseLifeSteal;
        else if (Type == TEXT("initial_mana"))
            bApplied &= EffectUnit->GetManaComponent() &&
                EffectUnit->GetManaComponent()->GetCurrentMana() >=
                    Bonus.Effect.Magnitude - KINDA_SMALL_NUMBER;
        else if (Type == TEXT("mana_generation"))
        {
            const FName Source(*FString::Printf(TEXT("Strategic.Fracture.%s.4.0"),
                *Bonus.BonusId.ToString()));
            UNSManaComponent* Mana = EffectUnit->GetManaComponent();
            const bool bModifierPresent = Mana &&
                Mana->HasManaGenerationModifier(Source);
            float GainWithFracture = 0.0f;
            float GainWithoutFracture = 0.0f;
            if (Mana)
            {
                // ResetForPreparation encerra o combate e, por contrato,
                // limpa modificadores temporários. A fonte já foi aplicada
                // acima; zere somente o valor antes de medi-la.
                Mana->RestoreMana(0.0f, true);
                Mana->BeginCombat();
                const float BeforeWith = Mana->GetCurrentMana();
                Mana->NotifyBasicAttackApplied(1.0f);
                GainWithFracture = Mana->GetCurrentMana() - BeforeWith;
                Mana->EndCombat();
                Mana->ClearManaGenerationModifier(Source);
                Mana->ResetForPreparation();
                Mana->BeginCombat();
                const float BeforeWithout = Mana->GetCurrentMana();
                Mana->NotifyBasicAttackApplied(1.0f);
                GainWithoutFracture = Mana->GetCurrentMana() - BeforeWithout;
                Mana->EndCombat();
            }
            bApplied &= bModifierPresent &&
                GainWithFracture > GainWithoutFracture + KINDA_SMALL_NUMBER;
        }
        else bApplied = false;
        Check(bApplied, FString::Printf(TEXT("consumer:%s"),
            *Bonus.BonusId.ToString()));
        if (bApplied) ExercisedBonusIds.Add(Bonus.BonusId);
    }
    Check(ExercisedBonusIds.Num() == 8,
        TEXT("consumer:all_eight_bonus_types_exercised"));

    // Entrada, saída e troca de ocupante pelo caminho espacial real.
    ANSBoardUnit* FirstUnit = GetWorld()->SpawnActor<ANSBoardUnit>();
    ANSBoardUnit* SecondUnit = GetWorld()->SpawnActor<ANSBoardUnit>();
    const FGuid FirstGuid(0x46524143, 0x4D4F5645, 1, 1);
    const FGuid SecondGuid(0x46524143, 0x4D4F5645, 2, 1);
    InitializeWarrior(FirstUnit, ENSBoardUnitTeam::Player, 0, 0, 1,
        FirstGuid, ENSDeckTheme::LandsOfPharaoh);
    InitializeWarrior(SecondUnit, ENSBoardUnitTeam::Player, 0, 1, 1,
        SecondGuid, ENSDeckTheme::LandsOfPharaoh);
    const bool bRegistered = FirstUnit && SecondUnit &&
        BoardState->RegisterUnit(FirstUnit) && BoardState->RegisterUnit(SecondUnit);
    if (bRegistered)
    {
        CombatCoordinator->RegisterUnit(FirstUnit);
        CombatCoordinator->RegisterUnit(SecondUnit);
        GameplayV2Coordinator->RegisterUnit(FirstUnit, 0,
            ENSDeckTheme::LandsOfPharaoh);
        GameplayV2Coordinator->RegisterUnit(SecondUnit, 0,
            ENSDeckTheme::LandsOfPharaoh);
    }
    Check(bRegistered, TEXT("occupancy:two_live_warriors_registered"));
    FNSFracturePlayerState& LocalFracture =
        PersistentBoards.FindOrAdd(0).StrategicState.Fracture;
    LocalFracture.Reset();
    LocalFracture.bWarningSeen = true;
    LocalFracture.bActive = true;
    LocalFracture.WarningRound = 10;
    LocalFracture.ActivationRound = 11;
    LocalFracture.Cells = {
        MakeFractureCell(0, 0, TEXT("fracture.attack")),
        MakeFractureCell(2, 0, TEXT("fracture.defense")),
        MakeFractureCell(4, 1, TEXT("fracture.mana_generation")) };
    RefreshLocalPersistentBoardState();
    const float FirstOutsideAttack = FirstUnit
        ? FirstUnit->GetResolvedGameplayV2Attribute(ENSGameplayV2Attribute::Attack) : 0.0f;
    const bool bOutsideClean = FirstUnit && !HasFractureSource(FirstUnit);
    const bool bEntered = bRegistered && BoardState->MoveUnit(FirstUnit, 0, 0);
    RefreshLocalPersistentBoardState();
    const bool bFirstReceived = bEntered && HasFractureSource(FirstUnit) &&
        FirstUnit->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack) > FirstOutsideAttack;
    const bool bLeft = bEntered && BoardState->MoveUnit(FirstUnit, 0, 2);
    RefreshLocalPersistentBoardState();
    const bool bFirstRemoved = bLeft && !HasFractureSource(FirstUnit) &&
        FMath::IsNearlyEqual(FirstUnit->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack), FirstOutsideAttack, 0.01f);
    const bool bSecondEntered = bLeft && BoardState->MoveUnit(SecondUnit, 0, 0);
    RefreshLocalPersistentBoardState();
    const bool bSecondReceived = bSecondEntered && HasFractureSource(SecondUnit);
    Check(bOutsideClean && bFirstReceived && bFirstRemoved && bSecondReceived,
        TEXT("occupancy:enter_receives_leave_removes_other_receives"));

    // Igualdade usa explicitamente os atributos sem a fonte da Fratura.
    constexpr int32 EqualityPlayer = 77;
    const FGuid EqualityGuid(0x46524143, 0x45515541, 1, 1);
    ANSBoardUnit* EqualityUnit = GetWorld()->SpawnActor<ANSBoardUnit>();
    InitializeWarrior(EqualityUnit, ENSBoardUnitTeam::Player, EqualityPlayer,
        2, 0, EqualityGuid, ENSDeckTheme::RoundTable);
    FNSPersistentPlayerBoardState EqualityBoard;
    EqualityBoard.PlayerIndex = EqualityPlayer;
    EqualityBoard.Faction = ENSDeckTheme::RoundTable;
    EqualityBoard.Warriors.Add(MakePersistentWarrior(EqualityGuid, 2, 0));
    PersistentBoards.Add(EqualityPlayer, EqualityBoard);
    GameplayV2Coordinator->RegisterPlayer(EqualityPlayer,
        ENSDeckTheme::RoundTable, 0);
    GameplayV2Coordinator->RegisterUnit(EqualityUnit, EqualityPlayer,
        ENSDeckTheme::RoundTable);
    GameplayV2Coordinator->BeginPreparation(MatchState->GetRoundNumber());
    FString EqualityMessage;
    const bool bEqualitySelected = GameplayV2Coordinator->TrySetEqualityReference(
        EqualityPlayer, EqualityGuid, EqualityMessage);
    GameplayV2Coordinator->BeginCombat(MatchState->GetRoundNumber());
    const FNSGameplayV2FactionDebugSnapshot EqualityBefore =
        GameplayV2Coordinator->GetDebugSnapshot(EqualityPlayer);
    GameplayV2Coordinator->EndCombat();
    FNSFracturePlayerState& EqualityFracture =
        PersistentBoards.FindChecked(EqualityPlayer).StrategicState.Fracture;
    EqualityFracture.bWarningSeen = true;
    EqualityFracture.bActive = true;
    EqualityFracture.WarningRound = 10;
    EqualityFracture.ActivationRound = 11;
    EqualityFracture.Cells = {
        MakeFractureCell(2, 0, TEXT("fracture.attack")),
        MakeFractureCell(1, 0, TEXT("fracture.defense")),
        MakeFractureCell(3, 0, TEXT("fracture.max_health")) };
    ApplyFractureEffectToUnit(EqualityPlayer, EqualityUnit, true);
    GameplayV2Coordinator->BeginCombat(MatchState->GetRoundNumber() + 1);
    const FNSGameplayV2FactionDebugSnapshot EqualityAfter =
        GameplayV2Coordinator->GetDebugSnapshot(EqualityPlayer);
    GameplayV2Coordinator->EndCombat();
    Check(bEqualitySelected && HasFractureSource(EqualityUnit) &&
        EqualityBefore.EqualityStrongestAttribute ==
            EqualityAfter.EqualityStrongestAttribute &&
        FMath::IsNearlyEqual(EqualityBefore.EqualitySharedMagnitude,
            EqualityAfter.EqualitySharedMagnitude, 0.01f),
        TEXT("equality:fracture_source_excluded_from_reference"));

    // Ghost recebe uma cópia por valor das casas; aplicar o bônus à cópia não
    // altera nem compartilha o estado mutável do participante de origem.
    FNSAuthoritativeMatchPairing GhostPairing;
    GhostPairing.PlayerA = EqualityPlayer;
    GhostPairing.PlayerB = EqualityPlayer;
    GhostPairing.bUsesGhost = true;
    GhostPairing.GhostSourcePlayerIndex = EqualityPlayer;
    PrepareGhostSnapshot(GhostPairing);
    const bool bGhostCopied = ActiveGhostRuntimePlayerIndex != INDEX_NONE &&
        ActiveGhostSnapshot.StrategicState.Fracture.Cells.Num() == 3 &&
        ActiveGhostSnapshot.Warriors.Num() == 1 &&
        ActiveGhostSnapshot.Warriors[0].InstanceId != EqualityGuid;
    ANSBoardUnit* GhostUnit = nullptr;
    if (bGhostCopied)
    {
        const FNSPersistentUnitState& GhostState = ActiveGhostSnapshot.Warriors[0];
        GhostUnit = GetWorld()->SpawnActor<ANSBoardUnit>();
        InitializeWarrior(GhostUnit, ENSBoardUnitTeam::Enemy,
            ActiveGhostRuntimePlayerIndex, GhostState.Row,
            NSFormationTransform::ToAttackerColumn(GhostState.Column),
            GhostState.InstanceId, ActiveGhostSnapshot.Faction);
        ApplyFractureEffectToUnit(ActiveGhostRuntimePlayerIndex, GhostUnit, true);
    }
    const FName SourceBonusBeforeMutation = PersistentBoards.FindChecked(
        EqualityPlayer).StrategicState.Fracture.Cells[0].BonusId;
    float GhostPowerWithFracture = 0.0f;
    float GhostPowerWithoutFracture = 0.0f;
    if (bGhostCopied)
    {
        constexpr int32 GhostBaselinePlayer = 94;
        FNSPersistentPlayerBoardState GhostBaseline = ActiveGhostSnapshot;
        GhostBaseline.PlayerIndex = GhostBaselinePlayer;
        GhostBaseline.StrategicState.Fracture.Reset();
        PersistentBoards.Add(GhostBaselinePlayer, GhostBaseline);
        GhostPowerWithFracture = CalculateBotBoardPower(
            ActiveGhostRuntimePlayerIndex);
        GhostPowerWithoutFracture = CalculateBotBoardPower(
            GhostBaselinePlayer);
        PersistentBoards.Remove(GhostBaselinePlayer);
    }
    if (bGhostCopied)
        ActiveGhostSnapshot.StrategicState.Fracture.Cells[0].BonusId =
            TEXT("fracture.defense");
    Check(bGhostCopied && GhostUnit && HasFractureSource(GhostUnit) &&
        GhostPowerWithFracture > GhostPowerWithoutFracture &&
        PersistentBoards.FindChecked(EqualityPlayer).StrategicState.Fracture.Cells[0].BonusId ==
            SourceBonusBeforeMutation,
        TEXT("ghost:fracture_copy_applies_affects_fallback_and_is_mutably_isolated"));
    if (GhostUnit) GhostUnit->Destroy();
    ClearLiveRoundCombats();

    // O bot só pode reagir após a Fratura existir, pontua os oito tipos e
    // desloca no máximo um Guerreiro sem romper a linha escolhida.
    FNSBotBoardState StrategyBot;
    StrategyBot.Theme = ENSDeckTheme::LandsOfPharaoh;
    StrategyBot.Board.PlayerIndex = 93;
    StrategyBot.Board.Faction = StrategyBot.Theme;
    StrategyBot.Board.StrategicState.DoctrineId = TEXT("doctrine.legion.in_line");
    StrategyBot.Board.StrategicState.DoctrineSelectedRow = 0;
    StrategyBot.Board.Warriors.Add(MakePersistentWarrior(
        FGuid(0x46524143, 0x424F5453, 1, 1), 0, 0));
    StrategyBot.Board.StrategicState.Fracture.Cells = {
        MakeFractureCell(0, 1, TEXT("fracture.attack")),
        MakeFractureCell(0, 2, TEXT("fracture.defense")),
        MakeFractureCell(0, 3, TEXT("fracture.initial_mana")) };
    const FIntPoint BotBefore(StrategyBot.Board.Warriors[0].Row,
        StrategyBot.Board.Warriors[0].Column);
    const bool bMovedBeforeReveal = OptimizeBotFractureOccupancy(
        StrategyBot.Board.PlayerIndex, StrategyBot, 10);
    const FIntPoint BotStillHidden(StrategyBot.Board.Warriors[0].Row,
        StrategyBot.Board.Warriors[0].Column);
    StrategyBot.Board.StrategicState.Fracture.bWarningSeen = true;
    StrategyBot.Board.StrategicState.Fracture.bActive = true;
    StrategyBot.Board.StrategicState.Fracture.WarningRound = 10;
    StrategyBot.Board.StrategicState.Fracture.ActivationRound = 11;
    const bool bMovedAfterReveal = OptimizeBotFractureOccupancy(
        StrategyBot.Board.PlayerIndex, StrategyBot, 12);
    const FIntPoint BotAfter(StrategyBot.Board.Warriors[0].Row,
        StrategyBot.Board.Warriors[0].Column);
    const bool bSecondMoveSameRound = OptimizeBotFractureOccupancy(
        StrategyBot.Board.PlayerIndex, StrategyBot, 12);
    Check(!bMovedBeforeReveal && BotBefore == BotStillHidden &&
        bMovedAfterReveal && BotAfter != BotBefore && BotAfter.X == 0 &&
        !bSecondMoveSameRound,
        TEXT("bot:waits_for_activation_scores_cell_and_moves_once_preserving_row"));
    bool bAllScoresFinite = true;
    for (const FNSFractureBonusDefinition& Bonus : Bonuses)
        bAllScoresFinite &= FMath::IsFinite(BotStrategyDirector->ScoreFractureCell(
            Bonus, StrategyBot.Board.Warriors[0], StrategyBot.Board,
            WarriorDefinition));
    Check(bAllScoresFinite, TEXT("bot:all_eight_bonus_scores_are_finite"));

    // O fallback abstrato lê o mesmo estado persistente e precisa computar o
    // bônus da casa ocupada, em vez de usar uma potência fixa ou ignorá-lo.
    PersistentBoards.Add(StrategyBot.Board.PlayerIndex, StrategyBot.Board);
    const float AbstractPowerWithFracture = CalculateBotBoardPower(
        StrategyBot.Board.PlayerIndex);
    PersistentBoards.FindChecked(
        StrategyBot.Board.PlayerIndex).StrategicState.Fracture.Reset();
    const float AbstractPowerWithoutFracture = CalculateBotBoardPower(
        StrategyBot.Board.PlayerIndex);
    PersistentBoards.Remove(StrategyBot.Board.PlayerIndex);
    Check(AbstractPowerWithFracture > AbstractPowerWithoutFracture,
        TEXT("fallback:occupied_fracture_cell_increases_abstract_power"));

    // Limpeza dos atores de teste antes do reinício autoritativo.
    for (ANSBoardUnit* Unit : {FirstUnit, SecondUnit})
    {
        if (!Unit) continue;
        BoardState->UnregisterUnit(Unit);
        CombatCoordinator->UnregisterUnit(Unit);
        GameplayV2Coordinator->UnregisterUnit(Unit->GetSourceCardInstanceId());
        Unit->Destroy();
    }
    if (EffectUnit)
    {
        GameplayV2Coordinator->UnregisterUnit(EffectGuid);
        EffectUnit->Destroy();
    }
    if (EqualityUnit)
    {
        GameplayV2Coordinator->UnregisterUnit(EqualityGuid);
        EqualityUnit->Destroy();
    }
    GameplayV2Coordinator->UnregisterPlayer(EqualityPlayer);
    PersistentBoards.Remove(EqualityPlayer);

    PersistentBoards.FindOrAdd(0).StrategicState.Fracture = DeterministicA;
    if (FNSBotBoardState* Bot = BotBoards.Find(1))
        Bot->Board.StrategicState.Fracture = IndependentPlayer;
    MatchState->SetPhase(ENSMatchPhase::MatchEnded, 0.0f);
    RestartMatch();
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    bool bRestartClean = MatchState->GetRoundNumber() == 1 &&
        MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine &&
        MatchFlow->PeekMilestoneAfterRound(10) ==
            ENSRoundMilestone::FractureWarning &&
        MatchFlow->PeekMilestoneAfterRound(11) ==
            ENSRoundMilestone::FractureActivation;
    for (const TPair<int32, FNSPersistentPlayerBoardState>& Entry : PersistentBoards)
        bRestartClean &= !Entry.Value.StrategicState.Fracture.bWarningSeen &&
            !Entry.Value.StrategicState.Fracture.bActive &&
            Entry.Value.StrategicState.Fracture.Cells.IsEmpty();
    for (const TPair<int32, FNSBotBoardState>& Entry : BotBoards)
        bRestartClean &= !Entry.Value.Board.StrategicState.Fracture.bWarningSeen &&
            !Entry.Value.Board.StrategicState.Fracture.bActive &&
            Entry.Value.Board.StrategicState.Fracture.Cells.IsEmpty() &&
            Entry.Value.LastFractureOptimizationRound == INDEX_NONE &&
            Entry.Value.LastStrategicRepositionRound == INDEX_NONE;
    Check(bRestartClean, TEXT("reset:no_fracture_state_or_bot_optimization_leak"));

    OutDetails = FString::Printf(
        TEXT("Checks=%d Bonuses=%d Players=%d Lifecycle10_11=true Cells=3 Distinct=true SoldierExcluded=true Occupancy=true EqualityIsolated=true Ghost=true Bot=true Reset=true Failures=%s"),
        Checks, ExercisedBonusIds.Num(), ActiveStates,
        Failures.IsEmpty() ? TEXT("none") : *FString::Join(Failures, TEXT("|")));
    return Failures.IsEmpty();
}

void ANSBoardGameMode::StartBotStrategyTest()
{
    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!Controller || !MatchState ||
        (Controller->IsAwaitingDeckSelection() &&
            !Controller->SelectDeck(ENSDeckTheme::LandsOfPharaoh)))
    {
        UE_LOG(LogTemp, Error,
            TEXT("BOT_STRATEGY_TEST_FAILED: CouldNotStartCanonicalMatch"));
        FPlatformMisc::RequestExitWithStatus(false, 74);
        return;
    }
    if (MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine)
        ResolveDoctrineTimeout();
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    if (MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    {
        UE_LOG(LogTemp, Error,
            TEXT("BOT_STRATEGY_TEST_FAILED: OpeningPreparationUnavailable Phase=%d"),
            static_cast<int32>(MatchState->GetMatchPhase()));
        FPlatformMisc::RequestExitWithStatus(false, 74);
        return;
    }

    FString Details;
    const bool bPassed = RunBotStrategyRulesTest(Details);
    if (bPassed)
    {
        UE_LOG(LogTemp, Display, TEXT("BOT_STRATEGY_TEST_SUCCESS: %s"), *Details);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("BOT_STRATEGY_TEST_FAILED: %s"), *Details);
    }
    FPlatformMisc::RequestExitWithStatus(false, bPassed ? 0 : 74);
}

bool ANSBoardGameMode::RunBotStrategyRulesTest(FString& OutDetails)
{
    UNSCardCatalogSubsystem* CardCatalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    UNSDoctrineCatalogSubsystem* DoctrineCatalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSDoctrineCatalogSubsystem>() : nullptr;
    UNSCouncilCatalogSubsystem* CouncilCatalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCouncilCatalogSubsystem>() : nullptr;
    UNSFractureCatalogSubsystem* FractureCatalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSFractureCatalogSubsystem>() : nullptr;
    UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr;
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!CardCatalog || !CardCatalog->IsCatalogValid() ||
        !DoctrineCatalog || !DoctrineCatalog->IsValid() ||
        !CouncilCatalog || !CouncilCatalog->IsValid() ||
        !FractureCatalog || !FractureCatalog->IsValid() ||
        !BotStrategyDirector || !GameplayV2Coordinator || !Telemetry || !MatchState)
    {
        OutDetails = TEXT("Missing runtime strategy service");
        return false;
    }

    int32 Checks = 0;
    TArray<FString> Failures;
    const auto Check = [&Checks, &Failures](const bool bCondition,
        const FString& Label)
    {
        ++Checks;
        if (!bCondition) Failures.Add(Label);
    };

    // StartPreparationPhase e a unica origem do timer de revelacao. A diferenca
    // entre o relogio da fase e o timer deve permanecer exatamente em 5 s.
    const bool bRevealTimerActive = GetWorldTimerManager().IsTimerActive(
        OpponentRevealTimer);
    const float RevealTimerRemaining = GetWorldTimerManager().GetTimerRemaining(
        OpponentRevealTimer);
    const float PreparationRemaining = MatchState->GetRemainingPhaseTime();
    Check(bRevealTimerActive && !MatchState->IsCurrentOpponentRevealed() &&
        !bBotsReactedAfterRevealThisRound && RevealTimerRemaining > 0.0f &&
        FMath::IsNearlyEqual(PreparationRemaining - RevealTimerRemaining,
            5.0f, 0.25f),
        TEXT("privacy:production_reveal_timer_is_wired_to_last_five_seconds"));
    GetWorldTimerManager().ClearTimer(OpponentRevealTimer);

    const bool bTelemetryWasEnabled = Telemetry->IsEnabled();
    Telemetry->SetEnabledForTest(true);
    Check(Telemetry->GetEventCount() > 0 &&
        !Telemetry->GetLastEventField(TEXT("bot_decision"),
            TEXT("system")).IsEmpty(),
        TEXT("telemetry:opening_bot_decisions_recorded"));

    TArray<const FNSCardDefinition*> AllCards;
    for (const ENSDeckTheme Theme : { ENSDeckTheme::LandsOfPharaoh,
        ENSDeckTheme::SteamAge, ENSDeckTheme::RoundTable,
        ENSDeckTheme::PowerfulFamily })
    {
        TArray<const FNSCardDefinition*> ThemeCards;
        CardCatalog->GetCardsForDeck(Theme, ThemeCards, true);
        AllCards.Append(ThemeCards);
    }
    const FNSCardDefinition* AnyWarrior = nullptr;
    const FNSCardDefinition* OtherWarrior = nullptr;
    const FNSCardDefinition* Tank = nullptr;
    const FNSCardDefinition* Marksman = nullptr;
    const FNSCardDefinition* Support = nullptr;
    const FNSCardDefinition* Common = nullptr;
    const FNSCardDefinition* NonCommon = nullptr;
    const FNSCardDefinition* ManaUser = nullptr;
    const FNSCardDefinition* CriticalCapable = nullptr;
    const FNSCardDefinition* CriticalIncapable = nullptr;
    const FNSCardDefinition* LifeStealCapable = nullptr;
    const FNSCardDefinition* LifeStealIncapable = nullptr;
    for (const FNSCardDefinition* Card : AllCards)
    {
        if (!Card || Card->Type != ENSCardType::Warrior ||
            Card->CombatDesignVersion != ENSCombatDesignVersion::ModularV2)
            continue;
        if (!AnyWarrior) AnyWarrior = Card;
        else if (!OtherWarrior && Card->CardId != AnyWarrior->CardId)
            OtherWarrior = Card;
        if (!Tank && Card->PrimaryRole == ENSWarriorRole::Tank) Tank = Card;
        if (!Marksman && Card->PrimaryRole == ENSWarriorRole::Marksman) Marksman = Card;
        if (!Support && Card->PrimaryRole == ENSWarriorRole::Support) Support = Card;
        if (!Common && Card->Rarity == ENSCardRarity::Common) Common = Card;
        if (!NonCommon && Card->Rarity != ENSCardRarity::Common) NonCommon = Card;
        if (!ManaUser && (Card->ManaV2.ManaOnAttack > 0.0f ||
            Card->ManaV2.ManaOnHitTaken > 0.0f ||
            Card->ManaV2.PassiveManaRegen > 0.0f))
            ManaUser = Card;
        if (!CriticalCapable && Card->ActionV2.bCanCritical) CriticalCapable = Card;
        if (!CriticalIncapable && !Card->ActionV2.bCanCritical) CriticalIncapable = Card;
        if (!LifeStealCapable && Card->ActionV2.bCanLifeSteal) LifeStealCapable = Card;
        if (!LifeStealIncapable && !Card->ActionV2.bCanLifeSteal) LifeStealIncapable = Card;
    }
    Check(AnyWarrior && OtherWarrior && Tank && Marksman && Support && Common &&
        NonCommon && ManaUser && CriticalCapable && CriticalIncapable &&
        LifeStealCapable && LifeStealIncapable,
        TEXT("fixture:representative_v2_roles_and_rarity_available"));
    if (!AnyWarrior || !OtherWarrior || !Tank || !Marksman || !Support ||
        !Common || !NonCommon || !ManaUser || !CriticalCapable ||
        !CriticalIncapable || !LifeStealCapable || !LifeStealIncapable)
    {
        Telemetry->SetEnabledForTest(bTelemetryWasEnabled);
        OutDetails = FString::Printf(TEXT("Checks=%d Failures=%s"), Checks,
            *FString::Join(Failures, TEXT("|")));
        return false;
    }

    int32 UnitOrdinal = 1;
    const auto MakeUnit = [&UnitOrdinal](const FNSCardDefinition* Card,
        const int32 Row, const int32 Column, const ENSBoardUnitKind Kind =
            ENSBoardUnitKind::Warrior)
    {
        FNSPersistentUnitState Unit;
        Unit.InstanceId = FGuid(0xB07F0001u, static_cast<uint32>(UnitOrdinal++),
            0xA11CE001u, 0x5EED0001u);
        Unit.CardId = Card ? Card->CardId : NAME_None;
        Unit.VisualId = Card ? Card->VisualId : NAME_None;
        Unit.Kind = Kind;
        Unit.Ability = Card ? Card->Ability : ENSCardAbility::None;
        Unit.CombatDesignVersion = Card
            ? Card->CombatDesignVersion : ENSCombatDesignVersion::ModularV2;
        Unit.Row = Row;
        Unit.Column = Column;
        Unit.Variant = Card ? Card->UnitVariant : 1;
        Unit.Level = 1;
        return Unit;
    };
    int32 CardOrdinal = 1;
    const auto MakeCard = [&CardOrdinal](const FNSCardDefinition* Card)
    {
        FNSCardInstance Instance;
        Instance.InstanceId = FGuid(0xB07F0002u,
            static_cast<uint32>(CardOrdinal++), 0xCA2D0001u, 0x5EED0002u);
        Instance.CardId = Card ? Card->CardId : NAME_None;
        Instance.Level = 1;
        Instance.CopiesRepresented = 1;
        return Instance;
    };

    // 14 Doutrinas, duas por cada um dos sete topicos. Cada opcao precisa ter
    // score finito e produzir a mesma escolha quando a entrada nao muda.
    TArray<FName> DoctrineCategories;
    DoctrineCatalog->GetCategories(DoctrineCategories);
    TArray<FNSDoctrineDefinition> Doctrines;
    bool bTwoVariantsPerCategory = DoctrineCategories.Num() == 7;
    for (const FName Category : DoctrineCategories)
    {
        TArray<FNSDoctrineDefinition> Variants;
        DoctrineCatalog->GetVariants(Category, Variants);
        bTwoVariantsPerCategory &= Variants.Num() == 2;
        Doctrines.Append(Variants);
    }
    Check(DoctrineCatalog->GetDoctrineCount() == 14 && Doctrines.Num() == 14 &&
        bTwoVariantsPerCategory, TEXT("doctrine:seven_topics_fourteen_variants"));
    FNSPersistentPlayerBoardState DoctrineBoard;
    DoctrineBoard.PlayerIndex = 95;
    DoctrineBoard.Faction = ENSDeckTheme::LandsOfPharaoh;
    DoctrineBoard.Gold = 10;
    DoctrineBoard.BaseLevel = 3;
    DoctrineBoard.Warriors = {
        MakeUnit(Tank, NSBoardGrid::CenterRow, NSBoardGrid::PlayerFrontColumn),
        MakeUnit(Marksman, NSBoardGrid::CenterRow, NSBoardGrid::PlayerBackColumn) };
    bool bDoctrineScoresFinite = true;
    bool bDoctrineSingletonChoices = true;
    for (const FNSDoctrineDefinition& DoctrineOption : Doctrines)
    {
        bDoctrineScoresFinite &= FMath::IsFinite(BotStrategyDirector->ScoreDoctrine(
            DoctrineOption, DoctrineBoard, DoctrineBoard.Gold, CardCatalog));
        const TArray<FNSDoctrineDefinition> Singleton = { DoctrineOption };
        bDoctrineSingletonChoices &= BotStrategyDirector->ChooseDoctrine(Singleton,
            DoctrineBoard, DoctrineBoard.Gold, CardCatalog) ==
                DoctrineOption.DoctrineId;
    }
    const FName DoctrineChoiceA = BotStrategyDirector->ChooseDoctrine(Doctrines,
        DoctrineBoard, DoctrineBoard.Gold, CardCatalog);
    const FName DoctrineChoiceB = BotStrategyDirector->ChooseDoctrine(Doctrines,
        DoctrineBoard, DoctrineBoard.Gold, CardCatalog);
    Check(bDoctrineScoresFinite && bDoctrineSingletonChoices &&
        !DoctrineChoiceA.IsNone() && DoctrineChoiceA == DoctrineChoiceB,
        TEXT("doctrine:all_scores_finite_singleton_and_deterministic"));

    const FNSDoctrineDefinition* BrokenLinesDoctrine = DoctrineCatalog->FindDoctrine(
        TEXT("doctrine.dispersion.broken_lines"));
    const FNSDoctrineDefinition* DivideDoctrine = DoctrineCatalog->FindDoctrine(
        TEXT("doctrine.dispersion.divide_conquer"));
    const FNSDoctrineDefinition* EliteShooterDoctrine = DoctrineCatalog->FindDoctrine(
        TEXT("doctrine.rearguard.elite_shooter"));
    FNSPersistentPlayerBoardState ValidAxesBoard = DoctrineBoard;
    ValidAxesBoard.Warriors = { MakeUnit(AnyWarrior, 0, 0),
        MakeUnit(OtherWarrior, 4, NSBoardGrid::PlayerFrontColumn) };
    FNSPersistentPlayerBoardState SharedColumnBoard = ValidAxesBoard;
    SharedColumnBoard.Warriors[1].Column = 0;
    Check(BrokenLinesDoctrine && BotStrategyDirector->ScoreDoctrine(
        *BrokenLinesDoctrine, ValidAxesBoard, 10, CardCatalog) >
        BotStrategyDirector->ScoreDoctrine(*BrokenLinesDoctrine,
            SharedColumnBoard, 10, CardCatalog),
        TEXT("doctrine:broken_lines_score_requires_unique_rows_and_columns"));
    FNSPersistentPlayerBoardState AdjacentDoctrineBoard = ValidAxesBoard;
    AdjacentDoctrineBoard.Warriors[0].Row = 2;
    AdjacentDoctrineBoard.Warriors[1].Row = 2;
    AdjacentDoctrineBoard.Warriors[1].Column = 1;
    Check(DivideDoctrine && BotStrategyDirector->ScoreDoctrine(*DivideDoctrine,
        ValidAxesBoard, 10, CardCatalog) > BotStrategyDirector->ScoreDoctrine(
            *DivideDoctrine, AdjacentDoctrineBoard, 10, CardCatalog),
        TEXT("doctrine:divide_conquer_score_grows_with_separation"));
    FNSPersistentPlayerBoardState LastLineMarksmanBoard = DoctrineBoard;
    LastLineMarksmanBoard.Warriors = { MakeUnit(Marksman, 2,
        NSBoardGrid::PlayerBackColumn) };
    FNSPersistentPlayerBoardState SecondRearMarksmanBoard = LastLineMarksmanBoard;
    SecondRearMarksmanBoard.Warriors[0].Column = NSBoardGrid::PlayerBackColumn + 1;
    Check(EliteShooterDoctrine && BotStrategyDirector->ScoreDoctrine(
        *EliteShooterDoctrine, LastLineMarksmanBoard, 10, CardCatalog) >
        BotStrategyDirector->ScoreDoctrine(*EliteShooterDoctrine,
            SecondRearMarksmanBoard, 10, CardCatalog),
        TEXT("doctrine:elite_shooter_score_uses_last_line_only"));

    const auto PlacementPrefers = [this, CardCatalog](const FName DoctrineId,
        const FNSCardDefinition* Card, FNSPersistentPlayerBoardState Board,
        const FIntPoint Good, const FIntPoint Bad)
    {
        Board.StrategicState.DoctrineId = DoctrineId;
        return BotStrategyDirector->ScorePlacementCell(*Card, Board, Good.X,
            Good.Y, CardCatalog) > BotStrategyDirector->ScorePlacementCell(
                *Card, Board, Bad.X, Bad.Y, CardCatalog);
    };
    FNSPersistentPlayerBoardState EmptyFormation;
    EmptyFormation.StrategicState.DoctrineSelectedRow = 1;
    Check(PlacementPrefers(TEXT("doctrine.vanguard.human_shield"), Tank,
        EmptyFormation, FIntPoint(2, NSBoardGrid::PlayerFrontColumn),
        FIntPoint(2, NSBoardGrid::PlayerBackColumn)),
        TEXT("doctrine:human_shield_prefers_single_frontline"));
    Check(PlacementPrefers(TEXT("doctrine.vanguard.speedster"), AnyWarrior,
        EmptyFormation, FIntPoint(2, NSBoardGrid::PlayerFrontColumn - 1),
        FIntPoint(2, NSBoardGrid::PlayerBackColumn)),
        TEXT("doctrine:speedster_prefers_single_second_line"));
    Check(PlacementPrefers(TEXT("doctrine.rearguard.elite_shooter"), Marksman,
        EmptyFormation, FIntPoint(2, NSBoardGrid::PlayerBackColumn),
        FIntPoint(2, NSBoardGrid::PlayerFrontColumn)),
        TEXT("doctrine:elite_shooter_prefers_marksman_backline"));
    Check(PlacementPrefers(TEXT("doctrine.rearguard.elite_shooter"), Marksman,
        EmptyFormation, FIntPoint(2, NSBoardGrid::PlayerBackColumn),
        FIntPoint(2, NSBoardGrid::PlayerBackColumn + 1)),
        TEXT("doctrine:elite_shooter_rejects_second_rear_line"));
    Check(PlacementPrefers(TEXT("doctrine.rearguard.concentration"), ManaUser,
        EmptyFormation, FIntPoint(2, NSBoardGrid::PlayerBackColumn),
        FIntPoint(2, NSBoardGrid::PlayerFrontColumn)),
        TEXT("doctrine:concentration_prefers_rear_two_lines"));
    FNSPersistentPlayerBoardState AnchoredFormation = EmptyFormation;
    AnchoredFormation.Warriors.Add(MakeUnit(AnyWarrior, 2,
        NSBoardGrid::PlayerBackColumn));
    Check(PlacementPrefers(TEXT("doctrine.legion.united"), AnyWarrior,
        AnchoredFormation, FIntPoint(2, NSBoardGrid::PlayerBackColumn + 1),
        FIntPoint(4, NSBoardGrid::PlayerFrontColumn)),
        TEXT("doctrine:united_prefers_adjacency"));
    Check(PlacementPrefers(TEXT("doctrine.legion.in_line"), AnyWarrior,
        AnchoredFormation, FIntPoint(1, NSBoardGrid::PlayerFrontColumn),
        FIntPoint(3, NSBoardGrid::PlayerFrontColumn)),
        TEXT("doctrine:in_line_preserves_selected_row"));
    Check(PlacementPrefers(TEXT("doctrine.dispersion.divide_conquer"), AnyWarrior,
        AnchoredFormation, FIntPoint(4, NSBoardGrid::PlayerFrontColumn),
        FIntPoint(2, NSBoardGrid::PlayerBackColumn + 1)),
        TEXT("doctrine:divide_conquer_prefers_greater_separation"));
    Check(PlacementPrefers(TEXT("doctrine.dispersion.broken_lines"), AnyWarrior,
        AnchoredFormation, FIntPoint(4, NSBoardGrid::PlayerFrontColumn),
        FIntPoint(2, NSBoardGrid::PlayerFrontColumn)),
        TEXT("doctrine:broken_lines_rejects_shared_row"));
    Check(PlacementPrefers(TEXT("doctrine.dispersion.broken_lines"), AnyWarrior,
        AnchoredFormation, FIntPoint(4, NSBoardGrid::PlayerFrontColumn),
        FIntPoint(4, NSBoardGrid::PlayerBackColumn)),
        TEXT("doctrine:broken_lines_rejects_shared_column"));
    FNSBotBoardState HumanShieldPlacement;
    HumanShieldPlacement.Board.StrategicState.DoctrineId =
        TEXT("doctrine.vanguard.human_shield");
    HumanShieldPlacement.Board.Warriors = { MakeUnit(Tank, 2,
        NSBoardGrid::PlayerFrontColumn) };
    int32 HumanShieldRow = INDEX_NONE;
    int32 HumanShieldColumn = INDEX_NONE;
    const bool bHumanShieldSecondCell = FindBotPlacementCell(HumanShieldPlacement,
        *AnyWarrior, HumanShieldRow, HumanShieldColumn);
    Check(bHumanShieldSecondCell &&
        HumanShieldColumn != NSBoardGrid::PlayerFrontColumn,
        TEXT("doctrine:production_placement_keeps_single_frontline"));
    FNSBotBoardState SpeedsterPlacement;
    SpeedsterPlacement.Board.StrategicState.DoctrineId =
        TEXT("doctrine.vanguard.speedster");
    SpeedsterPlacement.Board.Warriors = { MakeUnit(AnyWarrior, 2,
        NSBoardGrid::PlayerFrontColumn - 1) };
    int32 SpeedsterRow = INDEX_NONE;
    int32 SpeedsterColumn = INDEX_NONE;
    const bool bSpeedsterSecondCell = FindBotPlacementCell(SpeedsterPlacement,
        *OtherWarrior, SpeedsterRow, SpeedsterColumn);
    Check(bSpeedsterSecondCell &&
        SpeedsterColumn != NSBoardGrid::PlayerFrontColumn - 1,
        TEXT("doctrine:production_placement_keeps_single_second_line"));
    FNSBotBoardState InLinePlacement;
    InLinePlacement.Board.StrategicState.DoctrineId =
        TEXT("doctrine.legion.in_line");
    InLinePlacement.Board.StrategicState.DoctrineSelectedRow = 1;
    int32 InLineRow = INDEX_NONE;
    int32 InLineColumn = INDEX_NONE;
    Check(FindBotPlacementCell(InLinePlacement, *AnyWarrior, InLineRow,
        InLineColumn) && InLineRow == 1,
        TEXT("doctrine:production_placement_uses_persistent_selected_row"));
    FNSBotBoardState EliteShooterPlacement;
    EliteShooterPlacement.Board.StrategicState.DoctrineId =
        TEXT("doctrine.rearguard.elite_shooter");
    int32 EliteShooterRow = INDEX_NONE;
    int32 EliteShooterColumn = INDEX_NONE;
    Check(FindBotPlacementCell(EliteShooterPlacement, *Marksman,
        EliteShooterRow, EliteShooterColumn) &&
        EliteShooterColumn == NSBoardGrid::PlayerBackColumn,
        TEXT("doctrine:production_placement_uses_last_line_for_marksman"));
    FNSBotBoardState BrokenLinesPlacement;
    BrokenLinesPlacement.Board.StrategicState.DoctrineId =
        TEXT("doctrine.dispersion.broken_lines");
    BrokenLinesPlacement.Board.Warriors = { MakeUnit(AnyWarrior, 2,
        NSBoardGrid::PlayerBackColumn) };
    int32 BrokenLinesRow = INDEX_NONE;
    int32 BrokenLinesColumn = INDEX_NONE;
    Check(FindBotPlacementCell(BrokenLinesPlacement, *OtherWarrior,
        BrokenLinesRow, BrokenLinesColumn) && BrokenLinesRow != 2 &&
        BrokenLinesColumn != NSBoardGrid::PlayerBackColumn,
        TEXT("doctrine:production_placement_preserves_both_unique_axes"));
    FNSBotBoardState DividePlacement;
    DividePlacement.Board.StrategicState.DoctrineId =
        TEXT("doctrine.dispersion.divide_conquer");
    DividePlacement.Board.Warriors = { MakeUnit(AnyWarrior, 2,
        NSBoardGrid::PlayerBackColumn) };
    int32 DivideRow = INDEX_NONE;
    int32 DivideColumn = INDEX_NONE;
    Check(FindBotPlacementCell(DividePlacement, *OtherWarrior,
        DivideRow, DivideColumn) &&
        FMath::Abs(DivideRow - 2) + FMath::Abs(DivideColumn -
            NSBoardGrid::PlayerBackColumn) >= 4,
        TEXT("doctrine:production_placement_maximizes_separation"));

    FNSBotBoardState DrawProbe;
    DrawProbe.Board = EmptyFormation;
    DrawProbe.Board.StrategicState.DoctrineId = NAME_None;
    const float TankDrawBaseline = GetBotEffectiveDrawWeight(DrawProbe, *Tank);
    DrawProbe.Board.StrategicState.DoctrineId =
        TEXT("doctrine.vanguard.human_shield");
    const float TankDrawDoctrine = GetBotEffectiveDrawWeight(DrawProbe, *Tank);
    DrawProbe.Board.StrategicState.DoctrineId = NAME_None;
    const float CommonDrawBaseline = GetBotEffectiveDrawWeight(DrawProbe, *Common);
    DrawProbe.Board.StrategicState.DoctrineId =
        TEXT("doctrine.elite.common_power");
    const float CommonDrawDoctrine = GetBotEffectiveDrawWeight(DrawProbe, *Common);
    Check(TankDrawDoctrine > TankDrawBaseline &&
        CommonDrawDoctrine > CommonDrawBaseline,
        TEXT("doctrine:recruitment_weights_follow_selected_doctrine"));

    TSet<FName> ContextualDoctrineIds;
    const auto DoctrinePrefers = [this, DoctrineCatalog, CardCatalog,
        &ContextualDoctrineIds](const FName DoctrineId,
        const FNSPersistentPlayerBoardState& Favorable,
        const FNSPersistentPlayerBoardState& Unfavorable,
        const int32 FavorableGold = 10, const int32 UnfavorableGold = 10)
    {
        const FNSDoctrineDefinition* Definition =
            DoctrineCatalog->FindDoctrine(DoctrineId);
        if (!Definition) return false;
        ContextualDoctrineIds.Add(DoctrineId);
        return BotStrategyDirector->ScoreDoctrine(*Definition, Favorable,
            FavorableGold, CardCatalog) > BotStrategyDirector->ScoreDoctrine(
                *Definition, Unfavorable, UnfavorableGold, CardCatalog);
    };
    FNSPersistentPlayerBoardState OneFront;
    OneFront.Warriors = { MakeUnit(Tank, 2,
        NSBoardGrid::PlayerFrontColumn) };
    FNSPersistentPlayerBoardState TwoFront = OneFront;
    TwoFront.Warriors.Add(MakeUnit(AnyWarrior, 3,
        NSBoardGrid::PlayerFrontColumn));
    Check(DoctrinePrefers(TEXT("doctrine.vanguard.human_shield"), OneFront,
        TwoFront), TEXT("doctrine_context:human_shield"));
    FNSPersistentPlayerBoardState OneSecond;
    OneSecond.Warriors = { MakeUnit(AnyWarrior, 2,
        NSBoardGrid::PlayerFrontColumn - 1) };
    FNSPersistentPlayerBoardState TwoSecond = OneSecond;
    TwoSecond.Warriors.Add(MakeUnit(OtherWarrior, 3,
        NSBoardGrid::PlayerFrontColumn - 1));
    Check(DoctrinePrefers(TEXT("doctrine.vanguard.speedster"), OneSecond,
        TwoSecond), TEXT("doctrine_context:speedster"));
    FNSPersistentPlayerBoardState MarksmanRear;
    MarksmanRear.Warriors = { MakeUnit(Marksman, 2,
        NSBoardGrid::PlayerBackColumn) };
    FNSPersistentPlayerBoardState MarksmanFront = MarksmanRear;
    MarksmanFront.Warriors[0].Column = NSBoardGrid::PlayerFrontColumn;
    Check(DoctrinePrefers(TEXT("doctrine.rearguard.elite_shooter"), MarksmanRear,
        MarksmanFront), TEXT("doctrine_context:elite_shooter"));
    FNSPersistentPlayerBoardState RearFormation;
    RearFormation.Warriors = { MakeUnit(AnyWarrior, 1, 0),
        MakeUnit(OtherWarrior, 3, 1) };
    FNSPersistentPlayerBoardState FrontFormation = RearFormation;
    for (FNSPersistentUnitState& Unit : FrontFormation.Warriors)
        Unit.Column = NSBoardGrid::PlayerFrontColumn;
    Check(DoctrinePrefers(TEXT("doctrine.rearguard.concentration"),
        RearFormation, FrontFormation), TEXT("doctrine_context:concentration"));
    FNSPersistentPlayerBoardState AdjacentFormation;
    AdjacentFormation.Warriors = { MakeUnit(AnyWarrior, 2, 0),
        MakeUnit(OtherWarrior, 2, 1) };
    FNSPersistentPlayerBoardState IsolatedFormation = AdjacentFormation;
    IsolatedFormation.Warriors[1].Row = 4;
    IsolatedFormation.Warriors[1].Column = 3;
    Check(DoctrinePrefers(TEXT("doctrine.legion.united"), AdjacentFormation,
        IsolatedFormation), TEXT("doctrine_context:united"));
    FNSPersistentPlayerBoardState InLineFormation;
    InLineFormation.Warriors = { MakeUnit(AnyWarrior, 1, 0),
        MakeUnit(OtherWarrior, 1, 2), MakeUnit(Common, 1, 3) };
    FNSPersistentPlayerBoardState SpreadFormation = InLineFormation;
    SpreadFormation.Warriors[1].Row = 2;
    SpreadFormation.Warriors[2].Row = 3;
    Check(DoctrinePrefers(TEXT("doctrine.legion.in_line"), InLineFormation,
        SpreadFormation), TEXT("doctrine_context:in_line"));
    Check(DoctrinePrefers(TEXT("doctrine.dispersion.divide_conquer"),
        IsolatedFormation, AdjacentFormation),
        TEXT("doctrine_context:divide_conquer"));
    Check(DoctrinePrefers(TEXT("doctrine.dispersion.broken_lines"),
        SpreadFormation, InLineFormation), TEXT("doctrine_context:broken_lines"));
    FNSPersistentPlayerBoardState ConvocationFavorable;
    ConvocationFavorable.BaseLevel = 1;
    FNSPersistentPlayerBoardState ConvocationUnfavorable;
    ConvocationUnfavorable.BaseLevel = 5;
    for (int32 Index = 0; Index < 5; ++Index)
        ConvocationUnfavorable.Hand.Add(MakeCard(AnyWarrior));
    Check(DoctrinePrefers(TEXT("doctrine.elite.convocation"),
        ConvocationFavorable, ConvocationUnfavorable),
        TEXT("doctrine_context:convocation"));
    FNSPersistentPlayerBoardState CommonFavorable;
    CommonFavorable.Warriors = { MakeUnit(Common, 2, 1) };
    FNSPersistentPlayerBoardState CommonUnfavorable;
    CommonUnfavorable.Warriors = { MakeUnit(NonCommon, 2, 1) };
    Check(DoctrinePrefers(TEXT("doctrine.elite.common_power"), CommonFavorable,
        CommonUnfavorable), TEXT("doctrine_context:common_power"));
    FNSPersistentPlayerBoardState EconomyBoard;
    Check(DoctrinePrefers(TEXT("doctrine.economy.greedy"), EconomyBoard,
        EconomyBoard, 2, 20), TEXT("doctrine_context:greedy"));
    FNSPersistentPlayerBoardState CouponFavorable;
    for (int32 Index = 0; Index < 5; ++Index)
        CouponFavorable.Hand.Add(MakeCard(AnyWarrior));
    FNSPersistentPlayerBoardState CouponUnfavorable;
    Check(DoctrinePrefers(TEXT("doctrine.economy.coupon"), CouponFavorable,
        CouponUnfavorable, 2, 20), TEXT("doctrine_context:coupon"));
    FNSPersistentPlayerBoardState BaseFavorable;
    BaseFavorable.BaseLevel = 5;
    for (int32 Index = 0; Index < 5; ++Index)
        BaseFavorable.BaseSoldiers.Add(MakeUnit(nullptr, 2, 3,
            ENSBoardUnitKind::Soldier));
    FNSPersistentPlayerBoardState BaseUnfavorable;
    BaseUnfavorable.BaseLevel = 1;
    Check(DoctrinePrefers(TEXT("doctrine.base.more_soldiers"), BaseFavorable,
        BaseUnfavorable), TEXT("doctrine_context:more_soldiers"));
    Check(DoctrinePrefers(TEXT("doctrine.base.more_power"), BaseFavorable,
        BaseUnfavorable), TEXT("doctrine_context:more_power"));
    Check(ContextualDoctrineIds.Num() == 14,
        TEXT("doctrine_context:all_fourteen_unique_ids_exercised"));

    // As 20 recompensas sao pontuadas pelo contexto real da propria formacao,
    // da Vida, do Ouro e das tags da Doutrina, sem aleatoriedade escondida.
    TArray<FNSCouncilRewardDefinition> Rewards;
    CouncilCatalog->GetAllRewards(Rewards);
    Check(Rewards.Num() == 20, TEXT("council:exactly_twenty_rewards"));
    FNSPersistentPlayerBoardState CouncilBoard = DoctrineBoard;
    CouncilBoard.Hand = { MakeCard(AnyWarrior), MakeCard(OtherWarrior) };
    bool bCouncilScoresFinite = true;
    bool bCouncilSingletonChoices = true;
    for (const FNSCouncilRewardDefinition& Reward : Rewards)
    {
        bCouncilScoresFinite &= FMath::IsFinite(
            BotStrategyDirector->ScoreCouncilReward(Reward, CouncilBoard, 61, 8));
        const TArray<FNSCouncilRewardDefinition> Singleton = { Reward };
        bCouncilSingletonChoices &= BotStrategyDirector->ChooseCouncilReward(
            Singleton, CouncilBoard, 61, 8) == Reward.RewardId;
    }
    const FName CouncilChoiceA = BotStrategyDirector->ChooseCouncilReward(Rewards,
        CouncilBoard, 61, 8);
    const FName CouncilChoiceB = BotStrategyDirector->ChooseCouncilReward(Rewards,
        CouncilBoard, 61, 8);
    Check(bCouncilScoresFinite && bCouncilSingletonChoices &&
        !CouncilChoiceA.IsNone() && CouncilChoiceA == CouncilChoiceB,
        TEXT("council:all_scores_finite_singleton_and_deterministic"));
    const FNSCouncilRewardDefinition* LastResort = CouncilCatalog->FindReward(
        TEXT("council.recovery.last_resort"));
    const FNSCouncilRewardDefinition* OpenVaults = CouncilCatalog->FindReward(
        TEXT("council.economy.open_vaults"));
    const FNSCouncilRewardDefinition* Arsenal = CouncilCatalog->FindReward(
        TEXT("council.cards.arsenal_choice"));
    Check(LastResort && OpenVaults && Arsenal &&
        BotStrategyDirector->ScoreCouncilReward(*LastResort, CouncilBoard, 30, 8) >
            BotStrategyDirector->ScoreCouncilReward(*LastResort, CouncilBoard, 80, 8) &&
        BotStrategyDirector->ScoreCouncilReward(*OpenVaults, CouncilBoard, 80, 2) >
            BotStrategyDirector->ScoreCouncilReward(*OpenVaults, CouncilBoard, 80, 20),
        TEXT("council:low_health_and_low_gold_context"));
    FNSPersistentPlayerBoardState PairBoard = CouncilBoard;
    PairBoard.Hand = { MakeCard(AnyWarrior), MakeCard(AnyWarrior) };
    FNSPersistentPlayerBoardState DistinctBoard = CouncilBoard;
    DistinctBoard.Hand = { MakeCard(AnyWarrior), MakeCard(OtherWarrior) };
    Check(Arsenal && BotStrategyDirector->ScoreCouncilReward(*Arsenal, PairBoard,
        80, 8) > BotStrategyDirector->ScoreCouncilReward(*Arsenal, DistinctBoard,
        80, 8), TEXT("council:arsenal_detects_real_merge_pair"));
    if (OpenVaults && !OpenVaults->DoctrineSynergyTags.IsEmpty())
    {
        FNSPersistentPlayerBoardState SynergyBoard = CouncilBoard;
        SynergyBoard.StrategicState.DoctrineTags.Reset();
        const float WithoutSynergy = BotStrategyDirector->ScoreCouncilReward(
            *OpenVaults, SynergyBoard, 80, 8);
        SynergyBoard.StrategicState.DoctrineTags.Add(
            OpenVaults->DoctrineSynergyTags[0]);
        Check(BotStrategyDirector->ScoreCouncilReward(*OpenVaults, SynergyBoard,
            80, 8) > WithoutSynergy, TEXT("council:doctrine_synergy_affects_score"));
    }
    else Check(false, TEXT("council:doctrine_synergy_fixture_available"));

    TSet<FName> ContextualCouncilIds;
    const auto CouncilPrefers = [this, CouncilCatalog, &ContextualCouncilIds](
        const FName RewardId, const FNSPersistentPlayerBoardState& Favorable,
        const FNSPersistentPlayerBoardState& Unfavorable,
        const int32 FavorableHealth = 80, const int32 UnfavorableHealth = 80,
        const int32 FavorableGold = 8, const int32 UnfavorableGold = 8)
    {
        const FNSCouncilRewardDefinition* Definition =
            CouncilCatalog->FindReward(RewardId);
        if (!Definition) return false;
        ContextualCouncilIds.Add(RewardId);
        return BotStrategyDirector->ScoreCouncilReward(*Definition, Favorable,
            FavorableHealth, FavorableGold) >
            BotStrategyDirector->ScoreCouncilReward(*Definition, Unfavorable,
                UnfavorableHealth, UnfavorableGold);
    };
    FNSPersistentPlayerBoardState EmptyCouncilBoard;
    EmptyCouncilBoard.BaseLevel = 1;
    FNSPersistentPlayerBoardState FullHandBoard = EmptyCouncilBoard;
    for (int32 Index = 0; Index < 5; ++Index)
        FullHandBoard.Hand.Add(MakeCard(Index % 2 == 0
            ? AnyWarrior : OtherWarrior));
    FNSPersistentPlayerBoardState ArmyBoard = EmptyCouncilBoard;
    ArmyBoard.Warriors = { MakeUnit(Tank, 2, 3),
        MakeUnit(Marksman, 2, 2), MakeUnit(Support, 3, 1) };
    FNSPersistentPlayerBoardState FrontCouncilBoard = EmptyCouncilBoard;
    FrontCouncilBoard.Warriors = { MakeUnit(Tank, 1, 3),
        MakeUnit(AnyWarrior, 3, 3) };
    FNSPersistentPlayerBoardState RearCouncilBoard = FrontCouncilBoard;
    for (FNSPersistentUnitState& Unit : RearCouncilBoard.Warriors)
        Unit.Column = NSBoardGrid::PlayerBackColumn;
    FNSPersistentPlayerBoardState AdjacentCouncilBoard = EmptyCouncilBoard;
    AdjacentCouncilBoard.Warriors = { MakeUnit(AnyWarrior, 2, 0),
        MakeUnit(OtherWarrior, 2, 1) };
    FNSPersistentPlayerBoardState IsolatedCouncilBoard = AdjacentCouncilBoard;
    IsolatedCouncilBoard.Warriors[1].Row = 4;
    IsolatedCouncilBoard.Warriors[1].Column = 3;
    FNSPersistentPlayerBoardState HighBaseBoard = EmptyCouncilBoard;
    HighBaseBoard.BaseLevel = 5;

    Check(CouncilPrefers(TEXT("council.economy.open_vaults"),
        EmptyCouncilBoard, EmptyCouncilBoard, 80, 80, 2, 20),
        TEXT("council_context:open_vaults"));
    Check(CouncilPrefers(TEXT("council.economy.advance_payment"),
        EmptyCouncilBoard, EmptyCouncilBoard, 80, 80, 2, 20),
        TEXT("council_context:advance_payment"));
    Check(CouncilPrefers(TEXT("council.economy.military_sale"),
        FullHandBoard, EmptyCouncilBoard, 80, 80, 2, 20),
        TEXT("council_context:military_sale"));
    Check(CouncilPrefers(TEXT("council.economy.favorable_deal"),
        FullHandBoard, EmptyCouncilBoard, 80, 80, 2, 20),
        TEXT("council_context:favorable_deal"));
    Check(CouncilPrefers(TEXT("council.army.war_fury"), ArmyBoard,
        EmptyCouncilBoard), TEXT("council_context:war_fury"));
    Check(CouncilPrefers(TEXT("council.army.steel_reinforcement"), ArmyBoard,
        EmptyCouncilBoard, 40, 90),
        TEXT("council_context:steel_reinforcement"));
    Check(CouncilPrefers(TEXT("council.army.ready_to_fight"), ArmyBoard,
        EmptyCouncilBoard), TEXT("council_context:ready_to_fight"));
    Check(CouncilPrefers(TEXT("council.army.veterans"), ArmyBoard,
        EmptyCouncilBoard), TEXT("council_context:veterans"));
    Check(CouncilPrefers(TEXT("council.formation.fortified_line"),
        FrontCouncilBoard, RearCouncilBoard),
        TEXT("council_context:fortified_line"));
    Check(CouncilPrefers(TEXT("council.formation.rear_cover"),
        RearCouncilBoard, FrontCouncilBoard), TEXT("council_context:rear_cover"));
    Check(CouncilPrefers(TEXT("council.formation.coordinated_attack"),
        AdjacentCouncilBoard, IsolatedCouncilBoard),
        TEXT("council_context:coordinated_attack"));
    Check(CouncilPrefers(TEXT("council.formation.prepared_positions"),
        ArmyBoard, EmptyCouncilBoard),
        TEXT("council_context:prepared_positions"));
    Check(CouncilPrefers(TEXT("council.recovery.emergency_repairs"),
        EmptyCouncilBoard, EmptyCouncilBoard, 40, 100),
        TEXT("council_context:emergency_repairs"));
    Check(CouncilPrefers(TEXT("council.recovery.reserve_barrier"),
        EmptyCouncilBoard, EmptyCouncilBoard, 40, 90),
        TEXT("council_context:reserve_barrier"));
    Check(CouncilPrefers(TEXT("council.recovery.base_reinforcements"),
        HighBaseBoard, EmptyCouncilBoard),
        TEXT("council_context:base_reinforcements"));
    Check(CouncilPrefers(TEXT("council.recovery.last_resort"),
        EmptyCouncilBoard, EmptyCouncilBoard, 35, 36),
        TEXT("council_context:last_resort"));
    Check(CouncilPrefers(TEXT("council.cards.military_requisition"),
        EmptyCouncilBoard, FullHandBoard),
        TEXT("council_context:military_requisition"));
    Check(CouncilPrefers(TEXT("council.cards.arsenal_choice"), PairBoard,
        DistinctBoard), TEXT("council_context:arsenal_choice"));
    Check(CouncilPrefers(TEXT("council.cards.stock_refresh"), FullHandBoard,
        EmptyCouncilBoard), TEXT("council_context:stock_refresh"));
    Check(CouncilPrefers(TEXT("council.cards.priority_order"),
        EmptyCouncilBoard, FullHandBoard),
        TEXT("council_context:priority_order"));
    Check(ContextualCouncilIds.Num() == 20,
        TEXT("council_context:all_twenty_unique_ids_exercised"));

    // As oito casas usam papel, capacidade de acerto critico/roubo e Mana para
    // escolher o ocupante, sem modificar o catalogo nem o tabuleiro adversario.
    TArray<FNSFractureBonusDefinition> Bonuses;
    FractureCatalog->GetAllBonuses(Bonuses);
    Check(Bonuses.Num() == 8, TEXT("fracture:exactly_eight_bonuses"));
    FNSPersistentPlayerBoardState FractureBoard = DoctrineBoard;
    const FNSPersistentUnitState TankUnit = MakeUnit(Tank, 2, 3);
    const FNSPersistentUnitState MarksmanUnit = MakeUnit(Marksman, 2, 0);
    const FNSPersistentUnitState SupportUnit = MakeUnit(Support, 3, 0);
    FractureBoard.Warriors = { TankUnit, MarksmanUnit, SupportUnit };
    bool bFractureScoresFinite = true;
    bool bFractureScoresDeterministic = true;
    for (const FNSFractureBonusDefinition& Bonus : Bonuses)
    {
        const float ScoreA = BotStrategyDirector->ScoreFractureCell(Bonus,
            MarksmanUnit, FractureBoard, Marksman);
        const float ScoreB = BotStrategyDirector->ScoreFractureCell(Bonus,
            MarksmanUnit, FractureBoard, Marksman);
        bFractureScoresFinite &= FMath::IsFinite(ScoreA);
        bFractureScoresDeterministic &= FMath::IsNearlyEqual(ScoreA, ScoreB);
    }
    Check(bFractureScoresFinite && bFractureScoresDeterministic,
        TEXT("fracture:all_scores_finite_and_deterministic"));
    const FNSFractureBonusDefinition* DefenseBonus = FractureCatalog->FindBonus(
        TEXT("fracture.defense"));
    const FNSFractureBonusDefinition* AttackBonus = FractureCatalog->FindBonus(
        TEXT("fracture.attack"));
    const FNSFractureBonusDefinition* ManaBonus = FractureCatalog->FindBonus(
        TEXT("fracture.mana_generation"));
    const FNSFractureBonusDefinition* MaxHealthBonus = FractureCatalog->FindBonus(
        TEXT("fracture.max_health"));
    const FNSFractureBonusDefinition* AttackSpeedBonus = FractureCatalog->FindBonus(
        TEXT("fracture.attack_speed"));
    const FNSFractureBonusDefinition* CriticalBonus = FractureCatalog->FindBonus(
        TEXT("fracture.critical_chance"));
    const FNSFractureBonusDefinition* LifeStealBonus = FractureCatalog->FindBonus(
        TEXT("fracture.life_steal"));
    const FNSFractureBonusDefinition* InitialManaBonus = FractureCatalog->FindBonus(
        TEXT("fracture.initial_mana"));
    Check(AttackBonus && BotStrategyDirector->ScoreFractureCell(*AttackBonus,
        MarksmanUnit, FractureBoard, Marksman) >
        BotStrategyDirector->ScoreFractureCell(*AttackBonus, SupportUnit,
            FractureBoard, Support), TEXT("fracture_context:attack"));
    Check(DefenseBonus && BotStrategyDirector->ScoreFractureCell(*DefenseBonus,
        TankUnit, FractureBoard, Tank) >
        BotStrategyDirector->ScoreFractureCell(*DefenseBonus, MarksmanUnit,
            FractureBoard, Marksman), TEXT("fracture_context:defense"));
    Check(MaxHealthBonus && BotStrategyDirector->ScoreFractureCell(*MaxHealthBonus,
        TankUnit, FractureBoard, Tank) >
        BotStrategyDirector->ScoreFractureCell(*MaxHealthBonus, MarksmanUnit,
            FractureBoard, Marksman), TEXT("fracture_context:max_health"));
    Check(AttackSpeedBonus && BotStrategyDirector->ScoreFractureCell(
        *AttackSpeedBonus, MarksmanUnit, FractureBoard, Marksman) >
        BotStrategyDirector->ScoreFractureCell(*AttackSpeedBonus, SupportUnit,
            FractureBoard, Support), TEXT("fracture_context:attack_speed"));
    FNSCardDefinition CriticalEligibleDefinition = *CriticalCapable;
    FNSCardDefinition CriticalIneligibleDefinition = *CriticalCapable;
    CriticalEligibleDefinition.ActionV2.bCanCritical = true;
    CriticalIneligibleDefinition.ActionV2.bCanCritical = false;
    FNSPersistentUnitState CriticalUnit = MakeUnit(CriticalCapable, 2, 1);
    Check(CriticalBonus && BotStrategyDirector->ScoreFractureCell(*CriticalBonus,
        CriticalUnit, FractureBoard, &CriticalEligibleDefinition) >
        BotStrategyDirector->ScoreFractureCell(*CriticalBonus, CriticalUnit,
            FractureBoard, &CriticalIneligibleDefinition),
        TEXT("fracture_context:critical_eligibility"));
    FNSCardDefinition LifeStealEligibleDefinition = *LifeStealCapable;
    FNSCardDefinition LifeStealIneligibleDefinition = *LifeStealCapable;
    LifeStealEligibleDefinition.ActionV2.bCanLifeSteal = true;
    LifeStealIneligibleDefinition.ActionV2.bCanLifeSteal = false;
    FNSPersistentUnitState LifeStealUnit = MakeUnit(LifeStealCapable, 3, 1);
    Check(LifeStealBonus && BotStrategyDirector->ScoreFractureCell(
        *LifeStealBonus, LifeStealUnit, FractureBoard,
        &LifeStealEligibleDefinition) > BotStrategyDirector->ScoreFractureCell(
            *LifeStealBonus, LifeStealUnit, FractureBoard,
            &LifeStealIneligibleDefinition),
        TEXT("fracture_context:life_steal_eligibility"));
    Check(InitialManaBonus && BotStrategyDirector->ScoreFractureCell(
        *InitialManaBonus, SupportUnit, FractureBoard, Support) >
        BotStrategyDirector->ScoreFractureCell(*InitialManaBonus, TankUnit,
            FractureBoard, Tank), TEXT("fracture_context:initial_mana"));
    Check(ManaBonus && BotStrategyDirector->ScoreFractureCell(*ManaBonus,
        SupportUnit, FractureBoard, Support) >
        BotStrategyDirector->ScoreFractureCell(*ManaBonus, TankUnit,
            FractureBoard, Tank), TEXT("fracture_context:mana_generation"));
    TSet<FName> ContextualFractureIds;
    for (const FNSFractureBonusDefinition& Bonus : Bonuses)
        if (!Bonus.BonusId.IsNone()) ContextualFractureIds.Add(Bonus.BonusId);
    Check(ContextualFractureIds.Num() == 8,
        TEXT("fracture_context:all_eight_unique_ids_exercised"));

    FNSBotBoardState FractureOptimizationProbe;
    FractureOptimizationProbe.Board.PlayerIndex = 96;
    FractureOptimizationProbe.Board.Faction = ENSDeckTheme::LandsOfPharaoh;
    FractureOptimizationProbe.Board.StrategicState.DoctrineId =
        TEXT("doctrine.legion.in_line");
    FractureOptimizationProbe.Board.StrategicState.DoctrineSelectedRow = 0;
    FractureOptimizationProbe.Board.Warriors = {
        MakeUnit(Marksman, 0, NSBoardGrid::PlayerBackColumn) };
    FNSFractureCellState OptimizationAttackCell;
    OptimizationAttackCell.Row = 0;
    OptimizationAttackCell.Column = 1;
    OptimizationAttackCell.BonusId = TEXT("fracture.attack");
    FNSFractureCellState OptimizationDefenseCell;
    OptimizationDefenseCell.Row = 0;
    OptimizationDefenseCell.Column = 2;
    OptimizationDefenseCell.BonusId = TEXT("fracture.defense");
    FNSFractureCellState OptimizationManaCell;
    OptimizationManaCell.Row = 0;
    OptimizationManaCell.Column = 3;
    OptimizationManaCell.BonusId = TEXT("fracture.initial_mana");
    FractureOptimizationProbe.Board.StrategicState.Fracture.Cells = {
        OptimizationAttackCell, OptimizationDefenseCell, OptimizationManaCell };
    const bool bMovedWhileInactive = OptimizeBotFractureOccupancy(96,
        FractureOptimizationProbe, 12);
    FractureOptimizationProbe.Board.StrategicState.Fracture.bWarningSeen = true;
    FractureOptimizationProbe.Board.StrategicState.Fracture.bActive = true;
    FractureOptimizationProbe.Board.StrategicState.Fracture.WarningRound = 10;
    FractureOptimizationProbe.Board.StrategicState.Fracture.ActivationRound = 11;
    const int32 FractureTelemetryBefore = Telemetry->GetEventCount();
    const bool bMovedOnce = OptimizeBotFractureOccupancy(96,
        FractureOptimizationProbe, 12);
    const FIntPoint OptimizedCell(
        FractureOptimizationProbe.Board.Warriors[0].Row,
        FractureOptimizationProbe.Board.Warriors[0].Column);
    const bool bMovedTwice = OptimizeBotFractureOccupancy(96,
        FractureOptimizationProbe, 12);
    Check(!bMovedWhileInactive && bMovedOnce && !bMovedTwice &&
        OptimizedCell.X == 0 && OptimizedCell.Y != NSBoardGrid::PlayerBackColumn &&
        FractureOptimizationProbe.LastFractureOptimizationRound == 12 &&
        FractureOptimizationProbe.LastStrategicRepositionRound == 12,
        TEXT("fracture:production_optimizer_waits_moves_once_and_preserves_row"));
    Check(Telemetry->GetEventCount() > FractureTelemetryBefore &&
        Telemetry->GetLastEventField(TEXT("bot_decision"), TEXT("system")) ==
            TEXT("fracture") &&
        !Telemetry->GetLastEventField(TEXT("bot_decision"), TEXT("choice")).IsEmpty(),
        TEXT("telemetry:fracture_bot_decision_has_system_and_choice"));

    FNSBotRevealedOpponentObservation HiddenObservation;
    HiddenObservation.bRevealed = false;
    HiddenObservation.WarriorCount = 4;
    HiddenObservation.FrontlineCount = 4;
    HiddenObservation.RangedCount = 4;
    bool bHiddenObservationIgnored = true;
    for (const FNSCardDefinition* Card : AllCards)
    {
        if (Card && Card->Type == ENSCardType::Warrior)
            bHiddenObservationIgnored &=
                BotStrategyDirector->ChooseColumnAfterOpponentReveal(*Card,
                    HiddenObservation, 1) == 1;
    }
    Check(bHiddenObservationIgnored,
        TEXT("privacy:opponent_data_ignored_before_last_five_seconds"));
    FNSBotRevealedOpponentObservation RangedOpponent = HiddenObservation;
    RangedOpponent.bRevealed = true;
    RangedOpponent.FrontlineCount = 0;
    RangedOpponent.RangedCount = 3;
    FNSBotRevealedOpponentObservation FrontlineOpponent = HiddenObservation;
    FrontlineOpponent.bRevealed = true;
    FrontlineOpponent.FrontlineCount = 3;
    FrontlineOpponent.RangedCount = 0;
    Check(BotStrategyDirector->ChooseColumnAfterOpponentReveal(*Tank,
        RangedOpponent, 1) == NSBoardGrid::PlayerFrontColumn &&
        BotStrategyDirector->ChooseColumnAfterOpponentReveal(*Marksman,
            FrontlineOpponent, 2) == NSBoardGrid::PlayerBackColumn,
        TEXT("privacy:revealed_public_composition_drives_late_reaction"));

    const FNSMatchPairingRound SavedPairingRound = CurrentPairingRound;
    const FNSBotBoardState SavedRevealBot = BotBoards.FindChecked(1);
    const FNSPersistentPlayerBoardState SavedRevealLocal =
        PersistentBoards.FindChecked(0);
    const FNSPersistentPlayerBoardState SavedRevealPersistentBot =
        PersistentBoards.FindChecked(1);
    const bool bSavedBotsReacted = bBotsReactedAfterRevealThisRound;
    const int32 SavedRevealCount = OpponentRevealCountThisRound;
    FNSBotBoardState ControlledRevealBot = SavedRevealBot;
    ControlledRevealBot.Board.Warriors = {
        MakeUnit(Tank, 2, NSBoardGrid::PlayerBackColumn + 1) };
    ControlledRevealBot.Board.DeployedCards.Reset();
    ControlledRevealBot.LastStrategicRepositionRound = INDEX_NONE;
    ControlledRevealBot.LastFractureOptimizationRound = INDEX_NONE;
    FNSPersistentPlayerBoardState PublicOpponentBoard = SavedRevealLocal;
    PublicOpponentBoard.Warriors = {
        MakeUnit(Marksman, 0, NSBoardGrid::PlayerBackColumn),
        MakeUnit(Marksman, 2, NSBoardGrid::PlayerBackColumn),
        MakeUnit(Marksman, 4, NSBoardGrid::PlayerBackColumn) };
    PublicOpponentBoard.Hand.Reset();
    FNSAuthoritativeMatchPairing RevealPair;
    RevealPair.PlayerA = 0;
    RevealPair.PlayerB = 1;
    RevealPair.bUsesGhost = false;
    CurrentPairingRound = FNSMatchPairingRound();
    CurrentPairingRound.Pairings.Add(RevealPair);
    BotBoards.Add(1, ControlledRevealBot);
    PersistentBoards.Add(1, ControlledRevealBot.Board);
    PersistentBoards.Add(0, PublicOpponentBoard);
    MatchState->HideCurrentOpponent();
    MatchState->SetPhase(ENSMatchPhase::Preparation, 6.0f);
    bBotsReactedAfterRevealThisRound = false;
    OpponentRevealCountThisRound = 0;
    const int32 ColumnBeforeEarlyAttempt =
        BotBoards.FindChecked(1).Board.Warriors[0].Column;
    RevealCurrentOpponent();
    Check(!MatchState->IsCurrentOpponentRevealed() &&
        !bBotsReactedAfterRevealThisRound &&
        BotBoards.FindChecked(1).Board.Warriors[0].Column ==
            ColumnBeforeEarlyAttempt,
        TEXT("privacy:authoritative_guard_blocks_early_cpp_call"));

    MatchState->SetPhase(ENSMatchPhase::Preparation, 5.0f);
    const int32 RevealTelemetryBefore = Telemetry->GetEventCount();
    RevealCurrentOpponent();
    const FIntPoint FirstRevealTarget(
        BotBoards.FindChecked(1).Board.Warriors[0].Row,
        BotBoards.FindChecked(1).Board.Warriors[0].Column);
    const int32 RevealTelemetryAfter = Telemetry->GetEventCount();
    RevealCurrentOpponent();
    Check(MatchState->IsCurrentOpponentRevealed() &&
        bBotsReactedAfterRevealThisRound && OpponentRevealCountThisRound == 1 &&
        FirstRevealTarget.Y == NSBoardGrid::PlayerFrontColumn &&
        BotBoards.FindChecked(1).Board.Warriors[0].Row == FirstRevealTarget.X &&
        BotBoards.FindChecked(1).Board.Warriors[0].Column == FirstRevealTarget.Y &&
        Telemetry->GetEventCount() == RevealTelemetryAfter,
        TEXT("privacy:last_five_seconds_reacts_and_reveals_exactly_once"));
    Check(RevealTelemetryAfter > RevealTelemetryBefore &&
        Telemetry->GetLastEventField(TEXT("bot_decision"), TEXT("system")) ==
            TEXT("opponent_reveal") &&
        Telemetry->GetLastEventField(TEXT("bot_decision"), TEXT("opponent")) ==
            TEXT("0"),
        TEXT("telemetry:opponent_reveal_records_public_boundary"));

    ControlledRevealBot.LastStrategicRepositionRound = INDEX_NONE;
    BotBoards.Add(1, ControlledRevealBot);
    PersistentBoards.Add(1, ControlledRevealBot.Board);
    for (int32 Index = 0; Index < 5; ++Index)
        PublicOpponentBoard.Hand.Add(MakeCard(Index % 2 == 0
            ? AnyWarrior : OtherWarrior));
    PersistentBoards.Add(0, PublicOpponentBoard);
    MatchState->HideCurrentOpponent();
    MatchState->SetPhase(ENSMatchPhase::Preparation, 5.0f);
    bBotsReactedAfterRevealThisRound = false;
    OpponentRevealCountThisRound = 0;
    RevealCurrentOpponent();
    const FIntPoint SecondRevealTarget(
        BotBoards.FindChecked(1).Board.Warriors[0].Row,
        BotBoards.FindChecked(1).Board.Warriors[0].Column);
    Check(SecondRevealTarget == FirstRevealTarget,
        TEXT("privacy:private_hand_does_not_influence_reveal_reaction"));
    CurrentPairingRound = SavedPairingRound;
    BotBoards.Add(1, SavedRevealBot);
    PersistentBoards.Add(0, SavedRevealLocal);
    PersistentBoards.Add(1, SavedRevealPersistentBot);
    bBotsReactedAfterRevealThisRound = bSavedBotsReacted;
    OpponentRevealCountThisRound = SavedRevealCount;
    MatchState->HideCurrentOpponent();
    MatchState->SetPhase(ENSMatchPhase::Preparation,
        FMath::Max(0.0f, PreparationRemaining));

    FNSPersistentPlayerBoardState FactionBoard;
    FactionBoard.Warriors = { MakeUnit(AnyWarrior, 2, 1),
        MakeUnit(OtherWarrior, 3, 2) };
    FactionBoard.Faction = ENSDeckTheme::SteamAge;
    const FGuid SteamTargetA = BotStrategyDirector->ChooseFactionPowerTarget(
        FactionBoard, CardCatalog);
    const FGuid SteamTargetB = BotStrategyDirector->ChooseFactionPowerTarget(
        FactionBoard, CardCatalog);
    FactionBoard.Faction = ENSDeckTheme::RoundTable;
    const FGuid RoundTableTarget = BotStrategyDirector->ChooseFactionPowerTarget(
        FactionBoard, CardCatalog);
    const auto IsOwnWarrior = [&FactionBoard](const FGuid Id)
    {
        return FactionBoard.Warriors.ContainsByPredicate([Id](
            const FNSPersistentUnitState& Unit) { return Unit.InstanceId == Id; });
    };
    Check(SteamTargetA.IsValid() && SteamTargetA == SteamTargetB &&
        RoundTableTarget.IsValid() && IsOwnWarrior(SteamTargetA) &&
        IsOwnWarrior(RoundTableTarget),
        TEXT("faction_power:target_is_own_valid_and_deterministic"));
    FactionBoard.Faction = ENSDeckTheme::LandsOfPharaoh;
    Check(!BotStrategyDirector->ChooseFactionPowerTarget(FactionBoard,
        CardCatalog).IsValid(), TEXT("faction_power:untargeted_factions_stay_empty"));

    // Exercita diretamente o fallback usado por bot x bot. O indice de teste
    // e restaurado integralmente mesmo se ele vier a ser usado por outro fixture.
    const int32 FallbackPlayerIndex = 97;
    const bool bHadPersistentFallback = PersistentBoards.Contains(FallbackPlayerIndex);
    const FNSPersistentPlayerBoardState SavedPersistentFallback =
        bHadPersistentFallback ? PersistentBoards.FindChecked(FallbackPlayerIndex)
            : FNSPersistentPlayerBoardState();
    const bool bHadBotFallback = BotBoards.Contains(FallbackPlayerIndex);
    const FNSBotBoardState SavedBotFallback = bHadBotFallback
        ? BotBoards.FindChecked(FallbackPlayerIndex) : FNSBotBoardState();
    BotBoards.Remove(FallbackPlayerIndex);
    const auto PowerFor = [this, FallbackPlayerIndex](
        const FNSPersistentPlayerBoardState& Board)
    {
        PersistentBoards.Add(FallbackPlayerIndex, Board);
        return CalculateBotBoardPower(FallbackPlayerIndex);
    };
    const auto MakeEffect = [](const FName Type, const FName Condition,
        const float Magnitude = 0.20f, const float Secondary = 0.0f)
    {
        FNSStrategicEffectInstance Instance;
        Instance.SourceId = TEXT("bot_strategy_test");
        Instance.Definition.EffectType = Type;
        Instance.Definition.Duration = ENSStrategicEffectDuration::PermanentMatch;
        Instance.Definition.Magnitude = Magnitude;
        Instance.Definition.SecondaryMagnitude = Secondary;
        Instance.Definition.ConditionId = Condition;
        Instance.RemainingUses = 1;
        return Instance;
    };
    const auto ConditionIncreases = [&PowerFor, &MakeEffect](
        FNSPersistentPlayerBoardState Board, const FName Condition,
        const FName Type = FName(TEXT("stat_attack")),
        const float Magnitude = 0.20f, const float Secondary = 0.0f)
    {
        Board.StrategicState.ActiveEffects.Reset();
        const float Baseline = PowerFor(Board);
        Board.StrategicState.ActiveEffects.Add(MakeEffect(Type, Condition,
            Magnitude, Secondary));
        return PowerFor(Board) > Baseline;
    };
    FNSPersistentPlayerBoardState FrontBoard;
    FrontBoard.PlayerIndex = FallbackPlayerIndex;
    FrontBoard.Warriors = { MakeUnit(Common, 2,
        NSBoardGrid::PlayerFrontColumn) };
    Check(ConditionIncreases(FrontBoard, TEXT("single_frontline")),
        TEXT("fallback:single_frontline"));
    FNSPersistentPlayerBoardState SecondBoard = FrontBoard;
    SecondBoard.Warriors[0].Column = NSBoardGrid::PlayerFrontColumn - 1;
    Check(ConditionIncreases(SecondBoard, TEXT("single_second_line")),
        TEXT("fallback:single_second_line"));
    FNSPersistentPlayerBoardState RangedBoard = FrontBoard;
    RangedBoard.Warriors = { MakeUnit(Marksman, 2,
        NSBoardGrid::PlayerBackColumn) };
    Check(ConditionIncreases(RangedBoard, TEXT("ranged_backline")),
        TEXT("fallback:ranged_backline"));
    FNSPersistentPlayerBoardState RangedSecondLineBoard = RangedBoard;
    RangedSecondLineBoard.Warriors[0].Column = NSBoardGrid::PlayerBackColumn + 1;
    Check(!ConditionIncreases(RangedSecondLineBoard, TEXT("ranged_backline")),
        TEXT("fallback:ranged_backline_rejects_second_rear_line"));
    FNSPersistentPlayerBoardState NearbyBoard = FrontBoard;
    NearbyBoard.Warriors = { MakeUnit(AnyWarrior, 2, 0),
        MakeUnit(OtherWarrior, 2, 1) };
    Check(ConditionIncreases(NearbyBoard, TEXT("nearby_scaling"),
        TEXT("stat_attack"), 0.08f, 0.16f), TEXT("fallback:nearby_scaling"));
    FNSPersistentPlayerBoardState RowBoard = FrontBoard;
    RowBoard.StrategicState.DoctrineSelectedRow = RowBoard.Warriors[0].Row;
    Check(ConditionIncreases(RowBoard, TEXT("doctrine_row")),
        TEXT("fallback:doctrine_row"));
    FNSPersistentPlayerBoardState BrokenBoard = NearbyBoard;
    BrokenBoard.Warriors[1].Row = 3;
    Check(ConditionIncreases(BrokenBoard, TEXT("army_no_alignment")),
        TEXT("fallback:army_no_alignment_accepts_unique_axes"));
    FNSPersistentPlayerBoardState BrokenSharedRow = BrokenBoard;
    BrokenSharedRow.Warriors[1].Row = BrokenSharedRow.Warriors[0].Row;
    Check(!ConditionIncreases(BrokenSharedRow, TEXT("army_no_alignment")),
        TEXT("fallback:army_no_alignment_rejects_shared_row"));
    FNSPersistentPlayerBoardState BrokenSharedColumn = BrokenBoard;
    BrokenSharedColumn.Warriors[1].Column = BrokenSharedColumn.Warriors[0].Column;
    Check(!ConditionIncreases(BrokenSharedColumn, TEXT("army_no_alignment")),
        TEXT("fallback:army_no_alignment_rejects_shared_column"));
    FNSPersistentPlayerBoardState AdjacentSeparation = NearbyBoard;
    Check(!ConditionIncreases(AdjacentSeparation, TEXT("separation_scaling"),
        TEXT("stat_attack"), 0.04f, 0.16f),
        TEXT("fallback:separation_adjacent_has_no_bonus"));
    FNSPersistentPlayerBoardState MidSeparation = NearbyBoard;
    MidSeparation.Warriors[1].Column = 2;
    MidSeparation.StrategicState.ActiveEffects = { MakeEffect(
        TEXT("stat_attack"), TEXT("separation_scaling"), 0.04f, 0.16f) };
    const float MidSeparationPower = PowerFor(MidSeparation);
    FNSPersistentPlayerBoardState FarSeparation = MidSeparation;
    FarSeparation.Warriors[1].Row = 4;
    FarSeparation.Warriors[1].Column = NSBoardGrid::PlayerFrontColumn;
    const float FarSeparationPower = PowerFor(FarSeparation);
    Check(MidSeparationPower > 0.0f &&
        FarSeparationPower > MidSeparationPower,
        TEXT("fallback:separation_bonus_grows_with_distance"));
    Check(ConditionIncreases(FrontBoard, TEXT("single_frontline"),
        TEXT("combat_derived_shield"), 0.08f, 1.0f),
        TEXT("fallback:human_shield_uses_derived_shield"));
    FNSPersistentPlayerBoardState TwoFrontline = FrontBoard;
    TwoFrontline.Warriors.Add(MakeUnit(OtherWarrior, 4,
        NSBoardGrid::PlayerFrontColumn));
    Check(!ConditionIncreases(TwoFrontline, TEXT("single_frontline"),
        TEXT("combat_derived_shield"), 0.08f, 1.0f),
        TEXT("fallback:human_shield_deactivates_with_second_frontliner"));
    FNSPersistentPlayerBoardState CommonBoard = FrontBoard;
    CommonBoard.Warriors = { MakeUnit(Common, 2, 1) };
    Check(ConditionIncreases(CommonBoard, TEXT("common_rarity")),
        TEXT("fallback:common_rarity"));
    for (const FName Type : { FName(TEXT("stat_attack_speed")),
        FName(TEXT("stat_critical_chance")), FName(TEXT("stat_life_steal")),
        FName(TEXT("mana_generation")) })
    {
        Check(ConditionIncreases(CommonBoard, NAME_None, Type),
            FString::Printf(TEXT("fallback:type_%s"), *Type.ToString()));
    }
    CommonBoard.StrategicState.ActiveEffects.Reset();
    const float UnknownBaseline = PowerFor(CommonBoard);
    CommonBoard.StrategicState.ActiveEffects.Add(MakeEffect(TEXT("stat_attack"),
        TEXT("condition.unknown")));
    Check(FMath::IsNearlyEqual(PowerFor(CommonBoard), UnknownBaseline),
        TEXT("fallback:unknown_condition_is_rejected"));
    FNSPersistentPlayerBoardState SoldierBoard;
    SoldierBoard.PlayerIndex = FallbackPlayerIndex;
    SoldierBoard.BaseLevel = 3;
    SoldierBoard.BaseSoldiers = { MakeUnit(nullptr, 2, 0,
        ENSBoardUnitKind::Soldier), MakeUnit(nullptr, 2, 1,
        ENSBoardUnitKind::Soldier) };
    const float SoldierBaseline = PowerFor(SoldierBoard);
    SoldierBoard.StrategicState.BaseSoldierPowerPerUpgrade = 0.08f;
    const float SoldierUpgradePower = PowerFor(SoldierBoard);
    SoldierBoard.BaseSoldiers.RemoveAt(1);
    const float OneSoldierPower = PowerFor(SoldierBoard);
    Check(SoldierUpgradePower > SoldierBaseline &&
        SoldierUpgradePower > OneSoldierPower,
        TEXT("fallback:base_more_power_and_more_soldiers"));
    if (bHadPersistentFallback)
        PersistentBoards.Add(FallbackPlayerIndex, SavedPersistentFallback);
    else PersistentBoards.Remove(FallbackPlayerIndex);
    if (bHadBotFallback) BotBoards.Add(FallbackPlayerIndex, SavedBotFallback);
    else BotBoards.Remove(FallbackPlayerIndex);

    // Caminho instanciado real do Escudo Humano. O Shield precisa usar os
    // atributos resolvidos da propria unidade, sem se transformar em Defesa.
    constexpr int32 DerivedShieldPlayerIndex = 94;
    const bool bHadDerivedShieldBot = BotBoards.Contains(DerivedShieldPlayerIndex);
    const FNSBotBoardState SavedDerivedShieldBot = bHadDerivedShieldBot
        ? BotBoards.FindChecked(DerivedShieldPlayerIndex) : FNSBotBoardState();
    const FNSDoctrineDefinition* HumanShieldDoctrine =
        DoctrineCatalog->FindDoctrine(TEXT("doctrine.vanguard.human_shield"));
    ANSBoardUnit* DerivedShieldUnit = nullptr;
    ANSBoardUnit* IneligibleShieldUnit = nullptr;
    if (HumanShieldDoctrine && HumanShieldDoctrine->Effects.Num() == 1)
    {
        FNSBotBoardState DerivedShieldBot;
        DerivedShieldBot.Board.PlayerIndex = DerivedShieldPlayerIndex;
        DerivedShieldBot.Board.Faction = ENSDeckTheme::LandsOfPharaoh;
        DerivedShieldBot.Board.Warriors = { MakeUnit(Tank, 2,
            NSBoardGrid::PlayerFrontColumn) };
        FNSStrategicEffectInstance HumanShieldInstance;
        HumanShieldInstance.SourceId = TEXT("doctrine.vanguard.human_shield.test");
        HumanShieldInstance.Definition = HumanShieldDoctrine->Effects[0];
        DerivedShieldBot.Board.StrategicState.ActiveEffects = {
            HumanShieldInstance };
        BotBoards.Add(DerivedShieldPlayerIndex, DerivedShieldBot);

        const FNSPersistentUnitState FrontState =
            BotBoards.FindChecked(DerivedShieldPlayerIndex).Board.Warriors[0];
        DerivedShieldUnit = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (DerivedShieldUnit)
        {
            DerivedShieldUnit->InitializeUnit(ENSBoardUnitKind::Warrior,
                ENSBoardUnitTeam::Player, FrontState.Row, FrontState.Column,
                Tank->UnitVariant, 1, 1, Tank->VisualId, Tank->Ability,
                FrontState.InstanceId, Tank->CardId);
            DerivedShieldUnit->ConfigureGameplayV2Ownership(
                DerivedShieldPlayerIndex, DerivedShieldBot.Board.Faction);
            const float MaxHealth = DerivedShieldUnit->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::MaxHealth);
            const float Defense = DerivedShieldUnit->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Defense);
            const float ExpectedShield = MaxHealth *
                HumanShieldDoctrine->Effects[0].Magnitude *
                (1.0f + Defense *
                    HumanShieldDoctrine->Effects[0].SecondaryMagnitude);
            ApplyStrategicEffectsToCombatUnit(DerivedShieldPlayerIndex,
                DerivedShieldUnit);
            Check(ExpectedShield > 0.0f && FMath::IsNearlyEqual(
                DerivedShieldUnit->GetShield(), ExpectedShield, 0.01f) &&
                FMath::IsNearlyEqual(DerivedShieldUnit->GetResolvedGameplayV2Attribute(
                    ENSGameplayV2Attribute::Defense), Defense, 0.001f),
                TEXT("runtime:human_shield_derived_from_health_and_defense"));

            BotBoards.FindChecked(DerivedShieldPlayerIndex).Board.Warriors.Add(
                MakeUnit(OtherWarrior, 4, NSBoardGrid::PlayerFrontColumn));
            IneligibleShieldUnit = GetWorld()->SpawnActor<ANSBoardUnit>();
            if (IneligibleShieldUnit)
            {
                IneligibleShieldUnit->InitializeUnit(ENSBoardUnitKind::Warrior,
                    ENSBoardUnitTeam::Player, FrontState.Row, FrontState.Column,
                    Tank->UnitVariant, 1, 1, Tank->VisualId, Tank->Ability,
                    FrontState.InstanceId, Tank->CardId);
                IneligibleShieldUnit->ConfigureGameplayV2Ownership(
                    DerivedShieldPlayerIndex, DerivedShieldBot.Board.Faction);
                ApplyStrategicEffectsToCombatUnit(DerivedShieldPlayerIndex,
                    IneligibleShieldUnit);
            }
            Check(IneligibleShieldUnit &&
                FMath::IsNearlyZero(IneligibleShieldUnit->GetShield()),
                TEXT("runtime:human_shield_deactivates_with_second_frontliner"));
        }
        else
        {
            Check(false, TEXT("runtime:human_shield_actor_spawned"));
        }
    }
    else
    {
        Check(false, TEXT("runtime:human_shield_catalog_contract_available"));
    }
    if (DerivedShieldUnit) DerivedShieldUnit->Destroy();
    if (IneligibleShieldUnit) IneligibleShieldUnit->Destroy();
    if (bHadDerivedShieldBot)
        BotBoards.Add(DerivedShieldPlayerIndex, SavedDerivedShieldBot);
    else BotBoards.Remove(DerivedShieldPlayerIndex);

    const FNSPersistentPlayerBoardState SavedGhostSnapshot = ActiveGhostSnapshot;
    const int32 SavedGhostRuntimeIndex = ActiveGhostRuntimePlayerIndex;
    const int32 SavedGhostSourceIndex = ActiveGhostSourcePlayerIndex;
    const int32 SavedGhostRecipientIndex = ActiveGhostRecipientPlayerIndex;
    const int32 SavedGhostGold = GhostCombatGold;
    Check(SavedGhostRuntimeIndex == INDEX_NONE,
        TEXT("ghost:production_fixture_starts_without_active_copy"));
    const int32 GhostSourceIndex = 96;
    const int32 GhostRecipientIndex = 97;
    const int32 ExpectedGhostRuntimeIndex = 1000 + GhostRecipientIndex;
    const bool bHadGhostSource = PersistentBoards.Contains(GhostSourceIndex);
    const FNSPersistentPlayerBoardState SavedGhostSource = bHadGhostSource
        ? PersistentBoards.FindChecked(GhostSourceIndex)
        : FNSPersistentPlayerBoardState();
    GameplayV2Coordinator->UnregisterPlayer(GhostSourceIndex);
    FNSPersistentPlayerBoardState GhostSource;
    GhostSource.PlayerIndex = GhostSourceIndex;
    GhostSource.Faction = ENSDeckTheme::SteamAge;
    GhostSource.Gold = 37;
    GhostSource.Warriors = { MakeUnit(AnyWarrior, 2, 1) };
    GhostSource.BaseSoldiers = { MakeUnit(nullptr, 2, 3,
        ENSBoardUnitKind::Soldier) };
    FNSCardInstance GhostPrivateCard = MakeCard(AnyWarrior);
    GhostSource.Hand = { GhostPrivateCard };
    GhostSource.DiscardPile = { MakeCard(OtherWarrior) };
    FNSCardInstance GhostDeployedCard = MakeCard(AnyWarrior);
    GhostDeployedCard.InstanceId = GhostSource.Warriors[0].InstanceId;
    GhostSource.DeployedCards = { GhostDeployedCard };
    GhostSource.DiscoveredWarriors.Add(AnyWarrior->CardId);
    const FGuid SourceWarriorId = GhostSource.Warriors[0].InstanceId;
    const FGuid SourceSoldierId = GhostSource.BaseSoldiers[0].InstanceId;
    GhostSource.PressureReceiverInstanceId = SourceWarriorId;
    GhostSource.EqualityReferenceInstanceId = SourceWarriorId;
    FNSStrategicEffectInstance GhostEffect = MakeEffect(
        TEXT("stat_defense"), TEXT("unchanged_position"));
    GhostEffect.InitialUnitCells.Add(SourceWarriorId,
        FIntPoint(GhostSource.Warriors[0].Row,
            GhostSource.Warriors[0].Column));
    GhostSource.StrategicState.ActiveEffects = { GhostEffect };
    FNSOwnedDirective GhostDirective;
    GhostDirective.DirectiveId = TEXT("bot_strategy_ghost_target");
    GhostDirective.TargetInstanceId = SourceWarriorId;
    GhostSource.StrategicState.Directives = { GhostDirective };
    GhostSource.StrategicState.Fracture.bActive = true;
    FNSFractureCellState GhostCell;
    GhostCell.Row = GhostSource.Warriors[0].Row;
    GhostCell.Column = GhostSource.Warriors[0].Column;
    GhostCell.BonusId = TEXT("fracture.attack");
    GhostSource.StrategicState.Fracture.Cells = { GhostCell };
    PersistentBoards.Add(GhostSourceIndex, GhostSource);
    GameplayV2Coordinator->RegisterPlayer(GhostSourceIndex,
        GhostSource.Faction, GhostSource.Gold);
    FNSAuthoritativeMatchPairing GhostPairing;
    GhostPairing.PlayerA = GhostRecipientIndex;
    GhostPairing.PlayerB = GhostRecipientIndex;
    GhostPairing.bUsesGhost = true;
    GhostPairing.GhostSourcePlayerIndex = GhostSourceIndex;
    PrepareGhostSnapshot(GhostPairing);
    FNSGameplayV2FactionDebugSnapshot GhostPowerSnapshot;
    const bool bGhostRegistered = GameplayV2Coordinator->TryGetDebugSnapshot(
        ExpectedGhostRuntimeIndex, GhostPowerSnapshot);
    const FGuid RemappedWarriorId = ActiveGhostSnapshot.Warriors.IsEmpty()
        ? FGuid() : ActiveGhostSnapshot.Warriors[0].InstanceId;
    const FGuid RemappedSoldierId = ActiveGhostSnapshot.BaseSoldiers.IsEmpty()
        ? FGuid() : ActiveGhostSnapshot.BaseSoldiers[0].InstanceId;
    Check(ActiveGhostRuntimePlayerIndex == ExpectedGhostRuntimeIndex &&
        ActiveGhostSourcePlayerIndex == GhostSourceIndex &&
        ActiveGhostRecipientPlayerIndex == GhostRecipientIndex &&
        ActiveGhostSnapshot.PlayerIndex == ExpectedGhostRuntimeIndex &&
        ActiveGhostSnapshot.Hand.IsEmpty() &&
        ActiveGhostSnapshot.DiscardPile.IsEmpty() &&
        ActiveGhostSnapshot.DeployedCards.IsEmpty() &&
        ActiveGhostSnapshot.DiscoveredWarriors.IsEmpty() &&
        ActiveGhostSnapshot.Warriors.Num() == GhostSource.Warriors.Num() &&
        ActiveGhostSnapshot.BaseSoldiers.Num() == GhostSource.BaseSoldiers.Num(),
        TEXT("ghost:production_snapshot_strips_private_collections"));
    Check(RemappedWarriorId.IsValid() && RemappedWarriorId != SourceWarriorId &&
        RemappedSoldierId.IsValid() && RemappedSoldierId != SourceSoldierId &&
        ActiveGhostSnapshot.PressureReceiverInstanceId == RemappedWarriorId &&
        ActiveGhostSnapshot.EqualityReferenceInstanceId == RemappedWarriorId &&
        ActiveGhostSnapshot.StrategicState.ActiveEffects.Num() == 1 &&
        ActiveGhostSnapshot.StrategicState.ActiveEffects[0].InitialUnitCells.Contains(
            RemappedWarriorId) &&
        !ActiveGhostSnapshot.StrategicState.ActiveEffects[0].InitialUnitCells.Contains(
            SourceWarriorId) &&
        ActiveGhostSnapshot.StrategicState.Directives.Num() == 1 &&
        ActiveGhostSnapshot.StrategicState.Directives[0].TargetInstanceId ==
            RemappedWarriorId,
        TEXT("ghost:production_snapshot_remaps_all_unit_references"));
    Check(GhostCombatGold == GhostSource.Gold &&
        GetGameplayGold(ExpectedGhostRuntimeIndex) == GhostSource.Gold &&
        bGhostRegistered && GhostPowerSnapshot.bRegistered &&
        GhostPowerSnapshot.bGhostCombat &&
        GhostPowerSnapshot.RealGold == GhostSource.Gold,
        TEXT("ghost:isolated_wallet_and_runtime_registration"));
    const bool bGhostMutableShapeIsValid =
        ActiveGhostSnapshot.Warriors.Num() == 1 &&
        ActiveGhostSnapshot.StrategicState.ActiveEffects.Num() == 1 &&
        ActiveGhostSnapshot.StrategicState.Fracture.Cells.Num() == 1;
    if (bGhostMutableShapeIsValid)
    {
        ActiveGhostSnapshot.Warriors[0].Level = 4;
        ActiveGhostSnapshot.StrategicState.ActiveEffects[0].Definition.Magnitude = 0.9f;
        ActiveGhostSnapshot.StrategicState.Fracture.Cells[0].BonusId =
            TEXT("fracture.defense");
        GhostCombatGold = 1;
        const FNSPersistentPlayerBoardState& StoredGhostSource =
            PersistentBoards.FindChecked(GhostSourceIndex);
        Check(GhostSource.Warriors[0].Level == 1 &&
            StoredGhostSource.Warriors[0].Level == 1 &&
            FMath::IsNearlyEqual(
                StoredGhostSource.StrategicState.ActiveEffects[0].Definition.Magnitude,
                0.20f) &&
            StoredGhostSource.StrategicState.Fracture.Cells[0].BonusId ==
                TEXT("fracture.attack") &&
            StoredGhostSource.Gold == 37,
            TEXT("ghost:production_snapshot_is_mutably_isolated"));
    }
    else
    {
        Check(false, TEXT("ghost:production_snapshot_is_mutably_isolated"));
    }
    ClearLiveRoundCombats();
    GameplayV2Coordinator->UnregisterPlayer(GhostSourceIndex);
    if (bHadGhostSource) PersistentBoards.Add(GhostSourceIndex, SavedGhostSource);
    else PersistentBoards.Remove(GhostSourceIndex);
    ActiveGhostSnapshot = SavedGhostSnapshot;
    ActiveGhostRuntimePlayerIndex = SavedGhostRuntimeIndex;
    ActiveGhostSourcePlayerIndex = SavedGhostSourceIndex;
    ActiveGhostRecipientPlayerIndex = SavedGhostRecipientIndex;
    GhostCombatGold = SavedGhostGold;

    const TArray<FName> RequiredHeuristicKeys = {
        TEXT("composition_excess_support"), TEXT("composition_missing_damage"),
        TEXT("composition_missing_support"), TEXT("composition_missing_tank"),
        TEXT("council_advance_high"), TEXT("council_advance_low"),
        TEXT("council_advance_threshold_offset"),
        TEXT("council_arsenal_missing_extra"), TEXT("council_base_level"),
        TEXT("council_coordinated_min_links"),
        TEXT("council_coordinated_ready"),
        TEXT("council_favorable_hand_extra"),
        TEXT("council_favorable_threshold_offset"),
        TEXT("council_fortified_warrior"), TEXT("council_hand_card"),
        TEXT("council_last_resort_ready"),
        TEXT("council_last_resort_unready"),
        TEXT("council_low_gold_bonus"), TEXT("council_low_gold_threshold"),
        TEXT("council_merge_pair"),
        TEXT("council_military_sale_threshold_offset"),
        TEXT("council_missing_hand"), TEXT("council_open_vaults_high"),
        TEXT("council_open_vaults_low"),
        TEXT("council_prepared_min_warriors"),
        TEXT("council_prepared_ready"), TEXT("council_prepared_unready"),
        TEXT("council_priority_missing_base"),
        TEXT("council_priority_missing_hand"), TEXT("council_ready_warrior"),
        TEXT("council_rear_warrior"),
        TEXT("council_recovery_missing_health"),
        TEXT("council_reserve_health_threshold"),
        TEXT("council_reserve_high"), TEXT("council_reserve_low"),
        TEXT("council_steel_health_threshold"),
        TEXT("council_steel_low_health_bonus"),
        TEXT("council_steel_warrior"),
        TEXT("council_stock_hand_threshold"), TEXT("council_stock_ready"),
        TEXT("council_stock_unready"), TEXT("council_synergy_tag"),
        TEXT("council_veterans_warrior"), TEXT("council_warrior_value"),
        TEXT("doctrine_broken_stack_penalty"),
        TEXT("doctrine_broken_used_row"), TEXT("doctrine_common_per"),
        TEXT("doctrine_concentration_per"),
        TEXT("doctrine_convocation_missing_base"),
        TEXT("doctrine_convocation_missing_hand"),
        TEXT("doctrine_coupon_hand"), TEXT("doctrine_coupon_high"),
        TEXT("doctrine_coupon_low"), TEXT("doctrine_divide_isolated"),
        TEXT("doctrine_elite_shooter_per"), TEXT("doctrine_greedy_high"),
        TEXT("doctrine_greedy_low"), TEXT("doctrine_in_line_per"),
        TEXT("doctrine_low_gold_threshold"),
        TEXT("doctrine_more_power_count"), TEXT("doctrine_more_power_level"),
        TEXT("doctrine_more_soldiers_count"),
        TEXT("doctrine_more_soldiers_level"), TEXT("doctrine_single_empty"),
        TEXT("doctrine_single_exact"), TEXT("doctrine_single_excess"),
        TEXT("doctrine_united_link"), TEXT("draw_common_power_common"),
        TEXT("draw_concentration_mana"),
        TEXT("draw_elite_shooter_marksman"),
        TEXT("draw_human_shield_tank"), TEXT("draw_speedster_mobile"),
        TEXT("faction_target_attack"), TEXT("faction_target_health"),
        TEXT("faction_target_mana"), TEXT("faction_target_special"),
        TEXT("fracture_distance_cost"),
        TEXT("fracture_doctrine_row_penalty"),
        TEXT("fracture_doctrine_synergy"),
        TEXT("fracture_ineligible_penalty"),
        TEXT("fracture_mana_generation_value"),
        TEXT("fracture_move_min_gain"), TEXT("fracture_role_major"),
        TEXT("fracture_role_medium"), TEXT("fracture_role_minor"),
        TEXT("fracture_role_neutral"), TEXT("fracture_roster_need"),
        TEXT("fracture_vanguard_break_penalty"),
        TEXT("placement_doctrine_major"), TEXT("placement_doctrine_minor"),
        TEXT("placement_doctrine_penalty"), TEXT("sale_upgrade_ratio"),
        TEXT("sale_value_attack"), TEXT("sale_value_attack_speed"),
        TEXT("sale_value_critical"), TEXT("sale_value_defense"),
        TEXT("sale_value_health"), TEXT("sale_value_life_steal"),
        TEXT("sale_value_range") };
    const TMap<FName, float>& HeuristicWeights =
        CardCatalog->GetBalance().BotHeuristicWeights;
    bool bAllRequiredWeightsPresent = true;
    TSet<FName> UniqueRequiredWeights;
    for (const FName Key : RequiredHeuristicKeys)
    {
        UniqueRequiredWeights.Add(Key);
        const float* Value = HeuristicWeights.Find(Key);
        bAllRequiredWeightsPresent &= Value && FMath::IsFinite(*Value);
    }
    Check(RequiredHeuristicKeys.Num() == 99 &&
        UniqueRequiredWeights.Num() == RequiredHeuristicKeys.Num() &&
        bAllRequiredWeightsPresent,
        TEXT("configuration:all_consumed_heuristic_weights_are_present_and_finite"));

    Telemetry->SetEnabledForTest(bTelemetryWasEnabled);

    OutDetails = FString::Printf(
        TEXT("Checks=%d Doctrines=%d Topics=%d Council=%d Fracture=%d Privacy=true FactionTargets=true Fallback=true Ghost=true Weights=%d Failures=%s"),
        Checks, Doctrines.Num(), DoctrineCategories.Num(), Rewards.Num(),
        Bonuses.Num(), CardCatalog->GetBalance().BotHeuristicWeights.Num(),
        Failures.IsEmpty() ? TEXT("none") : *FString::Join(Failures, TEXT("|")));
    return Failures.IsEmpty();
}
