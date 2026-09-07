#include "Board/NSBoardGameMode.h"

#include "Board/NSBoardStateComponent.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Core/NSMatchGameState.h"
#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"
#include "GameplayV2/NSManaComponent.h"
#include "Match/NSMatchRandomComponent.h"
#include "Units/NSBoardUnit.h"
#include "Visual/NSVisualEffectSubsystem.h"
#include "Engine/World.h"

void ANSBoardGameMode::SpawnBoardInCombat(const FNSPersistentPlayerBoardState& Board,
    const ENSBoardUnitTeam Team, UNSCombatCoordinatorComponent* Coordinator,
    const bool bRegisterBoard, const bool bRegisterPowers, const bool bVisible)
{
    if (!GetWorld() || !Coordinator) return;
    const auto Spawn = [&](const FNSPersistentUnitState& State)
    {
        ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (!Unit) return;
        const int32 Column = Team == ENSBoardUnitTeam::Enemy
            ? NSFormationTransform::ToAttackerColumn(State.Column) : State.Column;
        Unit->InitializeUnit(State.Kind, Team, State.Row, Column, State.Variant,
            State.Level, 1, State.VisualId, State.Ability, State.InstanceId, State.CardId,
            NAME_None, false);
        Unit->ConfigureGameplayV2Ownership(Board.PlayerIndex, Board.Faction);
        Unit->ConfigureFormation(State.FormationIndex, State.FormationCount);
        Unit->SetBaseStatMultiplier(State.BaseStatMultiplier);
        Unit->RestorePermanentBuffs(State.PermanentBuffs);
        if (State.Shield > 0.0f) Unit->ApplyShield(State.Shield);
        if (State.BuffRemaining > 0.0f)
            Unit->ApplyTemporaryBuff(State.BuffMoveMultiplier,
                State.BuffAttackIntervalMultiplier, State.BuffRemaining);
        if (State.PendingCombatAttackMultiplier > 1.0f)
            Unit->QueueNextCombatAttackMultiplier(State.PendingCombatAttackMultiplier);
        if (UNSManaComponent* Mana = Unit->GetManaComponent()) Mana->RestoreMana(State.GameplayV2Mana);
        const ANSMatchGameState* MatchState = GetNSMatchGameState();
        Unit->SetCombatRandomSeedForTest(UNSMatchRandomComponent::DeriveSeed(
            MatchState ? MatchState->GetMatchSeed() : 1, TEXT("round_combat_unit"),
            MatchState ? MatchState->GetRoundNumber() : 1,
            static_cast<int32>(GetTypeHash(State.InstanceId))));
        if (bRegisterBoard && (!BoardState || !BoardState->RegisterUnit(Unit,
            State.Kind == ENSBoardUnitKind::Soldier)))
        {
            Unit->Destroy();
            return;
        }
        Coordinator->RegisterUnit(Unit);
        if (bRegisterPowers && GameplayV2Coordinator)
            GameplayV2Coordinator->RegisterUnit(Unit, Board.PlayerIndex, Board.Faction);
        Unit->SetActorHiddenInGame(!bVisible);
        Unit->SetActorEnableCollision(bVisible);
    };
    for (const FNSPersistentUnitState& State : Board.BaseSoldiers) Spawn(State);
    for (const FNSPersistentUnitState& State : Board.Warriors) Spawn(State);
}

