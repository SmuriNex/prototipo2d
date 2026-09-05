#pragma once

#include "CoreMinimal.h"

class UWorld;

/**
 * Isolated authoritative Phase 6C logic suite. Each command-line test builds a
 * transient combat fixture with fixed identities, advances it explicitly, and
 * destroys every actor/component before returning.
 */
class MEUPROJETO_API FNSGameplayV2TestSuite
{
public:
    static bool IsSupported(const FString& TestName);
    static FString GetMarker(const FString& TestName);
    static bool Run(UWorld* World, const FString& TestName, FString& OutDetails);
};
