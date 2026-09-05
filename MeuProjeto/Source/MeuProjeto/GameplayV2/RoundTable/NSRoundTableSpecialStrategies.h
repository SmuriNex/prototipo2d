#pragma once

#include "CoreMinimal.h"

class INSGameplayV2SpecialAbilityStrategy;
struct FNSPrototypeSpecialDefinition;

/** Phase 6D-2 registry. All numeric values live in Round Table card data. */
namespace NSRoundTableSpecialStrategies
{
    MEUPROJETO_API bool IsRegistered(FName SpecialId);
    MEUPROJETO_API TSharedPtr<INSGameplayV2SpecialAbilityStrategy> Make(
        const FNSPrototypeSpecialDefinition& Definition);
}
