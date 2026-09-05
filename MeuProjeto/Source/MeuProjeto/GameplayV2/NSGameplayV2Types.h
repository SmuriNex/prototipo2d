#pragma once

#include "CoreMinimal.h"
#include "NSGameplayV2Types.generated.h"

/** Canonical Gameplay V2 damage provenance. Do not infer it from VFX or meshes. */
UENUM(BlueprintType)
enum class ENSGameplayV2DamageKind : uint8
{
    BasicAttack,
    Special,
    Status,
    Other
};

/** Generic special categories. Utility confirms status, movement or economy effects. */
UENUM(BlueprintType)
enum class ENSGameplayV2SpecialType : uint8
{
    None UMETA(Hidden),
    Damage,
    Heal,
    Utility
};

UENUM(BlueprintType)
enum class ENSGameplayV2SpecialTarget : uint8
{
    Enemy,
    Ally,
    Self
};

/**
 * Deterministic targeting policies shared by configured roster specials.
 * Consigliere deliberately uses HighestHealthEnemy as its documented provisional rule.
 */
UENUM(BlueprintType)
enum class ENSGameplayV2SpecialTargetPolicy : uint8
{
    NearestEnemy,
    NearestAlly,
    LowestHealthEnemy,
    HighestHealthEnemy,
    Self
};

/** Observable lifecycle emitted by the generic special runner. */
UENUM(BlueprintType)
enum class ENSGameplayV2SpecialLifecycle : uint8
{
    Requested,
    Started,
    Rejected,
    Finished
};

/**
 * Declarative magnitude selected by a faction-power context.
 *
 * The context may amplify one configured magnitude, but it never changes target
 * count, range or another structural rule of the special.  The name is generic
 * because the strategy seam consumes faction-power contexts without branching on
 * a specific faction.
 */
UENUM(BlueprintType)
enum class ENSGameplayV2PowerScalingCategory : uint8
{
    None,
    Damage,
    Heal,
    Shield,
    Duration,
    BuffMagnitude,
    SummonMagnitude
};

/** The nine canonical attributes that faction modifiers may affect. */
UENUM(BlueprintType)
enum class ENSGameplayV2Attribute : uint8
{
    MaxHealth,
    Attack,
    Defense,
    AttackSpeed,
    MoveSpeed,
    AttackRange,
    CriticalChance,
    CriticalDamage,
    LifeSteal
};

namespace NSGameplayV2Rules
{
    inline constexpr float CanonicalMaxMana = 100.0f;
    inline constexpr float CanonicalSpecialCost = 100.0f;
}

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSManaConfig
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly) float MaxMana = 100.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float ManaOnAttack = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float ManaOnHitTaken = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float PassiveManaRegen = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float PassiveRegenStepSeconds = 0.25f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float SpecialCost = 100.0f;

    bool IsValid() const
    {
        return FMath::IsNearlyEqual(MaxMana, NSGameplayV2Rules::CanonicalMaxMana) &&
            FMath::IsNearlyEqual(SpecialCost, NSGameplayV2Rules::CanonicalSpecialCost) &&
            ManaOnAttack >= 0.0f && ManaOnHitTaken >= 0.0f &&
            PassiveManaRegen >= 0.0f && PassiveRegenStepSeconds > 0.0f;
    }
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSPrototypeSpecialDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName SpecialId = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FString DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FString Description;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) ENSGameplayV2SpecialType Type =
        ENSGameplayV2SpecialType::None;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) ENSGameplayV2SpecialTarget Target =
        ENSGameplayV2SpecialTarget::Enemy;
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    ENSGameplayV2SpecialTargetPolicy TargetPolicy =
        ENSGameplayV2SpecialTargetPolicy::NearestEnemy;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float BaseValue = 0.0f;
    /** Logical board-space range. Zero means no additional range restriction. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float Range = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bCanCritical = false;
    /** Central PROTOTYPE_TUNING / NOT_FINAL_BALANCE values consumed by strategies. */
    // Strategies execute authoritatively. UE does not support replicated TMap fields
    // nested inside a replicated USTRUCT, so tuning stays server/catalog-only.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, NotReplicated)
    TMap<FName, float> Parameters;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FName> StatusEffectIds;
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    ENSGameplayV2PowerScalingCategory PowerScalingCategory =
        ENSGameplayV2PowerScalingCategory::None;

    bool IsValid() const
    {
        return !SpecialId.IsNone() && Type != ENSGameplayV2SpecialType::None &&
            (BaseValue > 0.0f || Type == ENSGameplayV2SpecialType::Utility) &&
            Range >= 0.0f;
    }

    float GetParameter(const FName ParameterId, const float Fallback = 0.0f) const
    {
        const float* Value = Parameters.Find(ParameterId);
        return Value ? *Value : Fallback;
    }

    float ScaleMagnitude(const ENSGameplayV2PowerScalingCategory Category,
        const float Value, const float Scalar) const
    {
        return PowerScalingCategory == Category
            ? Value * FMath::Max(0.0f, Scalar)
            : Value;
    }

    float ScalePrimaryValue(const float Scalar) const
    {
        // Definitions created before the declarative category retain the 6C
        // prototype behavior. New roster content always declares its category.
        if (PowerScalingCategory == ENSGameplayV2PowerScalingCategory::None)
            return BaseValue * FMath::Max(0.0f, Scalar);
        if ((Type == ENSGameplayV2SpecialType::Damage &&
                PowerScalingCategory == ENSGameplayV2PowerScalingCategory::Damage) ||
            (Type == ENSGameplayV2SpecialType::Heal &&
                PowerScalingCategory == ENSGameplayV2PowerScalingCategory::Heal) ||
            PowerScalingCategory == ENSGameplayV2PowerScalingCategory::Shield)
        {
            return BaseValue * FMath::Max(0.0f, Scalar);
        }
        return BaseValue;
    }
};

