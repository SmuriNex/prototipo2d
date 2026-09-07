#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Components/ActorComponent.h"
#include "NSMatchResolutionComponent.generated.h"

/** Immutable inputs captured when one combat finishes. */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSMatchResolutionInput
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    int32 PlayerA = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly)
    int32 PlayerB = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly)
    int32 SurvivorsA = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 SurvivorsB = 0;

    UPROPERTY(BlueprintReadOnly)
    float RemainingTotalHealthA = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    float RemainingTotalHealthB = 0.0f;
};

/**
 * Pure resolution output. Applying damage, economy, elimination and ranking is
 * deliberately left to their authoritative match systems.
 */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSMatchResolutionResult
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    int32 WinnerIndex = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly)
    int32 LoserIndex = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly)
    int32 SurvivingUnitDifference = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 BaseDamage = 0;

    UPROPERTY(BlueprintReadOnly)
    bool bDraw = false;
};

/**
 * Stateless combat-result policy after Configure(). It reads only the combat
 * snapshot supplied by the caller and never mutates Match State or either
 * participant. There is intentionally no attacker/defender damage modifier.
 */
UCLASS(ClassGroup=(Match), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSMatchResolutionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSMatchResolutionComponent();

    void Configure(const FNSGameplayBalance& Balance);
    FNSMatchResolutionResult Resolve(const FNSMatchResolutionInput& Input) const;
    int32 CalculateBaseDamage(int32 SurvivingUnitDifference) const;

    int32 GetInitialBaseHealth() const { return InitialBaseHealth; }
    int32 GetBaseDamageFlat() const { return BaseDamageFlat; }
    int32 GetBaseDamagePerSurvivor() const { return BaseDamagePerSurvivor; }
    float GetHealthTieTolerance() const { return HealthTieTolerance; }

private:
    int32 InitialBaseHealth = 100;
    int32 BaseDamageFlat = 4;
    int32 BaseDamagePerSurvivor = 3;
    float HealthTieTolerance = 0.01f;
};
