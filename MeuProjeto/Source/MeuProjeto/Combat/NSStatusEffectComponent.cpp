#include "Combat/NSStatusEffectComponent.h"

#include "Combat/NSCombatDataSubsystem.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Units/NSBoardUnit.h"
#include "Visual/NSVisualEffectSubsystem.h"

UNSStatusEffectComponent::UNSStatusEffectComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

ANSBoardUnit* UNSStatusEffectComponent::ResolveOwnerUnit()
{
    if (!OwnerUnit.IsValid()) OwnerUnit = Cast<ANSBoardUnit>(GetOwner());
    return OwnerUnit.Get();
}

void UNSStatusEffectComponent::TickComponent(const float DeltaTime,
    const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    ANSBoardUnit* Unit = ResolveOwnerUnit();
    if (!Unit || !Unit->IsUnitAlive())
    {
        ActiveStatuses.Reset();
        SetComponentTickEnabled(false);
        return;
    }
    if (!Unit->HasAuthority()) return;

    for (int32 Index = ActiveStatuses.Num() - 1; Index >= 0; --Index)
    {
        if (!ActiveStatuses.IsValidIndex(Index)) continue;
        const FName EffectId = ActiveStatuses[Index].EffectId;
        if (ActiveStatuses[Index].EffectType == ENSStatusEffectType::Taunt &&
            (!ActiveStatuses[Index].SourceActor.IsValid() ||
                !Cast<ANSBoardUnit>(ActiveStatuses[Index].SourceActor.Get()) ||
                !Cast<ANSBoardUnit>(ActiveStatuses[Index].SourceActor.Get())->IsUnitAlive()))
        {
            EmitStatusEvent(static_cast<uint8>(ENSVisualGameplayEventType::StatusRemoved),
                ActiveStatuses[Index]);
            ActiveStatuses.RemoveAt(Index);
            continue;
        }
        if (ActiveStatuses[Index].TickInterval > 0.0f)
        {
            ActiveStatuses[Index].TimeUntilTick -= DeltaTime;
            while (ActiveStatuses.IsValidIndex(Index) &&
                ActiveStatuses[Index].EffectId == EffectId &&
                ActiveStatuses[Index].TimeUntilTick <= 0.0f &&
                ActiveStatuses[Index].RemainingDuration > 0.0f)
            {
                const float TickInterval = ActiveStatuses[Index].TickInterval;
                ProcessPeriodicEffect(ActiveStatuses[Index]);

                // Periodic damage can kill the owner. Death clears all statuses,
                // invalidating both the index and the reference passed above.
                if (!ActiveStatuses.IsValidIndex(Index) ||
                    ActiveStatuses[Index].EffectId != EffectId ||
                    !Unit->IsUnitAlive())
                {
                    break;
                }
                ActiveStatuses[Index].TimeUntilTick += TickInterval;
            }
        }
        if (!ActiveStatuses.IsValidIndex(Index) ||
            ActiveStatuses[Index].EffectId != EffectId)
        {
            continue;
        }
        ActiveStatuses[Index].RemainingDuration -= DeltaTime;
        if (ActiveStatuses[Index].RemainingDuration <= 0.0f)
        {
            EmitStatusEvent(static_cast<uint8>(ENSVisualGameplayEventType::StatusRemoved),
                ActiveStatuses[Index]);
            ActiveStatuses.RemoveAt(Index);
        }
    }
    if (ActiveStatuses.IsEmpty()) SetComponentTickEnabled(false);
}

bool UNSStatusEffectComponent::ApplyStatusById(const FName EffectId,
    AActor* SourceActor, const FGuid& SourceInstanceId)
{
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSCombatDataSubsystem* Data = GameInstance
        ? GameInstance->GetSubsystem<UNSCombatDataSubsystem>() : nullptr;
    const FNSStatusEffectDefinition* Definition = Data ? Data->FindStatusEffect(EffectId) : nullptr;
    return Definition && ApplyStatus(*Definition, SourceActor, SourceInstanceId);
}

