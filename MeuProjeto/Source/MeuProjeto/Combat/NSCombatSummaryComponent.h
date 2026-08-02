#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Strategy/NSWarSystemsTypes.h"
#include "NSCombatSummaryComponent.generated.h"

class UNSCombatCoordinatorComponent;

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSCombatSummaryComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    void BuildSummary(const UNSCombatCoordinatorComponent* Coordinator,
        const FNSPlayerStrategicState& StrategicState, int32 Round,
        bool bPlayerWon, int32 HealthDamage);
    const FNSCombatSummary& GetLastSummary() const { return LastSummary; }
    bool HasSummary() const { return LastSummary.Round > 0; }
    void ResetSummary() { LastSummary = FNSCombatSummary(); }
private:
    UPROPERTY(Transient) FNSCombatSummary LastSummary;
};
