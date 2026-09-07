#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Combat/NSCombatEventTypes.h"
#include "Components/ActorComponent.h"
#include "GameplayV2/NSGameplayV2Types.h"
#include "NSGameplayV2CoordinatorComponent.generated.h"

class ANSBoardUnit;
class UNSCombatCoordinatorComponent;

/** The canonical faction-power identities used by the Gameplay V2 dispatcher. */
UENUM(BlueprintType)
enum class ENSGameplayV2FactionPower : uint8
{
    None,
    Pressure,
    Eternity,
    Equality,
    Fortune
};

/**
 * Phase 6C has no approved Eternity recipient rule yet. The selected value is
 * intentionally named as a prototype policy so it cannot be mistaken for final design.
 */
UENUM(BlueprintType)
enum class ENSEternityPrototypeRecipientPolicy : uint8
{
    StableFirstEligible
};

UENUM(BlueprintType)
enum class ENSGameplayV2FactionEventType : uint8
{
    PressureChanged,
    PressureReceiverChanged,
    EternitySoulGenerated,
    EternityRecipientChanged,
    EqualityReferenceChanged,
    EqualityModifierApplied,
    FortuneChanged,
    StateReset
};

/** Compact typed event for telemetry, tests and temporary UI. It is never a visual command. */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSGameplayV2FactionEvent
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) ENSGameplayV2FactionEventType Type =
        ENSGameplayV2FactionEventType::StateReset;
    UPROPERTY(BlueprintReadOnly) int32 PlayerIndex = INDEX_NONE;
    UPROPERTY(BlueprintReadOnly) ENSDeckTheme Faction = ENSDeckTheme::None;
    UPROPERTY(BlueprintReadOnly) FGuid UnitInstanceId;
    UPROPERTY(BlueprintReadOnly) float Value = 0.0f;
    UPROPERTY(BlueprintReadOnly) FString Context;
    UPROPERTY(BlueprintReadOnly) bool bGhostCombat = false;
};

/** Snapshot-friendly read model consumed by the temporary inspection/debug UI. */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSGameplayV2FactionDebugSnapshot
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) bool bRegistered = false;
    UPROPERTY(BlueprintReadOnly) int32 PlayerIndex = INDEX_NONE;
    UPROPERTY(BlueprintReadOnly) ENSDeckTheme Faction = ENSDeckTheme::None;
    UPROPERTY(BlueprintReadOnly) ENSGameplayV2FactionPower Power =
        ENSGameplayV2FactionPower::None;
    UPROPERTY(BlueprintReadOnly) int32 RoundNumber = 0;
    UPROPERTY(BlueprintReadOnly) bool bPreparationActive = false;
    UPROPERTY(BlueprintReadOnly) bool bCombatActive = false;
    /** Backward-compatible alias for the authoritative wallet value. */
    UPROPERTY(BlueprintReadOnly) int32 Gold = 0;
    UPROPERTY(BlueprintReadOnly) int32 RealGold = 0;
    UPROPERTY(BlueprintReadOnly) int32 TemporaryFortuneGoldBonus = 0;
    UPROPERTY(BlueprintReadOnly) int32 EffectiveGoldForFortune = 0;
    UPROPERTY(BlueprintReadOnly) float Pressure = 0.0f;
    UPROPERTY(BlueprintReadOnly) FGuid SelectedPressureReceiver;
    UPROPERTY(BlueprintReadOnly) FGuid ActivePressureReceiver;
    UPROPERTY(BlueprintReadOnly) int32 EternitySouls = 0;
    UPROPERTY(BlueprintReadOnly) FGuid EternityRecipient;
    UPROPERTY(BlueprintReadOnly) FGuid SelectedEqualityReference;
    UPROPERTY(BlueprintReadOnly) FGuid ActiveEqualityReference;
    UPROPERTY(BlueprintReadOnly) ENSGameplayV2Attribute EqualityStrongestAttribute =
        ENSGameplayV2Attribute::MaxHealth;
    UPROPERTY(BlueprintReadOnly) float EqualitySharedMagnitude = 0.0f;
    UPROPERTY(BlueprintReadOnly) float FortuneScalar = 1.0f;
    UPROPERTY(BlueprintReadOnly) int32 Revision = 0;
    UPROPERTY(BlueprintReadOnly) bool bGhostCombat = false;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FNSOnGameplayV2FactionEvent,
    const FNSGameplayV2FactionEvent&);

