#include "Combat/NSCombatV2Types.h"
#include "Cards/NSCardTypes.h"

float FNSRarityDistributionV2::GetWeight(const ENSCardRarity Rarity) const
{
    switch (Rarity)
    {
    case ENSCardRarity::Common: return Common;
    case ENSCardRarity::Uncommon: return Uncommon;
    case ENSCardRarity::Rare: return Rare;
    default: return 0.0f;
    }
}

float NSCombatV2::ResolveDamageAfterDefense(const float RawDamage,
    const float Defense, const float MaxDefenseReduction)
{
    const float Reduction = FMath::Clamp(Defense, 0.0f,
        FMath::Clamp(MaxDefenseReduction, 0.0f, 0.99f));
    return FMath::Max(0.0f, RawDamage) * (1.0f - Reduction);
}

float NSCombatV2::ResolveCriticalDamage(const float BaseDamage,
    const bool bCritical, const float CriticalDamage)
{
    return FMath::Max(0.0f, BaseDamage) *
        (bCritical ? FMath::Max(1.0f, CriticalDamage) : 1.0f);
}

float NSCombatV2::ResolveLifeStealHealing(const float EffectiveDamage,
    const float AvailableTargetDurability, const float LifeSteal)
{
    const float RealDamage = FMath::Min(FMath::Max(0.0f, EffectiveDamage),
        FMath::Max(0.0f, AvailableTargetDurability));
    return RealDamage * FMath::Clamp(LifeSteal, 0.0f, 1.0f);
}

ENSWarriorRole NSCombatV2::ConvertLegacyRole(const uint8 LegacyRoleValue)
{
    switch (static_cast<ENSCombatRole>(LegacyRoleValue))
    {
    case ENSCombatRole::Tank: return ENSWarriorRole::Tank;
    case ENSCombatRole::Assassin: return ENSWarriorRole::Assassin;
    case ENSCombatRole::Ranged: return ENSWarriorRole::Marksman;
    case ENSCombatRole::Bruiser: return ENSWarriorRole::Duelist;
    case ENSCombatRole::Support: return ENSWarriorRole::Support;
    case ENSCombatRole::Disruptor: return ENSWarriorRole::Support;
    case ENSCombatRole::AntiTank: return ENSWarriorRole::Duelist;
    default: return ENSWarriorRole::None;
    }
}
