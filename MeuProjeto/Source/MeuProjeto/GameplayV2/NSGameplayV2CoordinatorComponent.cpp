#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"

#include "Combat/NSCombatCoordinatorComponent.h"
#include "GameplayV2/NSGameplayV2Tuning.h"
#include "GameplayV2/NSManaComponent.h"
#include "GameFramework/Actor.h"
#include "Units/NSBoardUnit.h"

namespace
{
const FName PressureSource(TEXT("GameplayV2.Faction.Pressure"));
const FName EternitySource(TEXT("GameplayV2.Faction.Eternity"));
const FName EqualitySource(TEXT("GameplayV2.Faction.Equality"));
const FName FortuneSource(TEXT("GameplayV2.Faction.Fortune"));

const FNSGameplayV2FactionTuning& GetPrototypeFactionTuning()
{
    static const FNSGameplayV2FactionTuning Value =
        NSGameplayV2Tuning::MakePrototypeFactionTuning();
    return Value;
}

FString AttributeName(const ENSGameplayV2Attribute Attribute)
{
    switch (Attribute)
    {
    case ENSGameplayV2Attribute::MaxHealth: return TEXT("Vida Maxima");
    case ENSGameplayV2Attribute::Attack: return TEXT("Ataque");
    case ENSGameplayV2Attribute::Defense: return TEXT("Defesa");
    case ENSGameplayV2Attribute::AttackSpeed: return TEXT("Velocidade de Ataque");
    case ENSGameplayV2Attribute::MoveSpeed: return TEXT("Movimento");
    case ENSGameplayV2Attribute::AttackRange: return TEXT("Alcance");
    case ENSGameplayV2Attribute::CriticalChance: return TEXT("Chance Critica");
    case ENSGameplayV2Attribute::CriticalDamage: return TEXT("Dano Critico");
    case ENSGameplayV2Attribute::LifeSteal: return TEXT("Roubo de Vida");
    default: return TEXT("Atributo");
    }
}
}

UNSGameplayV2CoordinatorComponent::UNSGameplayV2CoordinatorComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    BuildPowerDefinitions();
}

void UNSGameplayV2CoordinatorComponent::TickComponent(const float DeltaTime,
    const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    const AActor* OwnerActor = GetOwner();
    if (!OwnerActor || !OwnerActor->HasAuthority()) return;
    AdvanceTemporaryFortuneBonusesForTest(DeltaTime);
}

void UNSGameplayV2CoordinatorComponent::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    BindCombatCoordinator(nullptr);
    ResetMatch();
    Super::EndPlay(EndPlayReason);
}

void UNSGameplayV2CoordinatorComponent::BindCombatCoordinator(
    UNSCombatCoordinatorComponent* InCoordinator)
{
    if (CombatCoordinator.IsValid() && CombatEventHandle.IsValid())
        CombatCoordinator->OnCombatEvent().Remove(CombatEventHandle);
    CombatEventHandle.Reset();
    CombatCoordinator = InCoordinator;
    if (InCoordinator)
        CombatEventHandle = InCoordinator->OnCombatEvent().AddUObject(this,
            &UNSGameplayV2CoordinatorComponent::HandleCombatEvent);
}

void UNSGameplayV2CoordinatorComponent::BindAdditionalCombatCoordinator(
    UNSCombatCoordinatorComponent* InCoordinator)
{
    if (!InCoordinator || InCoordinator == CombatCoordinator.Get() ||
        AdditionalCoordinators.Contains(InCoordinator)) return;
    AdditionalCoordinators.Add(InCoordinator);
    AdditionalEventHandles.Add(InCoordinator->OnCombatEvent().AddWeakLambda(this,
        [this](const FNSCombatRuntimeEvent& Event)
        {
            // Match lifecycle belongs to the primary stream. A parallel fight
            // ending must never reset powers in a different, ongoing fight.
            if (Event.Type != ENSCombatEventType::CombatStarted &&
                Event.Type != ENSCombatEventType::CombatEnded) HandleCombatEvent(Event);
        }));
}

void UNSGameplayV2CoordinatorComponent::ClearAdditionalCombatCoordinators()
{
    for (int32 Index = 0; Index < AdditionalCoordinators.Num(); ++Index)
        if (AdditionalCoordinators[Index].IsValid() && AdditionalEventHandles.IsValidIndex(Index))
            AdditionalCoordinators[Index]->OnCombatEvent().Remove(AdditionalEventHandles[Index]);
    AdditionalCoordinators.Reset();
    AdditionalEventHandles.Reset();
}

void UNSGameplayV2CoordinatorComponent::BuildPowerDefinitions()
{
    PowerDefinitionsByFaction.Reset();
    PowerDefinitionsByKind.Reset();

    FPowerDefinition Pressure;
    Pressure.Power = ENSGameplayV2FactionPower::Pressure;
    Pressure.CombatEventHandler =
        &UNSGameplayV2CoordinatorComponent::HandlePressureCombatEvent;
    Pressure.PreparationHandler = &UNSGameplayV2CoordinatorComponent::PreparePressure;
    Pressure.CombatBeginHandler = &UNSGameplayV2CoordinatorComponent::BeginPressureCombat;
    Pressure.CombatEndHandler = &UNSGameplayV2CoordinatorComponent::EndPressureCombat;
    Pressure.SelectionHandler = &UNSGameplayV2CoordinatorComponent::SelectPressureReceiver;
    PowerDefinitionsByFaction.Add(ENSDeckTheme::SteamAge, Pressure);
    PowerDefinitionsByKind.Add(Pressure.Power, Pressure);

    FPowerDefinition Eternity;
    Eternity.Power = ENSGameplayV2FactionPower::Eternity;
    Eternity.CombatEventHandler =
        &UNSGameplayV2CoordinatorComponent::HandleEternityCombatEvent;
    Eternity.PreparationHandler = &UNSGameplayV2CoordinatorComponent::PrepareEternity;
    Eternity.CombatBeginHandler = &UNSGameplayV2CoordinatorComponent::BeginEternityCombat;
    Eternity.CombatEndHandler = &UNSGameplayV2CoordinatorComponent::EndEternityCombat;
    Eternity.UnitChangedHandler = &UNSGameplayV2CoordinatorComponent::RefreshEternity;
    PowerDefinitionsByFaction.Add(ENSDeckTheme::LandsOfPharaoh, Eternity);
    PowerDefinitionsByKind.Add(Eternity.Power, Eternity);

    FPowerDefinition Equality;
    Equality.Power = ENSGameplayV2FactionPower::Equality;
    Equality.PreparationHandler = &UNSGameplayV2CoordinatorComponent::PrepareEquality;
    Equality.CombatBeginHandler = &UNSGameplayV2CoordinatorComponent::BeginEqualityCombat;
    Equality.CombatEndHandler = &UNSGameplayV2CoordinatorComponent::EndEqualityCombat;
    Equality.SelectionHandler = &UNSGameplayV2CoordinatorComponent::SelectEqualityReference;
    Equality.UnitChangedHandler = &UNSGameplayV2CoordinatorComponent::RefreshEquality;
    PowerDefinitionsByFaction.Add(ENSDeckTheme::RoundTable, Equality);
    PowerDefinitionsByKind.Add(Equality.Power, Equality);

    FPowerDefinition Fortune;
    Fortune.Power = ENSGameplayV2FactionPower::Fortune;
    Fortune.PreparationHandler = &UNSGameplayV2CoordinatorComponent::PrepareFortune;
    Fortune.CombatBeginHandler = &UNSGameplayV2CoordinatorComponent::BeginFortuneCombat;
    Fortune.CombatEndHandler = &UNSGameplayV2CoordinatorComponent::EndFortuneCombat;
    Fortune.GoldChangedHandler = &UNSGameplayV2CoordinatorComponent::RefreshFortune;
    Fortune.UnitChangedHandler = &UNSGameplayV2CoordinatorComponent::RefreshFortune;
    PowerDefinitionsByFaction.Add(ENSDeckTheme::PowerfulFamily, Fortune);
    PowerDefinitionsByKind.Add(Fortune.Power, Fortune);
}

