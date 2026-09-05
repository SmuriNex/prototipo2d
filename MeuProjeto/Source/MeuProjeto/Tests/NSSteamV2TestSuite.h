#pragma once

#include "CoreMinimal.h"

class UWorld;

/**
 * Deterministic Phase 6D-3 contract suite for the ten Steam Age warriors.
 * Covers catalog ownership, all ten specials, Pressure magnitude categories and
 * the generic NonRosterSummon boundary without relying on presentation code.
 */
class MEUPROJETO_API FNSSteamV2TestSuite
{
public:
    static bool Run(UWorld* World, FString& OutDetails);
};