void ANSBoardGameMode::PrepareGhostSnapshot(const FNSAuthoritativeMatchPairing& Pairing)
{
    const FNSPersistentPlayerBoardState* Source = PersistentBoards.Find(Pairing.GhostSourcePlayerIndex);
    if (!Pairing.bUsesGhost || !Source || !GameplayV2Coordinator) return;
    ActiveGhostSourcePlayerIndex = Pairing.GhostSourcePlayerIndex;
    ActiveGhostRecipientPlayerIndex = Pairing.PlayerA;
    ActiveGhostRuntimePlayerIndex = 1000 + Pairing.PlayerA;
    ActiveGhostSnapshot = *Source;
    ActiveGhostSnapshot.PlayerIndex = ActiveGhostRuntimePlayerIndex;
    // Only combat state crosses this boundary. Wallet value is needed by
    // Fortune/Gold specials, but is a private isolated wallet, never the source.
    GhostCombatGold = Source->Gold;
    ActiveGhostSnapshot.Hand.Reset();
    ActiveGhostSnapshot.DiscardPile.Reset();
    ActiveGhostSnapshot.DeployedCards.Reset();
    ActiveGhostSnapshot.DiscoveredWarriors.Reset();
    TMap<FGuid, FGuid> Remap;
    const auto RemapUnit = [&](FNSPersistentUnitState& Unit)
    {
        const FGuid Old = Unit.InstanceId;
        Unit.InstanceId = FGuid(0x47484F53, ActiveGhostRuntimePlayerIndex,
            GetTypeHash(Old), Remap.Num() + 1);
        Remap.Add(Old, Unit.InstanceId);
    };
    for (FNSPersistentUnitState& Unit : ActiveGhostSnapshot.Warriors) RemapUnit(Unit);
    for (FNSPersistentUnitState& Unit : ActiveGhostSnapshot.BaseSoldiers) RemapUnit(Unit);
    const auto RemapId = [&Remap](FGuid& Id)
    { const FGuid* New = Remap.Find(Id); Id = New ? *New : FGuid(); };
    RemapId(ActiveGhostSnapshot.PressureReceiverInstanceId);
    RemapId(ActiveGhostSnapshot.EqualityReferenceInstanceId);
    for (FNSStrategicEffectInstance& Effect :
        ActiveGhostSnapshot.StrategicState.ActiveEffects)
    {
        TMap<FGuid, FIntPoint> RemappedCells;
        for (const TPair<FGuid, FIntPoint>& InitialCell : Effect.InitialUnitCells)
        {
            if (const FGuid* NewId = Remap.Find(InitialCell.Key))
                RemappedCells.Add(*NewId, InitialCell.Value);
        }
        Effect.InitialUnitCells = MoveTemp(RemappedCells);
    }
    for (FNSOwnedDirective& Directive : ActiveGhostSnapshot.StrategicState.Directives)
        RemapId(Directive.TargetInstanceId);
    if (!GameplayV2Coordinator->RegisterGhostPlayer(ActiveGhostSourcePlayerIndex,
        ActiveGhostRuntimePlayerIndex, Remap))
    {
        UE_LOG(LogTemp, Error, TEXT("GHOST_REGISTRATION_FAILED: Source=%d Runtime=%d"),
            ActiveGhostSourcePlayerIndex, ActiveGhostRuntimePlayerIndex);
    }
}

void ANSBoardGameMode::CreateLiveRoundCombats()
{
    if (GameplayV2Coordinator) GameplayV2Coordinator->SetExternallyManagedCombatLifecycle(true);
    RegisterGameplayV2Players();
    SynchronizeGameplayV2Units();
    SetPresentedCombat(CombatCoordinator);
    int32 PoolIndex = 0;
    for (const FNSAuthoritativeMatchPairing& Pairing : CurrentPairingRound.Pairings)
    {
        if (Pairing.bUsesGhost) PrepareGhostSnapshot(Pairing);
        const bool bLocal = Pairing.ContainsRealParticipant(0);
        UNSCombatCoordinatorComponent* Coordinator = bLocal ? CombatCoordinator.Get()
            : RoundCombatPool.IsValidIndex(PoolIndex) ? RoundCombatPool[PoolIndex++].Get() : nullptr;
        if (!Coordinator) continue;
        FNSLiveRoundCombat& Combat = LiveRoundCombats.Emplace_GetRef();
        Combat.Pairing = Pairing;
        Combat.Coordinator = Coordinator;
        if (GameplayV2Coordinator && !bLocal)
            GameplayV2Coordinator->BindAdditionalCombatCoordinator(Coordinator);
        if (!bLocal)
            if (const FNSPersistentPlayerBoardState* A = PersistentBoards.Find(Pairing.PlayerA))
                SpawnBoardInCombat(*A, ENSBoardUnitTeam::Player, Coordinator, false, true, false);
        const FNSPersistentPlayerBoardState* B = Pairing.bUsesGhost
            ? &ActiveGhostSnapshot : PersistentBoards.Find(Pairing.PlayerB);
        if (B) SpawnBoardInCombat(*B, ENSBoardUnitTeam::Enemy, Coordinator, bLocal, true, bLocal);
        TArray<ANSBoardUnit*> Units;
        Coordinator->GetUnits(Units);
        for (ANSBoardUnit* Unit : Units)
            if (Unit) ApplyStrategicEffectsToCombatUnit(Unit->GetOwnerPlayerIndex(), Unit);
    }
    // Os alvos de Pressão/Igualdade dos bots são escolhidos enquanto a
    // Preparação ainda está ativa e somente depois que seus próprios Actors
    // reais foram registrados. Ghost herda uma cópia remapeada e isolada.
    ResolveBotFactionPowerSelections();
    if (GameplayV2Coordinator) GameplayV2Coordinator->BeginCombat(GetNSMatchGameState()->GetRoundNumber());
    for (const FNSLiveRoundCombat& Combat : LiveRoundCombats) Combat.Coordinator->StartCombat();
    SetPresentedCombat(CombatCoordinator);
    UE_LOG(LogTemp, Display, TEXT("LIVE_ROUND_COMBATS_READY: Count=%d Ghost=%s"),
        LiveRoundCombats.Num(), ActiveGhostRuntimePlayerIndex != INDEX_NONE ? TEXT("true") : TEXT("false"));
}

