#pragma once

#include "CoreMinimal.h"
#include "GameplayV2/NSGameplayV2Types.h"

class ANSBoardUnit;

/** Immutable input passed through CanExecute -> SelectTarget -> Execute. */
struct MEUPROJETO_API FNSGameplayV2SpecialExecutionRequest
{
    ANSBoardUnit* Caster = nullptr;
    const FNSPrototypeSpecialDefinition* Definition = nullptr;
    FNSGameplayV2SpecialPowerContext PowerContext;
    float ScaledValue = 0.0f;

    float ScaleMagnitude(const ENSGameplayV2PowerScalingCategory Category,
        const float Value) const
    {
        return Definition
            ? Definition->ScaleMagnitude(Category, Value, PowerContext.Scalar)
            : Value;
    }
};

/**
 * Small strategy seam used by Mana. Phase 6D can provide one strategy per special
 * without adding targeting/effect switches to ANSBoardUnit or UNSManaComponent.
 */
class MEUPROJETO_API INSGameplayV2SpecialAbilityStrategy
{
public:
    virtual ~INSGameplayV2SpecialAbilityStrategy() = default;

    virtual bool CanExecute(
        const FNSGameplayV2SpecialExecutionRequest& Request) const = 0;
    virtual ANSBoardUnit* SelectTarget(
        const FNSGameplayV2SpecialExecutionRequest& Request) const = 0;
    /** Returns the authoritative amount actually applied; zero rejects the cast. */
    virtual float Execute(const FNSGameplayV2SpecialExecutionRequest& Request,
        ANSBoardUnit& Target) const = 0;
};

namespace NSGameplayV2SpecialAbilityStrategies
{
    /** DebugDamageSpecial / DebugHealSpecial only; not final roster content. */
    MEUPROJETO_API TSharedRef<INSGameplayV2SpecialAbilityStrategy>
        MakePrototypeStrategy();
    /** Registry seam used by roster data; unknown ids retain the 6C prototype. */
    MEUPROJETO_API TSharedRef<INSGameplayV2SpecialAbilityStrategy>
        MakeStrategyForDefinition(const FNSPrototypeSpecialDefinition& Definition);
}
