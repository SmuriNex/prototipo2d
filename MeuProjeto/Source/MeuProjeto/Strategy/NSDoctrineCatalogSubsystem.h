#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Strategy/NSStrategicGameplayTypes.h"
#include "NSDoctrineCatalogSubsystem.generated.h"

/** Catálogo de Doutrinas carregado de Content/Data/Strategy/doctrines.json. */
UCLASS()
class MEUPROJETO_API UNSDoctrineCatalogSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    bool Reload();
    bool IsValid() const { return bValid; }
    const TArray<FString>& GetErrors() const { return Errors; }
    const FNSDoctrineDefinition* FindDoctrine(FName DoctrineId) const;
    void GetCategories(TArray<FName>& OutCategories) const;
    void GetVariants(FName CategoryId, TArray<FNSDoctrineDefinition>& OutVariants) const;
    int32 GetDoctrineCount() const { return Doctrines.Num(); }

private:
    TMap<FName, FNSDoctrineDefinition> Doctrines;
    TArray<FString> Errors;
    bool bValid = false;
};