void ANSBoardGameMode::ClearLiveRoundCombats()
{
    if (GameplayV2Coordinator) GameplayV2Coordinator->ClearAdditionalCombatCoordinators();
    if (GameplayV2Coordinator) GameplayV2Coordinator->SetExternallyManagedCombatLifecycle(false);
    for (UNSCombatCoordinatorComponent* Coordinator : RoundCombatPool)
    {
        if (!Coordinator) continue;
        TArray<ANSBoardUnit*> Units;
        Coordinator->GetUnits(Units);
        for (ANSBoardUnit* Unit : Units)
        {
            if (!IsValid(Unit)) continue;
            Unit->EndAutoCombat();
            if (GameplayV2Coordinator) GameplayV2Coordinator->UnregisterUnit(Unit->GetSourceCardInstanceId());
            Unit->Destroy();
        }
        Coordinator->ResetUnits();
    }
    if (GameplayV2Coordinator && ActiveGhostRuntimePlayerIndex != INDEX_NONE)
        GameplayV2Coordinator->UnregisterPlayer(ActiveGhostRuntimePlayerIndex);
    ActiveGhostRuntimePlayerIndex = INDEX_NONE;
    ActiveGhostSourcePlayerIndex = INDEX_NONE;
    ActiveGhostRecipientPlayerIndex = INDEX_NONE;
    GhostCombatGold = 0;
    ActiveGhostSnapshot = FNSPersistentPlayerBoardState();
    LiveRoundCombats.Reset();
}

void ANSBoardGameMode::FinishLiveCombat(FNSLiveRoundCombat& Combat)
{
    if (Combat.bFinished || !Combat.Coordinator) return;
    FNSMatchResolutionInput& Input = Combat.FinishedInput;
    Input.PlayerA = Combat.Pairing.PlayerA;
    Input.PlayerB = Combat.Pairing.bUsesGhost ? 1000 + Combat.Pairing.PlayerA : Combat.Pairing.PlayerB;
    Input.SurvivorsA = Combat.Coordinator->CountAliveCombatants(ENSBoardUnitTeam::Player);
    Input.SurvivorsB = Combat.Coordinator->CountAliveCombatants(ENSBoardUnitTeam::Enemy);
    Input.RemainingTotalHealthA = Combat.Coordinator->SumAliveCombatHealth(ENSBoardUnitTeam::Player);
    Input.RemainingTotalHealthB = Combat.Coordinator->SumAliveCombatHealth(ENSBoardUnitTeam::Enemy);
    Combat.bFinished = true;
    // Freeze this fight only. Its result can no longer change while another
    // pairing continues, and its lifecycle cannot stop the other participants.
    Combat.Coordinator->FreezeCombat();
    if (GameplayV2Coordinator)
    {
        GameplayV2Coordinator->EndPlayerCombat(Input.PlayerA);
        GameplayV2Coordinator->EndPlayerCombat(Input.PlayerB);
    }
}

void ANSBoardGameMode::DestroyScoutingPresentation()
{
    if (!ScoutingCombatCoordinator) return;
    TArray<ANSBoardUnit*> Units;
    ScoutingCombatCoordinator->GetUnits(Units);
    for (ANSBoardUnit* Unit : Units) if (IsValid(Unit)) Unit->Destroy();
    ScoutingCombatCoordinator->ResetUnits();
}

void ANSBoardGameMode::SetPresentedCombat(UNSCombatCoordinatorComponent* Presented)
{
    const auto SetVisibility = [Presented](UNSCombatCoordinatorComponent* Coordinator)
    {
        if (!Coordinator) return;
        Coordinator->SetPresentationVisible(Coordinator == Presented);
    };
    SetVisibility(CombatCoordinator);
    SetVisibility(ScoutingCombatCoordinator);
    for (UNSCombatCoordinatorComponent* Coordinator : RoundCombatPool) SetVisibility(Coordinator);
    if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
        Effects->ClearAllEffects();
}

UNSCombatCoordinatorComponent* ANSBoardGameMode::GetPresentedCombatCoordinator() const
{
    if (!bScoutingActive) return CombatCoordinator;
    if (const ANSMatchGameState* State = GetNSMatchGameState(); State &&
        State->GetMatchPhase() == ENSMatchPhase::Combat)
    {
        const FNSLiveRoundCombat* Combat = LiveRoundCombats.FindByPredicate(
            [this](const FNSLiveRoundCombat& Entry)
            { return Entry.Pairing.ContainsRealParticipant(ScoutedPlayerIndex); });
        return Combat ? Combat->Coordinator : nullptr;
    }
    return ScoutingCombatCoordinator;
}
