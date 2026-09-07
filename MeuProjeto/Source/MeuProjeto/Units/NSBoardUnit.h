#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "GameplayV2/NSGameplayV2Types.h"
#include "GameFramework/Actor.h"
#include "NSBoardUnit.generated.h"

class UNSCombatCoordinatorComponent;
class UNSBoardUnitVisualComponent;
class UNSPrototypePrimitiveUnitComponent;
class UNSStatusEffectComponent;
class UNSManaComponent;
class USceneComponent;
enum class ENSVisualGameplayEventType : uint8;

UENUM(BlueprintType)
enum class ENSBoardUnitTeam : uint8
{
    Player,
    Enemy
};

UENUM(BlueprintType)
enum class ENSBoardUnitKind : uint8
{
    Soldier,
    Warrior,
    Enemy
};

/**
 * Participation in persistent/systemic army rules is independent from the
 * combat body kind. Summons still move, attack, defend and can be targeted,
 * while this single category keeps them out of roster systems.
 */
UENUM(BlueprintType)
enum class ENSCombatEntityCategory : uint8
{
    RosterUnit,
    NonRosterSummon
};

UCLASS()
class MEUPROJETO_API ANSBoardUnit : public AActor
{
    GENERATED_BODY()

public:
    ANSBoardUnit();

    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void InitializeUnit(ENSBoardUnitKind NewKind, ENSBoardUnitTeam NewTeam,
        int32 NewRow, int32 NewColumn, int32 NewVariant = 1, int32 NewLevel = 1,
        int32 NewStackCount = 1, FName NewVisualId = NAME_None,
        ENSCardAbility NewAbility = ENSCardAbility::None, FGuid NewSourceCardInstanceId = FGuid(),
        FName NewCardId = NAME_None, FName NewSpecializationId = NAME_None,
        bool bNewSpecializationChosen = false);
    UFUNCTION(BlueprintCallable, Category = "Board Unit")
    void SetStackCount(int32 NewStackCount, bool bRestoreHealth = true);
    void SetBaseStatMultiplier(float NewMultiplier);
    void ConfigureFormation(int32 NewFormationIndex, int32 NewFormationCount);
    bool UpgradeToLevel(int32 NewLevel);
    bool ChooseSpecialization(FName NewSpecializationId);
    void RestoreLevelForTransaction(int32 PreviousLevel);
    void ForceNextUpgradeFailureForTest() { bForceNextUpgradeFailureForTest = true; }
    void SetGridCell(int32 NewRow, int32 NewColumn);
    void SetCombatCoordinator(UNSCombatCoordinatorComponent* Coordinator);
    void SetCombatEntityCategory(ENSCombatEntityCategory NewCategory);
    /**
     * Places a transient combat entity around its summoner before registration.
     * Persistent roster/grid ownership is deliberately untouched.
     */
    bool SetTransientCombatSpawnPosition(const FVector2D& NewPosition);
    void BeginAutoCombat();
    void EndAutoCombat();
    void ResetForPreparation();
    void ReceiveUnitDamage(float Damage, ANSBoardUnit* DamageSource, bool bCritical = false);
    void ReceiveStatusDamage(float Damage, AActor* StatusSource = nullptr);
    float ReceiveV2ActionDamage(float RawDamage, ANSBoardUnit* DamageSource,
        bool bCritical, float MaxDefenseReduction,
        ENSGameplayV2DamageKind DamageKind = ENSGameplayV2DamageKind::BasicAttack,
        float DefenseIgnoreFraction = 0.0f);
    /** One normal deterministic crit roll followed by authoritative Special damage. */
    float DealGameplayV2SpecialDamage(ANSBoardUnit* Target, float RawDamage,
        bool bCanCritical, float DefenseIgnoreFraction = 0.0f);
    void HealUnit(float Amount, ANSBoardUnit* HealingSource = nullptr);
    void ApplyShield(float Amount);
    /** Removes only a numeric shield contribution; status ownership stays unchanged. */
    float RemoveShieldAmount(float Amount);
    /** Removes numeric Shield and its status representation as one atomic special effect. */
    float RemoveCurrentShield();
    void NotifyBaseUpgradeVisualEvent() const;
    void ApplyTemporaryBuff(float MoveMultiplier, float AttackIntervalMultiplier,
        float Duration, float MaxHealthDrainPerSecond = 0.0f);
    void ApplyPermanentAttackMultiplier(float Multiplier);
    void QueueNextCombatAttackMultiplier(float Multiplier);
    void SetNonLethalCombatDrain(float MaxHealthRatioPerSecond);
    bool ApplyPermanentBuff(const FNSBuffInstance& Buff);
    void RestorePermanentBuffs(const TArray<FNSBuffInstance>& Buffs);
    void ClearPermanentBuffs();
    FNSResolvedUnitStats GetResolvedStats() const;
    void GetInspectionBuffs(TArray<FNSBuffInstance>& OutBuffs) const;
    void ApplyCombatDebuff(float MoveMultiplier, float AttackIntervalMultiplier, float Duration);
    // Modificadores temporários de alcance permanecem separados de velocidade e ataque.
    void ApplyCombatRangeDebuff(float RangeMultiplier, float Duration);
    void ApplyCombatRangeBuff(float RangeBonus, float Duration);
    // Marca de alvo temporária usada por leitura de foco da Poderosa Família.
    // A marca não é um buff persistente de carta e expira com o combate.
    void ApplyTargetMark(float DamageTakenMultiplier, float Duration);
    void ApplyRoot(float Duration);
    void ApplyForcedMovement(const FVector2D& Direction, float Distance, float Duration);
    /** Hostile control: rejected centrally while Immunity is active. */
    bool TryApplyHostileDisplacement(const ANSBoardUnit* Source,
        const FVector2D& Direction, float Distance, float Duration);
    /** Voluntary charge/leap: never mistaken for hostile control. */
    bool ApplySelfPropelledMovement(const FVector2D& Direction,
        float Distance, float Duration);
    /**
     * Instant board-space reposition used by an authoritative leap special.
     * Persistent grid ownership is untouched and preparation reset restores it.
     */
    bool ApplyCombatLeapTo(const FVector2D& TargetPosition,
        float StopDistance = 0.65f);
    // API legada preservada para carregamento de partidas antigas. O confronto
    // nao possui mais bonus por ser atacante/defensor, portanto esta chamada
    // nao altera atributos nem controle da unidade.
    void ApplyInvasionMomentum(float MoveMultiplier, float AttackSpeedMultiplier,
        float ControlDurationResistance, float Duration);
    void SetAttackOrientation(bool /*bAttackingFromRight*/) {}
    void ResetSynergyModifiers();
    void AddSynergyModifier(FName Source, float DamageMultiplier = 1.0f,
        float DamageTakenMultiplier = 1.0f, float AttackIntervalMultiplier = 1.0f,
        float HealMultiplier = 1.0f, float CritChanceBonus = 0.0f,
        float PushMultiplier = 1.0f);
    void ConfigureGameplayV2Ownership(int32 InOwnerPlayerIndex,
        ENSDeckTheme InFactionTheme);
    bool SetGameplayV2StatModifier(FName SourceId,
        const FNSGameplayV2StatModifier& Modifier);
    bool SetGameplayV2TimedStatModifier(FName SourceId,
        const FNSGameplayV2StatModifier& Modifier, float Duration);
    bool ClearGameplayV2StatModifier(FName SourceId);
    void ClearAllGameplayV2StatModifiers();
    int32 ClearGameplayV2StatModifiersBySourcePrefix(
        const FString& SourcePrefix);
    TArray<FName> GetGameplayV2StatModifierSources() const;
    float GetResolvedGameplayV2Attribute(ENSGameplayV2Attribute Attribute) const;
    float GetResolvedGameplayV2AttributeExcludingSourcePrefix(
        ENSGameplayV2Attribute Attribute, const FString& SourcePrefix) const;
    ENSGameplayV2Attribute GetStrongestGameplayV2Attribute() const;
    void MarkRecentlyPulled(float Duration) { RecentlyPulledRemaining = FMath::Max(RecentlyPulledRemaining, Duration); }

