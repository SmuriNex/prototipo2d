#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Strategy/NSWarSystemsTypes.h"
#include "NSLocalTelemetrySubsystem.generated.h"

UCLASS(Config=Game, DefaultConfig)
class MEUPROJETO_API UNSLocalTelemetrySubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    void StartSession(FName FactionId);
    void RecordEvent(const FString& Type, const TMap<FString, FString>& Fields = {});
    void RecordCombatSummary(const FNSCombatSummary& Summary,
        bool bGhostCombat = false, bool bDraw = false);
    /** Read-only inspection of recorded events without reading/writing disk. */
    FString GetLastEventField(const FString& EventType, const FString& FieldName) const;
    bool Flush();
    bool IsEnabled() const { return bEnabled; }
    void SetEnabledForTest(bool bNewEnabled) { bEnabled = bNewEnabled; }
    const FString& GetLastFilePath() const { return LastFilePath; }
    int32 GetEventCount() const { return Events.Num(); }
private:
    UPROPERTY(Config) bool bEnabled = true;
    FString SessionId;
    FString Faction;
    FString StartedUtc;
    double StartedSeconds = 0.0;
    FString LastFilePath;
    TArray<TSharedPtr<class FJsonValue>> Events;
};
