#pragma once

#include "CoreMinimal.h"
#include "NSCombatV2Types.generated.h"

enum class ENSCardRarity : uint8;

UENUM(BlueprintType)
enum class ENSCombatDesignVersion : uint8
{
    Unspecified = 0 UMETA(Hidden),
    LegacyV1 = 1 UMETA(DisplayName = "Combat V1 (Legado)"),
    ModularV2 = 2 UMETA(DisplayName = "Combat V2")
};

UENUM(BlueprintType)
enum class ENSWarriorRole : uint8
{
    None UMETA(Hidden),
    Tank UMETA(DisplayName = "Tank"),
    Duelist UMETA(DisplayName = "Duelista"),
    Assassin UMETA(DisplayName = "Assassino"),
    Support UMETA(DisplayName = "Suporte"),
    Marksman UMETA(DisplayName = "Atirador")
};

UENUM(BlueprintType)
enum class ENSCombatActionType : uint8
{
    Damage,
    Heal,
    ApplyBuff,
    ApplyDebuff,
    DamageAndStatus,
    Displacement,
    Custom
};

UENUM(BlueprintType)
enum class ENSCombatTargetType : uint8
{
    Enemy,
    Ally,
    Self
};

UENUM(BlueprintType)
enum class ENSCombatTargetPriority : uint8
{
    Nearest,
    NearestAlly,
    LowestHealthAlly,
    HighestAttackAlly,
    MarkedEnemy,
    LowestHealthEnemy,
    HighestHealthEnemy,
    HighestAttackSpeedEnemy,
    FarthestEnemy,
    BacklineEnemy,
    IsolatedEnemy
};

UENUM(BlueprintType)
enum class ENSDisplacementType : uint8
{
    None,
    Push,
    Pull
};

UENUM(BlueprintType)
enum class ENSStatusEffectType : uint8
{
    Fortified,
    Shield,
    Accelerated,
    Agile,
    Regeneration,
    Slow,
    Stun,
    Taunt,
    Marked,
    Burn,
    Bleed,
    Poison,
    Blind,
    AttackSpeedSlow,
    Invisibility,
    Vulnerable,
    Immunity
};

UENUM(BlueprintType)
enum class ENSStatusStackPolicy : uint8
{
    RefreshDuration,
    StackIntensity,
    ReplaceIfStronger
};

UENUM(BlueprintType)
enum class ENSStatusMagnitudeMode : uint8
{
    Flat,
    PercentMaxHealth
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSWarriorStatsV2
{
    GENERATED_BODY()

    // Contrato oficial: exatamente nove atributos de Guerreiro.
    UPROPERTY(BlueprintReadOnly) float MaxHealth = 0.0f;
    UPROPERTY(BlueprintReadOnly) float Attack = 0.0f;
    UPROPERTY(BlueprintReadOnly) float Defense = 0.0f;
    UPROPERTY(BlueprintReadOnly) float AttackSpeed = 0.0f;
    UPROPERTY(BlueprintReadOnly) float MoveSpeed = 0.0f;
    UPROPERTY(BlueprintReadOnly) float AttackRange = 0.0f;
    UPROPERTY(BlueprintReadOnly) float CriticalChance = 0.0f;
    UPROPERTY(BlueprintReadOnly) float CriticalDamage = 1.5f;
    UPROPERTY(BlueprintReadOnly) float LifeSteal = 0.0f;

    bool IsValid() const
    {
        return MaxHealth > 0.0f && Attack >= 0.0f && Defense >= 0.0f &&
            Defense < 1.0f && AttackSpeed > 0.0f && MoveSpeed >= 0.0f &&
            AttackRange >= 0.0f && CriticalChance >= 0.0f && CriticalChance <= 1.0f &&
            CriticalDamage >= 1.0f && LifeSteal >= 0.0f && LifeSteal <= 1.0f;
    }
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSCombatDisplacementDefinition
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) ENSDisplacementType Type = ENSDisplacementType::None;
    UPROPERTY(BlueprintReadOnly) float Distance = 0.0f;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSWarriorActionDefinition
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName ActionId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FString DisplayName;
    UPROPERTY(BlueprintReadOnly) FString Description;
    UPROPERTY(BlueprintReadOnly) ENSCombatActionType ActionType = ENSCombatActionType::Damage;
    UPROPERTY(BlueprintReadOnly) ENSCombatTargetType TargetType = ENSCombatTargetType::Enemy;
    UPROPERTY(BlueprintReadOnly) ENSCombatTargetPriority TargetPriority = ENSCombatTargetPriority::Nearest;
    UPROPERTY(BlueprintReadOnly) float BaseValue = 0.0f;
    UPROPERTY(BlueprintReadOnly) float Range = 0.0f;
    UPROPERTY(BlueprintReadOnly) float ActionRateScale = 1.0f;
    UPROPERTY(BlueprintReadOnly) TArray<FName> StatusEffectIds;
    // Algumas ações atingem o inimigo e fortalecem o próprio Guerreiro na
    // mesma resolução. Continua sendo uma única ação, sem ataque escondido.
    UPROPERTY(BlueprintReadOnly) TArray<FName> SelfStatusEffectIds;
    UPROPERTY(BlueprintReadOnly) FNSCombatDisplacementDefinition Displacement;
    UPROPERTY(BlueprintReadOnly) bool bCanCritical = false;
    UPROPERTY(BlueprintReadOnly) bool bCanLifeSteal = false;
    UPROPERTY(BlueprintReadOnly) FName VfxId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName SfxId = NAME_None;

