#pragma once

#include "CoreMinimal.h"

class INSGameplayV2SpecialAbilityStrategy;
struct FNSPrototypeSpecialDefinition;

/** Phase 6D-1 registry. All numbers remain in central card JSON prototype tuning. */
namespace NSPowerfulFamilySpecialStrategies
{
    MEUPROJETO_API bool IsRegistered(FName SpecialId);
    MEUPROJETO_API TSharedPtr<INSGameplayV2SpecialAbilityStrategy> Make(
        const FNSPrototypeSpecialDefinition& Definition);
}
