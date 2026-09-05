#pragma once

#include "CoreMinimal.h"
#include "Combat/NSCombatV2Types.h"
#include "Components/ActorComponent.h"
#include "NSStatusEffectComponent.generated.h"

class ANSBoardUnit;

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSStatusEffectComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSStatusEffectComponent();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

    bool ApplyStatus(const FNSStatusEffectDefinition& Definition,
        AActor* SourceActor = nullptr, const FGuid& SourceInstanceId = FGuid());
    bool ApplyStatusById(FName EffectId, AActor* SourceActor = nullptr,
        const FGuid& SourceInstanceId = FGuid());
    /**
     * Reuses the canonical status definition while allowing an ability's
     * data-driven tuning to override magnitude and/or duration. Negative
     * values preserve the catalog definition.
     */
    bool ApplyStatusByIdWithOverrides(FName EffectId, AActor* SourceActor,
        const FGuid& SourceInstanceId, float MagnitudeOverride = -1.0f,
        float DurationOverride = -1.0f);
    bool RemoveStatus(FName EffectId);
    void ClearAllStatuses();
    void OnCombatStart();
    void OnCombatEnd();
    void OnActionStarted();
    void OnActionExecuted();
    void OnDamageDealt(float EffectiveDamage);
    void OnDamageReceived(float EffectiveDamage);
    /** Accounts for aggregate shield consumed by damage without emitting status events. */
    void OnShieldAbsorbed(float Amount);
    void OnCritical();
    void OnOwnerDeath();

    bool HasStatus(ENSStatusEffectType Type) const;
    bool IsStunned() const { return HasStatus(ENSStatusEffectType::Stun); }
    bool IsMarked() const { return HasStatus(ENSStatusEffectType::Marked); }
    bool IsAttackSpeedSlowed() const
        { return HasStatus(ENSStatusEffectType::AttackSpeedSlow); }
    bool IsInvisible() const { return HasStatus(ENSStatusEffectType::Invisibility); }
    /** Immunity rejects negative status/control effects, never ordinary damage. */
    bool IsImmune() const { return HasStatus(ENSStatusEffectType::Immunity); }
    /** Central multiplier consumed by the unit's single incoming-damage pipeline. */
    float GetIncomingDamageMultiplier() const;
    float GetAttackMultiplier() const;
    float GetDefenseBonus() const;
    float GetAttackSpeedMultiplier() const;
    float GetMoveSpeedMultiplier() const;
    float GetBlindMissChance() const;
    AActor* GetValidTauntSource() const;
    bool RollOffensiveActionHit(FRandomStream& Random) const;
    const TArray<FNSActiveStatusEffect>& GetActiveStatuses() const { return ActiveStatuses; }

private:
    UPROPERTY(Transient) TArray<FNSActiveStatusEffect> ActiveStatuses;
    TWeakObjectPtr<ANSBoardUnit> OwnerUnit;

    ANSBoardUnit* ResolveOwnerUnit();
    void ProcessPeriodicEffect(FNSActiveStatusEffect& Effect);
    void ReleaseGrantedShield(const FNSActiveStatusEffect& Effect);
    void EmitStatusEvent(uint8 EventTypeValue, const FNSActiveStatusEffect& Effect) const;
};
