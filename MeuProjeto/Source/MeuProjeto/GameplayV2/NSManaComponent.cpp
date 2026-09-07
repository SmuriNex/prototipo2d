#include "GameplayV2/NSManaComponent.h"
#include "Visual/NSVisualEffectSubsystem.h"

#include "GameplayV2/NSSpecialAbilityStrategy.h"
#include "Net/UnrealNetwork.h"
#include "Units/NSBoardUnit.h"

UNSManaComponent::UNSManaComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(true);
}

void UNSManaComponent::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UNSManaComponent, CurrentMana);
    DOREPLIFETIME(UNSManaComponent, ManaConfig);
    DOREPLIFETIME(UNSManaComponent, SpecialDefinition);
    DOREPLIFETIME(UNSManaComponent, bGameplayV2Enabled);
}

ANSBoardUnit* UNSManaComponent::ResolveOwnerUnit()
{
    if (!OwnerUnit.IsValid()) OwnerUnit = Cast<ANSBoardUnit>(GetOwner());
    return OwnerUnit.Get();
}

void UNSManaComponent::Configure(const FNSManaConfig& InConfig,
    const FNSPrototypeSpecialDefinition& InSpecialDefinition,
    TSharedPtr<INSGameplayV2SpecialAbilityStrategy> InStrategy)
{
    FNSManaConfig CanonicalConfig = InConfig;
    // Max and cost are closed Gameplay V2 rules, not prototype balance knobs.
    CanonicalConfig.MaxMana = NSGameplayV2Rules::CanonicalMaxMana;
    CanonicalConfig.SpecialCost = NSGameplayV2Rules::CanonicalSpecialCost;
    if (!CanonicalConfig.IsValid()) return;

    ManaConfig = CanonicalConfig;
    SpecialDefinition = InSpecialDefinition;
    ManaGenerationModifiers.Reset();
    SpecialAbilityStrategy = MoveTemp(InStrategy);
    if (!SpecialAbilityStrategy.IsValid())
        SpecialAbilityStrategy =
            NSGameplayV2SpecialAbilityStrategies::MakePrototypeStrategy();
    bGameplayV2Enabled = true;
    SetCurrentMana(CurrentMana);
}

void UNSManaComponent::SetSpecialAbilityStrategy(
    TSharedPtr<INSGameplayV2SpecialAbilityStrategy> InStrategy)
{
    SpecialAbilityStrategy = MoveTemp(InStrategy);
}

void UNSManaComponent::DisableGameplayV2()
{
    bGameplayV2Enabled = false;
    bCombatActive = false;
    bExecutingSpecial = false;
    PassiveRegenAccumulator = 0.0f;
    SpecialDefinition = FNSPrototypeSpecialDefinition();
    SpecialAbilityStrategy.Reset();
    ManaGenerationModifiers.Reset();
    SetCurrentMana(0.0f);
}

void UNSManaComponent::BeginCombat()
{
    ANSBoardUnit* Unit = ResolveOwnerUnit();
    if (!bGameplayV2Enabled || !Unit || !Unit->HasAuthority()) return;
    bCombatActive = true;
    bExecutingSpecial = false;
    PassiveRegenAccumulator = 0.0f;
    if (IsManaFull()) TryExecuteSpecial();
}

void UNSManaComponent::EndCombat()
{
    bCombatActive = false;
    bExecutingSpecial = false;
    PassiveRegenAccumulator = 0.0f;
    ManaGenerationModifiers.Reset();
}

void UNSManaComponent::ResetForPreparation()
{
    EndCombat();
    SetCurrentMana(0.0f);
}

void UNSManaComponent::AdvanceCombatStep(const float DeltaSeconds)
{
    ANSBoardUnit* Unit = ResolveOwnerUnit();
    if (!bGameplayV2Enabled || !bCombatActive || !Unit || !Unit->HasAuthority() ||
        DeltaSeconds <= 0.0f)
    {
        return;
    }

    AdvanceManaGenerationModifiers(DeltaSeconds);
    if (ManaConfig.PassiveManaRegen <= 0.0f || IsManaFull()) return;

    PassiveRegenAccumulator += DeltaSeconds;
    const float Step = ManaConfig.PassiveRegenStepSeconds;
    while (PassiveRegenAccumulator + KINDA_SMALL_NUMBER >= Step && !IsManaFull())
    {
        PassiveRegenAccumulator -= Step;
        AddMana(ManaConfig.PassiveManaRegen * Step *
            ResolveManaGenerationMultiplier(false, false, true));
    }
}

void UNSManaComponent::NotifyBasicAttackApplied(const float AppliedValue)
{
    if (AppliedValue > 0.0f) AddMana(ManaConfig.ManaOnAttack *
        ResolveManaGenerationMultiplier(true, false, false));
}