/** Named temporary Mana-generation layer used by effects such as Ordem do Chefe. */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSGameplayV2ManaGenerationModifier
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly) float ManaOnAttackMultiplier = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float ManaOnHitTakenMultiplier = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float PassiveManaRegenMultiplier = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float Duration = 0.0f;

    FNSGameplayV2ManaGenerationModifier Sanitized() const
    {
        FNSGameplayV2ManaGenerationModifier Result = *this;
        Result.ManaOnAttackMultiplier = FMath::Max(0.0f, Result.ManaOnAttackMultiplier);
        Result.ManaOnHitTakenMultiplier = FMath::Max(0.0f,
            Result.ManaOnHitTakenMultiplier);
        Result.PassiveManaRegenMultiplier = FMath::Max(0.0f,
            Result.PassiveManaRegenMultiplier);
        Result.Duration = FMath::Max(0.0f, Result.Duration);
        return Result;
    }
};

/**
 * Generic faction-power information supplied immediately before a special.
 * The special decides how Scalar affects its result; the context never mutates base stats.
 */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSGameplayV2SpecialPowerContext
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName SourceId = NAME_None;
    UPROPERTY(BlueprintReadOnly) float ResourceAmount = 0.0f;
    UPROPERTY(BlueprintReadOnly) float Scalar = 1.0f;
    UPROPERTY(BlueprintReadOnly) bool bConsumedOnConfirm = false;
};

/**
 * Named, replaceable Gameplay V2 modifier layer. Identity defaults make removal safe and
 * prevent round-over-round accumulation in the authoritative base/permanent attributes.
 */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSGameplayV2StatModifier
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly) float MaxHealthMultiplier = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float AttackMultiplier = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float DefenseBonus = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float AttackSpeedMultiplier = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float MoveSpeedMultiplier = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float AttackRangeBonus = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float CriticalChanceBonus = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float CriticalDamageMultiplier = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float LifeStealBonus = 0.0f;

    FNSGameplayV2StatModifier Sanitized() const
    {
        FNSGameplayV2StatModifier Result = *this;
        Result.MaxHealthMultiplier = FMath::Max(0.01f, Result.MaxHealthMultiplier);
        Result.AttackMultiplier = FMath::Max(0.0f, Result.AttackMultiplier);
        Result.AttackSpeedMultiplier = FMath::Max(0.0f, Result.AttackSpeedMultiplier);
        Result.MoveSpeedMultiplier = FMath::Max(0.0f, Result.MoveSpeedMultiplier);
        Result.CriticalDamageMultiplier = FMath::Max(0.0f,
            Result.CriticalDamageMultiplier);
        return Result;
    }
};

/**
 * All Phase 6C faction-power numbers in one replaceable prototype record.
 * PROTOTYPE_TUNING / NOT_FINAL_BALANCE.
 */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSGameplayV2FactionTuning
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly) float PressurePerDamage = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float PressureCap = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float PressureScalarPerPoint = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float PressureConsumeRatio = 0.0f;
    /** Generic, data-driven layer added once per Soul. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FNSGameplayV2StatModifier EternityPerSoulModifier;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 EternityMaxSouls = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float EqualityShareFraction = 0.0f;
    /** Explicit order is also the deterministic tie-break order. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<ENSGameplayV2Attribute> EqualityEligibleAttributes;
    /** Replaceable prototype choice; Fortune does not hard-code Attack in runtime logic. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    ENSGameplayV2Attribute FortunePrototypeAttribute =
        ENSGameplayV2Attribute::Attack;
    /** X = Gold, Y = Fortune scalar. Linear interpolation is the prototype policy. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FVector2D> FortuneCurve;
};
