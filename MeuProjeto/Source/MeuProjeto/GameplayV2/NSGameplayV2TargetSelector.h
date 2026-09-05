#pragma once

#include "CoreMinimal.h"
#include "GameplayV2/NSGameplayV2Types.h"

class ANSBoardUnit;

/** Shared deterministic selector; gameplay strategies own policy, UI does not. */
namespace NSGameplayV2TargetSelector
{
    MEUPROJETO_API ANSBoardUnit* Select(const ANSBoardUnit& Caster,
        ENSGameplayV2SpecialTargetPolicy Policy, float Range = 0.0f);
}