bool UNSStatusEffectComponent::ApplyStatus(const FNSStatusEffectDefinition& Definition,
    AActor* SourceActor, const FGuid& SourceInstanceId)
{
    ANSBoardUnit* Unit = ResolveOwnerUnit();
    if (!Unit || !Unit->IsUnitAlive() || !Definition.IsValid()) return false;
    const int32 ExistingIndex = ActiveStatuses.IndexOfByPredicate([&Definition](const FNSActiveStatusEffect& Active)
    {
        return Active.EffectId == Definition.EffectId;
    });
    bool bStackChanged = false;
    if (ExistingIndex != INDEX_NONE)
    {
        FNSActiveStatusEffect& Existing = ActiveStatuses[ExistingIndex];
        switch (Definition.StackPolicy)
        {
        case ENSStatusStackPolicy::RefreshDuration:
            Existing.RemainingDuration = Definition.Duration;
            break;
        case ENSStatusStackPolicy::StackIntensity:
            if (Existing.CurrentStacks < Definition.MaxStacks)
            {
                ++Existing.CurrentStacks;
                bStackChanged = true;
            }
            Existing.RemainingDuration = Definition.Duration;
            break;
        case ENSStatusStackPolicy::ReplaceIfStronger:
            if (Definition.Magnitude > Existing.Magnitude ||
                (FMath::IsNearlyEqual(Definition.Magnitude, Existing.Magnitude) &&
                    Definition.SecondaryMagnitude > Existing.SecondaryMagnitude))
            {
                Existing.Magnitude = Definition.Magnitude;
                Existing.SecondaryMagnitude = Definition.SecondaryMagnitude;
                Existing.SourceActor = SourceActor;
                Existing.SourceInstanceId = SourceInstanceId;
            }
            Existing.RemainingDuration = FMath::Max(Existing.RemainingDuration, Definition.Duration);
            break;
        }
        EmitStatusEvent(static_cast<uint8>(bStackChanged
            ? ENSVisualGameplayEventType::StatusStackChanged
            : ENSVisualGameplayEventType::StatusApplied), Existing);
        // A StackIntensity shield grants one charge per actual stack. A
        // reapplication at MaxStacks may refresh duration, but must not mint
        // shield value without increasing the represented gameplay stack.
        const bool bShouldGrantShield =
            Definition.EffectType == ENSStatusEffectType::Shield &&
            (Definition.StackPolicy != ENSStatusStackPolicy::StackIntensity ||
                bStackChanged);
        if (bShouldGrantShield)
        {
            const float Amount = Definition.MagnitudeMode == ENSStatusMagnitudeMode::PercentMaxHealth
                ? Unit->GetMaxHealth() * Definition.Magnitude : Definition.Magnitude;
            Unit->ApplyShield(Amount);
        }
        SetComponentTickEnabled(true);
        return true;
    }

    FNSActiveStatusEffect& Active = ActiveStatuses.Emplace_GetRef();
    Active.EffectId = Definition.EffectId;
    Active.DisplayName = Definition.DisplayName;
    Active.EffectType = Definition.EffectType;
    Active.bPositive = Definition.bPositive;
    Active.RemainingDuration = Definition.Duration;
    Active.CurrentStacks = 1;
    Active.MaxStacks = Definition.MaxStacks;
    Active.Magnitude = Definition.Magnitude;
    Active.SecondaryMagnitude = Definition.SecondaryMagnitude;
    Active.TickInterval = Definition.TickInterval;
    Active.TimeUntilTick = Definition.TickInterval;
    Active.MagnitudeMode = Definition.MagnitudeMode;
    Active.SourceActor = SourceActor;
    Active.SourceInstanceId = SourceInstanceId;
    Active.VisualId = Definition.VisualId;
    if (Definition.EffectType == ENSStatusEffectType::Shield)
    {
        const float Amount = Definition.MagnitudeMode == ENSStatusMagnitudeMode::PercentMaxHealth
            ? Unit->GetMaxHealth() * Definition.Magnitude : Definition.Magnitude;
        Unit->ApplyShield(Amount);
    }
    EmitStatusEvent(static_cast<uint8>(ENSVisualGameplayEventType::StatusApplied), Active);
    SetComponentTickEnabled(true);
    return true;
}