    ENSBoardUnitTeam GetUnitTeam() const { return Team; }
    ENSBoardUnitKind GetUnitKind() const { return Kind; }
    ENSCombatEntityCategory GetCombatEntityCategory() const
        { return CombatEntityCategory; }
    bool IsRosterSystemParticipant() const
        { return CombatEntityCategory == ENSCombatEntityCategory::RosterUnit; }
    bool IsTransientCombatEntity() const
        { return CombatEntityCategory == ENSCombatEntityCategory::NonRosterSummon; }
    int32 GetGridRow() const { return GridRow; }
    int32 GetGridColumn() const { return GridColumn; }
    int32 GetVariant() const { return Variant; }
    int32 GetUnitLevel() const { return UnitLevel; }
    int32 GetStackCount() const { return StackCount; }
    int32 GetActiveMemberCount() const;
    int32 GetCombatUnitCount() const;
    FName GetVisualId() const { return VisualId; }
    // Gancho deterministico usado apenas pelos testes visuais de artefatos. A
    // troca e observada pelo componente visual no tick seguinte e permite
    // validar tanto a resolucao de um id valido quanto o fallback global.
    void SetVisualIdForTest(FName NewVisualId) { VisualId = NewVisualId; }
    ENSCardAbility GetAbility() const { return Ability; }
    ENSCombatRole GetCombatRole() const { return CombatRole; }
    FName GetCardId() const { return CardId; }
    const FGuid& GetSourceCardInstanceId() const { return SourceCardInstanceId; }
    int32 GetFormationIndex() const { return FormationIndex; }
    int32 GetFormationCount() const { return FormationCount; }
    // Exposes the existing authoritative formation offset read-only so a
    // presentation backend can replace its layout without duplicating gameplay
    // math or discarding combat movement already accumulated in VisualPosition.
    FVector2D GetGameplayFormationOffset() const { return GetFormationOffset(); }
    float GetVisualRow() const { return VisualRow; }
    float GetVisualColumn() const { return VisualColumn; }
    float GetHealth() const { return Health; }
    float GetMaxHealth() const;
    float GetShield() const { return Shield; }
    bool IsUnitAlive() const { return bAlive; }
    /** Invisibility blocks hostile selection without pretending the unit died. */
    bool IsTargetableByEnemy() const;
    /** Coordinator hook used when a live target becomes untargetable. */
    void InvalidateCurrentTarget(const ANSBoardUnit* InvalidTarget);
    bool HasMovedDuringCombat() const { return bMovedDuringCombat; }
    bool HasAttackedDuringCombat() const { return bAttackedDuringCombat; }
    bool IsRooted() const { return RootRemaining > 0.0f; }
    bool IsSlowed() const { return CombatDebuffRemaining > 0.0f && CombatMoveMultiplier < 0.99f; }
    float GetTemporaryBuffRemaining() const { return TemporaryBuffRemaining; }
    float GetPendingCombatAttackMultiplier() const { return PendingCombatAttackMultiplier; }
    float GetBaseStatMultiplier() const { return BaseStatMultiplier; }
    float GetTemporaryMoveMultiplier() const { return TemporaryMoveMultiplier; }
    float GetTemporaryAttackIntervalMultiplier() const { return TemporaryAttackIntervalMultiplier; }
    // Estado legado preservado apenas para desserializar partidas antigas. A
    // progressao atual e linear e nunca expoe especializacoes/capstones.
    FName GetSpecializationId() const { return NAME_None; }
    bool HasChosenSpecialization() const { return false; }
    bool HasActiveCapstone() const { return false; }
    bool IsInvasionAttacker() const { return false; }
    bool WasRecentlyPulled() const { return RecentlyPulledRemaining > 0.0f; }
    int32 GetActiveSynergyCount() const { return ActiveSynergySources.Num(); }
    bool HasInvasionMomentum() const { return false; }
    bool IsTargetMarked() const { return TargetMarkRemaining > 0.0f; }
    float GetTargetMarkDamageTakenMultiplier() const { return TargetMarkDamageTakenMultiplier; }
    const TArray<FName>& GetActiveSynergySources() const { return ActiveSynergySources; }
    float GetCombatDamageDealt() const { return CombatDamageDealt; }
    float GetCombatDamageReceived() const { return CombatDamageReceived; }
    float GetCombatHealingDone() const { return CombatHealingDone; }
    int32 GetCombatEliminations() const { return CombatEliminations; }
    float GetSynergyDamageMultiplier() const { return SynergyDamageMultiplier; }
    float GetSynergyDamageTakenMultiplier() const { return SynergyDamageTakenMultiplier; }
    float GetSynergyAttackIntervalMultiplier() const { return SynergyAttackIntervalMultiplier; }
    float GetSynergyHealMultiplier() const { return SynergyHealMultiplier; }
    float GetFacingTargetColumn() const;
    /** Read-only combat diagnostics; presentation must never mutate these. */
    const ANSBoardUnit* GetCurrentTargetForPresentation() const
        { return CurrentTarget.Get(); }
    bool IsInCombat() const { return bInCombat; }
    float GetAttackCooldownForPresentation() const { return AttackCooldown; }
    float GetEffectiveCombatRangeForPresentation() const;
    bool IsUnderForcedMovement() const { return ForcedMovementRemaining > 0.0f; }
    const TArray<FNSBuffInstance>& GetPermanentBuffs() const { return PermanentBuffs; }
    UNSBoardUnitVisualComponent* GetVisualComponent() const { return VisualComponent; }
    UNSPrototypePrimitiveUnitComponent* GetPrimitiveVisualComponent() const
        { return PrimitiveVisualComponent; }
    UNSStatusEffectComponent* GetStatusEffectComponent() const { return StatusEffectComponent; }
    UNSManaComponent* GetManaComponent() const { return ManaComponent; }
    UNSCombatCoordinatorComponent* GetCombatCoordinator() const
        { return CombatCoordinator.Get(); }
    ENSCombatDesignVersion GetCombatDesignVersion() const { return CombatDesignVersion; }
    ENSWarriorRole GetPrimaryRoleV2() const { return PrimaryRoleV2; }
    ENSWarriorRole GetSecondaryRoleV2() const { return SecondaryRoleV2; }
    const FNSWarriorActionDefinition& GetActionDefinitionV2() const { return ActionV2; }
    int32 GetOwnerPlayerIndex() const { return OwnerPlayerIndex; }
    ENSDeckTheme GetFactionTheme() const { return FactionTheme; }
    bool ConfigureCombatV2ForTest(const FNSWarriorStatsV2& Stats,
        const FNSWarriorActionDefinition& Action, ENSWarriorRole PrimaryRole,
        ENSWarriorRole SecondaryRole = ENSWarriorRole::None);
    /** Production runtime configuration for non-roster combat entities; no Mana. */
    bool ConfigureRuntimeCombatV2(const FNSWarriorStatsV2& Stats,
        const FNSWarriorActionDefinition& Action, ENSWarriorRole PrimaryRole,
        ENSWarriorRole SecondaryRole = ENSWarriorRole::None);
    void SetCombatRandomSeedForTest(int32 Seed) { CombatRandomSeed = FMath::Max(1, Seed); }

private:
    friend class UNSPrototypeTestRunner;
    ANSBoardUnit* FindNearestEnemy() const;
    ANSBoardUnit* FindCombatV2Target() const;
    /** Emits movement only when the rounded visual board cell actually changes. */
    void NotifyLogicalCellChanged(bool bForce = false);
    void TickCombatV2(float DeltaSeconds);
    void ExecuteCombatV2Action(ANSBoardUnit* Target);
    void ConfigureStats();
    float GetAbilityParameter(FName Parameter, float Fallback) const;
    FNSGameplayV2StatModifier ResolveGameplayV2StatModifier(
        const FString& ExcludedSourcePrefix = FString()) const;
    float ResolveGameplayV2MaxHealth() const;
    void ApplyGameplayV2ModifiersToResolvedStats(FNSResolvedUnitStats& Stats,
        const FString& ExcludedSourcePrefix = FString()) const;
    FNSResolvedUnitStats GetResolvedStatsInternal(
        const FString& ExcludedSourcePrefix) const;