const UNSGameplayV2CoordinatorComponent::FPowerDefinition*
UNSGameplayV2CoordinatorComponent::FindDefinition(const ENSDeckTheme Faction) const
{
    return PowerDefinitionsByFaction.Find(Faction);
}

const UNSGameplayV2CoordinatorComponent::FPowerDefinition*
UNSGameplayV2CoordinatorComponent::FindDefinition(
    const ENSGameplayV2FactionPower Power) const
{
    return PowerDefinitionsByKind.Find(Power);
}

void UNSGameplayV2CoordinatorComponent::RegisterPlayer(const int32 PlayerIndex,
    const ENSDeckTheme Faction, const int32 Gold)
{
    if (PlayerIndex == INDEX_NONE || Faction == ENSDeckTheme::None) return;
    FPlayerRuntimeState& State = PlayerStates.FindOrAdd(PlayerIndex);
    const bool bFactionChanged = State.Faction != ENSDeckTheme::None &&
        State.Faction != Faction;
    if (bFactionChanged)
    {
        ClearModifierForPlayer(State, EternitySource);
        ClearModifierForPlayer(State, EqualitySource);
        ClearModifierForPlayer(State, FortuneSource);
        State.SelectedPressureReceiver.Invalidate();
        State.SelectedEqualityReference.Invalidate();
        State.Pressure = 0.0f;
        State.EternitySouls = 0;
        ClearTemporaryFortuneBonuses(State);
    }
    State.PlayerIndex = PlayerIndex;
    State.Faction = Faction;
    State.Gold = FMath::Max(0, Gold);
    State.TemporaryFortuneGoldBonus =
        CalculateTemporaryFortuneGoldBonus(State);
    State.EffectiveGoldForFortune = CalculateEffectiveGoldForFortune(State);
    State.RoundNumber = CurrentRoundNumber;
    State.bPreparationActive = bPreparationActive;
    State.bCombatActive = bCombatActive;
    const FPowerDefinition* Definition = FindDefinition(Faction);
    State.Power = Definition ? Definition->Power : ENSGameplayV2FactionPower::None;
    if (Definition && Definition->GoldChangedHandler)
        (this->*(Definition->GoldChangedHandler))(State);
}

bool UNSGameplayV2CoordinatorComponent::RegisterGhostPlayer(
    const int32 SourcePlayerIndex, const int32 GhostRuntimePlayerIndex,
    const TMap<FGuid, FGuid>& UnitIdRemap)
{
    const FPlayerRuntimeState* Source = PlayerStates.Find(SourcePlayerIndex);
    if (!Source || Source->bGhostCombat || GhostRuntimePlayerIndex < 1000 ||
        SourcePlayerIndex == GhostRuntimePlayerIndex ||
        PlayerStates.Contains(GhostRuntimePlayerIndex)) return false;

    // Copy before adding to the TMap: adding may invalidate Source. No pointer,
    // mutable container, delegate or actor ownership is shared with the original.
    FPlayerRuntimeState Copy = *Source;
    Copy.PlayerIndex = GhostRuntimePlayerIndex;
    Copy.bGhostCombat = true;
    Copy.Revision = 0;
    Copy.ProcessedDeathsThisCombat.Reset();
    const auto RemapSelection = [&UnitIdRemap](const FGuid& Original)
    {
        const FGuid* Remapped = UnitIdRemap.Find(Original);
        return Remapped ? *Remapped : FGuid();
    };
    Copy.SelectedPressureReceiver = RemapSelection(Copy.SelectedPressureReceiver);
    Copy.ActivePressureReceiver = RemapSelection(Copy.ActivePressureReceiver);
    Copy.EternityRecipient = RemapSelection(Copy.EternityRecipient);
    Copy.SelectedEqualityReference = RemapSelection(Copy.SelectedEqualityReference);
    Copy.ActiveEqualityReference = RemapSelection(Copy.ActiveEqualityReference);
    PlayerStates.Add(GhostRuntimePlayerIndex, MoveTemp(Copy));
    UpdateTemporaryFortuneTickState();
    return true;
}

bool UNSGameplayV2CoordinatorComponent::UnregisterPlayer(const int32 PlayerIndex)
{
    if (!PlayerStates.Contains(PlayerIndex)) return false;
    TArray<FGuid> OwnedUnitIds;
    for (const TPair<FGuid, FUnitRegistration>& Entry : UnitRegistry)
        if (Entry.Value.OwnerPlayerIndex == PlayerIndex) OwnedUnitIds.Add(Entry.Key);
    for (const FGuid& UnitId : OwnedUnitIds) UnregisterUnit(UnitId);
    PlayerStates.Remove(PlayerIndex);
    UpdateTemporaryFortuneTickState();
    return true;
}

bool UNSGameplayV2CoordinatorComponent::RegisterUnit(ANSBoardUnit* Unit,
    const int32 OwnerPlayerIndex, const ENSDeckTheme Faction)
{
    UNSManaComponent* Mana = IsValid(Unit) ? Unit->GetManaComponent() : nullptr;
    if (!IsValid(Unit) || OwnerPlayerIndex == INDEX_NONE ||
        Faction == ENSDeckTheme::None || !Unit->GetSourceCardInstanceId().IsValid() ||
        Unit->GetUnitKind() != ENSBoardUnitKind::Warrior || !Mana ||
        !Mana->IsGameplayV2Enabled() || !Unit->IsRosterSystemParticipant())
        return false;

    const FGuid UnitId = Unit->GetSourceCardInstanceId();
    if (FUnitRegistration* Existing = UnitRegistry.Find(UnitId))
    {
        if (ANSBoardUnit* ExistingUnit = Existing->Unit.Get())
        {
            ClearAllFactionModifiersForUnit(*ExistingUnit);
            if (UNSManaComponent* OldMana = ExistingUnit->GetManaComponent())
            {
                if (Existing->SpecialConfirmedHandle.IsValid())
                    OldMana->OnSpecialConfirmed().Remove(
                        Existing->SpecialConfirmedHandle);
                OldMana->ClearSpecialPowerContextProvider();
            }
        }
    }

    ClearAllFactionModifiersForUnit(*Unit);
    Unit->ConfigureGameplayV2Ownership(OwnerPlayerIndex, Faction);
    FUnitRegistration& Registration = UnitRegistry.FindOrAdd(UnitId);
    Registration.Unit = Unit;
    Registration.OwnerPlayerIndex = OwnerPlayerIndex;
    Registration.Faction = Faction;
    Registration.SpecialConfirmedHandle.Reset();

    Mana->SetSpecialPowerContextProvider(
        FNSBuildGameplayV2SpecialPowerContext::CreateWeakLambda(this,
            [this](const ANSBoardUnit* Caster,
                FNSGameplayV2SpecialPowerContext& OutContext)
            {
                GetPressureSpecialContext(Caster, OutContext);
            }));
    const TWeakObjectPtr<ANSBoardUnit> WeakUnit(Unit);
    Registration.SpecialConfirmedHandle = Mana->OnSpecialConfirmed().AddWeakLambda(
        this, [this, WeakUnit](const FName, ANSBoardUnit*, const float,
            const FNSGameplayV2SpecialPowerContext& Context)
        {
            NotifySpecialCastConfirmed(WeakUnit.Get(), Context);
        });

    if (FPlayerRuntimeState* State = PlayerStates.Find(OwnerPlayerIndex))
    {
        if (const FPowerDefinition* Definition = FindDefinition(State->Power);
            Definition && Definition->UnitChangedHandler)
            (this->*(Definition->UnitChangedHandler))(*State);
    }
    return true;
}

