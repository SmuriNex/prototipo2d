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
    bool RemoveStatus(FName EffectId);
    void ClearAllStatuses();
    void OnCombatStart();
    void OnCombatEnd();
    void OnActionStarted();
    void OnActionExecuted();
    void OnDamageDealt(float EffectiveDamage);
    void OnDamageReceived(float EffectiveDamage);
    void OnCritical();
    void OnOwnerDeath();

    bool HasStatus(ENSStatusEffectType Type) const;
    bool IsStunned() const { return HasStatus(ENSStatusEffectType::Stun); }
    bool IsMarked() const { return HasStatus(ENSStatusEffectType::Marked); }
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
    void EmitStatusEvent(uint8 EventTypeValue, const FNSActiveStatusEffect& Effect) const;
};
