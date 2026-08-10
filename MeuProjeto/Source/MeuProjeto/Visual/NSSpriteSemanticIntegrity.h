#pragma once

#include "CoreMinimal.h"

class UNSCardCatalogSubsystem;
class UNSVisualCatalogSubsystem;

struct FNSSpriteSemanticIntegrityResult
{
    int32 UnitIdentities = 0;
    int32 UnitFrames = 0;
    int32 Fields = 0;
    int32 Findings = 0;
    int32 BlockingFindings = 0;
    TArray<FString> Messages;
};

/** Auditoria read-only dos pixels de origem que alimentam o runtime UMG/Paper2D. */
class FNSSpriteSemanticIntegrity
{
public:
    static FNSSpriteSemanticIntegrityResult Run(
        UNSCardCatalogSubsystem* CardCatalog,
        UNSVisualCatalogSubsystem* VisualCatalog);
};