    UPROPERTY(Replicated)
    ENSBoardUnitTeam Team = ENSBoardUnitTeam::Player;

    UPROPERTY(Replicated)
    ENSBoardUnitKind Kind = ENSBoardUnitKind::Soldier;

    UPROPERTY(Replicated)
    ENSCombatEntityCategory CombatEntityCategory =
        ENSCombatEntityCategory::RosterUnit;

    UPROPERTY(Replicated)
    int32 GridRow = 0;

    UPROPERTY(Replicated)
    int32 GridColumn = 0;

    UPROPERTY(Replicated)
    int32 Variant = 1;

    UPROPERTY(Replicated)
    int32 UnitLevel = 1;

    // Soldados comuns compartilham um slot como pelotão. Guerreiros e inimigos usam 1.
    UPROPERTY(Replicated)
    int32 StackCount = 1;

    UPROPERTY(Replicated)
    FName VisualId = NAME_None;

    UPROPERTY(Replicated)
    ENSCardAbility Ability = ENSCardAbility::None;

    UPROPERTY(Replicated)
    ENSCombatRole CombatRole = ENSCombatRole::None;

    UPROPERTY(Replicated)
    FName CardId = NAME_None;

    UPROPERTY(Replicated)
    int32 OwnerPlayerIndex = INDEX_NONE;