bool UNSGameplayV2CoordinatorComponent::RegisterUnit(ANSBoardUnit* Unit)
{
    return Unit && RegisterUnit(Unit, Unit->GetOwnerPlayerIndex(),
        Unit->GetFactionTheme());
}

void UNSGameplayV2CoordinatorComponent::UnregisterUnit(const FGuid& UnitInstanceId)
{
    FUnitRegistration* Registration = UnitRegistry.Find(UnitInstanceId);
    if (!Registration) return;
    const int32 OwnerIndex = Registration->OwnerPlayerIndex;
    if (ANSBoardUnit* Unit = Registration->Unit.Get())
    {
        ClearAllFactionModifiersForUnit(*Unit);
        if (UNSManaComponent* Mana = Unit->GetManaComponent())
        {
            if (Registration->SpecialConfirmedHandle.IsValid())
                Mana->OnSpecialConfirmed().Remove(Registration->SpecialConfirmedHandle);
            Mana->ClearSpecialPowerContextProvider();
        }
    }
    UnitRegistry.Remove(UnitInstanceId);
    if (FPlayerRuntimeState* State = PlayerStates.Find(OwnerIndex))
    {
        if (State->SelectedPressureReceiver == UnitInstanceId)
        {
            State->SelectedPressureReceiver.Invalidate();
            TouchState(*State,
                ENSGameplayV2FactionEventType::PressureReceiverChanged);
        }
        if (State->ActivePressureReceiver == UnitInstanceId)
        {
            State->ActivePressureReceiver.Invalidate();
            State->Pressure = 0.0f;
            TouchState(*State, ENSGameplayV2FactionEventType::PressureChanged,
                FGuid(), 0.0f, TEXT("receiver_removed"));
        }
        if (State->SelectedEqualityReference == UnitInstanceId)
        {
            State->SelectedEqualityReference.Invalidate();
            TouchState(*State,
                ENSGameplayV2FactionEventType::EqualityReferenceChanged);
        }
        if (State->ActiveEqualityReference == UnitInstanceId)
            State->ActiveEqualityReference.Invalidate();
        if (State->EternityRecipient == UnitInstanceId)
        {
            State->EternityRecipient = SelectEternityRecipient(*State, FGuid());
            TouchState(*State,
                ENSGameplayV2FactionEventType::EternityRecipientChanged,
                State->EternityRecipient,
                static_cast<float>(State->EternitySouls),
                TEXT("recipient_removed"));
        }
        if (const FPowerDefinition* Definition = FindDefinition(State->Power);
            Definition && Definition->UnitChangedHandler)
            (this->*(Definition->UnitChangedHandler))(*State);
    }
}

void UNSGameplayV2CoordinatorComponent::NotifyGoldChanged(const int32 PlayerIndex,
    const int32 NewGold)
{
    FPlayerRuntimeState* State = PlayerStates.Find(PlayerIndex);
    if (!State) return;
    State->Gold = FMath::Max(0, NewGold);
    State->TemporaryFortuneGoldBonus =
        CalculateTemporaryFortuneGoldBonus(*State);
    State->EffectiveGoldForFortune = CalculateEffectiveGoldForFortune(*State);
    if (const FPowerDefinition* Definition = FindDefinition(State->Power);
        Definition && Definition->GoldChangedHandler)
        (this->*(Definition->GoldChangedHandler))(*State);
}

bool UNSGameplayV2CoordinatorComponent::ApplyTemporaryFortuneGoldBonus(
    const int32 PlayerIndex, const FName SourceId, const int32 Amount,
    const float Duration)
{
    FPlayerRuntimeState* State = PlayerStates.Find(PlayerIndex);
    if (!State || State->Power != ENSGameplayV2FactionPower::Fortune ||
        !State->bCombatActive || SourceId.IsNone() || Amount <= 0 ||
        !FMath::IsFinite(Duration) || Duration <= 0.0f)
    {
        return false;
    }

    FPlayerRuntimeState::FTemporaryFortuneGoldBonus& Bonus =
        State->TemporaryFortuneGoldBonuses.FindOrAdd(SourceId);
    Bonus.Amount = FMath::Max(1, Amount);
    Bonus.RemainingDuration = Duration;
    RefreshFortune(*State);
    UpdateTemporaryFortuneTickState();
    return true;
}

bool UNSGameplayV2CoordinatorComponent::ClearTemporaryFortuneGoldBonus(
    const int32 PlayerIndex, const FName SourceId)
{
    FPlayerRuntimeState* State = PlayerStates.Find(PlayerIndex);
    if (!State || SourceId.IsNone() ||
        State->TemporaryFortuneGoldBonuses.Remove(SourceId) == 0)
    {
        return false;
    }
    if (State->Power == ENSGameplayV2FactionPower::Fortune)
        RefreshFortune(*State);
    UpdateTemporaryFortuneTickState();
    return true;
}

void UNSGameplayV2CoordinatorComponent::AdvanceTemporaryFortuneBonusesForTest(
    const float DeltaSeconds)
{
    if (!FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.0f) return;

    TArray<int32> PlayerIndices;
    GetSortedPlayerIndices(PlayerIndices);
    for (const int32 PlayerIndex : PlayerIndices)
    {
        FPlayerRuntimeState& State = PlayerStates.FindChecked(PlayerIndex);
        if (State.TemporaryFortuneGoldBonuses.IsEmpty()) continue;

        TArray<FName> Sources;
        State.TemporaryFortuneGoldBonuses.GetKeys(Sources);
        Sources.Sort([](const FName& Left, const FName& Right)
        {
            return Left.ToString() < Right.ToString();
        });
        TArray<FName> ExpiredSources;
        for (const FName SourceId : Sources)
        {
            FPlayerRuntimeState::FTemporaryFortuneGoldBonus* Bonus =
                State.TemporaryFortuneGoldBonuses.Find(SourceId);
            if (!Bonus) continue;
            Bonus->RemainingDuration = FMath::Max(0.0f,
                Bonus->RemainingDuration - DeltaSeconds);
            if (Bonus->RemainingDuration <= KINDA_SMALL_NUMBER)
                ExpiredSources.Add(SourceId);
        }
        if (ExpiredSources.IsEmpty()) continue;
        for (const FName SourceId : ExpiredSources)
            State.TemporaryFortuneGoldBonuses.Remove(SourceId);
        if (State.Power == ENSGameplayV2FactionPower::Fortune)
            RefreshFortune(State);
    }
    UpdateTemporaryFortuneTickState();
}

void UNSGameplayV2CoordinatorComponent::SetEternityPrototypeRecipientPolicy(
    const ENSEternityPrototypeRecipientPolicy NewPolicy)
{
    EternityRecipientPolicy = NewPolicy;
    TArray<int32> PlayerIndices;
    GetSortedPlayerIndices(PlayerIndices);
    for (const int32 PlayerIndex : PlayerIndices)
    {
        FPlayerRuntimeState& State = PlayerStates.FindChecked(PlayerIndex);
        if (State.Power == ENSGameplayV2FactionPower::Eternity &&
            State.bCombatActive && State.EternitySouls > 0)
        {
            State.EternityRecipient = SelectEternityRecipient(State, FGuid());
            RefreshEternity(State);
        }
    }
}

