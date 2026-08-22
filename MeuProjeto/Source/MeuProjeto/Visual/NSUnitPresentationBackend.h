#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Visual/NSVisualTypes.h"
#include "NSUnitPresentationBackend.generated.h"

// Contrato Unreal-friendly de um backend de apresentacao. A Fase 1 fornece
// somente Legacy2D; backends futuros implementam esta interface sem mudar o
// gameplay nem o VisualId da entidade.
UINTERFACE(MinimalAPI)
class UNSUnitPresentationBackend : public UInterface
{
    GENERATED_BODY()
};

class MEUPROJETO_API INSUnitPresentationBackend
{
    GENERATED_BODY()

public:
    virtual ENSVisualRepresentationMode GetRepresentationMode() const = 0;
    virtual FNSUnitPresentationContext GetPresentationContext() const = 0;
    virtual void HandlePresentationEvent(const FNSVisualGameplayEvent& Event) = 0;
};
