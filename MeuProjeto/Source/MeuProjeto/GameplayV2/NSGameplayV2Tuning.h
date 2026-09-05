#pragma once

#include "CoreMinimal.h"
#include "GameplayV2/NSGameplayV2Types.h"

/**
 * Central Phase 6C prototype values.
 * PROTOTYPE_TUNING / NOT_FINAL_BALANCE: none of these numbers are final balance.
 */
namespace NSGameplayV2Tuning
{
    MEUPROJETO_API FNSManaConfig MakePrototypeManaConfig();
    MEUPROJETO_API FNSPrototypeSpecialDefinition MakePrototypeDamageSpecial();
    MEUPROJETO_API FNSPrototypeSpecialDefinition MakePrototypeHealSpecial();
    MEUPROJETO_API FNSGameplayV2FactionTuning MakePrototypeFactionTuning();
    MEUPROJETO_API float GetPrototypeAttributeReference(ENSGameplayV2Attribute Attribute);
}