void UNSGameplayV2CoordinatorComponent::BeginPreparation(const int32 RoundNumber)
{
    CurrentRoundNumber = FMath::Max(1, RoundNumber);
    bPreparationActive = true;
    bCombatActive = false;
    PruneInvalidUnits();
    TArray<int32> PlayerIndices;
    GetSortedPlayerIndices(PlayerIndices);
    for (const int32 PlayerIndex : PlayerIndices)
    {
        FPlayerRuntimeState& State = PlayerStates.FindChecked(PlayerIndex);
        State.RoundNumber = CurrentRoundNumber;
        State.bPreparationActive = true;
        State.bCombatActive = false;
        DispatchLifecycle(State, &FPowerDefinition::PreparationHandler);
    }
}

void UNSGameplayV2CoordinatorComponent::BeginCombat(const int32 RoundNumber)
{
    CurrentRoundNumber = FMath::Max(1, RoundNumber);
    bPreparationActive = false;
    bCombatActive = true;
    PruneInvalidUnits();
    TArray<int32> PlayerIndices;
    GetSortedPlayerIndices(PlayerIndices);
    for (const int32 PlayerIndex : PlayerIndices)
    {
        FPlayerRuntimeState& State = PlayerStates.FindChecked(PlayerIndex);
        State.RoundNumber = CurrentRoundNumber;
        State.bPreparationActive = false;
        State.bCombatActive = true;
        DispatchLifecycle(State, &FPowerDefinition::CombatBeginHandler);
    }
}

void UNSGameplayV2CoordinatorComponent::EndCombat()
{
    if (!bCombatActive) return;
    TArray<int32> PlayerIndices;
    GetSortedPlayerIndices(PlayerIndices);
    for (const int32 PlayerIndex : PlayerIndices)
    {
        EndPlayerCombat(PlayerIndex);
    }
    bCombatActive = false;
}

void UNSGameplayV2CoordinatorComponent::EndPlayerCombat(const int32 PlayerIndex)
{
    FPlayerRuntimeState* State = PlayerStates.Find(PlayerIndex);
    if (!State || !State->bCombatActive) return;
    DispatchLifecycle(*State, &FPowerDefinition::CombatEndHandler);
    State->bCombatActive = false;
}

void UNSGameplayV2CoordinatorComponent::ResetMatch()
{
    bExternallyManagedCombatLifecycle = false;
    ClearAdditionalCombatCoordinators();
    for (TPair<FGuid, FUnitRegistration>& Entry : UnitRegistry)
    {
        if (ANSBoardUnit* Unit = Entry.Value.Unit.Get())
        {
            ClearAllFactionModifiersForUnit(*Unit);
            if (UNSManaComponent* Mana = Unit->GetManaComponent())
            {
                if (Entry.Value.SpecialConfirmedHandle.IsValid())
                    Mana->OnSpecialConfirmed().Remove(
                        Entry.Value.SpecialConfirmedHandle);
                Mana->ClearSpecialPowerContextProvider();
            }
        }
    }
    UnitRegistry.Reset();
    PlayerStates.Reset();
    CurrentRoundNumber = 0;
    bPreparationActive = false;
    bCombatActive = false;
    SetComponentTickEnabled(false);
}

void UNSGameplayV2CoordinatorComponent::DispatchLifecycle(
    FPlayerRuntimeState& State,
    FLifecycleHandler FPowerDefinition::* HandlerMember)
{
    const FPowerDefinition* Definition = FindDefinition(State.Power);
    if (!Definition) return;
    const FLifecycleHandler Handler = Definition->*HandlerMember;
    if (Handler) (this->*Handler)(State);
}

void UNSGameplayV2CoordinatorComponent::GetSortedPlayerIndices(
    TArray<int32>& OutPlayerIndices) const
{
    PlayerStates.GetKeys(OutPlayerIndices);
    OutPlayerIndices.Sort();
}

bool UNSGameplayV2CoordinatorComponent::TrySetPressureReceiver(
    const int32 PlayerIndex, const FGuid& UnitInstanceId, FString& OutMessage)
{
    FPlayerRuntimeState* State = PlayerStates.Find(PlayerIndex);
    return State && State->Power == ENSGameplayV2FactionPower::Pressure &&
        SelectPressureReceiver(*State, UnitInstanceId, OutMessage);
}

bool UNSGameplayV2CoordinatorComponent::TrySetEqualityReference(
    const int32 PlayerIndex, const FGuid& UnitInstanceId, FString& OutMessage)
{
    FPlayerRuntimeState* State = PlayerStates.Find(PlayerIndex);
    return State && State->Power == ENSGameplayV2FactionPower::Equality &&
        SelectEqualityReference(*State, UnitInstanceId, OutMessage);
}

bool UNSGameplayV2CoordinatorComponent::TrySelectLocalFactionPowerTarget(
    const int32 PlayerIndex, ANSBoardUnit* SelectedUnit, FString& OutMessage)
{
    FPlayerRuntimeState* State = PlayerStates.Find(PlayerIndex);
    const FPowerDefinition* Definition = State ? FindDefinition(State->Power) : nullptr;
    if (!State || !Definition || !Definition->SelectionHandler)
    {
        OutMessage = TEXT("Esta faccao nao usa uma unidade de referencia na Fase 6C");
        return false;
    }
    if (!SelectedUnit)
    {
        OutMessage = TEXT("Selecione um Guerreiro");
        return false;
    }
    return (this->*(Definition->SelectionHandler))(*State,
        SelectedUnit->GetSourceCardInstanceId(), OutMessage);
}

bool UNSGameplayV2CoordinatorComponent::ValidateSelectableUnit(
    const FPlayerRuntimeState& State, const FGuid& UnitInstanceId,
    FString& OutMessage) const
{
    if (!bPreparationActive || !State.bPreparationActive)
    {
        OutMessage = TEXT("A escolha so pode ser alterada na Preparacao");
        return false;
    }
    const FUnitRegistration* Registration = FindUnitRegistration(UnitInstanceId);
    const ANSBoardUnit* Unit = Registration ? Registration->Unit.Get() : nullptr;
    if (!Registration || !Unit || Registration->OwnerPlayerIndex != State.PlayerIndex ||
        Registration->Faction != State.Faction ||
        Unit->GetUnitKind() != ENSBoardUnitKind::Warrior ||
        !Unit->IsRosterSystemParticipant() || !Unit->IsUnitAlive())
    {
        OutMessage = TEXT("O alvo deve ser um Guerreiro elegivel da propria faccao");
        return false;
    }
    return true;
}

bool UNSGameplayV2CoordinatorComponent::ValidateStoredSelection(
    const FPlayerRuntimeState& State, const FGuid& UnitInstanceId) const
{
    if (!UnitInstanceId.IsValid()) return false;
    const FUnitRegistration* Registration = FindUnitRegistration(UnitInstanceId);
    const ANSBoardUnit* Unit = Registration ? Registration->Unit.Get() : nullptr;
    return Registration && Unit && Unit->IsUnitAlive() &&
        Unit->GetUnitKind() == ENSBoardUnitKind::Warrior &&
        Unit->IsRosterSystemParticipant() &&
        Registration->OwnerPlayerIndex == State.PlayerIndex &&
        Registration->Faction == State.Faction;
}

bool UNSGameplayV2CoordinatorComponent::SelectPressureReceiver(
    FPlayerRuntimeState& State, const FGuid& UnitId, FString& OutMessage)
{
    if (!ValidateSelectableUnit(State, UnitId, OutMessage)) return false;
    State.SelectedPressureReceiver = UnitId;
    TouchState(State, ENSGameplayV2FactionEventType::PressureReceiverChanged,
        UnitId);
    OutMessage = TEXT("Receptor da Pressao definido para a proxima batalha");
    return true;
}