void UNSManaComponent::NotifyDirectHitTaken(const float AppliedDamage)
{
    if (AppliedDamage > 0.0f) AddMana(ManaConfig.ManaOnHitTaken *
        ResolveManaGenerationMultiplier(false, true, false));
}

bool UNSManaComponent::SetManaGenerationModifier(const FName SourceId,
    const FNSGameplayV2ManaGenerationModifier& Modifier)
{
    ANSBoardUnit* Unit = ResolveOwnerUnit();
    if (SourceId.IsNone() || !Unit || !Unit->HasAuthority() ||
        Modifier.Duration <= 0.0f) return false;
    ManaGenerationModifiers.Add(SourceId, Modifier.Sanitized());
    return true;
}

bool UNSManaComponent::ClearManaGenerationModifier(const FName SourceId)
{
    ANSBoardUnit* Unit = ResolveOwnerUnit();
    return Unit && Unit->HasAuthority() && !SourceId.IsNone() &&
        ManaGenerationModifiers.Remove(SourceId) > 0;
}

int32 UNSManaComponent::ClearManaGenerationModifiersBySourcePrefix(
    const FString& SourcePrefix)
{
    ANSBoardUnit* Unit = ResolveOwnerUnit();
    if (!Unit || !Unit->HasAuthority() || SourcePrefix.IsEmpty()) return 0;
    TArray<FName> Sources;
    ManaGenerationModifiers.GetKeys(Sources);
    int32 Cleared = 0;
    for (const FName SourceId : Sources)
    {
        if (SourceId.ToString().StartsWith(SourcePrefix,
            ESearchCase::CaseSensitive))
        {
            Cleared += ManaGenerationModifiers.Remove(SourceId);
        }
    }
    return Cleared;
}

void UNSManaComponent::ClearAllManaGenerationModifiers()
{
    ManaGenerationModifiers.Reset();
}

bool UNSManaComponent::HasManaGenerationModifier(const FName SourceId) const
{
    return !SourceId.IsNone() && ManaGenerationModifiers.Contains(SourceId);
}

float UNSManaComponent::ResolveManaGenerationMultiplier(const bool bAttack,
    const bool bHitTaken, const bool bPassive) const
{
    float Result = 1.0f;
    TArray<FName> Sources;
    ManaGenerationModifiers.GetKeys(Sources);
    Sources.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
    for (const FName SourceId : Sources)
    {
        const FNSGameplayV2ManaGenerationModifier* Modifier =
            ManaGenerationModifiers.Find(SourceId);
        if (!Modifier || Modifier->Duration <= 0.0f) continue;
        if (bAttack) Result *= Modifier->ManaOnAttackMultiplier;
        if (bHitTaken) Result *= Modifier->ManaOnHitTakenMultiplier;
        if (bPassive) Result *= Modifier->PassiveManaRegenMultiplier;
    }
    return FMath::Max(0.0f, Result);
}

void UNSManaComponent::AdvanceManaGenerationModifiers(const float DeltaSeconds)
{
    TArray<FName> Expired;
    for (TPair<FName, FNSGameplayV2ManaGenerationModifier>& Pair :
        ManaGenerationModifiers)
    {
        Pair.Value.Duration = FMath::Max(0.0f, Pair.Value.Duration - DeltaSeconds);
        if (Pair.Value.Duration <= 0.0f) Expired.Add(Pair.Key);
    }
    for (const FName SourceId : Expired) ManaGenerationModifiers.Remove(SourceId);
}

bool UNSManaComponent::RestoreMana(const float NewMana,
    const bool bAllowDuringCombat)
{
    ANSBoardUnit* Unit = ResolveOwnerUnit();
    if (!bGameplayV2Enabled || !Unit || !Unit->HasAuthority() ||
        (bCombatActive && !bAllowDuringCombat))
    {
        return false;
    }

    const bool bWasFull = IsManaFull();
    SetCurrentMana(NewMana);
    if (!bWasFull && IsManaFull()) ManaFullEvent.Broadcast();
    return true;
}

bool UNSManaComponent::AddManaForTest(const float Amount)
{
    ANSBoardUnit* Unit = ResolveOwnerUnit();
    if (!bGameplayV2Enabled || !bCombatActive || !Unit ||
        !Unit->HasAuthority() || Amount <= 0.0f || IsManaFull())
    {
        return false;
    }
    AddMana(Amount);
    // A confirmed automatic cast may return CurrentMana to its original value;
    // true reports that the valid harness event was accepted, not merely a delta.
    return true;
}

