#pragma once

#include "CoreMinimal.h"

class UWorld;

/** Functional and integrated Phase 6D-4 verification. */
struct FNSPharaohV2TestSuite
{
    static bool Run(UWorld* World, FString& OutDetails);
};