bool UNSGameplayV2CoordinatorComponent::SelectEqualityReference(
    FPlayerRuntimeState& State, const FGuid& UnitId, FString& OutMessage)
{
    if (!ValidateSelectableUnit(State, UnitId, OutMessage)) return false;
    State.SelectedEqualityReference = UnitId;
    RefreshEquality(State);
    TouchState(State, ENSGameplayV2FactionEventType::EqualityReferenceChanged,
        UnitId);
    OutMessage = TEXT("Referencia da Igualdade definida para a proxima batalha");
    return true;
}

bool UNSGameplayV2CoordinatorComponent::GetPressureSpecialContext(
    const ANSBoardUnit* Caster,
    FNSGameplayV2SpecialPowerContext& OutContext) const
{
    OutContext = FNSGameplayV2SpecialPowerContext();
    if (!Caster || !bCombatActive) return false;
    const FUnitRegistration* Registration =
        FindUnitRegistration(Caster->GetSourceCardInstanceId());
    const FPlayerRuntimeState* State = Registration
        ? PlayerStates.Find(Registration->OwnerPlayerIndex) : nullptr;
    if (!State || State->Power != ENSGameplayV2FactionPower::Pressure ||
        State->ActivePressureReceiver != Caster->GetSourceCardInstanceId() ||
        State->Pressure <= 0.0f)
        return false;
    const FNSGameplayV2FactionTuning& Tuning = GetPrototypeFactionTuning();
    OutContext.SourceId = PressureSource;
    OutContext.ResourceAmount = State->Pressure;
    OutContext.Scalar = 1.0f + State->Pressure *
        Tuning.PressureScalarPerPoint;
    OutContext.bConsumedOnConfirm = Tuning.PressureConsumeRatio > 0.0f;
    return true;
}

void UNSGameplayV2CoordinatorComponent::NotifySpecialCastConfirmed(
    const ANSBoardUnit* Caster,
    const FNSGameplayV2SpecialPowerContext& Context)
{
    if (!Caster || Context.SourceId != PressureSource ||
        !Context.bConsumedOnConfirm) return;
    const FUnitRegistration* Registration =
        FindUnitRegistration(Caster->GetSourceCardInstanceId());
    FPlayerRuntimeState* State = Registration
        ? PlayerStates.Find(Registration->OwnerPlayerIndex) : nullptr;
    if (!State || State->ActivePressureReceiver != Caster->GetSourceCardInstanceId())
        return;
    State->Pressure = FMath::Clamp(State->Pressure -
        Context.ResourceAmount * GetPrototypeFactionTuning().PressureConsumeRatio,
        0.0f, GetPrototypeFactionTuning().PressureCap);
    TouchState(*State, ENSGameplayV2FactionEventType::PressureChanged,
        Caster->GetSourceCardInstanceId(), State->Pressure,
        TEXT("special_confirmed"));
}

void UNSGameplayV2CoordinatorComponent::HandleCombatEvent(
    const FNSCombatRuntimeEvent& Event)
{
    if (Event.Type == ENSCombatEventType::CombatStarted)
    {
        if (!bExternallyManagedCombatLifecycle && !bCombatActive) BeginCombat(FMath::Max(1, CurrentRoundNumber));
        return;
    }
    if (Event.Type == ENSCombatEventType::CombatEnded)
    {
        if (!bExternallyManagedCombatLifecycle) EndCombat();
        return;
    }
    PruneInvalidUnits();
    TArray<int32> PlayerIndices;
    GetSortedPlayerIndices(PlayerIndices);
    for (const int32 PlayerIndex : PlayerIndices)
    {
        FPlayerRuntimeState& State = PlayerStates.FindChecked(PlayerIndex);
        const FPowerDefinition* Definition = FindDefinition(State.Power);
        if (Definition && Definition->CombatEventHandler)
            (this->*(Definition->CombatEventHandler))(State, Event);
    }
}

void UNSGameplayV2CoordinatorComponent::HandlePressureCombatEvent(
    FPlayerRuntimeState& State, const FNSCombatRuntimeEvent& Event)
{
    if (!State.bCombatActive || Event.Type != ENSCombatEventType::DamageApplied ||
        Event.Value <= 0.0f) return;
    const FUnitRegistration* Target = FindUnitRegistration(Event.TargetInstanceId);
    if (!Target || Target->OwnerPlayerIndex != State.PlayerIndex ||
        Target->Faction != State.Faction) return;
    const float Previous = State.Pressure;
    State.Pressure = FMath::Clamp(State.Pressure + Event.Value *
        GetPrototypeFactionTuning().PressurePerDamage, 0.0f,
        GetPrototypeFactionTuning().PressureCap);
    if (!FMath::IsNearlyEqual(Previous, State.Pressure))
        TouchState(State, ENSGameplayV2FactionEventType::PressureChanged,
            Event.TargetInstanceId, State.Pressure, TEXT("damage_taken"));
}

void UNSGameplayV2CoordinatorComponent::HandleEternityCombatEvent(
    FPlayerRuntimeState& State, const FNSCombatRuntimeEvent& Event)
{
    if (!State.bCombatActive || Event.Type != ENSCombatEventType::UnitDied ||
        State.ProcessedDeathsThisCombat.Contains(Event.TargetInstanceId)) return;
    const FUnitRegistration* Dead = FindUnitRegistration(Event.TargetInstanceId);
    if (!Dead || Dead->OwnerPlayerIndex != State.PlayerIndex ||
        Dead->Faction != State.Faction) return;
    State.ProcessedDeathsThisCombat.Add(Event.TargetInstanceId);
    State.EternitySouls = FMath::Min(State.EternitySouls + 1,
        GetPrototypeFactionTuning().EternityMaxSouls);
    State.EternityRecipient = SelectEternityRecipient(State,
        Event.TargetInstanceId);
    RefreshEternity(State);
    TouchState(State, ENSGameplayV2FactionEventType::EternitySoulGenerated,
        State.EternityRecipient, static_cast<float>(State.EternitySouls),
        TEXT("stable_first_eligible_prototype"));
}

void UNSGameplayV2CoordinatorComponent::PreparePressure(FPlayerRuntimeState& State)
{
    State.Pressure = 0.0f;
    State.ActivePressureReceiver.Invalidate();
    if (!ValidateStoredSelection(State, State.SelectedPressureReceiver))
        State.SelectedPressureReceiver.Invalidate();
    TouchState(State, ENSGameplayV2FactionEventType::StateReset);
}

void UNSGameplayV2CoordinatorComponent::BeginPressureCombat(FPlayerRuntimeState& State)
{
    State.Pressure = 0.0f;
    State.ActivePressureReceiver = ValidateStoredSelection(State,
        State.SelectedPressureReceiver) ? State.SelectedPressureReceiver : FGuid();
}

void UNSGameplayV2CoordinatorComponent::EndPressureCombat(FPlayerRuntimeState& State)
{
    State.Pressure = 0.0f;
    State.ActivePressureReceiver.Invalidate();
}

void UNSGameplayV2CoordinatorComponent::PrepareEternity(FPlayerRuntimeState& State)
{
    State.EternitySouls = 0;
    State.EternityRecipient.Invalidate();
    State.ProcessedDeathsThisCombat.Reset();
    ClearModifierForPlayer(State, EternitySource);
    TouchState(State, ENSGameplayV2FactionEventType::StateReset);
}

void UNSGameplayV2CoordinatorComponent::BeginEternityCombat(FPlayerRuntimeState& State)
{
    State.EternitySouls = 0;
    State.EternityRecipient.Invalidate();
    State.ProcessedDeathsThisCombat.Reset();
    ClearModifierForPlayer(State, EternitySource);
}

void UNSGameplayV2CoordinatorComponent::EndEternityCombat(FPlayerRuntimeState& State)
{
    ClearModifierForPlayer(State, EternitySource);
    State.EternitySouls = 0;
    State.EternityRecipient.Invalidate();
    State.ProcessedDeathsThisCombat.Reset();
}

