#pragma once

#include "CoreMinimal.h"

class UWorld;

/** Audit-only fixtures. A failed expectation records a bug candidate, never fixes it. */
struct FNSPhase75AuditTestSuite
{
    static bool Run(UWorld* World, FString& OutDetails);
    static bool RunUI(UWorld* World, FString& OutDetails);
    static bool RunExtended(UWorld* World, FString& OutDetails);
};