    UPROPERTY(Replicated)
    ENSDeckTheme FactionTheme = ENSDeckTheme::None;

    UPROPERTY(Replicated)
    FName SpecializationId = NAME_None;

    UPROPERTY(Replicated)
    bool bSpecializationChosen = false;

    UPROPERTY(Replicated)
    FGuid SourceCardInstanceId;

    UPROPERTY(Replicated)
    int32 FormationIndex = 0;

    UPROPERTY(Replicated)
    int32 FormationCount = 1;

    UPROPERTY(Replicated)
    float VisualRow = 0.0f;

    UPROPERTY(Replicated)
    float VisualColumn = 0.0f;

    UPROPERTY(Replicated)
    float Health = 60.0f;

    UPROPERTY(Replicated)
    float MaxHealth = 60.0f;

    UPROPERTY(Replicated)
    bool bAlive = true;

    float AttackDamage = 12.0f;
    float MemberMaxHealth = 60.0f;
    float MoveSpeed = 0.95f;
    float AttackInterval = 0.75f;
    float AttackRange = 0.58f;
    float AttackCooldown = 0.0f;
    // Escala de nível já usada para Vida/Ataque. Mantida separadamente para
    // ações V2 sem Ataque base (principalmente cura) não perderem progressão.
    float CardLevelStatMultiplier = 1.0f;
    float Shield = 0.0f;
    float TemporaryMoveMultiplier = 1.0f;
    float TemporaryAttackIntervalMultiplier = 1.0f;
    float TemporaryBuffRemaining = 0.0f;
    float TemporaryHealthDrainPerSecond = 0.0f;
    float PendingCombatAttackMultiplier = 1.0f;
    float ActiveCombatAttackMultiplier = 1.0f;
    float BaseStatMultiplier = 1.0f;
    float CombatMoveMultiplier = 1.0f;
    float CombatAttackIntervalMultiplier = 1.0f;
    float CombatDebuffRemaining = 0.0f;
    float CombatRangeMultiplier = 1.0f;
    float CombatRangeDebuffRemaining = 0.0f;
    float TargetMarkDamageTakenMultiplier = 1.0f;
    float TargetMarkRemaining = 0.0f;
    float RootRemaining = 0.0f;
    float ControlResistanceRemaining = 0.0f;
    float ControlDurationMultiplier = 1.0f;
    float SynergyDamageMultiplier = 1.0f;
    float SynergyDamageTakenMultiplier = 1.0f;
    float SynergyAttackIntervalMultiplier = 1.0f;
    float SynergyHealMultiplier = 1.0f;
    float SynergyCritChanceBonus = 0.0f;
    float SynergyPushMultiplier = 1.0f;
    float RecentlyPulledRemaining = 0.0f;
    // Estados de identidade de combate. Eles sao temporarios, resetam no
    // proximo combate/preparacao e nunca viram buffs persistentes da carta.
    float AbilityCombatDamageMultiplier = 1.0f;
    float AbilityCombatDamageRemaining = 0.0f;
    float ArthurKillDamageMultiplier = 1.0f;
    TArray<FNSBuffInstance> PermanentBuffs;
    float PermanentAttackMultiplier = 1.0f;
    float PermanentDefenseBonus = 0.0f;
    float PermanentHealthMultiplier = 1.0f;
    float PermanentMoveMultiplier = 1.0f;
    float PermanentAttackSpeedMultiplier = 1.0f;
    float PermanentRangeBonus = 0.0f;
    float PermanentCritChanceBonus = 0.0f;
    float PermanentCritDamageMultiplier = 1.0f;
    float PermanentShieldBonus = 0.0f;
    TArray<FName> ActiveSynergySources;
    FVector2D ForcedMovementDirection = FVector2D::ZeroVector;
    float ForcedMovementSpeed = 0.0f;
    float ForcedMovementRemaining = 0.0f;
    int32 LastNotifiedVisualRow = INDEX_NONE;
    int32 LastNotifiedVisualColumn = INDEX_NONE;
    bool bInCombat = false;
    bool bMovedDuringCombat = false;
    bool bAttackedDuringCombat = false;
    bool bForceNextUpgradeFailureForTest = false;
    bool bReviveConsumed = false;
    int32 CombatAttackCount = 0;
    float CombatDamageDealt = 0.0f;
    float CombatDamageReceived = 0.0f;
    float CombatHealingDone = 0.0f;
    int32 CombatEliminations = 0;
    TWeakObjectPtr<ANSBoardUnit> CurrentTarget;
    TWeakObjectPtr<ANSBoardUnit> ForcedTauntTarget;
    TWeakObjectPtr<UNSCombatCoordinatorComponent> CombatCoordinator;
    FRandomStream CombatRandom;
    int32 CombatRandomSeed = 1;
    ENSCombatDesignVersion CombatDesignVersion = ENSCombatDesignVersion::LegacyV1;
    ENSWarriorRole PrimaryRoleV2 = ENSWarriorRole::None;
    ENSWarriorRole SecondaryRoleV2 = ENSWarriorRole::None;
    FNSWarriorStatsV2 BaseStatsV2;
    FNSWarriorActionDefinition ActionV2;
    float DefenseV2 = 0.0f;
    float CriticalChanceV2 = 0.0f;
    float CriticalDamageV2 = 1.5f;
    float LifeStealV2 = 0.0f;
    UPROPERTY(Transient)
    TMap<FName, FNSGameplayV2StatModifier> GameplayV2StatModifiers;
    TMap<FName, float> GameplayV2TimedStatModifierDurations;

