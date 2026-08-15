#pragma once

#include "CoreMinimal.h"
#include "NSCombatEventTypes.generated.h"

UENUM(BlueprintType)
enum class ENSCombatEventType : uint8
{
    CombatStarted,
    CombatEnded,
    UnitSpawned,
    UnitDied,
    DamageApplied,
    HealingApplied,
    StatusApplied,
    StatusRemoved,
    UnitMoved,
    UnitMerged,
    BoardChanged
};

/** Dados compactos, orientados a evento, para resumo, telemetria e UI futura. */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSCombatRuntimeEvent
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) ENSCombatEventType Type = ENSCombatEventType::CombatStarted;
    UPROPERTY(BlueprintReadOnly) float CombatTime = 0.0f;
    UPROPERTY(BlueprintReadOnly) FGuid SourceInstanceId;
    UPROPERTY(BlueprintReadOnly) FGuid TargetInstanceId;
    UPROPERTY(BlueprintReadOnly) FName SourceCardId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName StatusId = NAME_None;
    UPROPERTY(BlueprintReadOnly) float Value = 0.0f;
    UPROPERTY(BlueprintReadOnly) FString Context;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FNSOnCombatRuntimeEvent, const FNSCombatRuntimeEvent&);
