#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/NSCombatEventTypes.h"
#include "Units/NSBoardUnit.h"
#include "NSCombatCoordinatorComponent.generated.h"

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

USTRUCT(BlueprintType)
struct FNSPredictedTarget
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FGuid TargetInstanceId;
    UPROPERTY(BlueprintReadOnly) FName TargetCardId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName Rule = NAME_None;
    UPROPERTY(BlueprintReadOnly) FString Reason;

    bool IsValid() const { return TargetInstanceId.IsValid(); }
};

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSCombatCoordinatorComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSCombatCoordinatorComponent();

    void RegisterUnit(ANSBoardUnit* Unit);
    void UnregisterUnit(ANSBoardUnit* Unit);
    void ResetUnits();
    void SetPresentationVisible(bool bVisible);
    bool IsPresentationVisible() const { return bPresentationVisible; }
    void StartCombat();
    void FreezeCombat();
    void StopCombatAndPrepare();
    ANSBoardUnit* SelectTarget(const ANSBoardUnit* Requester) const;
    /** Drops a now-invalid enemy target and reacquires immediately when possible. */
    void InvalidateTargetReferences(const ANSBoardUnit* Target);
    /** A previsão e a seleção V2 usam exatamente a mesma regra. */
    ANSBoardUnit* SelectCombatV2Target(const ANSBoardUnit* Requester,
        FString* OutReason = nullptr) const;
    FNSPredictedTarget PredictCurrentTarget(const ANSBoardUnit* Requester) const;
    void GetAllies(const ANSBoardUnit* Requester, TArray<ANSBoardUnit*>& OutAllies) const;
    void GetUnits(TArray<ANSBoardUnit*>& OutUnits) const;
    // Diagnostico read-only para testes de lifecycle: inclui weak slots ainda
    // presentes, portanto detecta crescimento mesmo quando o Actor ja morreu.
    int32 GetTrackedUnitSlotCountForTest() const { return Units.Num(); }
    void GetEnemies(ENSBoardUnitTeam Team, TArray<ANSBoardUnit*>& OutEnemies) const;
    int32 CountAlive(ENSBoardUnitTeam Team) const;
    float SumAliveHealth(ENSBoardUnitTeam Team) const;
    int32 CountAliveCombatants(ENSBoardUnitTeam Team) const;
    float SumAliveCombatHealth(ENSBoardUnitTeam Team) const;
    bool HasAliveCombatPresence(ENSBoardUnitTeam Team) const;
    void RecalculateSynergies();
    void MarkSynergiesDirty(bool bRefreshImmediately = true);
    bool AreSynergiesDirty() const { return bSynergiesDirty; }
    int32 GetSynergyRevision() const { return SynergyRevision; }
    const TArray<FName>& GetActiveSynergies() const { return ActiveSynergies; }
    const TArray<FNSSynergyStatus>& GetSynergyStatuses() const { return SynergyStatuses; }

    void NotifyDamage(const ANSBoardUnit* Source, const ANSBoardUnit* Target,
        float Damage, bool bDot = false);
    void NotifyHealing(const ANSBoardUnit* Source, const ANSBoardUnit* Target,
        float Amount);
    void NotifyStatus(const ANSBoardUnit* Source, const ANSBoardUnit* Target,
        FName StatusId, bool bApplied, float Intensity = 0.0f);
    void NotifyUnitDied(const ANSBoardUnit* Unit, const ANSBoardUnit* Killer = nullptr);
    void NotifyUnitMoved(ANSBoardUnit* Unit);
    /** Logical-cell hook: updates cell-bound effects without duplicating move events. */
    void NotifyUnitLogicalCellChanged(ANSBoardUnit* Unit);
    /** Continuous motion hook: refreshes range-gated Specials without board events. */
    void NotifyUnitPositionChanged(const ANSBoardUnit* Unit);
    void NotifyUnitMerged(const ANSBoardUnit* Unit);
    void NotifyBoardChanged(const FString& Context = FString());
    const TArray<FNSCombatRuntimeEvent>& GetCombatEvents() const { return CombatEvents; }
    float GetCombatDuration() const;
    FGuid GetFirstEliminatedUnitId() const { return FirstEliminatedUnitId; }
    float GetFirstEliminationTime() const { return FirstEliminationTime; }
    FNSOnCombatRuntimeEvent& OnCombatEvent() { return CombatEvent; }

private:
    void CleanupTransientCombatEntities();
    void RecordEvent(ENSCombatEventType Type, const ANSBoardUnit* Source,
        const ANSBoardUnit* Target, float Value = 0.0f, FName StatusId = NAME_None,
        const FString& Context = FString());
    float GetCombatTime() const;
    // Reavaliacao dirigida pelos eventos que podem criar/remover um alvo ou
    // condicao valida. Nao existe polling dedicado de especiais.
    void RequestGameplayV2SpecialReevaluation();

    TArray<TWeakObjectPtr<ANSBoardUnit>> Units;
    TArray<FName> ActiveSynergies;
    TArray<FNSSynergyStatus> SynergyStatuses;
    bool bSynergiesDirty = true;
    int32 SynergyRevision = 0;
    float CombatStartedAt = 0.0f;
    FGuid FirstEliminatedUnitId;
    float FirstEliminationTime = -1.0f;
    TArray<FNSCombatRuntimeEvent> CombatEvents;
    FNSOnCombatRuntimeEvent CombatEvent;
    bool bCombatActive = false;
    bool bPresentationVisible = true;
};