bool UNSStatusEffectComponent::RemoveStatus(const FName EffectId)
{
    const int32 Index = ActiveStatuses.IndexOfByPredicate([EffectId](const FNSActiveStatusEffect& Active)
    {
        return Active.EffectId == EffectId;
    });
    if (Index == INDEX_NONE) return false;
    EmitStatusEvent(static_cast<uint8>(ENSVisualGameplayEventType::StatusRemoved), ActiveStatuses[Index]);
    ActiveStatuses.RemoveAt(Index);
    if (ActiveStatuses.IsEmpty()) SetComponentTickEnabled(false);
    return true;
}

void UNSStatusEffectComponent::ClearAllStatuses()
{
    for (const FNSActiveStatusEffect& Effect : ActiveStatuses)
        EmitStatusEvent(static_cast<uint8>(ENSVisualGameplayEventType::StatusRemoved), Effect);
    ActiveStatuses.Reset();
    SetComponentTickEnabled(false);
}

void UNSStatusEffectComponent::OnCombatStart() { ClearAllStatuses(); }
void UNSStatusEffectComponent::OnCombatEnd() { ClearAllStatuses(); }
void UNSStatusEffectComponent::OnActionStarted() {}

void UNSStatusEffectComponent::OnActionExecuted()
{
    ANSBoardUnit* Unit = ResolveOwnerUnit();
    if (!Unit) return;
    for (FNSActiveStatusEffect& Effect : ActiveStatuses)
    {
        if (Effect.EffectType == ENSStatusEffectType::Bleed)
        {
            Unit->ReceiveStatusDamage(Effect.Magnitude * Effect.CurrentStacks,
                Effect.SourceActor.Get());
        }
    }
}

void UNSStatusEffectComponent::OnDamageDealt(const float EffectiveDamage) { (void)EffectiveDamage; }
void UNSStatusEffectComponent::OnDamageReceived(const float EffectiveDamage) { (void)EffectiveDamage; }
void UNSStatusEffectComponent::OnCritical() {}
void UNSStatusEffectComponent::OnOwnerDeath() { ClearAllStatuses(); }

bool UNSStatusEffectComponent::HasStatus(const ENSStatusEffectType Type) const
{
    return ActiveStatuses.ContainsByPredicate([Type](const FNSActiveStatusEffect& Active)
    {
        return Active.EffectType == Type && Active.RemainingDuration > 0.0f;
    });
}

float UNSStatusEffectComponent::GetAttackMultiplier() const
{
    float Result = 1.0f;
    for (const FNSActiveStatusEffect& Effect : ActiveStatuses)
        if (Effect.EffectType == ENSStatusEffectType::Fortified)
            Result *= 1.0f + Effect.Magnitude * Effect.CurrentStacks;
    return Result;
}

float UNSStatusEffectComponent::GetDefenseBonus() const
{
    float Result = 0.0f;
    for (const FNSActiveStatusEffect& Effect : ActiveStatuses)
        if (Effect.EffectType == ENSStatusEffectType::Fortified)
            Result += Effect.SecondaryMagnitude * Effect.CurrentStacks;
    return Result;
}

float UNSStatusEffectComponent::GetAttackSpeedMultiplier() const
{
    float Result = 1.0f;
    for (const FNSActiveStatusEffect& Effect : ActiveStatuses)
        if (Effect.EffectType == ENSStatusEffectType::Accelerated)
            Result *= 1.0f + Effect.Magnitude * Effect.CurrentStacks;
    return Result;
}

float UNSStatusEffectComponent::GetMoveSpeedMultiplier() const
{
    float Result = 1.0f;
    for (const FNSActiveStatusEffect& Effect : ActiveStatuses)
    {
        if (Effect.EffectType == ENSStatusEffectType::Agile)
            Result *= 1.0f + Effect.Magnitude * Effect.CurrentStacks;
        else if (Effect.EffectType == ENSStatusEffectType::Slow)
            Result *= FMath::Max(0.0f, 1.0f - Effect.Magnitude * Effect.CurrentStacks);
    }
    return Result;
}