void UNSGameplayV2CoordinatorComponent::PrepareEquality(FPlayerRuntimeState& State)
{
    State.ActiveEqualityReference.Invalidate();
    if (!ValidateStoredSelection(State, State.SelectedEqualityReference))
        State.SelectedEqualityReference.Invalidate();
    RefreshEquality(State);
}

void UNSGameplayV2CoordinatorComponent::BeginEqualityCombat(FPlayerRuntimeState& State)
{
    State.ActiveEqualityReference = ValidateStoredSelection(State,
        State.SelectedEqualityReference) ? State.SelectedEqualityReference : FGuid();
    RefreshEquality(State);
}

void UNSGameplayV2CoordinatorComponent::EndEqualityCombat(FPlayerRuntimeState& State)
{
    ClearModifierForPlayer(State, EqualitySource);
    State.ActiveEqualityReference.Invalidate();
    State.EqualitySharedMagnitude = 0.0f;
}

void UNSGameplayV2CoordinatorComponent::PrepareFortune(FPlayerRuntimeState& State)
{
    ClearTemporaryFortuneBonuses(State);
    RefreshFortune(State);
}

void UNSGameplayV2CoordinatorComponent::BeginFortuneCombat(FPlayerRuntimeState& State)
{
    RefreshFortune(State);
}

void UNSGameplayV2CoordinatorComponent::EndFortuneCombat(FPlayerRuntimeState& State)
{
    ClearModifierForPlayer(State, FortuneSource);
    ClearTemporaryFortuneBonuses(State);
    State.FortuneScalar = 1.0f;
}

void UNSGameplayV2CoordinatorComponent::RefreshEquality(FPlayerRuntimeState& State)
{
    ClearModifierForPlayer(State, EqualitySource);
    const FGuid ReferenceId = State.bCombatActive
        ? State.ActiveEqualityReference : State.SelectedEqualityReference;
    ANSBoardUnit* Reference = ResolveUnit(ReferenceId);
    if (!Reference || !Reference->IsUnitAlive())
    {
        State.EqualitySharedMagnitude = 0.0f;
        return;
    }
    float Normalized = 0.0f;
    State.EqualityStrongestAttribute = FindStrongestEqualityAttribute(
        *Reference, Normalized);
    const float Raw = Reference->GetResolvedGameplayV2AttributeExcludingSourcePrefix(
        State.EqualityStrongestAttribute, TEXT("Strategic.Fracture."));
    FNSGameplayV2StatModifier Modifier = MakeEqualityModifier(
        State.EqualityStrongestAttribute, Raw, State.EqualitySharedMagnitude);
    TArray<ANSBoardUnit*> Eligible;
    GetEligibleUnits(State, Eligible, ReferenceId);
    for (ANSBoardUnit* Unit : Eligible)
        Unit->SetGameplayV2StatModifier(EqualitySource, Modifier);
    TouchState(State, ENSGameplayV2FactionEventType::EqualityModifierApplied,
        ReferenceId, State.EqualitySharedMagnitude,
        AttributeName(State.EqualityStrongestAttribute));
}

void UNSGameplayV2CoordinatorComponent::RefreshFortune(FPlayerRuntimeState& State)
{
    ClearModifierForPlayer(State, FortuneSource);
    State.TemporaryFortuneGoldBonus =
        CalculateTemporaryFortuneGoldBonus(State);
    State.EffectiveGoldForFortune = CalculateEffectiveGoldForFortune(State);
    State.FortuneScalar = EvaluateFortuneScalar(State.EffectiveGoldForFortune);
    const FNSGameplayV2StatModifier Modifier =
        MakeFortuneModifier(State.FortuneScalar);
    TArray<ANSBoardUnit*> Eligible;
    GetEligibleUnits(State, Eligible);
    for (ANSBoardUnit* Unit : Eligible)
        Unit->SetGameplayV2StatModifier(FortuneSource, Modifier);
    TouchState(State, ENSGameplayV2FactionEventType::FortuneChanged,
        FGuid(), State.FortuneScalar,
        FString::Printf(TEXT("real_gold=%d temporary_bonus=%d effective_gold=%d"),
            State.Gold, State.TemporaryFortuneGoldBonus,
            State.EffectiveGoldForFortune));
}

void UNSGameplayV2CoordinatorComponent::RefreshEternity(FPlayerRuntimeState& State)
{
    ClearModifierForPlayer(State, EternitySource);
    ANSBoardUnit* Recipient = ResolveUnit(State.EternityRecipient);
    if (!Recipient || !Recipient->IsUnitAlive() || State.EternitySouls <= 0)
        return;
    Recipient->SetGameplayV2StatModifier(EternitySource,
        MakeEternityModifier(State.EternitySouls));
    TouchState(State, ENSGameplayV2FactionEventType::EternityRecipientChanged,
        State.EternityRecipient, static_cast<float>(State.EternitySouls));
}

ENSGameplayV2Attribute
UNSGameplayV2CoordinatorComponent::FindStrongestEqualityAttribute(
    const ANSBoardUnit& Reference, float& OutNormalizedMagnitude) const
{
    const FNSGameplayV2FactionTuning& Tuning = GetPrototypeFactionTuning();
    ENSGameplayV2Attribute Best = Tuning.EqualityEligibleAttributes.IsEmpty()
        ? ENSGameplayV2Attribute::Attack : Tuning.EqualityEligibleAttributes[0];
    float BestScore = -1.0f;
    for (const ENSGameplayV2Attribute Attribute : Tuning.EqualityEligibleAttributes)
    {
        const float Score = Reference.GetResolvedGameplayV2AttributeExcludingSourcePrefix(
            Attribute, TEXT("Strategic.Fracture.")) /
            FMath::Max(KINDA_SMALL_NUMBER,
                NSGameplayV2Tuning::GetPrototypeAttributeReference(Attribute));
        if (Score > BestScore + KINDA_SMALL_NUMBER)
        {
            Best = Attribute;
            BestScore = Score;
        }
    }
    OutNormalizedMagnitude = FMath::Max(0.0f, BestScore);
    return Best;
}

FNSGameplayV2StatModifier UNSGameplayV2CoordinatorComponent::MakeEqualityModifier(
    const ENSGameplayV2Attribute Attribute, const float RawReferenceValue,
    float& OutSharedMagnitude) const
{
    const float Share = FMath::Clamp(
        GetPrototypeFactionTuning().EqualityShareFraction,
        0.0f, 0.99f);
    OutSharedMagnitude = FMath::Max(0.0f, RawReferenceValue) * Share;
    const float Normalized = RawReferenceValue /
        FMath::Max(KINDA_SMALL_NUMBER,
            NSGameplayV2Tuning::GetPrototypeAttributeReference(Attribute));
    const float Multiplier = 1.0f + FMath::Max(0.0f, Normalized) * Share;
    FNSGameplayV2StatModifier Result;
    switch (Attribute)
    {
    case ENSGameplayV2Attribute::MaxHealth: Result.MaxHealthMultiplier = Multiplier; break;
    case ENSGameplayV2Attribute::Attack: Result.AttackMultiplier = Multiplier; break;
    case ENSGameplayV2Attribute::Defense: Result.DefenseBonus = OutSharedMagnitude; break;
    case ENSGameplayV2Attribute::AttackSpeed: Result.AttackSpeedMultiplier = Multiplier; break;
    case ENSGameplayV2Attribute::MoveSpeed: Result.MoveSpeedMultiplier = Multiplier; break;
    case ENSGameplayV2Attribute::AttackRange: Result.AttackRangeBonus = OutSharedMagnitude; break;
    case ENSGameplayV2Attribute::CriticalChance: Result.CriticalChanceBonus = OutSharedMagnitude; break;
    case ENSGameplayV2Attribute::CriticalDamage: Result.CriticalDamageMultiplier = Multiplier; break;
    case ENSGameplayV2Attribute::LifeSteal: Result.LifeStealBonus = OutSharedMagnitude; break;
    default: break;
    }
    return Result;
}

