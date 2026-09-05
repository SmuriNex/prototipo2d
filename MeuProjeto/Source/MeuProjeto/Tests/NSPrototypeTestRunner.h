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
    void RunPhase4LifecycleTest();
    bool RunArchitectureSeparationTest(FString& OutDetails) const;
    bool RunPhase1VisualArchitectureTest(FString& OutDetails) const;
    bool RunPhase2FullscreenArchitectureTest(FString& OutDetails) const;
    bool RunPhase3PrimitivePresentationTest(FString& OutDetails) const;
    bool RunPhase3LegacyRegressionTest(FString& OutDetails) const;
    bool RunPhase4BoardSpatialInteractionTest(FString& OutDetails) const;
    bool RunPhase4LegacyRegressionTest(FString& OutDetails) const;
    bool RunRoundTableDataTest(FString& OutDetails) const;
    bool RunFourFactionDataTest(FString& OutDetails) const;
    bool RunDoctrineDataTest(FString& OutDetails) const;
    bool RunCouncilV2DataTest(FString& OutDetails) const;
    bool RunFusionEvolutionTest(FString& OutDetails) const;
    bool RunFusionMergeRulesTest(FString& OutDetails) const;
    bool RunFusionDataTest(FString& OutDetails) const;
    bool RunWarriorRosterValidationTest(FString& OutDetails) const;
    bool RunRecruitmentFocusTest(FString& OutDetails) const;
    bool RunWarMarketRemovalTest(FString& OutDetails) const;
    bool RunCombatSummaryTest(FString& OutDetails) const;
    bool RunLocalTelemetryTest(FString& OutDetails) const;
    bool RunNewWarriorVisualIntegrityTest(FString& OutDetails) const;
    bool RunBaseEconomyRulesTest(FString& OutDetails) const;
    bool RunAudioLayerTest(FString& OutDetails) const;
    bool RunVisualValidationTest(FString& OutDetails) const;
    bool RunCombatV2FoundationTest(FString& OutDetails) const;
    bool RunPhase5CombatCoreTest(FString& OutDetails) const;
    bool RunPhase5ProjectilePresentationTest(FString& OutDetails) const;
    bool RunPhase6CGameplayV2Test(FString& OutDetails) const;
    void RunFactionE2ETest();
    void Finish(bool bSuccess, const FString& Marker, const FString& Details) const;
    TWeakObjectPtr<ANSBoardPlayerController> Controller;
    FString RequestedTest;
};
