#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Strategy/NSWarSystemsTypes.h"
#include "NSStrategicCatalogSubsystem.generated.h"

UCLASS()
class MEUPROJETO_API UNSStrategicCatalogSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    bool Reload();
    const FNSWarCouncilDirective* FindDirective(FName DirectiveId) const;
    void GetDirectivesForFaction(FName FactionId,
        TArray<const FNSWarCouncilDirective*>& OutDirectives) const;
    void BuildCouncilOptions(FName FactionId, const FNSPlayerStrategicState& State,
        int32 Round, int32 PlayerIndex, bool bHasValidWarriorTarget,
        TArray<FNSWarCouncilDirective>& OutOptions) const;
    // Compatibility overload for callers that do not collect valid Warrior targets yet.
    void BuildCouncilOptions(FName FactionId, const FNSPlayerStrategicState& State,
        int32 Round, int32 PlayerIndex, TArray<FNSWarCouncilDirective>& OutOptions) const;
    bool IsValid() const { return bValid; }
    const TArray<FString>& GetErrors() const { return Errors; }

private:
    TMap<FName, FNSWarCouncilDirective> Directives;
    TArray<FString> Errors;
    bool bValid = false;
};
