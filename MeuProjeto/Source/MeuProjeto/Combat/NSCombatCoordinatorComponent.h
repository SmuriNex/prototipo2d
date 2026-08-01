#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Units/NSBoardUnit.h"
#include "NSCombatCoordinatorComponent.generated.h"

class ANSBoardField;

USTRUCT(BlueprintType)
struct FNSSynergyStatus
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FName Id = NAME_None;
    UPROPERTY(BlueprintReadOnly) FString DisplayName;
    UPROPERTY(BlueprintReadOnly) FString Description;
    UPROPERTY(BlueprintReadOnly) int32 Current = 0;
    UPROPERTY(BlueprintReadOnly) int32 Required = 2;
    UPROPERTY(BlueprintReadOnly) bool bActive = false;
    UPROPERTY(BlueprintReadOnly) TArray<FGuid> Contributors;
};

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSCombatCoordinatorComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSCombatCoordinatorComponent();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

    void RegisterUnit(ANSBoardUnit* Unit);
    void UnregisterUnit(ANSBoardUnit* Unit);
    void ResetUnits();
    void RegisterField(ANSBoardField* Field);
    void UnregisterField(ANSBoardField* Field);
    void StartCombat();
    void StopCombatAndPrepare();
    ANSBoardUnit* SelectTarget(const ANSBoardUnit* Requester) const;
    void GetAllies(const ANSBoardUnit* Requester, TArray<ANSBoardUnit*>& OutAllies) const;
    void GetUnits(TArray<ANSBoardUnit*>& OutUnits) const;
    void GetEnemies(ENSBoardUnitTeam Team, TArray<ANSBoardUnit*>& OutEnemies) const;
    void GetFields(TArray<ANSBoardField*>& OutFields) const;
    float GetGuardianDamageReduction(const ANSBoardUnit* Unit) const;
    int32 CountAlive(ENSBoardUnitTeam Team) const;
    float SumAliveHealth(ENSBoardUnitTeam Team) const;
    int32 CountAliveFields(ENSBoardUnitTeam Team) const;
    float SumAliveFieldHealth(ENSBoardUnitTeam Team) const;
    int32 CountAliveCombatants(ENSBoardUnitTeam Team) const;
    float SumAliveCombatHealth(ENSBoardUnitTeam Team) const;
    bool HasAliveCombatPresence(ENSBoardUnitTeam Team) const;
    void RecalculateSynergies();
    const TArray<FName>& GetActiveSynergies() const { return ActiveSynergies; }
    const TArray<FNSSynergyStatus>& GetSynergyStatuses() const { return SynergyStatuses; }

private:
    TArray<TWeakObjectPtr<ANSBoardUnit>> Units;
    TArray<TWeakObjectPtr<ANSBoardField>> Fields;
    TArray<FName> ActiveSynergies;
    TArray<FNSSynergyStatus> SynergyStatuses;
    float SynergyRefreshRemaining = 0.0f;
};
