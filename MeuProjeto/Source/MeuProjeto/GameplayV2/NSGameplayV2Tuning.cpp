#include "GameplayV2/NSGameplayV2Tuning.h"

FNSManaConfig NSGameplayV2Tuning::MakePrototypeManaConfig()
{
    FNSManaConfig Result;
    // PROTOTYPE_TUNING / NOT_FINAL_BALANCE.
    Result.ManaOnAttack = 25.0f;
    Result.ManaOnHitTaken = 15.0f;
    Result.PassiveManaRegen = 5.0f;
    Result.PassiveRegenStepSeconds = 0.25f;
    return Result;
}

FNSPrototypeSpecialDefinition NSGameplayV2Tuning::MakePrototypeDamageSpecial()
{
    FNSPrototypeSpecialDefinition Result;
    Result.SpecialId = TEXT("debug_damage_special");
    Result.Type = ENSGameplayV2SpecialType::Damage;
    Result.Target = ENSGameplayV2SpecialTarget::Enemy;
    // PROTOTYPE_TUNING / NOT_FINAL_BALANCE.
    Result.BaseValue = 80.0f;
    Result.Range = 10.0f;
    return Result;
}

FNSPrototypeSpecialDefinition NSGameplayV2Tuning::MakePrototypeHealSpecial()
{
    FNSPrototypeSpecialDefinition Result;
    Result.SpecialId = TEXT("debug_heal_special");
    Result.Type = ENSGameplayV2SpecialType::Heal;
    Result.Target = ENSGameplayV2SpecialTarget::Ally;
    // PROTOTYPE_TUNING / NOT_FINAL_BALANCE.
    Result.BaseValue = 100.0f;
    Result.Range = 10.0f;
    return Result;
}

FNSGameplayV2FactionTuning NSGameplayV2Tuning::MakePrototypeFactionTuning()
{
    FNSGameplayV2FactionTuning Result;
    // PROTOTYPE_TUNING / NOT_FINAL_BALANCE. These values prove the four power
    // flows and must remain replaceable until the balance phase closes them.
    Result.PressurePerDamage = 1.0f;
    Result.PressureCap = 100.0f;
    Result.PressureScalarPerPoint = 0.005f;
    Result.PressureConsumeRatio = 1.0f;
    Result.EternityPerSoulModifier.DefenseBonus = 0.03f;
    Result.EternityMaxSouls = 5;
    Result.EqualityShareFraction = 0.15f;
    Result.EqualityEligibleAttributes = {
        ENSGameplayV2Attribute::MaxHealth,
        ENSGameplayV2Attribute::Attack,
        ENSGameplayV2Attribute::Defense,
        ENSGameplayV2Attribute::AttackSpeed,
        ENSGameplayV2Attribute::MoveSpeed,
        ENSGameplayV2Attribute::AttackRange,
        ENSGameplayV2Attribute::CriticalChance,
        ENSGameplayV2Attribute::CriticalDamage,
        ENSGameplayV2Attribute::LifeSteal
    };
    Result.FortunePrototypeAttribute = ENSGameplayV2Attribute::Attack;
    Result.FortuneCurve = {
        FVector2D(0.0f, 1.0f),
        FVector2D(10.0f, 1.05f),
        FVector2D(20.0f, 1.10f),
        FVector2D(40.0f, 1.20f)
    };
    return Result;
}

float NSGameplayV2Tuning::GetPrototypeAttributeReference(
    const ENSGameplayV2Attribute Attribute)
{
    // PROTOTYPE_TUNING / NOT_FINAL_BALANCE. Normalization only makes unlike
    // attributes comparable for the Phase 6C Equality prototype.
    switch (Attribute)
    {
    case ENSGameplayV2Attribute::MaxHealth: return 1000.0f;
    case ENSGameplayV2Attribute::Attack: return 100.0f;
    case ENSGameplayV2Attribute::Defense: return 0.50f;
    case ENSGameplayV2Attribute::AttackSpeed: return 2.0f;
    case ENSGameplayV2Attribute::MoveSpeed: return 2.0f;
    case ENSGameplayV2Attribute::AttackRange: return 8.0f;
    case ENSGameplayV2Attribute::CriticalChance: return 0.50f;
    case ENSGameplayV2Attribute::CriticalDamage: return 2.5f;
    case ENSGameplayV2Attribute::LifeSteal: return 0.50f;
    default: return 1.0f;
    }
}