FNSGameplayV2StatModifier UNSGameplayV2CoordinatorComponent::MakeEternityModifier(
    const int32 Souls) const
{
    const int32 Count = FMath::Clamp(Souls, 0,
        GetPrototypeFactionTuning().EternityMaxSouls);
    const FNSGameplayV2StatModifier PerSoul =
        GetPrototypeFactionTuning().EternityPerSoulModifier.Sanitized();
    FNSGameplayV2StatModifier Result;
    Result.MaxHealthMultiplier = FMath::Pow(PerSoul.MaxHealthMultiplier, Count);
    Result.AttackMultiplier = FMath::Pow(PerSoul.AttackMultiplier, Count);
    Result.DefenseBonus = PerSoul.DefenseBonus * Count;
    Result.AttackSpeedMultiplier = FMath::Pow(PerSoul.AttackSpeedMultiplier, Count);
    Result.MoveSpeedMultiplier = FMath::Pow(PerSoul.MoveSpeedMultiplier, Count);
    Result.AttackRangeBonus = PerSoul.AttackRangeBonus * Count;
    Result.CriticalChanceBonus = PerSoul.CriticalChanceBonus * Count;
    Result.CriticalDamageMultiplier = FMath::Pow(PerSoul.CriticalDamageMultiplier, Count);
    Result.LifeStealBonus = PerSoul.LifeStealBonus * Count;
    return Result;
}

FNSGameplayV2StatModifier UNSGameplayV2CoordinatorComponent::MakeFortuneModifier(
    const float Scalar) const
{
    FNSGameplayV2StatModifier Result;
    const float SafeScalar = FMath::Max(1.0f, Scalar);
    const ENSGameplayV2Attribute Attribute =
        GetPrototypeFactionTuning().FortunePrototypeAttribute;
    const float Bonus = (SafeScalar - 1.0f) *
        NSGameplayV2Tuning::GetPrototypeAttributeReference(Attribute);
    switch (Attribute)
    {
    case ENSGameplayV2Attribute::MaxHealth: Result.MaxHealthMultiplier = SafeScalar; break;
    case ENSGameplayV2Attribute::Attack: Result.AttackMultiplier = SafeScalar; break;
    case ENSGameplayV2Attribute::Defense: Result.DefenseBonus = Bonus; break;
    case ENSGameplayV2Attribute::AttackSpeed: Result.AttackSpeedMultiplier = SafeScalar; break;
    case ENSGameplayV2Attribute::MoveSpeed: Result.MoveSpeedMultiplier = SafeScalar; break;
    case ENSGameplayV2Attribute::AttackRange: Result.AttackRangeBonus = Bonus; break;
    case ENSGameplayV2Attribute::CriticalChance: Result.CriticalChanceBonus = Bonus; break;
    case ENSGameplayV2Attribute::CriticalDamage: Result.CriticalDamageMultiplier = SafeScalar; break;
    case ENSGameplayV2Attribute::LifeSteal: Result.LifeStealBonus = Bonus; break;
    default: break;
    }
    return Result;
}

FGuid UNSGameplayV2CoordinatorComponent::SelectEternityRecipient(
    const FPlayerRuntimeState& State, const FGuid& DeadUnitId) const
{
    TArray<ANSBoardUnit*> Eligible;
    GetEligibleUnits(State, Eligible, DeadUnitId);
    switch (EternityRecipientPolicy)
    {
    case ENSEternityPrototypeRecipientPolicy::StableFirstEligible:
    default:
        return Eligible.IsEmpty()
            ? FGuid() : Eligible[0]->GetSourceCardInstanceId();
    }
}

float UNSGameplayV2CoordinatorComponent::EvaluateFortuneScalar(const int32 Gold) const
{
    const TArray<FVector2D>& Curve = GetPrototypeFactionTuning().FortuneCurve;
    if (Curve.IsEmpty()) return 1.0f;
    const float X = static_cast<float>(FMath::Max(0, Gold));
    if (X <= Curve[0].X) return Curve[0].Y;
    for (int32 Index = 1; Index < Curve.Num(); ++Index)
    {
        if (X <= Curve[Index].X)
        {
            const float Alpha = FMath::GetRangePct(
                FVector2D(Curve[Index - 1].X, Curve[Index].X), X);
            return FMath::Lerp(Curve[Index - 1].Y, Curve[Index].Y, Alpha);
        }
    }
    return Curve.Last().Y;
}

int32 UNSGameplayV2CoordinatorComponent::CalculateTemporaryFortuneGoldBonus(
    const FPlayerRuntimeState& State) const
{
    int64 Total = 0;
    for (const TPair<FName,
        FPlayerRuntimeState::FTemporaryFortuneGoldBonus>& Entry :
        State.TemporaryFortuneGoldBonuses)
    {
        Total += static_cast<int64>(FMath::Max(0, Entry.Value.Amount));
        Total = FMath::Min<int64>(Total, static_cast<int64>(MAX_int32));
    }
    return static_cast<int32>(Total);
}

int32 UNSGameplayV2CoordinatorComponent::CalculateEffectiveGoldForFortune(
    const FPlayerRuntimeState& State) const
{
    const int64 Effective = static_cast<int64>(FMath::Max(0, State.Gold)) +
        static_cast<int64>(CalculateTemporaryFortuneGoldBonus(State));
    return static_cast<int32>(FMath::Min<int64>(Effective,
        static_cast<int64>(MAX_int32)));
}

void UNSGameplayV2CoordinatorComponent::ClearTemporaryFortuneBonuses(
    FPlayerRuntimeState& State)
{
    State.TemporaryFortuneGoldBonuses.Reset();
    State.TemporaryFortuneGoldBonus = 0;
    State.EffectiveGoldForFortune = FMath::Max(0, State.Gold);
    UpdateTemporaryFortuneTickState();
}

void UNSGameplayV2CoordinatorComponent::UpdateTemporaryFortuneTickState()
{
    bool bHasActiveBonus = false;
    for (const TPair<int32, FPlayerRuntimeState>& Entry : PlayerStates)
    {
        if (!Entry.Value.TemporaryFortuneGoldBonuses.IsEmpty())
        {
            bHasActiveBonus = true;
            break;
        }
    }
    SetComponentTickEnabled(bHasActiveBonus);
}

UNSGameplayV2CoordinatorComponent::FUnitRegistration*
UNSGameplayV2CoordinatorComponent::FindUnitRegistration(const FGuid& UnitInstanceId)
{
    return UnitRegistry.Find(UnitInstanceId);
}

const UNSGameplayV2CoordinatorComponent::FUnitRegistration*
UNSGameplayV2CoordinatorComponent::FindUnitRegistration(
    const FGuid& UnitInstanceId) const
{
    return UnitRegistry.Find(UnitInstanceId);
}

ANSBoardUnit* UNSGameplayV2CoordinatorComponent::ResolveUnit(
    const FGuid& UnitInstanceId) const
{
    const FUnitRegistration* Registration = FindUnitRegistration(UnitInstanceId);
    return Registration ? Registration->Unit.Get() : nullptr;
}