/**
 * Authoritative, event-driven Gameplay V2 faction-power coordinator.
 *
 * Ownership is registered explicitly by stable unit GUID. The component never infers a
 * player from Player/Enemy presentation teams, which is essential while scouting mirrors
 * another board. All faction modifiers use named replaceable Gameplay V2 layers.
 */
UCLASS(ClassGroup=(GameplayV2), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSGameplayV2CoordinatorComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSGameplayV2CoordinatorComponent();

    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    /** Establishes the only subscription to the existing typed combat event stream. */
    void BindCombatCoordinator(UNSCombatCoordinatorComponent* InCoordinator);
    void BindAdditionalCombatCoordinator(UNSCombatCoordinatorComponent* InCoordinator);
    void ClearAdditionalCombatCoordinators();

    void RegisterPlayer(int32 PlayerIndex, ENSDeckTheme Faction, int32 Gold);
    /** Value-copy of combat powers. Reserved identities never address a real wallet. */
    bool RegisterGhostPlayer(int32 SourcePlayerIndex, int32 GhostRuntimePlayerIndex,
        const TMap<FGuid, FGuid>& UnitIdRemap);
    bool UnregisterPlayer(int32 PlayerIndex);
    bool RegisterUnit(ANSBoardUnit* Unit, int32 OwnerPlayerIndex,
        ENSDeckTheme Faction);
    /** Convenience overload; ownership still comes from explicit fields on BoardUnit. */
    bool RegisterUnit(ANSBoardUnit* Unit);
    void UnregisterUnit(const FGuid& UnitInstanceId);
    void NotifyGoldChanged(int32 PlayerIndex, int32 NewGold);
    /**
     * Adds or replaces one named, combat-scoped Fortune-only Gold bonus.
     * The authoritative wallet is never mutated by this operation.
     */
    UFUNCTION(BlueprintCallable, Category = "Gameplay V2|Fortune")
    bool ApplyTemporaryFortuneGoldBonus(int32 PlayerIndex, FName SourceId,
        int32 Amount, float Duration);
    UFUNCTION(BlueprintCallable, Category = "Gameplay V2|Fortune")
    bool ClearTemporaryFortuneGoldBonus(int32 PlayerIndex, FName SourceId);
    /** Deterministic clock seam used both by the component tick and automation. */
    void AdvanceTemporaryFortuneBonusesForTest(float DeltaSeconds);
    void SetEternityPrototypeRecipientPolicy(
        ENSEternityPrototypeRecipientPolicy NewPolicy);
    ENSEternityPrototypeRecipientPolicy GetEternityPrototypeRecipientPolicy() const
        { return EternityRecipientPolicy; }

    void BeginPreparation(int32 RoundNumber);
    void BeginCombat(int32 RoundNumber);
    void EndCombat();
    void EndPlayerCombat(int32 PlayerIndex);
    void SetExternallyManagedCombatLifecycle(bool bManaged) { bExternallyManagedCombatLifecycle = bManaged; }
    void ResetMatch();

    bool TrySetPressureReceiver(int32 PlayerIndex, const FGuid& UnitInstanceId,
        FString& OutMessage);
    bool TrySetEqualityReference(int32 PlayerIndex, const FGuid& UnitInstanceId,
        FString& OutMessage);
    /** UI facade: the faction's data-table entry chooses the selector, not UI conditionals. */
    bool TrySelectLocalFactionPowerTarget(int32 PlayerIndex,
        ANSBoardUnit* SelectedUnit, FString& OutMessage);

    /** Supplies Pressure without assuming whether a special affects damage/heal/area/etc. */
    bool GetPressureSpecialContext(const ANSBoardUnit* Caster,
        FNSGameplayV2SpecialPowerContext& OutContext) const;
    /** Pressure is consumed only after the special system confirms an applied cast. */
    void NotifySpecialCastConfirmed(const ANSBoardUnit* Caster,
        const FNSGameplayV2SpecialPowerContext& Context);

    FNSGameplayV2FactionDebugSnapshot GetDebugSnapshot(int32 PlayerIndex) const;
    bool TryGetDebugSnapshot(int32 PlayerIndex,
        FNSGameplayV2FactionDebugSnapshot& OutSnapshot) const;
    FString GetDebugText(int32 PlayerIndex) const;
    FNSOnGameplayV2FactionEvent& OnFactionEvent() { return FactionEvent; }

    int32 GetRegisteredUnitCountForTest() const;
    float EvaluateFortuneScalarForTest(int32 Gold) const;
    bool IsUnitRegisteredForPlayerForTest(const FGuid& UnitInstanceId,
        int32 PlayerIndex) const;

private:
    struct FUnitRegistration
    {
        TWeakObjectPtr<ANSBoardUnit> Unit;
        int32 OwnerPlayerIndex = INDEX_NONE;
        ENSDeckTheme Faction = ENSDeckTheme::None;
        FDelegateHandle SpecialConfirmedHandle;
    };

    struct FPlayerRuntimeState
    {
        struct FTemporaryFortuneGoldBonus
        {
            int32 Amount = 0;
            float RemainingDuration = 0.0f;
        };

        int32 PlayerIndex = INDEX_NONE;
        ENSDeckTheme Faction = ENSDeckTheme::None;
        ENSGameplayV2FactionPower Power = ENSGameplayV2FactionPower::None;
        int32 Gold = 0;
        int32 RoundNumber = 0;
        bool bPreparationActive = false;
        bool bCombatActive = false;
        float Pressure = 0.0f;
        FGuid SelectedPressureReceiver;
        FGuid ActivePressureReceiver;
        int32 EternitySouls = 0;
        FGuid EternityRecipient;
        FGuid SelectedEqualityReference;
        FGuid ActiveEqualityReference;
        ENSGameplayV2Attribute EqualityStrongestAttribute =
            ENSGameplayV2Attribute::MaxHealth;
        float EqualitySharedMagnitude = 0.0f;
        float FortuneScalar = 1.0f;
        int32 TemporaryFortuneGoldBonus = 0;
        int32 EffectiveGoldForFortune = 0;
        TMap<FName, FTemporaryFortuneGoldBonus> TemporaryFortuneGoldBonuses;
        int32 Revision = 0;
        bool bGhostCombat = false;
        TSet<FGuid> ProcessedDeathsThisCombat;
    };

    using FCombatEventHandler = void (UNSGameplayV2CoordinatorComponent::*)(
        FPlayerRuntimeState&, const FNSCombatRuntimeEvent&);
    using FLifecycleHandler = void (UNSGameplayV2CoordinatorComponent::*)(
        FPlayerRuntimeState&);
    using FSelectionHandler = bool (UNSGameplayV2CoordinatorComponent::*)(
        FPlayerRuntimeState&, const FGuid&, FString&);
    using FRefreshHandler = void (UNSGameplayV2CoordinatorComponent::*)(
        FPlayerRuntimeState&);

    struct FPowerDefinition
    {
        ENSGameplayV2FactionPower Power = ENSGameplayV2FactionPower::None;
        FCombatEventHandler CombatEventHandler = nullptr;
        FLifecycleHandler PreparationHandler = nullptr;
        FLifecycleHandler CombatBeginHandler = nullptr;
        FLifecycleHandler CombatEndHandler = nullptr;
        FSelectionHandler SelectionHandler = nullptr;
        FRefreshHandler GoldChangedHandler = nullptr;
        FRefreshHandler UnitChangedHandler = nullptr;
    };

    void BuildPowerDefinitions();
    const FPowerDefinition* FindDefinition(ENSDeckTheme Faction) const;
    const FPowerDefinition* FindDefinition(ENSGameplayV2FactionPower Power) const;
    void HandleCombatEvent(const FNSCombatRuntimeEvent& Event);
    void DispatchLifecycle(FPlayerRuntimeState& State,
        FLifecycleHandler FPowerDefinition::* HandlerMember);
    void GetSortedPlayerIndices(TArray<int32>& OutPlayerIndices) const;
    void PruneInvalidUnits();

    bool ValidateSelectableUnit(const FPlayerRuntimeState& State,
        const FGuid& UnitInstanceId, FString& OutMessage) const;
    bool ValidateStoredSelection(const FPlayerRuntimeState& State,
        const FGuid& UnitInstanceId) const;
    FUnitRegistration* FindUnitRegistration(const FGuid& UnitInstanceId);
    const FUnitRegistration* FindUnitRegistration(const FGuid& UnitInstanceId) const;
    ANSBoardUnit* ResolveUnit(const FGuid& UnitInstanceId) const;
    void GetEligibleUnits(const FPlayerRuntimeState& State,
        TArray<ANSBoardUnit*>& OutUnits, const FGuid& ExcludedId = FGuid()) const;

    void HandlePressureCombatEvent(FPlayerRuntimeState& State,
        const FNSCombatRuntimeEvent& Event);
    void HandleEternityCombatEvent(FPlayerRuntimeState& State,
        const FNSCombatRuntimeEvent& Event);
    void PreparePressure(FPlayerRuntimeState& State);
    void BeginPressureCombat(FPlayerRuntimeState& State);
    void EndPressureCombat(FPlayerRuntimeState& State);
    void PrepareEternity(FPlayerRuntimeState& State);
    void BeginEternityCombat(FPlayerRuntimeState& State);
    void EndEternityCombat(FPlayerRuntimeState& State);
    void PrepareEquality(FPlayerRuntimeState& State);
    void BeginEqualityCombat(FPlayerRuntimeState& State);
    void EndEqualityCombat(FPlayerRuntimeState& State);
    void PrepareFortune(FPlayerRuntimeState& State);
    void BeginFortuneCombat(FPlayerRuntimeState& State);
    void EndFortuneCombat(FPlayerRuntimeState& State);
    bool SelectPressureReceiver(FPlayerRuntimeState& State, const FGuid& UnitId,
        FString& OutMessage);
    bool SelectEqualityReference(FPlayerRuntimeState& State, const FGuid& UnitId,
        FString& OutMessage);
    void RefreshEquality(FPlayerRuntimeState& State);
    void RefreshFortune(FPlayerRuntimeState& State);
    void RefreshEternity(FPlayerRuntimeState& State);

    ENSGameplayV2Attribute FindStrongestEqualityAttribute(
        const ANSBoardUnit& Reference, float& OutNormalizedMagnitude) const;
    FNSGameplayV2StatModifier MakeEqualityModifier(
        ENSGameplayV2Attribute Attribute, float RawReferenceValue,
        float& OutSharedMagnitude) const;
    FNSGameplayV2StatModifier MakeEternityModifier(int32 Souls) const;
    FNSGameplayV2StatModifier MakeFortuneModifier(float Scalar) const;
    FGuid SelectEternityRecipient(const FPlayerRuntimeState& State,
        const FGuid& DeadUnitId) const;
    float EvaluateFortuneScalar(int32 Gold) const;
    int32 CalculateTemporaryFortuneGoldBonus(
        const FPlayerRuntimeState& State) const;
    int32 CalculateEffectiveGoldForFortune(
        const FPlayerRuntimeState& State) const;
    void ClearTemporaryFortuneBonuses(FPlayerRuntimeState& State);
    void UpdateTemporaryFortuneTickState();

    void ClearModifierForPlayer(const FPlayerRuntimeState& State, FName SourceId);
    void ClearAllFactionModifiersForUnit(ANSBoardUnit& Unit) const;
    void TouchState(FPlayerRuntimeState& State, ENSGameplayV2FactionEventType Type,
        const FGuid& UnitId = FGuid(), float Value = 0.0f,
        const FString& Context = FString());

    TWeakObjectPtr<UNSCombatCoordinatorComponent> CombatCoordinator;
    FDelegateHandle CombatEventHandle;
    TArray<TWeakObjectPtr<UNSCombatCoordinatorComponent>> AdditionalCoordinators;
    TArray<FDelegateHandle> AdditionalEventHandles;
    TMap<FGuid, FUnitRegistration> UnitRegistry;
    TMap<int32, FPlayerRuntimeState> PlayerStates;
    TMap<ENSDeckTheme, FPowerDefinition> PowerDefinitionsByFaction;
    TMap<ENSGameplayV2FactionPower, FPowerDefinition> PowerDefinitionsByKind;
    FNSOnGameplayV2FactionEvent FactionEvent;
    ENSEternityPrototypeRecipientPolicy EternityRecipientPolicy =
        ENSEternityPrototypeRecipientPolicy::StableFirstEligible;
    int32 CurrentRoundNumber = 0;
    bool bPreparationActive = false;
    bool bCombatActive = false;
    bool bExternallyManagedCombatLifecycle = false;
};
