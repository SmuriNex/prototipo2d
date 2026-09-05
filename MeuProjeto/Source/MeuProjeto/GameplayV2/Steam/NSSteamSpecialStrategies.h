#pragma once

#include "CoreMinimal.h"

class INSGameplayV2SpecialAbilityStrategy;
struct FNSPrototypeSpecialDefinition;

/** Phase 6D-3 registry. Numeric values remain data-owned prototype tuning. */
namespace NSSteamSpecialStrategies
{
    MEUPROJETO_API bool IsRegistered(FName SpecialId);
    MEUPROJETO_API TSharedPtr<INSGameplayV2SpecialAbilityStrategy> Make(
        const FNSPrototypeSpecialDefinition& Definition);
}
