#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NSMatchRandomComponent.generated.h"

/**
 * Fonte única de aleatoriedade relevante para uma partida. Streams com nome
 * são derivados da Seed da partida, enquanto streams persistentes preservam
 * sua sequência entre chamadas. Assim a reprodução não depende de rand()
 * global, da ordem de widgets ou do relógio depois que a Seed foi definida.
 */
UCLASS(ClassGroup=(Match), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSMatchRandomComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSMatchRandomComponent();

    /** RequestedSeed = 0 resolve `-MatchSeed=` ou gera uma seed nova. */
    int32 InitializeMatch(int32 RequestedSeed = 0);
    void ResetMatch();

    int32 GetMatchSeed() const { return MatchSeed; }
    bool IsInitialized() const { return bInitialized; }

    /** Stream independente e reproduzível para uma operação com escopo. */
    FRandomStream MakeScopedStream(FName Domain, int32 ScopeA = 0,
        int32 ScopeB = 0) const;

    /** Stream sequencial nomeado, usado quando a sequência faz parte da regra. */
    int32 RandRange(FName Domain, int32 MinInclusive, int32 MaxInclusive);
    float FRandRange(FName Domain, float MinInclusive, float MaxInclusive);
    bool RandBool(FName Domain);

    static int32 DeriveSeed(int32 BaseSeed, FName Domain, int32 ScopeA = 0,
        int32 ScopeB = 0);

private:
    FRandomStream& FindOrCreateStream(FName Domain);

    UPROPERTY(VisibleInstanceOnly, Category="Match RNG")
    int32 MatchSeed = 0;

    bool bInitialized = false;
    TMap<FName, FRandomStream> StatefulStreams;
};
