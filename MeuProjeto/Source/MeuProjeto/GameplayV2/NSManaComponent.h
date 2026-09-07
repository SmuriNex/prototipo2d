#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayV2/NSGameplayV2Types.h"
#include "NSManaComponent.generated.h"

class ANSBoardUnit;
class INSGameplayV2SpecialAbilityStrategy;

DECLARE_MULTICAST_DELEGATE_TwoParams(FNSOnGameplayV2ManaChanged, float, float);
DECLARE_MULTICAST_DELEGATE(FNSOnGameplayV2ManaFull);
DECLARE_MULTICAST_DELEGATE_FourParams(FNSOnGameplayV2SpecialConfirmed,
    FName, ANSBoardUnit*, float, const FNSGameplayV2SpecialPowerContext&);
DECLARE_MULTICAST_DELEGATE_FiveParams(FNSOnGameplayV2SpecialLifecycle,
    ENSGameplayV2SpecialLifecycle, FName, ANSBoardUnit*, float, const FString&);
DECLARE_DELEGATE_TwoParams(FNSBuildGameplayV2SpecialPowerContext,
    const ANSBoardUnit*, FNSGameplayV2SpecialPowerContext&);

/** Authoritative, presentation-independent Mana and prototype-special state. */
UCLASS(ClassGroup=(GameplayV2), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSManaComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSManaComponent();

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void Configure(const FNSManaConfig& InConfig,
        const FNSPrototypeSpecialDefinition& InSpecialDefinition,
        TSharedPtr<INSGameplayV2SpecialAbilityStrategy> InStrategy = nullptr);
    void SetSpecialAbilityStrategy(
        TSharedPtr<INSGameplayV2SpecialAbilityStrategy> InStrategy);
    void DisableGameplayV2();
    void BeginCombat();
    void EndCombat();
    void ResetForPreparation();
    void AdvanceCombatStep(float DeltaSeconds);

    /** Called once after a BasicAttack applied at least one valid hit. */
    void NotifyBasicAttackApplied(float AppliedValue);
    /** Called for each direct, positive-durability hit received by the owner. */
    void NotifyDirectHitTaken(float AppliedDamage);
    /** Event-driven reevaluation point for target/status/position changes. */
    bool TryExecuteSpecial();
    /** Public semantic alias used by coordinators when relevant combat state changes. */
    bool RequestSpecialReevaluation() { return TryExecuteSpecial(); }

    /**
     * Authoritative snapshot restore. Combat mutation must be explicitly opted into;
     * restoring never executes a special as a side effect.
     */
    bool RestoreMana(float NewMana, bool bAllowDuringCombat = false);
    /** Harness-only event path: obeys normal combat rules and may auto-cast at full Mana. */
    bool AddManaForTest(float Amount);

    void SetSpecialPowerContextProvider(
        FNSBuildGameplayV2SpecialPowerContext InProvider)
    {
        SpecialPowerContextProvider = MoveTemp(InProvider);
    }
    void ClearSpecialPowerContextProvider() { SpecialPowerContextProvider.Unbind(); }

    bool SetManaGenerationModifier(FName SourceId,
        const FNSGameplayV2ManaGenerationModifier& Modifier);
    bool ClearManaGenerationModifier(FName SourceId);
    int32 ClearManaGenerationModifiersBySourcePrefix(
        const FString& SourcePrefix);
    void ClearAllManaGenerationModifiers();
    bool HasManaGenerationModifier(FName SourceId) const;

    float GetCurrentMana() const { return CurrentMana; }
    float GetMaxMana() const { return ManaConfig.MaxMana; }
    float GetNormalizedMana() const
    {
        return ManaConfig.MaxMana > 0.0f ? CurrentMana / ManaConfig.MaxMana : 0.0f;
    }
    /** Compatibility alias for callers that prefer noun-first naming. */
    float GetManaNormalized() const { return GetNormalizedMana(); }
    bool IsManaFull() const
    {
        return CurrentMana + KINDA_SMALL_NUMBER >= ManaConfig.SpecialCost;
    }
    bool IsCombatActive() const { return bCombatActive; }
    bool IsGameplayV2Enabled() const { return bGameplayV2Enabled; }
    const FNSManaConfig& GetManaConfig() const { return ManaConfig; }
    const FNSPrototypeSpecialDefinition& GetSpecialDefinition() const
    {
        return SpecialDefinition;
    }

    FNSOnGameplayV2ManaChanged& OnManaChanged() { return ManaChangedEvent; }
    FNSOnGameplayV2ManaFull& OnManaFull() { return ManaFullEvent; }
    FNSOnGameplayV2SpecialConfirmed& OnSpecialConfirmed()
    {
        return SpecialConfirmedEvent;
    }
    FNSOnGameplayV2SpecialLifecycle& OnSpecialLifecycle()
    {
        return SpecialLifecycleEvent;
    }

private:
    UPROPERTY(ReplicatedUsing=OnRep_CurrentMana, Transient)
    float CurrentMana = 0.0f;

    UPROPERTY(Replicated, Transient)
    FNSManaConfig ManaConfig;

    UPROPERTY(Replicated, Transient)
    FNSPrototypeSpecialDefinition SpecialDefinition;

    UPROPERTY(Replicated, Transient)
    bool bGameplayV2Enabled = false;

    bool bCombatActive = false;
    bool bExecutingSpecial = false;
    float PassiveRegenAccumulator = 0.0f;
    TWeakObjectPtr<ANSBoardUnit> OwnerUnit;
    FNSBuildGameplayV2SpecialPowerContext SpecialPowerContextProvider;
    FNSOnGameplayV2ManaChanged ManaChangedEvent;
    FNSOnGameplayV2ManaFull ManaFullEvent;
    FNSOnGameplayV2SpecialConfirmed SpecialConfirmedEvent;
    FNSOnGameplayV2SpecialLifecycle SpecialLifecycleEvent;
    TSharedPtr<INSGameplayV2SpecialAbilityStrategy> SpecialAbilityStrategy;
    TMap<FName, FNSGameplayV2ManaGenerationModifier> ManaGenerationModifiers;

    ANSBoardUnit* ResolveOwnerUnit();
    void AddMana(float Amount);
    void SetCurrentMana(float NewMana);
    float ResolveManaGenerationMultiplier(bool bAttack, bool bHitTaken,
        bool bPassive) const;
    void AdvanceManaGenerationModifiers(float DeltaSeconds);

    UFUNCTION()
    void OnRep_CurrentMana(float PreviousMana);
};