    bool IsOffensiveDamageAction() const
    {
        return TargetType == ENSCombatTargetType::Enemy &&
            (ActionType == ENSCombatActionType::Damage ||
                ActionType == ENSCombatActionType::DamageAndStatus ||
                ActionType == ENSCombatActionType::Displacement);
    }

    bool IsValid() const
    {
        if (ActionId.IsNone() || DisplayName.IsEmpty() || ActionRateScale <= 0.0f ||
            Range < 0.0f || BaseValue < 0.0f)
        {
            return false;
        }
        if (Displacement.Type == ENSDisplacementType::None &&
            !FMath::IsNearlyZero(Displacement.Distance))
        {
            return false;
        }
        return Displacement.Type == ENSDisplacementType::None || Displacement.Distance > 0.0f;
    }
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSStatusEffectDefinition
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName EffectId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FString DisplayName;
    UPROPERTY(BlueprintReadOnly) ENSStatusEffectType EffectType = ENSStatusEffectType::Marked;
    UPROPERTY(BlueprintReadOnly) bool bPositive = false;
    UPROPERTY(BlueprintReadOnly) float Duration = 0.0f;
    UPROPERTY(BlueprintReadOnly) ENSStatusStackPolicy StackPolicy = ENSStatusStackPolicy::RefreshDuration;
    UPROPERTY(BlueprintReadOnly) int32 MaxStacks = 1;
    UPROPERTY(BlueprintReadOnly) float Magnitude = 0.0f;
    UPROPERTY(BlueprintReadOnly) float SecondaryMagnitude = 0.0f;
    UPROPERTY(BlueprintReadOnly) float TickInterval = 0.0f;
    UPROPERTY(BlueprintReadOnly) ENSStatusMagnitudeMode MagnitudeMode = ENSStatusMagnitudeMode::Flat;
    UPROPERTY(BlueprintReadOnly) FName VisualId = NAME_None;

    bool IsValid() const
    {
        return !EffectId.IsNone() && !DisplayName.IsEmpty() && Duration >= 0.0f &&
            MaxStacks >= 1 && TickInterval >= 0.0f;
    }
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSActiveStatusEffect
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName EffectId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FString DisplayName;
    UPROPERTY(BlueprintReadOnly) ENSStatusEffectType EffectType = ENSStatusEffectType::Marked;
    UPROPERTY(BlueprintReadOnly) bool bPositive = false;
    UPROPERTY(BlueprintReadOnly) float RemainingDuration = 0.0f;
    UPROPERTY(BlueprintReadOnly) int32 CurrentStacks = 1;
    UPROPERTY(BlueprintReadOnly) int32 MaxStacks = 1;
    UPROPERTY(BlueprintReadOnly) float Magnitude = 0.0f;
    UPROPERTY(BlueprintReadOnly) float SecondaryMagnitude = 0.0f;
    UPROPERTY(BlueprintReadOnly) float TickInterval = 0.0f;
    UPROPERTY(BlueprintReadOnly) float TimeUntilTick = 0.0f;
    UPROPERTY(BlueprintReadOnly) ENSStatusMagnitudeMode MagnitudeMode = ENSStatusMagnitudeMode::Flat;
    UPROPERTY(BlueprintReadOnly) FGuid SourceInstanceId;
    UPROPERTY(BlueprintReadOnly) TWeakObjectPtr<AActor> SourceActor;
    UPROPERTY(BlueprintReadOnly) FName VisualId = NAME_None;
    /** Portion of the unit's aggregate shield still owned by this timed status. */
    UPROPERTY(BlueprintReadOnly) float RemainingGrantedShield = 0.0f;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSRarityCostRangeV2
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) int32 MinCost = 0;
    UPROPERTY(BlueprintReadOnly) int32 MaxCost = 0;

    bool Contains(const int32 Cost) const { return Cost >= MinCost && Cost <= MaxCost; }
    bool IsValid() const { return MinCost >= 0 && MaxCost >= MinCost; }
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSRarityDistributionV2
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) int32 Level = 1;
    UPROPERTY(BlueprintReadOnly) float Common = 0.0f;
    UPROPERTY(BlueprintReadOnly) float Uncommon = 0.0f;
    UPROPERTY(BlueprintReadOnly) float Rare = 0.0f;

    float Sum() const { return Common + Uncommon + Rare; }
    float GetWeight(const ENSCardRarity Rarity) const;
};

namespace NSCombatV2
{
    MEUPROJETO_API float ResolveDamageAfterDefense(float RawDamage, float Defense,
        float MaxDefenseReduction);
    MEUPROJETO_API float ResolveCriticalDamage(float BaseDamage, bool bCritical,
        float CriticalDamage);
    MEUPROJETO_API float ResolveLifeStealHealing(float EffectiveDamage,
        float AvailableTargetDurability, float LifeSteal);
    MEUPROJETO_API ENSWarriorRole ConvertLegacyRole(uint8 LegacyRoleValue);
}