void UNSGameplayV2CoordinatorComponent::GetEligibleUnits(
    const FPlayerRuntimeState& State, TArray<ANSBoardUnit*>& OutUnits,
    const FGuid& ExcludedId) const
{
    OutUnits.Reset();
    for (const TPair<FGuid, FUnitRegistration>& Entry : UnitRegistry)
    {
        ANSBoardUnit* Unit = Entry.Value.Unit.Get();
        if (Entry.Key != ExcludedId && Unit && Unit->IsUnitAlive() &&
            Unit->GetUnitKind() == ENSBoardUnitKind::Warrior &&
            Unit->GetManaComponent() &&
            Unit->GetManaComponent()->IsGameplayV2Enabled() &&
            Entry.Value.OwnerPlayerIndex == State.PlayerIndex &&
            Entry.Value.Faction == State.Faction)
            OutUnits.Add(Unit);
    }
    OutUnits.Sort([](const ANSBoardUnit& A, const ANSBoardUnit& B)
    {
        return A.GetSourceCardInstanceId().ToString(EGuidFormats::Digits) <
            B.GetSourceCardInstanceId().ToString(EGuidFormats::Digits);
    });
}

void UNSGameplayV2CoordinatorComponent::ClearModifierForPlayer(
    const FPlayerRuntimeState& State, const FName SourceId)
{
    for (const TPair<FGuid, FUnitRegistration>& Entry : UnitRegistry)
        if (Entry.Value.OwnerPlayerIndex == State.PlayerIndex &&
            Entry.Value.Faction == State.Faction)
            if (ANSBoardUnit* Unit = Entry.Value.Unit.Get())
                Unit->ClearGameplayV2StatModifier(SourceId);
}

void UNSGameplayV2CoordinatorComponent::ClearAllFactionModifiersForUnit(
    ANSBoardUnit& Unit) const
{
    Unit.ClearGameplayV2StatModifier(EternitySource);
    Unit.ClearGameplayV2StatModifier(EqualitySource);
    Unit.ClearGameplayV2StatModifier(FortuneSource);
}

void UNSGameplayV2CoordinatorComponent::PruneInvalidUnits()
{
    TArray<FGuid> Invalid;
    for (const TPair<FGuid, FUnitRegistration>& Entry : UnitRegistry)
        if (!Entry.Value.Unit.IsValid()) Invalid.Add(Entry.Key);
    for (const FGuid& UnitId : Invalid) UnregisterUnit(UnitId);
}

void UNSGameplayV2CoordinatorComponent::TouchState(FPlayerRuntimeState& State,
    const ENSGameplayV2FactionEventType Type, const FGuid& UnitId,
    const float Value, const FString& Context)
{
    ++State.Revision;
    FNSGameplayV2FactionEvent Event;
    Event.Type = Type;
    Event.PlayerIndex = State.PlayerIndex;
    Event.Faction = State.Faction;
    Event.UnitInstanceId = UnitId;
    Event.Value = Value;
    Event.Context = Context;
    Event.bGhostCombat = State.bGhostCombat;
    FactionEvent.Broadcast(Event);
}

FNSGameplayV2FactionDebugSnapshot
UNSGameplayV2CoordinatorComponent::GetDebugSnapshot(const int32 PlayerIndex) const
{
    FNSGameplayV2FactionDebugSnapshot Result;
    TryGetDebugSnapshot(PlayerIndex, Result);
    return Result;
}

bool UNSGameplayV2CoordinatorComponent::TryGetDebugSnapshot(
    const int32 PlayerIndex, FNSGameplayV2FactionDebugSnapshot& OutSnapshot) const
{
    const FPlayerRuntimeState* State = PlayerStates.Find(PlayerIndex);
    if (!State) return false;
    OutSnapshot.bRegistered = true;
    OutSnapshot.PlayerIndex = State->PlayerIndex;
    OutSnapshot.Faction = State->Faction;
    OutSnapshot.Power = State->Power;
    OutSnapshot.RoundNumber = State->RoundNumber;
    OutSnapshot.bPreparationActive = State->bPreparationActive;
    OutSnapshot.bCombatActive = State->bCombatActive;
    OutSnapshot.Gold = State->Gold;
    OutSnapshot.RealGold = State->Gold;
    OutSnapshot.TemporaryFortuneGoldBonus =
        State->TemporaryFortuneGoldBonus;
    OutSnapshot.EffectiveGoldForFortune = State->EffectiveGoldForFortune;
    OutSnapshot.Pressure = State->Pressure;
    OutSnapshot.SelectedPressureReceiver = State->SelectedPressureReceiver;
    OutSnapshot.ActivePressureReceiver = State->ActivePressureReceiver;
    OutSnapshot.EternitySouls = State->EternitySouls;
    OutSnapshot.EternityRecipient = State->EternityRecipient;
    OutSnapshot.SelectedEqualityReference = State->SelectedEqualityReference;
    OutSnapshot.ActiveEqualityReference = State->ActiveEqualityReference;
    OutSnapshot.EqualityStrongestAttribute = State->EqualityStrongestAttribute;
    OutSnapshot.EqualitySharedMagnitude = State->EqualitySharedMagnitude;
    OutSnapshot.FortuneScalar = State->FortuneScalar;
    OutSnapshot.Revision = State->Revision;
    OutSnapshot.bGhostCombat = State->bGhostCombat;
    return true;
}

FString UNSGameplayV2CoordinatorComponent::GetDebugText(const int32 PlayerIndex) const
{
    FNSGameplayV2FactionDebugSnapshot S;
    if (!TryGetDebugSnapshot(PlayerIndex, S))
        return TEXT("Gameplay V2 aguardando registro");
    switch (S.Power)
    {
    case ENSGameplayV2FactionPower::Pressure:
        return FString::Printf(TEXT("PRESSAO %.0f/%.0f | Receptor: %s"),
            S.Pressure, GetPrototypeFactionTuning().PressureCap,
            S.SelectedPressureReceiver.IsValid() ? TEXT("definido") : TEXT("selecione + F"));
    case ENSGameplayV2FactionPower::Eternity:
        return FString::Printf(TEXT("ETERNIDADE | Almas: %d | Receptor: %s"),
            S.EternitySouls, S.EternityRecipient.IsValid() ? TEXT("ativo") : TEXT("aguardando morte"));
    case ENSGameplayV2FactionPower::Equality:
        return FString::Printf(TEXT("IGUALDADE | Ref.: %s | %s +%.1f"),
            S.SelectedEqualityReference.IsValid() ? TEXT("definida") : TEXT("selecione + F"),
            *AttributeName(S.EqualityStrongestAttribute), S.EqualitySharedMagnitude);
    case ENSGameplayV2FactionPower::Fortune:
        return FString::Printf(
            TEXT("FORTUNA | Ouro real: %d | Bonus: +%d | Efetivo: %d | Escala: x%.2f"),
            S.RealGold, S.TemporaryFortuneGoldBonus,
            S.EffectiveGoldForFortune, S.FortuneScalar);
    default:
        return TEXT("Poder de faccao indisponivel");
    }
}

int32 UNSGameplayV2CoordinatorComponent::GetRegisteredUnitCountForTest() const
{
    int32 Count = 0;
    for (const TPair<FGuid, FUnitRegistration>& Entry : UnitRegistry)
        if (Entry.Value.Unit.IsValid()) ++Count;
    return Count;
}

float UNSGameplayV2CoordinatorComponent::EvaluateFortuneScalarForTest(
    const int32 Gold) const
{
    return EvaluateFortuneScalar(Gold);
}

bool UNSGameplayV2CoordinatorComponent::IsUnitRegisteredForPlayerForTest(
    const FGuid& UnitInstanceId, const int32 PlayerIndex) const
{
    const FUnitRegistration* Registration = FindUnitRegistration(UnitInstanceId);
    return Registration && Registration->Unit.IsValid() &&
        Registration->OwnerPlayerIndex == PlayerIndex;
}
