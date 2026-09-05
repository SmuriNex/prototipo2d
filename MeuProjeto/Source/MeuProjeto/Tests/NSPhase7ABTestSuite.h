#pragma once

#include "CoreMinimal.h"

class UWorld;

/**
 * Deterministic coverage for Phase 7A/7B. The suite uses isolated runtime
 * actors/components, so it validates authoritative rules without depending on
 * presentation timing or mutating the live match owned by the map.
 */
class MEUPROJETO_API FNSPhase7ABTestSuite
{
public:
    static bool IsSupported(const FString& TestName);
    static FString GetMarker(const FString& TestName);
    static bool Run(UWorld* World, const FString& TestName, FString& OutDetails);
};
