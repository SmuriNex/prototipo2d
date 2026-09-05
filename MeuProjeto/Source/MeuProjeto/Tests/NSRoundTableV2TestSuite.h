#pragma once

#include "CoreMinimal.h"

class UWorld;

/**
 * Deterministic Phase 6D-2 contract suite for the ten Round Table warriors.
 * Exercises catalog data, generic statuses, Mana, targeting and faction power
 * through authoritative runtime components without depending on presentation.
 */
class MEUPROJETO_API FNSRoundTableV2TestSuite
{
public:
    static bool Run(UWorld* World, FString& OutDetails);
};

