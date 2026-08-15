#pragma once

#include "CoreMinimal.h"
#include "Combat/NSCombatV2Types.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NSCombatDataSubsystem.generated.h"

UCLASS()
class MEUPROJETO_API UNSCombatDataSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    bool ReloadCombatData();
    const FNSStatusEffectDefinition* FindStatusEffect(FName EffectId) const;
    void GetStatusEffects(TArray<FNSStatusEffectDefinition>& OutDefinitions) const;
    bool IsCombatDataValid() const { return bDataValid; }
    const TArray<FString>& GetValidationErrors() const { return ValidationErrors; }

private:
    UPROPERTY(Transient) TMap<FName, FNSStatusEffectDefinition> StatusEffects;
    UPROPERTY(Transient) TArray<FString> ValidationErrors;
    bool bDataValid = false;
};