    UPROPERTY(VisibleAnywhere, Category = "Visual")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, Category = "Visual")
    TObjectPtr<UNSBoardUnitVisualComponent> VisualComponent;

    UPROPERTY(VisibleAnywhere, Category = "Visual")
    TObjectPtr<UNSPrototypePrimitiveUnitComponent> PrimitiveVisualComponent;

    UPROPERTY(VisibleAnywhere, Category = "Combat V2")
    TObjectPtr<UNSStatusEffectComponent> StatusEffectComponent;

    UPROPERTY(VisibleAnywhere, Category = "Gameplay V2")
    TObjectPtr<UNSManaComponent> ManaComponent;

    void ApplyDamageInternal(float Damage, bool bApplyDirectDefense = true,
        bool bCritical = false, float LegacyPresentationDamage = -1.0f,
        float MaxDefenseReduction = -1.0f,
        float DefenseIgnoreFraction = 0.0f);
    void AdvanceGameplayV2TimedStatModifiers(float DeltaSeconds);
    void ClearGameplayV2TimedStatModifiers();
    FVector2D GetFormationOffset() const;
    void RebuildPermanentModifiers();
    void EmitVisualGameplayEvent(ENSVisualGameplayEventType Type, float Value = 0.0f,
        const FString& Context = FString()) const;
};