float UNSStatusEffectComponent::GetBlindMissChance() const
{
    float Result = 0.0f;
    for (const FNSActiveStatusEffect& Effect : ActiveStatuses)
        if (Effect.EffectType == ENSStatusEffectType::Blind)
            Result = FMath::Max(Result, Effect.Magnitude * Effect.CurrentStacks);
    return FMath::Clamp(Result, 0.0f, 1.0f);
}

AActor* UNSStatusEffectComponent::GetValidTauntSource() const
{
    for (const FNSActiveStatusEffect& Effect : ActiveStatuses)
    {
        ANSBoardUnit* Source = Effect.EffectType == ENSStatusEffectType::Taunt
            ? Cast<ANSBoardUnit>(Effect.SourceActor.Get()) : nullptr;
        if (Source && Source->IsUnitAlive()) return Source;
    }
    return nullptr;
}

bool UNSStatusEffectComponent::RollOffensiveActionHit(FRandomStream& Random) const
{
    return Random.FRand() >= GetBlindMissChance();
}

void UNSStatusEffectComponent::ProcessPeriodicEffect(FNSActiveStatusEffect& Effect)
{
    ANSBoardUnit* Unit = ResolveOwnerUnit();
    if (!Unit) return;
    const float Amount = Effect.MagnitudeMode == ENSStatusMagnitudeMode::PercentMaxHealth
        ? Unit->GetMaxHealth() * Effect.Magnitude : Effect.Magnitude;
    switch (Effect.EffectType)
    {
    case ENSStatusEffectType::Regeneration:
        Unit->HealUnit(Amount * Effect.CurrentStacks,
            Cast<ANSBoardUnit>(Effect.SourceActor.Get()));
        break;
    case ENSStatusEffectType::Burn:
    case ENSStatusEffectType::Poison:
        Unit->ReceiveStatusDamage(Amount * Effect.CurrentStacks, Effect.SourceActor.Get());
        break;
    default:
        break;
    }
}

void UNSStatusEffectComponent::EmitStatusEvent(const uint8 EventTypeValue,
    const FNSActiveStatusEffect& Effect) const
{
    ANSBoardUnit* Unit = OwnerUnit.Get();
    UNSVisualEffectSubsystem* Visuals = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr;
    if (!Visuals || !Unit) return;
    FNSVisualGameplayEvent Event;
    Event.Type = static_cast<ENSVisualGameplayEventType>(EventTypeValue);
    Event.EntityInstanceId = Unit->GetSourceCardInstanceId();
    Event.VisualId = Effect.VisualId;
    Event.BoardPosition = FVector2D(Unit->GetVisualColumn(), Unit->GetVisualRow());
    Event.Value = Effect.Magnitude;
    Event.Context = Effect.DisplayName;
    Visuals->EmitGameplayEvent(Event);
    if (UNSCombatCoordinatorComponent* Coordinator =
        Unit->GetCombatCoordinator())
    {
        const ENSVisualGameplayEventType EventType =
            static_cast<ENSVisualGameplayEventType>(EventTypeValue);
        const bool bApplied = EventType == ENSVisualGameplayEventType::StatusApplied ||
            EventType == ENSVisualGameplayEventType::StatusStackChanged;
        Coordinator->NotifyStatus(Cast<ANSBoardUnit>(Effect.SourceActor.Get()),
            Unit, Effect.EffectId, bApplied,
            Effect.Magnitude * static_cast<float>(Effect.CurrentStacks));
    }
    const ENSVisualEffectType Type = Effect.bPositive ? ENSVisualEffectType::Buff
        : ENSVisualEffectType::Area;
    Visuals->EmitNamed(Effect.VisualId, Type, Event.BoardPosition, Event.BoardPosition,
        0.45f, 0.0f, FMath::Max(0.5f, static_cast<float>(Effect.CurrentStacks)));
}
