#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NSPrototypeTestRunner.generated.h"

class ANSBoardPlayerController;

UCLASS(ClassGroup=(Testing), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSPrototypeTestRunner : public UActorComponent
{
    GENERATED_BODY()
public:
    UNSPrototypeTestRunner();
    void Initialize(ANSBoardPlayerController* InController);
    bool TryScheduleRequestedTest();
    const FString& GetRequestedTest() const { return RequestedTest; }

private:
    void RunRequestedTest();
    bool RunArchitectureSeparationTest(FString& OutDetails) const;
    bool RunRoundTableDataTest(FString& OutDetails) const;
    bool RunFourFactionDataTest(FString& OutDetails) const;
    bool RunWarCouncilTest(FString& OutDetails) const;
    bool RunWarCouncilDataTest(FString& OutDetails) const;
    bool RunSupportDirectiveMigrationTest(FString& OutDetails) const;
    bool RunBranchEvolutionTest(FString& OutDetails) const;
    bool RunBranchMergeRulesTest(FString& OutDetails) const;
    bool RunAllSpecializationsDataTest(FString& OutDetails) const;
    bool RunBotSpecializationTest(FString& OutDetails) const;
    bool RunWarriorRosterValidationTest(FString& OutDetails) const;
    bool RunRecruitmentFocusTest(FString& OutDetails) const;
    bool RunWarMarketRemovalTest(FString& OutDetails) const;
    bool RunCombatSummaryTest(FString& OutDetails) const;
    bool RunLocalTelemetryTest(FString& OutDetails) const;
    bool RunNewWarriorVisualIntegrityTest(FString& OutDetails) const;
    bool RunBaseEconomyRulesTest(FString& OutDetails) const;
    bool RunAudioLayerTest(FString& OutDetails) const;
    bool RunCombatV2FoundationTest(FString& OutDetails) const;
    void Finish(bool bSuccess, const FString& Marker, const FString& Details) const;
    TWeakObjectPtr<ANSBoardPlayerController> Controller;
    FString RequestedTest;
};