void UNSManaComponent::AddMana(const float Amount)
{
    ANSBoardUnit* Unit = ResolveOwnerUnit();
    if (!bGameplayV2Enabled || !bCombatActive || !Unit || !Unit->HasAuthority() ||
        Amount <= 0.0f || IsManaFull())
    {
        return;
    }
    const bool bWasFull = IsManaFull();
    SetCurrentMana(CurrentMana + Amount);
    if (!bWasFull && IsManaFull())
    {
        ManaFullEvent.Broadcast();
        TryExecuteSpecial();
    }
}

void UNSManaComponent::SetCurrentMana(const float NewMana)
{
    const float Previous = CurrentMana;
    CurrentMana = FMath::Clamp(NewMana, 0.0f,
        NSGameplayV2Rules::CanonicalMaxMana);
    if (!FMath::IsNearlyEqual(Previous, CurrentMana))
        ManaChangedEvent.Broadcast(Previous, CurrentMana);
}

void UNSManaComponent::OnRep_CurrentMana(const float PreviousMana)
{
    if (!FMath::IsNearlyEqual(PreviousMana, CurrentMana))
        ManaChangedEvent.Broadcast(PreviousMana, CurrentMana);
    if (PreviousMana + KINDA_SMALL_NUMBER < ManaConfig.SpecialCost && IsManaFull())
        ManaFullEvent.Broadcast();
}

bool UNSManaComponent::TryExecuteSpecial()
{
    FNSVisualEffectScope PresentationScope(GetOwner());
    ANSBoardUnit* Unit = ResolveOwnerUnit();
    if (!bGameplayV2Enabled || !bCombatActive || bExecutingSpecial || !IsManaFull() ||
        !SpecialDefinition.IsValid() || !Unit || !Unit->HasAuthority())
    {
        return false;
    }

    SpecialLifecycleEvent.Broadcast(ENSGameplayV2SpecialLifecycle::Requested,
        SpecialDefinition.SpecialId, nullptr, 0.0f, TEXT("mana_full"));
    if (!SpecialAbilityStrategy.IsValid())
    {
        SpecialLifecycleEvent.Broadcast(ENSGameplayV2SpecialLifecycle::Rejected,
            SpecialDefinition.SpecialId, nullptr, 0.0f,
            TEXT("strategy_unavailable"));
        return false;
    }

    FNSGameplayV2SpecialPowerContext PowerContext;
    if (SpecialPowerContextProvider.IsBound())
        SpecialPowerContextProvider.Execute(Unit, PowerContext);
    const float ScaledValue = SpecialDefinition.ScalePrimaryValue(
        PowerContext.Scalar);

    FNSGameplayV2SpecialExecutionRequest Request;
    Request.Caster = Unit;
    Request.Definition = &SpecialDefinition;
    Request.PowerContext = PowerContext;
    Request.ScaledValue = ScaledValue;
    if (!SpecialAbilityStrategy->CanExecute(Request))
    {
        SpecialLifecycleEvent.Broadcast(ENSGameplayV2SpecialLifecycle::Rejected,
            SpecialDefinition.SpecialId, nullptr, 0.0f,
            TEXT("can_execute_false"));
        return false;
    }

    ANSBoardUnit* Target = SpecialAbilityStrategy->SelectTarget(Request);
    if (!Target)
    {
        SpecialLifecycleEvent.Broadcast(ENSGameplayV2SpecialLifecycle::Rejected,
            SpecialDefinition.SpecialId, nullptr, 0.0f,
            TEXT("target_unavailable"));
        return false; // Full Mana is intentionally retained.
    }

    TGuardValue<bool> ExecutingGuard(bExecutingSpecial, true);
    SpecialLifecycleEvent.Broadcast(ENSGameplayV2SpecialLifecycle::Started,
        SpecialDefinition.SpecialId, Target, 0.0f, TEXT("execute"));
    const float AppliedValue = SpecialAbilityStrategy->Execute(Request, *Target);
    if (AppliedValue <= 0.0f)
    {
        SpecialLifecycleEvent.Broadcast(ENSGameplayV2SpecialLifecycle::Rejected,
            SpecialDefinition.SpecialId, Target, 0.0f,
            TEXT("no_effect_applied"));
        return false; // Rejected casts never spend Mana.
    }

    SetCurrentMana(CurrentMana - ManaConfig.SpecialCost);
    SpecialConfirmedEvent.Broadcast(SpecialDefinition.SpecialId, Target,
        AppliedValue, PowerContext);
    SpecialLifecycleEvent.Broadcast(ENSGameplayV2SpecialLifecycle::Finished,
        SpecialDefinition.SpecialId, Target, AppliedValue, TEXT("confirmed"));
    return true;
}
