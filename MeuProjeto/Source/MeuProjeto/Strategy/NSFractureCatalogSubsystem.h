#pragma once

#include "CoreMinimal.h"
#include "Strategy/NSStrategicGameplayTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NSFractureCatalogSubsystem.generated.h"

/** Catálogo fechado dos oito bônus provisórios da Fratura Dimensional. */
UCLASS()
class MEUPROJETO_API UNSFractureCatalogSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    bool Reload();
    bool IsValid() const { return bValid; }
    const TArray<FString>& GetErrors() const { return Errors; }
    int32 GetBonusCount() const { return Bonuses.Num(); }
    const FNSFractureBonusDefinition* FindBonus(FName BonusId) const;
    void GetAllBonuses(TArray<FNSFractureBonusDefinition>& OutBonuses) const;

private:
    TMap<FName, FNSFractureBonusDefinition> Bonuses;
    TArray<FString> Errors;
    bool bValid = false;
};
