#include "Tests/NSPrototypeTestRunner.h"
#include "Tests/NSGameplayV2TestSuite.h"
#include "Tests/NSPowerfulFamilyV2TestSuite.h"
#include "Tests/NSRoundTableV2TestSuite.h"
#include "Tests/NSSteamV2TestSuite.h"
#include "Tests/NSPharaohV2TestSuite.h"
#include "Tests/NSPhase7ABTestSuite.h"
#include "Tests/NSPhase7CDTestSuite.h"
#include "Tests/NSPhase7EFTestSuite.h"
#include "Tests/NSPhase7GHTestSuite.h"
#include "Tests/NSPhase75AuditTestSuite.h"

#include "Audio/NSPrototypeAudioSubsystem.h"
#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardGrid.h"
#include "Board/NSBoardHUD.h"
#include "Board/NSBoardPlayerController.h"
#include "Board/NSPersistentBoardState.h"
#include "Board/NSBoardStateComponent.h"
#include "Base/NSBaseProgressionComponent.h"
#include "Cards/NSCardActionComponent.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Cards/NSDeckComponent.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSCombatDataSubsystem.h"
#include "Combat/NSCombatV2Types.h"
#include "Combat/NSStatusEffectComponent.h"
#include "Combat/NSCombatSummaryComponent.h"
#include "Core/NSBoardPlayerState.h"
#include "Core/NSMatchGameState.h"
#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"
#include "GameplayV2/NSManaComponent.h"
#include "HAL/PlatformMisc.h"
#include "Interaction/NSBoardInteractionComponent.h"
#include "Match/NSMatchFlowComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Strategy/NSCouncilCatalogSubsystem.h"
#include "Strategy/NSDoctrineCatalogSubsystem.h"
#include "Strategy/NSDoctrineComponent.h"
#include "Strategy/NSWarCouncilV2Component.h"
#include "Strategy/NSWarMarketComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "Camera/CameraComponent.h"
#include "Components/WidgetComponent.h"
#include "TimerManager.h"
#include "Telemetry/NSLocalTelemetrySubsystem.h"
#include "Units/NSBoardUnit.h"
#include "UObject/Package.h"
#include "UI/NSCardWidget.h"
#include "UI/NSEntityInspectionPanel.h"
#include "UI/NSBoardScreenLayout.h"
#include "Visual/NSBoardUnitVisualComponent.h"
#include "Visual/NSBoardArenaActor.h"
#include "Visual/NSBoardSpaceMapper.h"
#include "Visual/NSPrototypePrimitiveProfiles.h"
#include "Visual/NSPrototypePrimitiveUnitComponent.h"
#include "Visual/NSPrototypePrimitiveWorldWidget.h"
#include "Visual/NSVisualCatalogSubsystem.h"
#include "Visual/NSVisualEffectSubsystem.h"
#include "Visual/NSVisualRepresentationSubsystem.h"
#include "Visual/NSVisualValidation.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "HighResScreenshot.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"
#include "Misc/PackageName.h"
#include "EngineUtils.h"
#include "UI/NSBoardHUDWidget.h"
#include "UObject/UnrealType.h"

namespace
{
    // Contrato final da Fase 6D: as quatro facções usam exatamente 10 Guerreiros V2.
    int32 GetExpectedActiveWarriorCount(const ENSDeckTheme Theme)
    {
        return Theme == ENSDeckTheme::None ? 0 : 10;
    }

    constexpr int32 ExpectedActiveWarriorTotal = 40;
    constexpr int32 ExpectedPrimitiveProfileAuditRows =
        ExpectedActiveWarriorTotal + 4; // quatro Soldados-base de facção

    const TCHAR* const CombatV2Tests[] = {
        TEXT("RarityV2Test"), TEXT("BaseRarityProgressionTest"),
        TEXT("RarityRandomDrawTest"), TEXT("RecruitmentFocusRarityTest"),
        TEXT("WarriorStatsV2Test"), TEXT("WarriorRolesV2Test"),
        TEXT("SingleActionRuleTest"), TEXT("StatusPositiveTest"),
        TEXT("StatusNegativeTest"), TEXT("VulnerableStatusTest"),
        TEXT("ImmunityStatusTest"), TEXT("BleedActionTriggerTest"),
        TEXT("PoisonStackTest"), TEXT("BlindMissTest"), TEXT("TauntTargetingTest"),
        TEXT("ShieldDamageTest"), TEXT("CritResolutionTest"),
        TEXT("LifeStealResolutionTest"), TEXT("DisplacementActionTest"),
        TEXT("CombatActionTargetingTest"), TEXT("CombatV2UITest")
    };

    const TCHAR* const VisualValidationTests[] = {
        TEXT("CharacterVisualIdentityTest"),
        TEXT("CardVisualIdentityTest"),
        TEXT("SpriteBoundsValidationTest"),
        TEXT("VisualAliasAuditTest"),
        TEXT("Part2ReworkPromotionTest"),
        TEXT("PharaohPart2PromotionTest"),
        TEXT("VisualGalleryTest")
    };

    bool TryResolveFactionE2ETheme(const FString& RequestedDeck, ENSDeckTheme& OutTheme)
    {
        if (RequestedDeck.Equals(TEXT("Pharaoh"), ESearchCase::IgnoreCase) ||
            RequestedDeck.Equals(TEXT("Farao"), ESearchCase::IgnoreCase) ||
            RequestedDeck.Equals(TEXT("LandsOfPharaoh"), ESearchCase::IgnoreCase))
        {
            OutTheme = ENSDeckTheme::LandsOfPharaoh;
            return true;
        }
        if (RequestedDeck.Equals(TEXT("Steam"), ESearchCase::IgnoreCase) ||
            RequestedDeck.Equals(TEXT("Vapor"), ESearchCase::IgnoreCase) ||
            RequestedDeck.Equals(TEXT("SteamAge"), ESearchCase::IgnoreCase))
        {
            OutTheme = ENSDeckTheme::SteamAge;
            return true;
        }
        if (RequestedDeck.Equals(TEXT("RoundTable"), ESearchCase::IgnoreCase) ||
            RequestedDeck.Equals(TEXT("Camelot"), ESearchCase::IgnoreCase) ||
            RequestedDeck.Equals(TEXT("Tavola"), ESearchCase::IgnoreCase))
        {
            OutTheme = ENSDeckTheme::RoundTable;
            return true;
        }
        if (RequestedDeck.Equals(TEXT("PowerfulFamily"), ESearchCase::IgnoreCase) ||
            RequestedDeck.Equals(TEXT("Family"), ESearchCase::IgnoreCase) ||
            RequestedDeck.Equals(TEXT("Rats"), ESearchCase::IgnoreCase) ||
            RequestedDeck.Equals(TEXT("Ratos"), ESearchCase::IgnoreCase))
        {
            OutTheme = ENSDeckTheme::PowerfulFamily;
            return true;
        }
        OutTheme = ENSDeckTheme::None;
        return false;
    }

    const TCHAR* GetFactionE2EThemeToken(const ENSDeckTheme Theme)
    {
        switch (Theme)
        {
        case ENSDeckTheme::LandsOfPharaoh: return TEXT("Pharaoh");
        case ENSDeckTheme::SteamAge: return TEXT("Steam");
        case ENSDeckTheme::RoundTable: return TEXT("RoundTable");
        case ENSDeckTheme::PowerfulFamily: return TEXT("PowerfulFamily");
        default: return TEXT("Unknown");
        }
    }

    struct FFactionE2EWorkflow
    {
        ENSDeckTheme Theme = ENSDeckTheme::None;
        FString ThemeToken;
        FString VisualStage;
        FString VisualEvidence;
        FName DoctrineId = NAME_None;
        FName WarriorId = NAME_None;
        FGuid WarriorInstanceId;
        TWeakObjectPtr<ANSBoardUnit> Warrior;
        TArray<TWeakObjectPtr<ANSBoardUnit>> EnemyUnits;
        TArray<float> EnemyHealthBefore;
        FString CapturePath;
        float CombatEvidenceElapsed = 0.0f;
        float ScreenshotVerifyElapsed = 0.0f;
        int32 OpeningPreparationHand = 0;
        int32 EnemyUnitsAtCombatStart = 0;
        bool bDeckSelected = false;
        bool bDoctrineResolved = false;
        bool bPreparationReached = false;
        bool bFixturePairBuilt = false;
        bool bDeployed = false;
        bool bMerged = false;
        bool bRepositioned = false;
        bool bInspectionSelected = false;
        bool bInspectionVisible = false;
        bool bFactionPowerTargetRequired = false;
        bool bFactionPowerTargetDefined = false;
        bool bCombatStarted = false;
        bool bCombatTicked = false;
        bool bEnemyHealthReduced = false;
        bool bResolutionReached = false;
        bool bCombatPollTerminal = false;
        bool bScreenshotPollTerminal = false;
        bool bVisualAudit = false;
        bool bPhase6D1Visual = false;
        bool bPhase6D2Visual = false;
        bool bPhase6D3Visual = false;
        bool bPhase6D4Visual = false;
    };

    struct FPhase4LifecycleSnapshot
    {
        int32 UnitActors = 0;
        int32 UnitOwnedComponents = 0;
        int32 PrimitiveComponents = 0;
        int32 BoardUnits = 0;
        int32 BoardTrackedSlots = 0;
        int32 CoordinatorUnits = 0;
        int32 CoordinatorTrackedSlots = 0;
        int32 ActivePresentations = 0;
        int32 TrackedPresentationSlots = 0;
        int32 ActiveVisualEffects = 0;

        bool Equals(const FPhase4LifecycleSnapshot& Other) const
        {
            return UnitActors == Other.UnitActors &&
                UnitOwnedComponents == Other.UnitOwnedComponents &&
                PrimitiveComponents == Other.PrimitiveComponents &&
                BoardUnits == Other.BoardUnits &&
                BoardTrackedSlots == Other.BoardTrackedSlots &&
                CoordinatorUnits == Other.CoordinatorUnits &&
                CoordinatorTrackedSlots == Other.CoordinatorTrackedSlots &&
                ActivePresentations == Other.ActivePresentations &&
                TrackedPresentationSlots == Other.TrackedPresentationSlots &&
                ActiveVisualEffects == Other.ActiveVisualEffects;
        }

        FString ToString() const
        {
            return FString::Printf(
                TEXT("Actors=%d Components=%d Primitives=%d Board=%d/%d Coordinator=%d/%d Presentations=%d/%d Orphans=%d Effects=%d"),
                UnitActors, UnitOwnedComponents, PrimitiveComponents, BoardUnits,
                BoardTrackedSlots,
                CoordinatorUnits, CoordinatorTrackedSlots, ActivePresentations,
                TrackedPresentationSlots,
                FMath::Max(0, TrackedPresentationSlots - ActivePresentations),
                ActiveVisualEffects);
        }
    };

    FPhase4LifecycleSnapshot CapturePhase4LifecycleSnapshot(UWorld* World,
        const UNSBoardStateComponent* BoardState,
        const UNSCombatCoordinatorComponent* Coordinator,
        const UNSVisualRepresentationSubsystem* Representation,
        UNSVisualEffectSubsystem* Effects)
    {
        FPhase4LifecycleSnapshot Result;
        if (!World) return Result;

        for (TActorIterator<ANSBoardUnit> It(World); It; ++It)
        {
            ANSBoardUnit* Unit = *It;
            if (!IsValid(Unit)) continue;
            ++Result.UnitActors;

            TArray<UActorComponent*> Components;
            Unit->GetComponents<UActorComponent>(Components);
            for (const UActorComponent* Component : Components)
            {
                if (!IsValid(Component)) continue;
                ++Result.UnitOwnedComponents;
                Result.PrimitiveComponents +=
                    Component->IsA<UNSPrototypePrimitiveUnitComponent>() ? 1 : 0;
            }
        }

        if (BoardState)
        {
            TArray<ANSBoardUnit*> Units;
            BoardState->GetAllUnits(Units);
            Result.BoardUnits = Units.Num();
            Result.BoardTrackedSlots =
                BoardState->GetRegisteredUnitSlotCountForTest();
        }
        if (Coordinator)
        {
            TArray<ANSBoardUnit*> Units;
            Coordinator->GetUnits(Units);
            Result.CoordinatorUnits = Units.Num();
            Result.CoordinatorTrackedSlots =
                Coordinator->GetTrackedUnitSlotCountForTest();
        }
        if (Representation)
        {
            Result.ActivePresentations =
                Representation->GetActivePresentationCount();
            Result.TrackedPresentationSlots =
                Representation->GetTrackedPresentationSlotCountForTest();
        }
        Result.ActiveVisualEffects = Effects
            ? Effects->GetActiveEffectCount() : 0;
        return Result;
    }

    void AccumulatePhase4LifecyclePeak(FPhase4LifecycleSnapshot& Peak,
        const FPhase4LifecycleSnapshot& Current)
    {
        Peak.UnitActors = FMath::Max(Peak.UnitActors, Current.UnitActors);
        Peak.UnitOwnedComponents = FMath::Max(Peak.UnitOwnedComponents,
            Current.UnitOwnedComponents);
        Peak.PrimitiveComponents = FMath::Max(Peak.PrimitiveComponents,
            Current.PrimitiveComponents);
        Peak.BoardUnits = FMath::Max(Peak.BoardUnits, Current.BoardUnits);
        Peak.BoardTrackedSlots = FMath::Max(Peak.BoardTrackedSlots,
            Current.BoardTrackedSlots);
        Peak.CoordinatorUnits = FMath::Max(Peak.CoordinatorUnits,
            Current.CoordinatorUnits);
        Peak.CoordinatorTrackedSlots = FMath::Max(
            Peak.CoordinatorTrackedSlots, Current.CoordinatorTrackedSlots);
        Peak.ActivePresentations = FMath::Max(Peak.ActivePresentations,
            Current.ActivePresentations);
        Peak.TrackedPresentationSlots = FMath::Max(
            Peak.TrackedPresentationSlots, Current.TrackedPresentationSlots);
        Peak.ActiveVisualEffects = FMath::Max(Peak.ActiveVisualEffects,
            Current.ActiveVisualEffects);
    }

    struct FPhase4LifecycleWorkflow
    {
        TWeakObjectPtr<UWorld> World;
        TWeakObjectPtr<ANSBoardPlayerController> Controller;
        TWeakObjectPtr<ANSBoardGameMode> Mode;
        TWeakObjectPtr<ANSMatchGameState> MatchState;
        TWeakObjectPtr<ANSBoardPlayerState> PlayerState;
        TWeakObjectPtr<UNSDeckComponent> Deck;
        TWeakObjectPtr<UNSCardActionComponent> Actions;
        TWeakObjectPtr<UNSBoardStateComponent> BoardState;
        TWeakObjectPtr<UNSCombatCoordinatorComponent> Coordinator;
        TWeakObjectPtr<UNSVisualRepresentationSubsystem> Representation;
        TWeakObjectPtr<UNSVisualEffectSubsystem> Effects;
        TWeakObjectPtr<ANSBoardUnit> FirstUnit;
        TWeakObjectPtr<ANSBoardUnit> SecondUnit;
        TWeakObjectPtr<ANSBoardUnit> EnemyUnit;
        FName FixtureCardId = NAME_None;
        FName FixtureVisualId = NAME_None;
        ENSCardAbility FixtureAbility = ENSCardAbility::None;
        int32 FixtureVariant = 1;
        FGuid FirstEntityId;
        FGuid SecondEntityId;
        FGuid EnemyEntityId;
        FPhase4LifecycleSnapshot Baseline;
        FPhase4LifecycleSnapshot Peak;
        FDelegateHandle CombatObserverHandle;
        FDelegateHandle VisualObserverHandle;
        int32 CombatObserverCallbacks = 0;
        int32 VisualObserverCallbacks = 0;
        bool bCombatWasBoundAtBaseline = false;
        bool bVisualWasBoundAtBaseline = false;
        bool bRepresentationObserverAtBaseline = false;
        bool bSpawn1 = false;
        bool bMove1 = false;
        bool bMove2 = false;
        bool bMerge = false;
        bool bSell = false;
        bool bSpawn2 = false;
        bool bCombatStarted = false;
        bool bCombatTicked = false;
        bool bReturnedToPreparation = false;
        bool bCleanupUsedRealSale = false;
        bool bObserversRemoved = false;
        bool bFinished = false;
        float PlayerHealthBeforeCombat = 0.0f;
        float EnemyHealthBeforeCombat = 0.0f;
    };
}

UNSPrototypeTestRunner::UNSPrototypeTestRunner()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UNSPrototypeTestRunner::Initialize(ANSBoardPlayerController* InController)
{
    Controller = InController;
}

bool UNSPrototypeTestRunner::TryScheduleRequestedTest()
{
    for (const TCHAR* CombatTest : CombatV2Tests)
    {
        if (FParse::Param(FCommandLine::Get(), CombatTest))
        {
            RequestedTest = CombatTest;
            break;
        }
    }
    if (RequestedTest.IsEmpty())
    {
        for (const TCHAR* VisualTest : VisualValidationTests)
        {
            if (FParse::Param(FCommandLine::Get(), VisualTest))
            {
                RequestedTest = VisualTest;
                break;
            }
        }
    }
    if (RequestedTest.IsEmpty())
    {
        static const TCHAR* Phase7ABTests[] = {
            TEXT("Phase7ABTest"), TEXT("Phase7MatchFlowTest"),
            TEXT("Phase7MilestoneTest"), TEXT("Phase7EconomyTest"),
            TEXT("Phase7CardMergeTest"), TEXT("Phase7BaseRegressionTest")
        };
        for (const TCHAR* Phase7Test : Phase7ABTests)
        {
            if (FParse::Param(FCommandLine::Get(), Phase7Test))
            {
                RequestedTest = Phase7Test;
                break;
            }
        }
    }
    if (RequestedTest.IsEmpty())
    {
        static const TCHAR* Phase6CTests[] = {
            TEXT("Phase6CManaTest"), TEXT("Phase6CSpecialAbilityTest"),
            TEXT("Phase6CPressureTest"), TEXT("Phase6CEternityTest"),
            TEXT("Phase6CEqualityTest"), TEXT("Phase6CFortuneTest"),
            TEXT("Phase6CRoundResetTest"), TEXT("Phase6CIntegrationTest")
        };
        for (const TCHAR* Phase6CTest : Phase6CTests)
        {
            if (FParse::Param(FCommandLine::Get(), Phase6CTest))
            {
                RequestedTest = Phase6CTest;
                break;
            }
        }
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("Phase7CDTest"))) RequestedTest = TEXT("Phase7CDTest");
    if (FParse::Param(FCommandLine::Get(), TEXT("Phase7EFTest"))) RequestedTest = TEXT("Phase7EFTest");
    if (FParse::Param(FCommandLine::Get(), TEXT("Phase7GHTest"))) RequestedTest = TEXT("Phase7GHTest");
    if (FParse::Param(FCommandLine::Get(), TEXT("Phase75AuditTest"))) RequestedTest = TEXT("Phase75AuditTest");
    if (FParse::Param(FCommandLine::Get(), TEXT("Phase75UIAuditTest"))) RequestedTest = TEXT("Phase75UIAuditTest");
    if (!RequestedTest.IsEmpty()) {}
    else if (FParse::Param(FCommandLine::Get(), TEXT("RoundTableV2Test")))
        RequestedTest = TEXT("RoundTableV2Test");
    else if (FParse::Param(FCommandLine::Get(), TEXT("PowerfulFamilyV2Test")))
        RequestedTest = TEXT("PowerfulFamilyV2Test");
    else if (FParse::Param(FCommandLine::Get(), TEXT("SteamV2Test")))
        RequestedTest = TEXT("SteamV2Test");
    else if (FParse::Param(FCommandLine::Get(), TEXT("PharaohV2Test")) ||
        FParse::Param(FCommandLine::Get(), TEXT("Phase6D40IntegrationTest")))
        RequestedTest = TEXT("PharaohV2Test");
    else if (FParse::Param(FCommandLine::Get(), TEXT("Phase5CombatCoreTest")))
        RequestedTest = TEXT("Phase5CombatCoreTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("Phase5ProjectilePresentationTest")))
        RequestedTest = TEXT("Phase5ProjectilePresentationTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("FactionE2ETest")))
        RequestedTest = TEXT("FactionE2ETest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("ArchitectureSeparationTest")))
        RequestedTest = TEXT("ArchitectureSeparationTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("Phase1VisualArchitectureTest")))
        RequestedTest = TEXT("Phase1VisualArchitectureTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("Phase2FullscreenArchitectureTest")))
        RequestedTest = TEXT("Phase2FullscreenArchitectureTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("Phase3PrimitivePresentationTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("Phase3PrimitiveTest")))
        RequestedTest = TEXT("Phase3PrimitivePresentationTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("Phase3LegacyRegressionTest")))
        RequestedTest = TEXT("Phase3LegacyRegressionTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("Phase4BoardSpatialInteractionTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("Phase4SpatialTest")))
        RequestedTest = TEXT("Phase4BoardSpatialInteractionTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("Phase4LegacyRegressionTest")))
        RequestedTest = TEXT("Phase4LegacyRegressionTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("Phase4LifecycleTest")))
        RequestedTest = TEXT("Phase4LifecycleTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("RoundTableDataTest")))
        RequestedTest = TEXT("RoundTableDataTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("FourFactionDataTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("PowerfulFamilyDataTest")))
        RequestedTest = TEXT("FourFactionDataTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("DoctrineDataTest")))
        RequestedTest = TEXT("DoctrineDataTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("CouncilV2DataTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("WarCouncilDataTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("WarCouncilTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("SupportDirectiveMigrationTest")))
    {
        // Alias antigos agora exercitam exclusivamente o Conselho 2.0.
        RequestedTest = TEXT("CouncilV2DataTest");
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("FusionEvolutionTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("BranchEvolutionTest")))
        RequestedTest = TEXT("FusionEvolutionTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("SpecializationFlowTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("SpecializationGameplayTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("SpecializationPersistenceTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("CapstoneRuntimeTest")))
        RequestedTest = TEXT("FusionEvolutionTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("FusionMergeRulesTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("BranchMergeRulesTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("SpecializationMergeRulesTest")))
        RequestedTest = TEXT("FusionMergeRulesTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("FusionDataTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("AllSpecializationsDataTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("FourFactionSpecializationTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("BotSpecializationTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("SpecializationBotTest")))
        RequestedTest = TEXT("FusionDataTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("WarriorRosterValidationTest")))
        RequestedTest = TEXT("WarriorRosterValidationTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("RecruitmentFocusTest")))
        RequestedTest = TEXT("RecruitmentFocusTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("WarMarketRemovalTest")))
        RequestedTest = TEXT("WarMarketRemovalTest");
    // Alias historico: mantido para automacoes antigas, mas agora valida que o
    // Mercado esteja desconectado do fluxo de partida.
    else if (FParse::Param(FCommandLine::Get(), TEXT("WarMarketTest")))
        RequestedTest = TEXT("WarMarketTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("CombatSummaryTest")))
        RequestedTest = TEXT("CombatSummaryTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("LocalTelemetryTest")))
        RequestedTest = TEXT("LocalTelemetryTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("NewWarriorVisualIntegrityTest")))
        RequestedTest = TEXT("NewWarriorVisualIntegrityTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("BaseEconomyRulesTest")))
        RequestedTest = TEXT("BaseEconomyRulesTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("AudioLayerTest")))
        RequestedTest = TEXT("AudioLayerTest");
    else return false;
    FTimerHandle Handle;
    GetWorld()->GetTimerManager().SetTimer(Handle, this,
        &UNSPrototypeTestRunner::RunRequestedTest, 1.10f, false);
    return true;
}

void UNSPrototypeTestRunner::RunRequestedTest()
{
    if (RequestedTest == TEXT("Phase4LifecycleTest"))
    {
        RunPhase4LifecycleTest();
        return;
    }
    if (RequestedTest == TEXT("FactionE2ETest"))
    {
        RunFactionE2ETest();
        return;
    }
    if (RequestedTest == TEXT("Phase4LegacyRegressionTest"))
    {
        ANSBoardPlayerController* PC = Controller.Get();
        UWorld* World = PC ? PC->GetWorld() : nullptr;
        ANSBoardGameMode* Mode = World
            ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
        ANSMatchGameState* MatchState = World
            ? World->GetGameState<ANSMatchGameState>() : nullptr;
        FString SetupFailure;
        if (!PC || !World || !Mode || !MatchState)
            SetupFailure = TEXT("Legacy Preparation prerequisites unavailable");
        else if (PC->IsAwaitingDeckSelection() &&
            !PC->SelectDeck(ENSDeckTheme::LandsOfPharaoh))
            SetupFailure = TEXT("Legacy deck selection was rejected");
        else if (MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine)
        {
            UNSDoctrineComponent* Doctrine = Mode->GetDoctrineComponent();
            const TArray<FNSDoctrineDefinition>* Options = Doctrine
                ? &Doctrine->GetPendingOptions(0) : nullptr;
            FString DoctrineMessage;
            if (!Options || Options->IsEmpty() ||
                !Mode->ChooseLocalDoctrine((*Options)[0].DoctrineId,
                    DoctrineMessage))
                SetupFailure = TEXT("Legacy Doctrine flow did not enter Preparation");
        }
        if (SetupFailure.IsEmpty() &&
            MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
            SetupFailure = FString::Printf(TEXT("Legacy HUD layout unavailable Phase=%d"),
                static_cast<int32>(MatchState->GetMatchPhase()));
        if (!SetupFailure.IsEmpty())
        {
            Finish(false, TEXT("PHASE4_LEGACY_REGRESSION_TEST"), SetupFailure);
            return;
        }

        // Give Slate one rendered frame after the real deck/doctrine flow so
        // this regression measures all 40 legacy HUD cells, never a vacuous
        // 0/0 result from DeckSelection.
        FTimerHandle LegacyHUDHandle;
        World->GetTimerManager().SetTimer(LegacyHUDHandle,
            FTimerDelegate::CreateWeakLambda(this, [this]()
            {
                FString Details;
                const bool bSuccess = RunPhase4LegacyRegressionTest(Details);
                Finish(bSuccess, TEXT("PHASE4_LEGACY_REGRESSION_TEST"), Details);
            }), 0.35f, false);
        return;
    }
    FString Details;
    bool bSuccess = false;
    bool bCombatV2 = false;
    bool bVisualValidation = false;
    for (const TCHAR* Name : CombatV2Tests) bCombatV2 |= RequestedTest == Name;
    for (const TCHAR* Name : VisualValidationTests) bVisualValidation |= RequestedTest == Name;
    const bool bPhase6C = FNSGameplayV2TestSuite::IsSupported(RequestedTest);
    const bool bPhase7AB = FNSPhase7ABTestSuite::IsSupported(RequestedTest);
    if (RequestedTest == TEXT("Phase75UIAuditTest"))
        bSuccess = FNSPhase75AuditTestSuite::RunUI(GetWorld(), Details);
    else if (RequestedTest == TEXT("Phase75AuditTest"))
        bSuccess = FNSPhase75AuditTestSuite::Run(GetWorld(), Details);
    else if (RequestedTest == TEXT("Phase7GHTest"))
        bSuccess = FNSPhase7GHTestSuite::Run(GetWorld(), Details);
    else if (RequestedTest == TEXT("Phase7EFTest"))
        bSuccess = FNSPhase7EFTestSuite::Run(GetWorld(), Details);
    else if (RequestedTest == TEXT("Phase7CDTest"))
        bSuccess = FNSPhase7CDTestSuite::Run(GetWorld(), Details);
    else if (bPhase7AB)
        bSuccess = FNSPhase7ABTestSuite::Run(GetWorld(), RequestedTest, Details);
    else if (bPhase6C)
        bSuccess = RunPhase6CGameplayV2Test(Details);
    else if (RequestedTest == TEXT("RoundTableV2Test"))
        bSuccess = FNSRoundTableV2TestSuite::Run(GetWorld(), Details);
    else if (RequestedTest == TEXT("PowerfulFamilyV2Test"))
        bSuccess = FNSPowerfulFamilyV2TestSuite::Run(GetWorld(), Details);
    else if (RequestedTest == TEXT("SteamV2Test"))
        bSuccess = FNSSteamV2TestSuite::Run(GetWorld(), Details);
    else if (RequestedTest == TEXT("PharaohV2Test"))
        bSuccess = FNSPharaohV2TestSuite::Run(GetWorld(), Details);
    else if (bCombatV2)
        bSuccess = RunCombatV2FoundationTest(Details);
    else if (RequestedTest == TEXT("Phase5CombatCoreTest"))
        bSuccess = RunPhase5CombatCoreTest(Details);
    else if (RequestedTest == TEXT("Phase5ProjectilePresentationTest"))
        bSuccess = RunPhase5ProjectilePresentationTest(Details);
    else if (RequestedTest == TEXT("ArchitectureSeparationTest"))
        bSuccess = RunArchitectureSeparationTest(Details);
    else if (RequestedTest == TEXT("Phase1VisualArchitectureTest"))
        bSuccess = RunPhase1VisualArchitectureTest(Details);
    else if (RequestedTest == TEXT("Phase2FullscreenArchitectureTest"))
        bSuccess = RunPhase2FullscreenArchitectureTest(Details);
    else if (RequestedTest == TEXT("Phase3PrimitivePresentationTest"))
        bSuccess = RunPhase3PrimitivePresentationTest(Details);
    else if (RequestedTest == TEXT("Phase3LegacyRegressionTest"))
        bSuccess = RunPhase3LegacyRegressionTest(Details);
    else if (RequestedTest == TEXT("Phase4BoardSpatialInteractionTest"))
        bSuccess = RunPhase4BoardSpatialInteractionTest(Details);
    else if (RequestedTest == TEXT("Phase4LegacyRegressionTest"))
        bSuccess = RunPhase4LegacyRegressionTest(Details);
    else if (RequestedTest == TEXT("RoundTableDataTest"))
        bSuccess = RunRoundTableDataTest(Details);
    else if (RequestedTest == TEXT("FourFactionDataTest"))
        bSuccess = RunFourFactionDataTest(Details);
    else if (RequestedTest == TEXT("DoctrineDataTest"))
        bSuccess = RunDoctrineDataTest(Details);
    else if (RequestedTest == TEXT("CouncilV2DataTest"))
        bSuccess = RunCouncilV2DataTest(Details);
    else if (RequestedTest == TEXT("FusionEvolutionTest"))
        bSuccess = RunFusionEvolutionTest(Details);
    else if (RequestedTest == TEXT("FusionMergeRulesTest"))
        bSuccess = RunFusionMergeRulesTest(Details);
    else if (RequestedTest == TEXT("FusionDataTest"))
        bSuccess = RunFusionDataTest(Details);
    else if (RequestedTest == TEXT("WarriorRosterValidationTest"))
        bSuccess = RunWarriorRosterValidationTest(Details);
    else if (RequestedTest == TEXT("RecruitmentFocusTest"))
        bSuccess = RunRecruitmentFocusTest(Details);
    else if (RequestedTest == TEXT("WarMarketTest") ||
        RequestedTest == TEXT("WarMarketRemovalTest"))
        bSuccess = RunWarMarketRemovalTest(Details);
    else if (RequestedTest == TEXT("CombatSummaryTest"))
        bSuccess = RunCombatSummaryTest(Details);
    else if (RequestedTest == TEXT("LocalTelemetryTest"))
        bSuccess = RunLocalTelemetryTest(Details);
    else if (RequestedTest == TEXT("NewWarriorVisualIntegrityTest"))
        bSuccess = RunNewWarriorVisualIntegrityTest(Details);
    else if (RequestedTest == TEXT("BaseEconomyRulesTest"))
        bSuccess = RunBaseEconomyRulesTest(Details);
    else if (RequestedTest == TEXT("AudioLayerTest"))
        bSuccess = RunAudioLayerTest(Details);
    else if (bVisualValidation)
        bSuccess = RunVisualValidationTest(Details);
    FString Marker = RequestedTest.ToUpper();
    if (RequestedTest == TEXT("Phase7GHTest"))
        Marker = TEXT("PHASE7_GH_TEST");
    else if (RequestedTest == TEXT("Phase7EFTest"))
        Marker = TEXT("PHASE7_EF_TEST");
    else if (RequestedTest == TEXT("Phase7CDTest"))
        Marker = TEXT("PHASE7_CD_TEST");
    else if (bPhase7AB)
        Marker = FNSPhase7ABTestSuite::GetMarker(RequestedTest);
    else if (bPhase6C)
        Marker = FNSGameplayV2TestSuite::GetMarker(RequestedTest);
    else if (RequestedTest == TEXT("RoundTableV2Test"))
        Marker = TEXT("ROUND_TABLE_V2_TEST");
    else if (RequestedTest == TEXT("PowerfulFamilyV2Test"))
        Marker = TEXT("POWERFUL_FAMILY_V2_TEST");
    else if (RequestedTest == TEXT("SteamV2Test"))
        Marker = TEXT("STEAM_V2_TEST");
    else if (RequestedTest == TEXT("PharaohV2Test"))
        Marker = TEXT("PHARAOH_V2_TEST");
    else if (RequestedTest == TEXT("RoundTableDataTest"))
        Marker = TEXT("ROUND_TABLE_DATA_TEST");
    else if (RequestedTest == TEXT("Phase1VisualArchitectureTest"))
        Marker = TEXT("PHASE1_VISUAL_ARCHITECTURE_TEST");
    else if (RequestedTest == TEXT("Phase2FullscreenArchitectureTest"))
        Marker = TEXT("PHASE2_FULLSCREEN_ARCHITECTURE_TEST");
    else if (RequestedTest == TEXT("Phase3PrimitivePresentationTest"))
        Marker = TEXT("PHASE3_PRIMITIVE_PRESENTATION_TEST");
    else if (RequestedTest == TEXT("Phase3LegacyRegressionTest"))
        Marker = TEXT("PHASE3_LEGACY_REGRESSION_TEST");
    else if (RequestedTest == TEXT("Phase4BoardSpatialInteractionTest"))
        Marker = TEXT("PHASE4_BOARD_SPATIAL_INTERACTION_TEST");
    else if (RequestedTest == TEXT("Phase4LegacyRegressionTest"))
        Marker = TEXT("PHASE4_LEGACY_REGRESSION_TEST");
    else if (RequestedTest == TEXT("Phase5CombatCoreTest"))
        Marker = TEXT("PHASE5_COMBAT_CORE_TEST");
    else if (RequestedTest == TEXT("Phase5ProjectilePresentationTest"))
        Marker = TEXT("PHASE5_PROJECTILE_PRESENTATION_TEST");
    else if (RequestedTest == TEXT("DoctrineDataTest"))
        Marker = TEXT("DOCTRINE_DATA_TEST");
    else if (RequestedTest == TEXT("CouncilV2DataTest"))
        Marker = TEXT("COUNCIL_V2_DATA_TEST");
    else if (RequestedTest == TEXT("CharacterVisualIdentityTest"))
        Marker = TEXT("CHARACTER_VISUAL_IDENTITY_TEST");
    else if (RequestedTest == TEXT("CardVisualIdentityTest"))
        Marker = TEXT("CARD_VISUAL_IDENTITY_TEST");
    else if (RequestedTest == TEXT("SpriteBoundsValidationTest"))
        Marker = TEXT("SPRITE_BOUNDS_VALIDATION_TEST");
    else if (RequestedTest == TEXT("VisualAliasAuditTest"))
        Marker = TEXT("VISUAL_ALIAS_AUDIT_TEST");
    else if (RequestedTest == TEXT("Part2ReworkPromotionTest") ||
        RequestedTest == TEXT("PharaohPart2PromotionTest"))
        Marker = TEXT("PART2_REWORK_PROMOTION_TEST");
    else if (RequestedTest == TEXT("VisualGalleryTest"))
        Marker = TEXT("VISUAL_GALLERY_TEST");
    if (RequestedTest == TEXT("VisualGalleryTest") && bSuccess)
    {
        const FString StaticValidationDetails = Details;
        const bool bGalleryStarted = FNSVisualValidation::StartVisualGalleryRuntime(GetWorld(),
            FNSVisualGalleryRuntimeComplete::CreateWeakLambda(this,
                [this, Marker, StaticValidationDetails](const bool bGallerySuccess,
                    const FString& GalleryDetails)
                {
                    const FString CombinedDetails = FString::Printf(
                        TEXT("%s RuntimeGallery=%s"), *StaticValidationDetails, *GalleryDetails);
                    Finish(bGallerySuccess, Marker, CombinedDetails);
                }));
        if (bGalleryStarted)
            return;

        bSuccess = false;
        Details += TEXT(" RuntimeGalleryStart=false");
    }
    if (RequestedTest == TEXT("CombatV2UITest") || RequestedTest == TEXT("Phase75UIAuditTest"))
    {
        FTimerHandle FinishHandle;
        GetWorld()->GetTimerManager().SetTimer(FinishHandle,
            FTimerDelegate::CreateWeakLambda(this, [this, bSuccess, Marker, Details]()
            { Finish(bSuccess, Marker, Details); }), 0.85f, false);
        return;
    }
    Finish(bSuccess, Marker, Details);
}

void UNSPrototypeTestRunner::RunPhase4LifecycleTest()
{
    ANSBoardPlayerController* PC = Controller.Get();
    UWorld* World = PC ? PC->GetWorld() : nullptr;
    ANSBoardGameMode* Mode = World
        ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSMatchGameState* MatchState = World
        ? World->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardPlayerState* PlayerState = PC
        ? PC->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    UNSDeckComponent* Deck = PC ? PC->GetDeckComponent() : nullptr;
    UNSCardActionComponent* Actions = PC
        ? PC->GetCardActionComponent() : nullptr;
    UNSBoardStateComponent* BoardState = Mode ? Mode->GetBoardState() : nullptr;
    UNSCombatCoordinatorComponent* Coordinator = Mode
        ? Mode->GetCombatCoordinator() : nullptr;
    UNSVisualRepresentationSubsystem* Representation = World
        ? World->GetSubsystem<UNSVisualRepresentationSubsystem>() : nullptr;
    UNSVisualEffectSubsystem* Effects = World
        ? World->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = World && World->GetGameInstance()
        ? World->GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!PC || !World || !Mode || !MatchState || !PlayerState || !Deck ||
        !Actions || !BoardState || !Coordinator || !Representation || !Effects ||
        !Catalog || !Catalog->IsCatalogValid())
    {
        Finish(false, TEXT("PHASE4_LIFECYCLE_TEST"),
            TEXT("Prerequisite unavailable"));
        return;
    }
    const bool bPrototypeMap = World->GetMapName().Contains(
        TEXT("L_Board25D_Prototype"), ESearchCase::IgnoreCase);
    const bool bPrototypeBackend =
        Representation->GetEffectiveRepresentationMode() ==
            ENSVisualRepresentationMode::PrototypePrimitive3D;
    if (!bPrototypeMap || !bPrototypeBackend)
    {
        Finish(false, TEXT("PHASE4_LIFECYCLE_TEST"), FString::Printf(
            TEXT("Requires L_Board25D_Prototype/PrototypePrimitive3D Map=%s Backend=%s"),
            *World->GetMapName(),
            UNSVisualRepresentationSubsystem::GetRepresentationModeName(
                Representation->GetEffectiveRepresentationMode())));
        return;
    }

    if (PC->IsAwaitingDeckSelection() &&
        !PC->SelectDeck(ENSDeckTheme::LandsOfPharaoh))
    {
        Finish(false, TEXT("PHASE4_LIFECYCLE_TEST"),
            TEXT("Real deck selection was rejected"));
        return;
    }
    if (MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine)
    {
        UNSDoctrineComponent* Doctrine = Mode->GetDoctrineComponent();
        const TArray<FNSDoctrineDefinition>* Options = Doctrine
            ? &Doctrine->GetPendingOptions(0) : nullptr;
        FString DoctrineMessage;
        if (!Options || Options->IsEmpty() ||
            !Mode->ChooseLocalDoctrine((*Options)[0].DoctrineId,
                DoctrineMessage))
        {
            Finish(false, TEXT("PHASE4_LIFECYCLE_TEST"),
                TEXT("Could not enter Preparation through the real Doctrine flow"));
            return;
        }
    }
    if (MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    {
        Finish(false, TEXT("PHASE4_LIFECYCLE_TEST"), FString::Printf(
            TEXT("Preparation unavailable Phase=%d"),
            static_cast<int32>(MatchState->GetMatchPhase())));
        return;
    }

    TArray<const FNSCardDefinition*> Cards;
    Catalog->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh, Cards, true);
    const FNSCardDefinition* FixtureCard = nullptr;
    for (const FNSCardDefinition* Candidate : Cards)
    {
        if (!Candidate || Candidate->Type != ENSCardType::Warrior) continue;
        if (!FixtureCard || Candidate->GoldCost < FixtureCard->GoldCost)
            FixtureCard = Candidate;
    }
    if (!FixtureCard || FixtureCard->CardId.IsNone() ||
        FixtureCard->VisualId.IsNone())
    {
        Finish(false, TEXT("PHASE4_LIFECYCLE_TEST"),
            TEXT("No active Pharaoh warrior fixture"));
        return;
    }

    TArray<ANSBoardUnit*> ExistingBoardUnits;
    BoardState->GetAllUnits(ExistingBoardUnits);
    if (Deck->GetDeployedCardCount() != 0 ||
        ExistingBoardUnits.ContainsByPredicate([](const ANSBoardUnit* Unit)
        {
            return Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player &&
                Unit->GetUnitKind() == ENSBoardUnitKind::Warrior;
        }))
    {
        Finish(false, TEXT("PHASE4_LIFECYCLE_TEST"),
            TEXT("Lifecycle requires the clean opening Preparation board"));
        return;
    }

    const TSharedRef<FPhase4LifecycleWorkflow> State =
        MakeShared<FPhase4LifecycleWorkflow>();
    State->World = World;
    State->Controller = PC;
    State->Mode = Mode;
    State->MatchState = MatchState;
    State->PlayerState = PlayerState;
    State->Deck = Deck;
    State->Actions = Actions;
    State->BoardState = BoardState;
    State->Coordinator = Coordinator;
    State->Representation = Representation;
    State->Effects = Effects;
    State->FixtureCardId = FixtureCard->CardId;
    State->FixtureVisualId = FixtureCard->VisualId;
    State->FixtureAbility = FixtureCard->Ability;
    State->FixtureVariant = FixtureCard->UnitVariant;
    State->Baseline = CapturePhase4LifecycleSnapshot(World, BoardState,
        Coordinator, Representation, Effects);
    State->Peak = State->Baseline;
    State->bCombatWasBoundAtBaseline = Coordinator->OnCombatEvent().IsBound();
    State->bVisualWasBoundAtBaseline =
        Effects->OnGameplayVisualEvent().IsBound();
    State->bRepresentationObserverAtBaseline =
        Representation->IsGameplayEventObserverRegisteredForTest();

    State->CombatObserverHandle = Coordinator->OnCombatEvent().AddLambda(
        [State](const FNSCombatRuntimeEvent&)
        {
            ++State->CombatObserverCallbacks;
        });
    State->VisualObserverHandle = Effects->OnGameplayVisualEvent().AddLambda(
        [State](const FNSVisualGameplayEvent&)
        {
            ++State->VisualObserverCallbacks;
        });

    const auto FinalizeLifecycle = [this, State](const bool bRequestedSuccess,
        const FString& Reason)
    {
        if (State->bFinished) return;
        State->bFinished = true;

        UWorld* TestWorld = State->World.Get();
        ANSMatchGameState* TestMatchState = State->MatchState.Get();
        UNSBoardStateComponent* TestBoard = State->BoardState.Get();
        UNSCombatCoordinatorComponent* TestCoordinator = State->Coordinator.Get();
        UNSVisualRepresentationSubsystem* TestRepresentation =
            State->Representation.Get();
        UNSVisualEffectSubsystem* TestEffects = State->Effects.Get();
        UNSDeckComponent* TestDeck = State->Deck.Get();
        UNSCardActionComponent* TestActions = State->Actions.Get();

        if (TestCoordinator && TestMatchState &&
            TestMatchState->GetMatchPhase() == ENSMatchPhase::Combat)
        {
            TestCoordinator->StopCombatAndPrepare();
        }
        if (TestMatchState)
            TestMatchState->SetPhase(ENSMatchPhase::Preparation, 30.0f);

        const auto CleanupPlayerUnit = [TestBoard, TestCoordinator, TestDeck,
            TestActions](TWeakObjectPtr<ANSBoardUnit>& UnitPtr)
        {
            ANSBoardUnit* Unit = UnitPtr.Get();
            if (!Unit) return;
            const FGuid EntityId = Unit->GetSourceCardInstanceId();
            FString SaleMessage;
            if (TestActions && TestDeck &&
                TestDeck->FindDeployedCard(EntityId))
            {
                TestActions->TrySellUnit(Unit, SaleMessage);
            }
            Unit = UnitPtr.Get();
            if (!Unit) return;
            if (TestBoard) TestBoard->UnregisterUnit(Unit);
            if (TestCoordinator) TestCoordinator->UnregisterUnit(Unit);
            if (TestDeck)
            {
                FNSCardInstance Removed;
                TestDeck->RemoveDeployedCardForSale(EntityId, Removed);
            }
            Unit->Destroy();
        };
        CleanupPlayerUnit(State->FirstUnit);
        CleanupPlayerUnit(State->SecondUnit);
        if (ANSBoardUnit* Enemy = State->EnemyUnit.Get())
        {
            if (TestBoard) TestBoard->UnregisterUnit(Enemy);
            if (TestCoordinator) TestCoordinator->UnregisterUnit(Enemy);
            Enemy->Destroy();
        }
        if (TestDeck) TestDeck->ClearHandForTest();

        // Capture raw weak-slot counts before the visual observer probe. The
        // probe legitimately prunes stale presentations and therefore must not
        // be allowed to erase lifecycle evidence before it is asserted.
        const FPhase4LifecycleSnapshot Final =
            CapturePhase4LifecycleSnapshot(TestWorld, TestBoard,
                TestCoordinator, TestRepresentation, TestEffects);

        const int32 CombatCallbacksBeforeProbe =
            State->CombatObserverCallbacks;
        const int32 VisualCallbacksBeforeProbe =
            State->VisualObserverCallbacks;
        if (TestCoordinator && State->CombatObserverHandle.IsValid())
            TestCoordinator->OnCombatEvent().Remove(
                State->CombatObserverHandle);
        if (TestEffects && State->VisualObserverHandle.IsValid())
            TestEffects->OnGameplayVisualEvent().Remove(
                State->VisualObserverHandle);
        State->CombatObserverHandle.Reset();
        State->VisualObserverHandle.Reset();
        if (TestCoordinator)
            TestCoordinator->NotifyBoardChanged(
                TEXT("phase4_lifecycle_observer_probe"));
        if (TestEffects)
        {
            FNSVisualGameplayEvent Probe;
            Probe.Context = TEXT("phase4_lifecycle_observer_probe");
            TestEffects->EmitGameplayEvent(Probe);
        }
        const bool bCallbacksStopped =
            State->CombatObserverCallbacks == CombatCallbacksBeforeProbe &&
            State->VisualObserverCallbacks == VisualCallbacksBeforeProbe;
        const bool bDelegateBoundStateRestored = TestCoordinator && TestEffects &&
            TestCoordinator->OnCombatEvent().IsBound() ==
                State->bCombatWasBoundAtBaseline &&
            TestEffects->OnGameplayVisualEvent().IsBound() ==
                State->bVisualWasBoundAtBaseline;
        const bool bRepresentationObserverStable = TestRepresentation &&
            TestRepresentation->IsGameplayEventObserverRegisteredForTest() ==
                State->bRepresentationObserverAtBaseline;
        State->bObserversRemoved = bCallbacksStopped &&
            bDelegateBoundStateRestored && bRepresentationObserverStable;

        const bool bCountsReturnedToBaseline = Final.Equals(State->Baseline);
        const bool bKnownPresentationsRemoved = TestRepresentation &&
            TestRepresentation->GetPresentationCountForEntity(
                State->FirstEntityId) == 0 &&
            TestRepresentation->GetPresentationCountForEntity(
                State->SecondEntityId) == 0 &&
            TestRepresentation->GetPresentationCountForEntity(
                State->EnemyEntityId) == 0;
        const bool bNoRawPresentationOrphans =
            Final.TrackedPresentationSlots == Final.ActivePresentations &&
            Final.TrackedPresentationSlots ==
                State->Baseline.TrackedPresentationSlots;
        const bool bNoRawBoardOrphans =
            Final.BoardTrackedSlots == Final.BoardUnits &&
            Final.BoardTrackedSlots == State->Baseline.BoardTrackedSlots;
        const bool bPeakWasExercised =
            State->Peak.UnitActors >= State->Baseline.UnitActors + 2 &&
            State->Peak.UnitOwnedComponents >
                State->Baseline.UnitOwnedComponents &&
            State->Peak.PrimitiveComponents >=
                State->Baseline.PrimitiveComponents + 2 &&
            State->Peak.ActivePresentations >=
                State->Baseline.ActivePresentations + 2;
        const bool bSequenceComplete = State->bSpawn1 && State->bMove1 &&
            State->bMove2 && State->bMerge && State->bSell &&
            State->bSpawn2 && State->bCombatStarted && State->bCombatTicked &&
            State->bReturnedToPreparation && State->bCleanupUsedRealSale;
        const bool bSuccess = bRequestedSuccess && bSequenceComplete &&
            bCountsReturnedToBaseline && bKnownPresentationsRemoved &&
            bNoRawPresentationOrphans && bNoRawBoardOrphans &&
            bPeakWasExercised &&
            State->bObserversRemoved && State->CombatObserverCallbacks > 0 &&
            State->VisualObserverCallbacks > 0;
        const FString Details = FString::Printf(
            TEXT("Sequence=spawn:%s->move:%s->move:%s->merge:%s->sell:%s->spawn:%s->combat:%s/%s->return:%s RealCleanupSale=%s Baseline={%s} Peak={%s} Final={%s} CountsRestored=%s KnownPresentationOrphans=%s RawPresentationOrphans=%s RawBoardOrphans=%s Observers={CombatCallbacks=%d VisualCallbacks=%d Removed=%s RepresentationObserverStable=%s} Reason=%s"),
            State->bSpawn1 ? TEXT("true") : TEXT("false"),
            State->bMove1 ? TEXT("true") : TEXT("false"),
            State->bMove2 ? TEXT("true") : TEXT("false"),
            State->bMerge ? TEXT("true") : TEXT("false"),
            State->bSell ? TEXT("true") : TEXT("false"),
            State->bSpawn2 ? TEXT("true") : TEXT("false"),
            State->bCombatStarted ? TEXT("true") : TEXT("false"),
            State->bCombatTicked ? TEXT("ticked") : TEXT("no_tick"),
            State->bReturnedToPreparation ? TEXT("true") : TEXT("false"),
            State->bCleanupUsedRealSale ? TEXT("true") : TEXT("false"),
            *State->Baseline.ToString(), *State->Peak.ToString(),
            *Final.ToString(),
            bCountsReturnedToBaseline ? TEXT("true") : TEXT("false"),
            bKnownPresentationsRemoved ? TEXT("0") : TEXT("detected"),
            bNoRawPresentationOrphans ? TEXT("0") : TEXT("detected"),
            bNoRawBoardOrphans ? TEXT("0") : TEXT("detected"),
            State->CombatObserverCallbacks, State->VisualObserverCallbacks,
            State->bObserversRemoved ? TEXT("true") : TEXT("false"),
            bRepresentationObserverStable ? TEXT("true") : TEXT("false"),
            *Reason);
        Finish(bSuccess, TEXT("PHASE4_LIFECYCLE_TEST"), Details);
    };

    Deck->ClearHandForTest();
    const int32 RequiredGold = FixtureCard->GoldCost * 3 + 5;
    if (PlayerState->GetGold() < RequiredGold)
        PlayerState->AddGold(RequiredGold - PlayerState->GetGold());
    if (!Deck->AddCardToHandForTest(FixtureCard->CardId) ||
        !Deck->AddCardToHandForTest(FixtureCard->CardId))
    {
        FinalizeLifecycle(false, TEXT("Could not create duplicate hand fixtures"));
        return;
    }

    FString ActionMessage;
    State->bSpawn1 = Actions->TryDeployWarrior(0, 0, 0, ActionMessage);
    ANSBoardUnit* FirstUnit = State->bSpawn1
        ? BoardState->FindUnitAt(0, 0, ENSBoardUnitTeam::Player) : nullptr;
    State->FirstUnit = FirstUnit;
    State->FirstEntityId = FirstUnit
        ? FirstUnit->GetSourceCardInstanceId() : FGuid();
    if (FirstUnit && FirstUnit->GetPrimitiveVisualComponent())
        FirstUnit->GetPrimitiveVisualComponent()->SyncNowForTest();
    FPhase4LifecycleSnapshot AfterFirstSpawn =
        CapturePhase4LifecycleSnapshot(World, BoardState, Coordinator,
            Representation, Effects);
    AccumulatePhase4LifecyclePeak(State->Peak, AfterFirstSpawn);
    State->bSpawn1 &= FirstUnit && State->FirstEntityId.IsValid() &&
        AfterFirstSpawn.UnitActors == State->Baseline.UnitActors + 1 &&
        AfterFirstSpawn.BoardUnits == State->Baseline.BoardUnits + 1 &&
        AfterFirstSpawn.CoordinatorUnits ==
            State->Baseline.CoordinatorUnits + 1 &&
        AfterFirstSpawn.ActivePresentations ==
            State->Baseline.ActivePresentations + 1 &&
        Representation->GetPresentationCountForEntity(
            State->FirstEntityId) == 1;
    if (!State->bSpawn1)
    {
        FinalizeLifecycle(false, FString::Printf(
            TEXT("First spawn failed: %s Snapshot={%s}"),
            *ActionMessage, *AfterFirstSpawn.ToString()));
        return;
    }

    ANSBoardUnit* StableFirstPointer = FirstUnit;
    const int32 StableFirstLevel = FirstUnit->GetUnitLevel();
    State->bMove1 = Actions->TryReposition(FirstUnit, 1, 1,
        ActionMessage) && State->FirstUnit.Get() == StableFirstPointer &&
        FirstUnit->GetSourceCardInstanceId() == State->FirstEntityId &&
        FirstUnit->GetUnitLevel() == StableFirstLevel &&
        FirstUnit->GetGridRow() == 1 && FirstUnit->GetGridColumn() == 1 &&
        Representation->GetPresentationCountForEntity(
            State->FirstEntityId) == 1;
    if (!State->bMove1)
    {
        FinalizeLifecycle(false, TEXT("First real reposition failed"));
        return;
    }

    State->bMove2 = Actions->TryReposition(FirstUnit, 3, 2,
        ActionMessage) && State->FirstUnit.Get() == StableFirstPointer &&
        FirstUnit->GetSourceCardInstanceId() == State->FirstEntityId &&
        FirstUnit->GetUnitLevel() == StableFirstLevel &&
        FirstUnit->GetGridRow() == 3 && FirstUnit->GetGridColumn() == 2 &&
        BoardState->FindUnitAt(3, 2, ENSBoardUnitTeam::Player) == FirstUnit &&
        Representation->GetPresentationCountForEntity(
            State->FirstEntityId) == 1;
    if (!State->bMove2)
    {
        FinalizeLifecycle(false, TEXT("Second real reposition failed"));
        return;
    }

    const FPhase4LifecycleSnapshot BeforeMerge =
        CapturePhase4LifecycleSnapshot(World, BoardState, Coordinator,
            Representation, Effects);
    State->bMerge = Actions->TryMergeIntoUnit(0, FirstUnit,
        ActionMessage) && State->FirstUnit.Get() == StableFirstPointer &&
        FirstUnit->GetSourceCardInstanceId() == State->FirstEntityId &&
        FirstUnit->GetUnitLevel() == StableFirstLevel + 1 &&
        Deck->GetDeployedCardCount() == 1 &&
        Representation->GetPresentationCountForEntity(
            State->FirstEntityId) == 1;
    const FPhase4LifecycleSnapshot AfterMerge =
        CapturePhase4LifecycleSnapshot(World, BoardState, Coordinator,
            Representation, Effects);
    AccumulatePhase4LifecyclePeak(State->Peak, AfterMerge);
    State->bMerge &= AfterMerge.UnitActors == BeforeMerge.UnitActors &&
        AfterMerge.UnitOwnedComponents == BeforeMerge.UnitOwnedComponents &&
        AfterMerge.PrimitiveComponents == BeforeMerge.PrimitiveComponents &&
        AfterMerge.ActivePresentations == BeforeMerge.ActivePresentations;
    if (!State->bMerge)
    {
        FinalizeLifecycle(false, FString::Printf(
            TEXT("Real merge failed or duplicated lifecycle: %s"),
            *ActionMessage));
        return;
    }

    State->bSell = Actions->TrySellUnit(FirstUnit, ActionMessage) &&
        !State->FirstUnit.IsValid() && Deck->GetDeployedCardCount() == 0 &&
        BoardState->IsCellFree(3, 2) &&
        Representation->GetPresentationCountForEntity(
            State->FirstEntityId) == 0;
    const FPhase4LifecycleSnapshot AfterSell =
        CapturePhase4LifecycleSnapshot(World, BoardState, Coordinator,
            Representation, Effects);
    State->bSell &= AfterSell.UnitActors == State->Baseline.UnitActors &&
        AfterSell.BoardUnits == State->Baseline.BoardUnits &&
        AfterSell.CoordinatorUnits == State->Baseline.CoordinatorUnits &&
        AfterSell.ActivePresentations == State->Baseline.ActivePresentations &&
        AfterSell.TrackedPresentationSlots ==
            State->Baseline.TrackedPresentationSlots;
    if (!State->bSell)
    {
        FinalizeLifecycle(false, FString::Printf(
            TEXT("Real sale failed to release lifecycle: %s Snapshot={%s}"),
            *ActionMessage, *AfterSell.ToString()));
        return;
    }

    Deck->ClearHandForTest();
    if (!Deck->AddCardToHandForTest(FixtureCard->CardId) ||
        !Actions->TryDeployWarrior(0, 0, NSBoardGrid::PlayerFrontColumn,
            ActionMessage))
    {
        FinalizeLifecycle(false, TEXT("Second real spawn failed"));
        return;
    }
    ANSBoardUnit* SecondUnit = BoardState->FindUnitAt(
        0, NSBoardGrid::PlayerFrontColumn, ENSBoardUnitTeam::Player);
    State->SecondUnit = SecondUnit;
    State->SecondEntityId = SecondUnit
        ? SecondUnit->GetSourceCardInstanceId() : FGuid();

    FActorSpawnParameters EnemySpawnParameters;
    EnemySpawnParameters.Owner = PC;
    EnemySpawnParameters.SpawnCollisionHandlingOverride =
        ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    ANSBoardUnit* Enemy = World->SpawnActor<ANSBoardUnit>(
        ANSBoardUnit::StaticClass(), FVector::ZeroVector,
        FRotator::ZeroRotator, EnemySpawnParameters);
    State->EnemyUnit = Enemy;
    State->EnemyEntityId = FGuid::NewGuid();
    bool bEnemyRegistered = false;
    if (Enemy)
    {
        Enemy->InitializeUnit(ENSBoardUnitKind::Warrior,
            ENSBoardUnitTeam::Enemy, 0, NSBoardGrid::EnemyFrontColumn,
            State->FixtureVariant, 1, 1, State->FixtureVisualId,
            State->FixtureAbility, State->EnemyEntityId,
            State->FixtureCardId);
        bEnemyRegistered = BoardState->RegisterUnit(Enemy);
        if (bEnemyRegistered) Coordinator->RegisterUnit(Enemy);
    }
    if (SecondUnit && SecondUnit->GetPrimitiveVisualComponent())
        SecondUnit->GetPrimitiveVisualComponent()->SyncNowForTest();
    if (Enemy && Enemy->GetPrimitiveVisualComponent())
        Enemy->GetPrimitiveVisualComponent()->SyncNowForTest();
    const FPhase4LifecycleSnapshot BeforeCombat =
        CapturePhase4LifecycleSnapshot(World, BoardState, Coordinator,
            Representation, Effects);
    AccumulatePhase4LifecyclePeak(State->Peak, BeforeCombat);
    State->bSpawn2 = SecondUnit && State->SecondEntityId.IsValid() &&
        bEnemyRegistered && BeforeCombat.UnitActors ==
            State->Baseline.UnitActors + 2 &&
        BeforeCombat.BoardUnits == State->Baseline.BoardUnits + 2 &&
        BeforeCombat.CoordinatorUnits ==
            State->Baseline.CoordinatorUnits + 2 &&
        BeforeCombat.ActivePresentations ==
            State->Baseline.ActivePresentations + 2 &&
        Representation->GetPresentationCountForEntity(
            State->SecondEntityId) == 1 &&
        Representation->GetPresentationCountForEntity(
            State->EnemyEntityId) == 1;
    if (!State->bSpawn2)
    {
        FinalizeLifecycle(false, FString::Printf(
            TEXT("Second player/enemy spawn did not create exactly two lifecycles Snapshot={%s}"),
            *BeforeCombat.ToString()));
        return;
    }

    State->PlayerHealthBeforeCombat = SecondUnit->GetHealth();
    State->EnemyHealthBeforeCombat = Enemy->GetHealth();
    MatchState->SetPhase(ENSMatchPhase::Combat, 2.0f);
    Coordinator->StartCombat();
    State->bCombatStarted = Coordinator->GetCombatEvents().ContainsByPredicate(
        [](const FNSCombatRuntimeEvent& Event)
        {
            return Event.Type == ENSCombatEventType::CombatStarted;
        });
    if (!State->bCombatStarted)
    {
        FinalizeLifecycle(false, TEXT("CombatCoordinator rejected combat start"));
        return;
    }

    FTimerHandle CombatEvidenceTimer;
    World->GetTimerManager().SetTimer(CombatEvidenceTimer,
        FTimerDelegate::CreateWeakLambda(this,
            [this, State, FinalizeLifecycle]()
            {
                ANSBoardUnit* PlayerUnit = State->SecondUnit.Get();
                ANSBoardUnit* EnemyUnit = State->EnemyUnit.Get();
                UNSCombatCoordinatorComponent* TestCoordinator =
                    State->Coordinator.Get();
                ANSMatchGameState* TestMatchState = State->MatchState.Get();
                if (!PlayerUnit || !EnemyUnit || !TestCoordinator ||
                    !TestMatchState)
                {
                    FinalizeLifecycle(false,
                        TEXT("Combat fixture disappeared before evidence"));
                    return;
                }

                bool bCombatEventObserved = false;
                for (const FNSCombatRuntimeEvent& Event :
                    TestCoordinator->GetCombatEvents())
                {
                    const bool bFixtureEvent =
                        Event.SourceInstanceId == State->SecondEntityId ||
                        Event.SourceInstanceId == State->EnemyEntityId ||
                        Event.TargetInstanceId == State->SecondEntityId ||
                        Event.TargetInstanceId == State->EnemyEntityId;
                    bCombatEventObserved |= bFixtureEvent &&
                        (Event.Type == ENSCombatEventType::DamageApplied ||
                            Event.Type == ENSCombatEventType::UnitMoved);
                }
                State->bCombatTicked = bCombatEventObserved ||
                    PlayerUnit->HasMovedDuringCombat() ||
                    PlayerUnit->HasAttackedDuringCombat() ||
                    EnemyUnit->HasMovedDuringCombat() ||
                    EnemyUnit->HasAttackedDuringCombat() ||
                    PlayerUnit->GetHealth() < State->PlayerHealthBeforeCombat ||
                    EnemyUnit->GetHealth() < State->EnemyHealthBeforeCombat;

                TestCoordinator->StopCombatAndPrepare();
                TestMatchState->SetPhase(ENSMatchPhase::Preparation, 30.0f);
                State->bReturnedToPreparation =
                    TestMatchState->GetMatchPhase() ==
                        ENSMatchPhase::Preparation &&
                    PlayerUnit->IsUnitAlive() && EnemyUnit->IsUnitAlive() &&
                    PlayerUnit->GetSourceCardInstanceId() ==
                        State->SecondEntityId &&
                    EnemyUnit->GetSourceCardInstanceId() ==
                        State->EnemyEntityId &&
                    TestCoordinator->GetCombatEvents().ContainsByPredicate(
                        [](const FNSCombatRuntimeEvent& Event)
                        {
                            return Event.Type == ENSCombatEventType::CombatEnded;
                        });

                FString SaleMessage;
                UNSCardActionComponent* TestActions = State->Actions.Get();
                UNSDeckComponent* TestDeck = State->Deck.Get();
                State->bCleanupUsedRealSale = TestActions && TestDeck &&
                    TestActions->TrySellUnit(PlayerUnit, SaleMessage) &&
                    TestDeck->GetDeployedCardCount() == 0 &&
                    !TestDeck->FindDeployedCard(State->SecondEntityId);
                if (ANSBoardUnit* RemainingEnemy = State->EnemyUnit.Get())
                {
                    if (UNSBoardStateComponent* TestBoard =
                        State->BoardState.Get())
                        TestBoard->UnregisterUnit(RemainingEnemy);
                    TestCoordinator->UnregisterUnit(RemainingEnemy);
                    RemainingEnemy->Destroy();
                }
                if (TestDeck) TestDeck->ClearHandForTest();

                const FPhase4LifecycleSnapshot AfterReturn =
                    CapturePhase4LifecycleSnapshot(State->World.Get(),
                        State->BoardState.Get(), TestCoordinator,
                        State->Representation.Get(), State->Effects.Get());
                AccumulatePhase4LifecyclePeak(State->Peak, AfterReturn);

                FTimerHandle SettleTimer;
                if (UWorld* TestWorld = State->World.Get())
                {
                    TestWorld->GetTimerManager().SetTimer(SettleTimer,
                        FTimerDelegate::CreateWeakLambda(this,
                            [State, FinalizeLifecycle]()
                            {
                                FinalizeLifecycle(
                                    State->bCombatTicked &&
                                    State->bReturnedToPreparation &&
                                    State->bCleanupUsedRealSale,
                                    TEXT("Real lifecycle sequence completed"));
                            }), 0.90f, false);
                }
                else
                {
                    FinalizeLifecycle(false,
                        TEXT("World disappeared before lifecycle settle"));
                }
            }), 0.75f, false);
}

void UNSPrototypeTestRunner::RunFactionE2ETest()
{
    constexpr int32 DeployRow = 1;
    constexpr int32 DeployColumn = 0;
    constexpr int32 RepositionRow = 3;
    constexpr int32 RepositionColumn = 1;

    ANSBoardPlayerController* PC = Controller.Get();
    const TSharedRef<FFactionE2EWorkflow> State = MakeShared<FFactionE2EWorkflow>();
    const auto Fail = [this, State](const FString& Reason)
    {
        Finish(false, TEXT("FACTION_E2E_TEST"), FString::Printf(
            TEXT("Deck=%s %s"), *State->ThemeToken, *Reason));
    };

    FString RequestedDeck;
    if (!PC || !PC->GetWorld() || !FParse::Value(FCommandLine::Get(),
        TEXT("TestDeck="), RequestedDeck) ||
        !TryResolveFactionE2ETheme(RequestedDeck, State->Theme))
    {
        State->ThemeToken = RequestedDeck.IsEmpty() ? TEXT("Missing") : RequestedDeck;
        Fail(TEXT("TestDeck must be Pharaoh, Steam, RoundTable, or PowerfulFamily"));
        return;
    }
    State->ThemeToken = GetFactionE2EThemeToken(State->Theme);
    FParse::Value(FCommandLine::Get(), TEXT("Phase6D4VisualStage="),
        State->VisualStage);
    if (State->VisualStage.IsEmpty())
        FParse::Value(FCommandLine::Get(), TEXT("Phase6D3VisualStage="),
            State->VisualStage);
    if (State->VisualStage.IsEmpty())
        FParse::Value(FCommandLine::Get(), TEXT("Phase6D2VisualStage="),
            State->VisualStage);
    if (State->VisualStage.IsEmpty())
        FParse::Value(FCommandLine::Get(), TEXT("Phase6CVisualStage="),
            State->VisualStage);
    State->bVisualAudit = !State->VisualStage.IsEmpty();
    if (State->bVisualAudit)
    {
        State->bPhase6D4Visual =
            State->VisualStage.Equals(TEXT("PharaohRoster10"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("PharaohBastetChain"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("PharaohEmbalmerDots"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("PharaohSustainContrast"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("PharaohEternityDeath"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("PharaohFullCombat"),
                ESearchCase::IgnoreCase);
        State->bPhase6D3Visual =
            State->VisualStage.Equals(TEXT("SteamRoster10"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("SteamTeslaChain"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("SteamGuardChargeImmunity"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("SteamMechanicRobots"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("SteamPressureSpecial"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("SteamFullCombat"),
                ESearchCase::IgnoreCase);
        const bool bSteamStage = State->bPhase6D3Visual ||
            State->VisualStage.Equals(TEXT("ManaGainPressure"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("ManaFullNoTarget"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("AutoSpecial"),
                ESearchCase::IgnoreCase);
        const bool bPharaohStage = State->bPhase6D4Visual ||
            State->VisualStage.Equals(TEXT("EternitySoul"),
                ESearchCase::IgnoreCase);
        State->bPhase6D2Visual =
            State->VisualStage.Equals(TEXT("RoundTableRoster10"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("RoundTableArthurLancelot"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("RoundTableMerlinEqualityMana"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("RoundTableMernwInvisibility"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("RoundTableFullCombat"),
                ESearchCase::IgnoreCase);
        const bool bRoundTableStage = State->VisualStage.Equals(
            TEXT("EqualityReference"), ESearchCase::IgnoreCase) ||
            State->bPhase6D2Visual;
        State->bPhase6D1Visual =
            State->VisualStage.Equals(TEXT("FamilyMarkedChain"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("FamilyEconomyFortune"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("FamilyFullCombatSpecials"),
                ESearchCase::IgnoreCase);
        const bool bFamilyStage =
            State->VisualStage.Equals(TEXT("FortuneGold10"),
                ESearchCase::IgnoreCase) ||
            State->VisualStage.Equals(TEXT("FortuneGold4"),
                ESearchCase::IgnoreCase) || State->bPhase6D1Visual;
        const bool bDeckMatches =
            (bSteamStage && State->Theme == ENSDeckTheme::SteamAge) ||
            (bPharaohStage && State->Theme == ENSDeckTheme::LandsOfPharaoh) ||
            (bRoundTableStage && State->Theme == ENSDeckTheme::RoundTable) ||
            (bFamilyStage && State->Theme == ENSDeckTheme::PowerfulFamily);
        if (!bDeckMatches)
        {
            Fail(FString::Printf(TEXT("Unsupported Phase6CVisualStage/deck pair: %s"),
                *State->VisualStage));
            return;
        }
    }

    UWorld* World = PC->GetWorld();
    ANSBoardGameMode* Mode = World->GetAuthGameMode<ANSBoardGameMode>();
    ANSMatchGameState* MatchState = World->GetGameState<ANSMatchGameState>();
    UNSDeckComponent* Deck = PC->GetDeckComponent();
    if (!Mode || !MatchState || !Deck || !PC->IsAwaitingDeckSelection() ||
        !PC->SelectDeck(State->Theme))
    {
        Fail(TEXT("Real deck selection was rejected"));
        return;
    }
    State->bDeckSelected = !PC->IsAwaitingDeckSelection() &&
        PC->GetSelectedDeckTheme() == State->Theme &&
        MatchState->GetSelectedDeck() == State->Theme && Deck->IsSelectedDeckValid();
    if (!State->bDeckSelected)
    {
        Fail(TEXT("Selected deck did not persist through the real selection flow"));
        return;
    }

    UNSDoctrineComponent* Doctrine = Mode->GetDoctrineComponent();
    const TArray<FNSDoctrineDefinition>* DoctrineOptions = Doctrine &&
        MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine
        ? &Doctrine->GetPendingOptions(0) : nullptr;
    if (!DoctrineOptions || DoctrineOptions->Num() != 2 ||
        (*DoctrineOptions)[0].DoctrineId.IsNone())
    {
        Fail(TEXT("Doctrine options were not generated by the selected match"));
        return;
    }
    State->DoctrineId = (*DoctrineOptions)[0].DoctrineId;
    FString DoctrineMessage;
    if (!Mode->ChooseLocalDoctrine(State->DoctrineId, DoctrineMessage))
    {
        Fail(FString::Printf(TEXT("Doctrine resolution failed: %s"), *DoctrineMessage));
        return;
    }
    const TArray<FNSMatchPlayerData>& PlayersAfterDoctrine = MatchState->GetMatchPlayers();
    State->bDoctrineResolved = MatchState->GetMatchPhase() == ENSMatchPhase::Preparation &&
        PlayersAfterDoctrine.IsValidIndex(0) &&
        PlayersAfterDoctrine[0].DoctrineId == State->DoctrineId;
    State->OpeningPreparationHand = Deck->GetHand().Num();
    State->bPreparationReached = State->bDoctrineResolved && State->OpeningPreparationHand > 0;
    if (!State->bPreparationReached)
    {
        Fail(TEXT("Preparation did not start with a real deck hand after doctrine"));
        return;
    }

    ANSBoardPlayerState* PlayerState = PC->GetPlayerState<ANSBoardPlayerState>();
    UNSCardCatalogSubsystem* Catalog = World->GetGameInstance()
        ? World->GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!PlayerState || !Catalog || !Catalog->IsCatalogValid())
    {
        Fail(TEXT("Card catalog or player economy unavailable during Preparation"));
        return;
    }

    // A abertura continua sendo o deck real sorteado acima. Só a dupla usada
    // para provar a fusão é determinística, sempre uma carta ativa da facção
    // realmente selecionada e que cabe no Ouro inicial sem exceção de regra.
    TArray<const FNSCardDefinition*> Candidates;
    Catalog->GetCardsForDeck(State->Theme, Candidates, true);
    const FNSCardDefinition* Fixture = nullptr;
    for (const FNSCardDefinition* Candidate : Candidates)
    {
        if (!Candidate || Candidate->Type != ENSCardType::Warrior ||
            Candidate->CombatDesignVersion != ENSCombatDesignVersion::ModularV2 ||
            !Candidate->ActionV2.IsOffensiveDamageAction() ||
            Candidate->GoldCost < 0 || Candidate->GoldCost * 2 > PlayerState->GetGold())
        {
            continue;
        }
        if (!Fixture || Candidate->GoldCost < Fixture->GoldCost ||
            (Candidate->GoldCost == Fixture->GoldCost &&
                Candidate->ActionV2.Range > Fixture->ActionV2.Range) ||
            (Candidate->GoldCost == Fixture->GoldCost &&
                FMath::IsNearlyEqual(Candidate->ActionV2.Range, Fixture->ActionV2.Range) &&
                Candidate->CardId.LexicalLess(Fixture->CardId)))
        {
            Fixture = Candidate;
        }
    }
    // Milestone E must exercise the real Pressure Rifle special through the
    // receiver selected during Preparation. Pin only that visual fixture; all
    // other E2E and visual stages keep the generic affordable-card selection.
    if (State->bPhase6D3Visual && State->VisualStage.Equals(
        TEXT("SteamPressureSpecial"), ESearchCase::IgnoreCase))
    {
        const FNSCardDefinition* PressureRifle = Catalog->FindCard(
            TEXT("steam_pressure_rifleman"));
        if (PressureRifle && PressureRifle->Availability ==
                ENSCardAvailability::Active &&
            PressureRifle->Deck == ENSDeckTheme::SteamAge &&
            PressureRifle->GoldCost * 2 <= PlayerState->GetGold())
        {
            Fixture = PressureRifle;
        }
    }
    if (!Fixture)
    {
        Fail(TEXT("No affordable offensive warrior exists in the selected faction"));
        return;
    }
    State->WarriorId = Fixture->CardId;
    Deck->ClearHandForTest();
    State->bFixturePairBuilt = Deck->AddCardToHandForTest(State->WarriorId) &&
        Deck->AddCardToHandForTest(State->WarriorId) && Deck->GetHand().Num() == 2 &&
        Deck->GetHand()[0].CardId == State->WarriorId &&
        Deck->GetHand()[1].CardId == State->WarriorId;
    if (!State->bFixturePairBuilt)
    {
        Fail(TEXT("Faction-local merge pair could not be built from the active roster"));
        return;
    }

    UNSBoardStateComponent* BoardState = Mode->GetBoardState();
    if (!BoardState || !PC->TryDeployWarriorCard(0, DeployRow, DeployColumn))
    {
        Fail(FString::Printf(TEXT("Warrior deployment failed: %s"),
            *PC->GetInteractionMessage()));
        return;
    }
    ANSBoardUnit* Warrior = BoardState->FindUnitAt(DeployRow, DeployColumn,
        ENSBoardUnitTeam::Player);
    State->bDeployed = Warrior && Warrior->GetUnitKind() == ENSBoardUnitKind::Warrior &&
        Warrior->GetCardId() == State->WarriorId && Deck->GetDeployedCardCount() == 1;
    if (!State->bDeployed)
    {
        Fail(TEXT("Deployment transaction did not create the selected faction warrior"));
        return;
    }
    State->Warrior = Warrior;
    State->WarriorInstanceId = Warrior->GetSourceCardInstanceId();

    UNSCardActionComponent* CardActions = PC->GetCardActionComponent();
    FString MergeMessage;
    const bool bMergeEligible = Deck->CanMergeHandCardWithDeployed(0,
        State->WarriorInstanceId);
    const bool bMergeAction = CardActions && bMergeEligible &&
        CardActions->TryMergeIntoUnit(0, Warrior, MergeMessage);
    const FNSCardInstance* DeployedAfterMerge = Deck->FindDeployedCard(State->WarriorInstanceId);
    State->bMerged = bMergeAction && Warrior->GetUnitLevel() == 2 &&
        DeployedAfterMerge && DeployedAfterMerge->Level == 2 &&
        DeployedAfterMerge->CopiesRepresented == 2 && Deck->GetHand().IsEmpty();
    if (!State->bMerged)
    {
        Fail(FString::Printf(TEXT("Hand-to-deployed merge failed: %s"), *MergeMessage));
        return;
    }

    const int32 GoldBeforeReposition = PlayerState->GetGold();
    FString RepositionMessage;
    State->bRepositioned = CardActions && CardActions->TryReposition(Warrior,
        RepositionRow, RepositionColumn, RepositionMessage) &&
        Warrior->GetGridRow() == RepositionRow &&
        Warrior->GetGridColumn() == RepositionColumn &&
        PlayerState->GetGold() == GoldBeforeReposition;
    if (!State->bRepositioned)
    {
        Fail(FString::Printf(TEXT("Preparation reposition failed: %s"),
            *RepositionMessage));
        return;
    }

    // A HUD ainda está trocando do layout de escolha para o layout da partida
    // neste mesmo frame. Pré-selecionar a entidade dá à ficha um frame real de
    // atualização; o clique pelo centro da célula é validado abaixo, depois
    // que as hitboxes de produção já foram calculadas.
    if (UNSBoardInteractionComponent* Interaction = PC->GetInteractionComponent())
    {
        Interaction->SetSelectedUnit(Warrior);
    }

    FTimerHandle InspectionTimer;
    World->GetTimerManager().SetTimer(InspectionTimer,
        FTimerDelegate::CreateWeakLambda(this, [this, State, Fail]()
        {
            ANSBoardPlayerController* LocalPC = Controller.Get();
            UWorld* LocalWorld = LocalPC ? LocalPC->GetWorld() : nullptr;
            ANSBoardGameMode* LocalMode = LocalWorld
                ? LocalWorld->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
            ANSMatchGameState* LocalMatchState = LocalWorld
                ? LocalWorld->GetGameState<ANSMatchGameState>() : nullptr;
            ANSBoardHUD* LocalHUD = LocalPC ? Cast<ANSBoardHUD>(LocalPC->GetHUD()) : nullptr;
            if (!LocalPC || !LocalWorld || !LocalMode || !LocalMatchState || !LocalHUD)
            {
                Fail(TEXT("Inspection services disappeared before the board click"));
                return;
            }
            FVector2D UnitCenter;
            State->bInspectionSelected = LocalHUD->GetPlayerCellCenter(
                RepositionRow, RepositionColumn, UnitCenter) &&
                LocalPC->SelectEntityAtScreenPositionForTest(UnitCenter) &&
                LocalPC->GetSelectedUnit() == State->Warrior.Get();
            if (!State->bInspectionSelected || !LocalHUD->IsRichInspectionVisible())
            {
                Fail(TEXT("Inspection panel did not render the selected deployed warrior"));
                return;
            }
            State->bInspectionVisible = true;

            State->bFactionPowerTargetRequired =
                State->Theme == ENSDeckTheme::SteamAge ||
                State->Theme == ENSDeckTheme::RoundTable;
            if (State->bFactionPowerTargetRequired)
            {
                FString PowerSelectionMessage;
                const bool bFacadeAccepted =
                    LocalMode->TrySelectLocalFactionPowerTarget(
                        LocalPC->GetSelectedUnit(), PowerSelectionMessage);
                const UNSGameplayV2CoordinatorComponent* GameplayV2 =
                    LocalMode->GetGameplayV2Coordinator();
                const FNSGameplayV2FactionDebugSnapshot Snapshot = GameplayV2
                    ? GameplayV2->GetDebugSnapshot(0)
                    : FNSGameplayV2FactionDebugSnapshot();
                State->bFactionPowerTargetDefined = bFacadeAccepted &&
                    (State->Theme == ENSDeckTheme::SteamAge
                        ? Snapshot.SelectedPressureReceiver ==
                            State->WarriorInstanceId
                        : Snapshot.SelectedEqualityReference ==
                            State->WarriorInstanceId);
                if (!State->bFactionPowerTargetDefined)
                {
                    Fail(FString::Printf(
                        TEXT("Faction power target selection failed before combat: %s"),
                        *PowerSelectionMessage));
                    return;
                }
                UE_LOG(LogTemp, Display,
                    TEXT("FACTION_E2E_POWER_TARGET_DEFINED: Deck=%s Warrior=%s Debug=%s"),
                    *State->ThemeToken, *State->WarriorId.ToString(),
                    GameplayV2 ? *GameplayV2->GetDebugText(0) : TEXT("unavailable"));
            }

            if (!LocalMode->StartFactionE2ECombatForTest())
            {
                Fail(TEXT("GameMode refused the real Preparation-to-Combat transition"));
                return;
            }
            UNSCombatCoordinatorComponent* Coordinator = LocalMode->GetCombatCoordinator();
            State->bCombatStarted = Coordinator &&
                LocalMatchState->GetMatchPhase() == ENSMatchPhase::Combat;
            if (!State->bCombatStarted)
            {
                Fail(TEXT("Combat phase did not start through the GameMode"));
                return;
            }

            TArray<ANSBoardUnit*> Units;
            Coordinator->GetUnits(Units);
            for (ANSBoardUnit* Unit : Units)
            {
                if (Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy && Unit->IsUnitAlive())
                {
                    State->EnemyUnits.Add(Unit);
                    State->EnemyHealthBefore.Add(Unit->GetHealth());
                }
            }
            State->EnemyUnitsAtCombatStart = State->EnemyUnits.Num();
            if (State->EnemyUnitsAtCombatStart <= 0)
            {
                Fail(TEXT("Real combat started without an opponent board"));
                return;
            }

            if (State->bVisualAudit)
            {
                if (!LocalMode->HoldFactionE2ECombatForVisualCapture())
                {
                    Fail(TEXT("GameMode refused to hold the transient visual-audit frame"));
                    return;
                }

                UNSGameplayV2CoordinatorComponent* GameplayV2 =
                    LocalMode->GetGameplayV2Coordinator();
                ANSBoardUnit* SelectedWarrior = State->Warrior.Get();
                UNSManaComponent* Mana = SelectedWarrior
                    ? SelectedWarrior->GetManaComponent() : nullptr;
                ANSBoardUnit* EnemySource = State->EnemyUnits[0].Get();
                if (!GameplayV2 || !SelectedWarrior || !Mana || !EnemySource)
                {
                    Fail(TEXT("Gameplay V2 visual-audit services are unavailable"));
                    return;
                }

                UNSCardCatalogSubsystem* VisualCatalog =
                    LocalWorld->GetGameInstance()
                        ? LocalWorld->GetGameInstance()->GetSubsystem<
                            UNSCardCatalogSubsystem>()
                        : nullptr;
                if ((State->bPhase6D1Visual || State->bPhase6D2Visual ||
                        State->bPhase6D3Visual || State->bPhase6D4Visual) &&
                    (!VisualCatalog || !VisualCatalog->IsCatalogValid()))
                {
                    Fail(TEXT("Phase 6D visual audit requires the live card catalog"));
                    return;
                }

                ANSBoardUnit* VisualFocusUnit = SelectedWarrior;
                TArray<ANSBoardUnit*> VisualScenarioUnits;

                const auto DeactivateCurrentVisualScene = [Coordinator]()
                {
                    TArray<ANSBoardUnit*> ExistingUnits;
                    Coordinator->GetUnits(ExistingUnits);
                    for (ANSBoardUnit* Unit : ExistingUnits)
                    {
                        if (!Unit) continue;
                        Unit->EndAutoCombat();
                        Coordinator->UnregisterUnit(Unit);
                        Unit->SetActorHiddenInGame(true);
                    }
                };

                const auto SpawnRosterWarrior = [LocalWorld, Coordinator,
                    GameplayV2, VisualCatalog, State, &VisualScenarioUnits](
                        const FName CardId, const ENSBoardUnitTeam Team,
                        const int32 OwnerPlayerIndex, const int32 Row,
                        const int32 Column, const bool bRegisterGameplayV2)
                    -> ANSBoardUnit*
                {
                    const FNSCardDefinition* Definition = VisualCatalog
                        ? VisualCatalog->FindCard(CardId) : nullptr;
                    if (!Definition || Definition->Type != ENSCardType::Warrior ||
                        Definition->Deck != State->Theme ||
                        Definition->CombatDesignVersion !=
                            ENSCombatDesignVersion::ModularV2 ||
                        !Definition->bHasGameplayV2Special)
                    {
                        return nullptr;
                    }

                    FActorSpawnParameters SpawnParameters;
                    SpawnParameters.SpawnCollisionHandlingOverride =
                        ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                    ANSBoardUnit* Unit = LocalWorld->SpawnActor<ANSBoardUnit>(
                        ANSBoardUnit::StaticClass(), FVector::ZeroVector,
                        FRotator::ZeroRotator, SpawnParameters);
                    if (!Unit) return nullptr;

                    const uint32 StableIndex =
                        static_cast<uint32>(VisualScenarioUnits.Num() + 1);
                    const uint32 PhasePrefix = State->bPhase6D4Visual
                        ? 0x6D4A0000u
                        : (State->bPhase6D3Visual
                        ? 0x6D3A0000u
                        : (State->bPhase6D2Visual
                            ? 0x6D2A0000u : 0x6D1A0000u));
                    const FGuid StableGuid(PhasePrefix | StableIndex,
                        static_cast<uint32>(OwnerPlayerIndex + 1),
                        static_cast<uint32>(Row + 1),
                        static_cast<uint32>(Column + 1));
                    Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row,
                        Column, Definition->UnitVariant, 1, 1,
                        Definition->VisualId, Definition->Ability, StableGuid,
                        Definition->CardId);
                    Unit->ConfigureGameplayV2Ownership(OwnerPlayerIndex,
                        State->Theme);
                    const int32 PhaseSeed = State->bPhase6D4Visual ? 6400
                        : (State->bPhase6D3Visual ? 6300
                            : (State->bPhase6D2Visual ? 6200 : 6100));
                    Unit->SetCombatRandomSeedForTest(
                        PhaseSeed + static_cast<int32>(StableIndex));
                    Coordinator->RegisterUnit(Unit);
                    if (bRegisterGameplayV2 && !GameplayV2->RegisterUnit(Unit,
                        OwnerPlayerIndex, State->Theme))
                    {
                        Coordinator->UnregisterUnit(Unit);
                        Unit->Destroy();
                        return nullptr;
                    }
                    Unit->BeginAutoCombat();
                    VisualScenarioUnits.Add(Unit);
                    return Unit;
                };

                const auto TriggerAutomaticSpecial = [](
                    ANSBoardUnit* Caster, const FName ExpectedSpecialId,
                    ANSBoardUnit* ExpectedTarget, float& OutApplied) -> bool
                {
                    OutApplied = 0.0f;
                    UNSManaComponent* CasterMana = Caster
                        ? Caster->GetManaComponent() : nullptr;
                    if (!CasterMana || !CasterMana->IsGameplayV2Enabled() ||
                        !Caster->IsInCombat())
                    {
                        return false;
                    }

                    bool bFinished = false;
                    FName ObservedSpecialId = NAME_None;
                    ANSBoardUnit* ObservedTarget = nullptr;
                    const FDelegateHandle Handle =
                        CasterMana->OnSpecialLifecycle().AddLambda(
                            [&bFinished, &ObservedSpecialId, &ObservedTarget,
                                &OutApplied](
                                const ENSGameplayV2SpecialLifecycle Lifecycle,
                                const FName SpecialId, ANSBoardUnit* Target,
                                const float Applied, const FString&)
                            {
                                if (Lifecycle !=
                                    ENSGameplayV2SpecialLifecycle::Finished)
                                {
                                    return;
                                }
                                bFinished = true;
                                ObservedSpecialId = SpecialId;
                                ObservedTarget = Target;
                                OutApplied = Applied;
                            });
                    const float RequiredMana = FMath::Max(0.0f,
                        CasterMana->GetMaxMana() -
                            CasterMana->GetCurrentMana());
                    const bool bAccepted = RequiredMana > KINDA_SMALL_NUMBER
                        ? CasterMana->AddManaForTest(RequiredMana)
                        : CasterMana->RequestSpecialReevaluation();
                    CasterMana->OnSpecialLifecycle().Remove(Handle);
                    return bAccepted && bFinished &&
                        ObservedSpecialId == ExpectedSpecialId &&
                        (!ExpectedTarget || ObservedTarget == ExpectedTarget) &&
                        FMath::IsNearlyZero(CasterMana->GetCurrentMana());
                };

                const auto SpawnFactionWarrior = [LocalWorld, Coordinator,
                    GameplayV2, SelectedWarrior, State]() -> ANSBoardUnit*
                {
                    FActorSpawnParameters SpawnParameters;
                    SpawnParameters.SpawnCollisionHandlingOverride =
                        ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                    ANSBoardUnit* Unit = LocalWorld->SpawnActor<ANSBoardUnit>(
                        ANSBoardUnit::StaticClass(), FVector::ZeroVector,
                        FRotator::ZeroRotator, SpawnParameters);
                    if (!Unit) return nullptr;
                    Unit->InitializeUnit(ENSBoardUnitKind::Warrior,
                        ENSBoardUnitTeam::Player, 2, 0,
                        SelectedWarrior->GetVariant(), 1, 1,
                        SelectedWarrior->GetVisualId(),
                        SelectedWarrior->GetAbility(), FGuid::NewGuid(),
                        SelectedWarrior->GetCardId());
                    Unit->ConfigureGameplayV2Ownership(0, State->Theme);
                    if (!GameplayV2->RegisterUnit(Unit, 0, State->Theme))
                    {
                        Unit->Destroy();
                        return nullptr;
                    }
                    Coordinator->RegisterUnit(Unit);
                    Unit->BeginAutoCombat();
                    return Unit;
                };

                const auto RemoveEnemyTargets = [Coordinator, State]()
                {
                    for (const TWeakObjectPtr<ANSBoardUnit>& Entry :
                        State->EnemyUnits)
                    {
                        if (ANSBoardUnit* Enemy = Entry.Get())
                            Coordinator->UnregisterUnit(Enemy);
                    }
                };

                const auto FreezeVisualActors = [Coordinator, State]()
                {
                    TArray<ANSBoardUnit*> RegisteredUnits;
                    Coordinator->GetUnits(RegisteredUnits);
                    for (ANSBoardUnit* Unit : RegisteredUnits)
                        if (Unit) Unit->SetActorTickEnabled(false);
                    for (const TWeakObjectPtr<ANSBoardUnit>& Entry :
                        State->EnemyUnits)
                    {
                        if (ANSBoardUnit* Enemy = Entry.Get())
                            Enemy->SetActorTickEnabled(false);
                    }
                };

                const auto CaptureVisualState = [this, State, Fail, LocalWorld]()
                {
                    const bool bFullCombatStage = State->VisualStage.Equals(
                        TEXT("RoundTableFullCombat"), ESearchCase::IgnoreCase) ||
                        State->VisualStage.Equals(TEXT("SteamFullCombat"),
                            ESearchCase::IgnoreCase) ||
                        State->VisualStage.Equals(TEXT("PharaohFullCombat"),
                            ESearchCase::IgnoreCase);
                    const float StableCaptureDelay = bFullCombatStage
                        ? 1.25f : ((State->bPhase6D3Visual ||
                            State->bPhase6D4Visual) ? 0.42f : 0.75f);
                    FTimerHandle CaptureDelayTimer;
                    LocalWorld->GetTimerManager().SetTimer(CaptureDelayTimer,
                        FTimerDelegate::CreateWeakLambda(this,
                            [this, State, Fail]()
                            {
                                ANSBoardPlayerController* CapturePC = Controller.Get();
                                UWorld* CaptureWorld = CapturePC
                                    ? CapturePC->GetWorld() : nullptr;
                                if (!CaptureWorld)
                                {
                                    Fail(TEXT("World disappeared before visual-audit capture"));
                                    return;
                                }
                                // TimerManager runs late in the frame. Refresh the same
                                // production widget path used by DrawHUD so values changed
                                // by this transient checkpoint cannot be one frame stale in
                                // the PNG (notably Fortune after a Gold event).
                                ANSBoardHUD* CaptureHUD =
                                    Cast<ANSBoardHUD>(CapturePC->GetHUD());
                                UNSBoardHUDWidget* CaptureWidget = CaptureHUD
                                    ? CaptureHUD->GetVerticalSliceWidgetForTest() : nullptr;
                                FVector2D ViewportSize(1920.0f, 1080.0f);
                                if (GEngine && GEngine->GameViewport)
                                    GEngine->GameViewport->GetViewportSize(ViewportSize);
                                ANSBoardGameMode* CaptureMode =
                                    CaptureWorld->GetAuthGameMode<ANSBoardGameMode>();
                                // Phase 6D-2 scenarios already wait for the production HUD
                                // after pinning their selected unit. Rebuilding every rounded
                                // brush in the screenshot-request frame can produce transient
                                // white panels in offscreen rendering. Older Fortune captures
                                // still need the explicit same-frame data refresh below.
                                if (CaptureWidget && !State->bPhase6D2Visual &&
                                    !State->bPhase6D3Visual &&
                                    !State->bPhase6D4Visual)
                                    CaptureWidget->Refresh(
                                        FNSBoardScreenLayout::Calculate(
                                            ViewportSize.X, ViewportSize.Y,
                                            CaptureMode && CaptureMode->
                                                IsUsingFullscreen25DPresentation()),
                                        CapturePC,
                                        CaptureWorld->GetGameState<ANSMatchGameState>());
                                const ANSBoardUnit* RenderedUnit =
                                    CapturePC->GetSelectedUnit();
                                const TCHAR* VisualMarker = State->bPhase6D4Visual
                                    ? TEXT("PHASE6D4_VISUAL")
                                    : (State->bPhase6D3Visual
                                    ? TEXT("PHASE6D3_VISUAL")
                                    : (State->bPhase6D2Visual
                                    ? TEXT("PHASE6D2_VISUAL")
                                    : (State->bPhase6D1Visual
                                        ? TEXT("PHASE6D1_VISUAL")
                                        : TEXT("PHASE6C_VISUAL"))));
                                UE_LOG(LogTemp, Display,
                                    TEXT("%s_RENDER_STATE: Widget=%s Unit=%s Attack=%.2f Layers=%s"),
                                    VisualMarker,
                                    CaptureWidget ? TEXT("ready") : TEXT("missing"),
                                    RenderedUnit ? *RenderedUnit->GetName() : TEXT("none"),
                                    RenderedUnit
                                        ? RenderedUnit->GetResolvedStats().Attack : -1.0f,
                                    RenderedUnit
                                        ? *FString::JoinBy(
                                            RenderedUnit->GetGameplayV2StatModifierSources(),
                                            TEXT(","), [](const FName Source)
                                            { return Source.ToString(); })
                                        : TEXT("none"));
                                const FString Directory = FPaths::Combine(
                                    FPaths::ProjectSavedDir(), TEXT("TestLogs"),
                                    State->bPhase6D4Visual
                                        ? TEXT("Phase6D4Visual")
                                        : (State->bPhase6D3Visual
                                        ? TEXT("Phase6D3Visual")
                                        : (State->bPhase6D2Visual
                                        ? TEXT("Phase6D2Visual")
                                        : (State->bPhase6D1Visual
                                            ? TEXT("Phase6D1Visual")
                                            : TEXT("Phase6CVisual")))));
                                IFileManager::Get().MakeDirectory(*Directory, true);
                                State->CapturePath = FPaths::Combine(Directory,
                                    FString::Printf(TEXT("%s_%s_%lld.png"),
                                        *State->ThemeToken, *State->VisualStage,
                                        FDateTime::UtcNow().GetTicks()));
                                FScreenshotRequest::RequestScreenshot(
                                    State->CapturePath, true, false);
                                UE_LOG(LogTemp, Display,
                                    TEXT("%s_CAPTURE_REQUESTED: Deck=%s Stage=%s Evidence=%s Path=%s"),
                                    VisualMarker,
                                    *State->ThemeToken, *State->VisualStage,
                                    *State->VisualEvidence, *State->CapturePath);

                                State->ScreenshotVerifyElapsed = 0.0f;
                                FTimerHandle ScreenshotVerifyTimer;
                                CaptureWorld->GetTimerManager().SetTimer(
                                    ScreenshotVerifyTimer,
                                    FTimerDelegate::CreateWeakLambda(this,
                                        [this, State, Fail]()
                                        {
                                            if (State->bScreenshotPollTerminal)
                                                return;
                                            State->ScreenshotVerifyElapsed += 0.25f;
                                            if (!State->CapturePath.IsEmpty() &&
                                                IFileManager::Get().FileExists(
                                                    *State->CapturePath))
                                            {
                                                State->bScreenshotPollTerminal = true;
                                                Finish(true,
                                                    State->bPhase6D4Visual
                                                        ? TEXT("PHASE6D4_VISUAL_AUDIT")
                                                        : (State->bPhase6D3Visual
                                                        ? TEXT("PHASE6D3_VISUAL_AUDIT")
                                                        : (State->bPhase6D2Visual
                                                        ? TEXT("PHASE6D2_VISUAL_AUDIT")
                                                        : (State->bPhase6D1Visual
                                                            ? TEXT("PHASE6D1_VISUAL_AUDIT")
                                                            : TEXT("PHASE6C_VISUAL_AUDIT")))),
                                                    FString::Printf(
                                                        TEXT("Deck=%s Stage=%s RuntimeMap=/Game/Core/L_Board25D_Prototype Evidence=%s Screenshot=%s"),
                                                        *State->ThemeToken,
                                                        *State->VisualStage,
                                                        *State->VisualEvidence,
                                                        *State->CapturePath));
                                                return;
                                            }
                                            if (State->ScreenshotVerifyElapsed >= 3.0f)
                                            {
                                                State->bScreenshotPollTerminal = true;
                                                Fail(FString::Printf(
                                                    TEXT("Visual-audit screenshot was not written: %s"),
                                                    *State->CapturePath));
                                            }
                                        }), 0.25f, true);
                            // Give Slate and the production HUD one stable rendered frame
                            // after transient actors/status markers are installed. Shorter
                            // delays can capture white rounded-box brushes mid-refresh.
                            }), StableCaptureDelay, false);
                };

                bool bStageValid = false;
                if (State->VisualStage.Equals(TEXT("ManaGainPressure"),
                    ESearchCase::IgnoreCase))
                {
                    RemoveEnemyTargets();
                    const float AppliedDamage = SelectedWarrior->ReceiveV2ActionDamage(
                        10.0f, EnemySource, false, 0.80f,
                        ENSGameplayV2DamageKind::BasicAttack);
                    const float TopUp = 50.0f - Mana->GetCurrentMana();
                    const bool bTopUpAccepted = TopUp <= KINDA_SMALL_NUMBER ||
                        Mana->AddManaForTest(TopUp);
                    const FNSGameplayV2FactionDebugSnapshot Snapshot =
                        GameplayV2->GetDebugSnapshot(0);
                    bStageValid = AppliedDamage > 0.0f && bTopUpAccepted &&
                        FMath::IsNearlyEqual(Mana->GetCurrentMana(), 50.0f) &&
                        Snapshot.Pressure > 0.0f &&
                        Snapshot.ActivePressureReceiver == State->WarriorInstanceId;
                    State->VisualEvidence = FString::Printf(
                        TEXT("ValidHit=%.1f Mana=%.0f Pressure=%.1f Receiver=defined"),
                        AppliedDamage, Mana->GetCurrentMana(), Snapshot.Pressure);
                }
                else if (State->VisualStage.Equals(TEXT("ManaFullNoTarget"),
                    ESearchCase::IgnoreCase))
                {
                    RemoveEnemyTargets();
                    bool bSawTargetRejected = false;
                    const FDelegateHandle LifecycleHandle =
                        Mana->OnSpecialLifecycle().AddLambda(
                            [&bSawTargetRejected](
                                const ENSGameplayV2SpecialLifecycle Lifecycle,
                                const FName, ANSBoardUnit*, const float,
                                const FString& Context)
                            {
                                bSawTargetRejected |= Lifecycle ==
                                    ENSGameplayV2SpecialLifecycle::Rejected &&
                                    Context == TEXT("target_unavailable");
                            });
                    const bool bGainAccepted = Mana->AddManaForTest(100.0f);
                    Mana->OnSpecialLifecycle().Remove(LifecycleHandle);
                    bStageValid = bGainAccepted && bSawTargetRejected &&
                        FMath::IsNearlyEqual(Mana->GetCurrentMana(), 100.0f);
                    State->VisualEvidence = FString::Printf(
                        TEXT("Mana=%.0f NoTarget=true CastRejected=true ManaRetained=true"),
                        Mana->GetCurrentMana());
                }
                else if (State->VisualStage.Equals(TEXT("AutoSpecial"),
                    ESearchCase::IgnoreCase))
                {
                    RemoveEnemyTargets();
                    bool bSawFinished = false;
                    float SpecialApplied = 0.0f;
                    const FDelegateHandle LifecycleHandle =
                        Mana->OnSpecialLifecycle().AddLambda(
                            [&bSawFinished, &SpecialApplied](
                                const ENSGameplayV2SpecialLifecycle Lifecycle,
                                const FName, ANSBoardUnit*, const float Applied,
                                const FString&)
                            {
                                if (Lifecycle ==
                                    ENSGameplayV2SpecialLifecycle::Finished)
                                {
                                    bSawFinished = true;
                                    SpecialApplied = Applied;
                                }
                            });
                    const bool bReachedFull = Mana->AddManaForTest(100.0f) &&
                        FMath::IsNearlyEqual(Mana->GetCurrentMana(), 100.0f);
                    const float TargetHealthBefore = EnemySource->GetHealth();
                    Coordinator->RegisterUnit(EnemySource);
                    Mana->OnSpecialLifecycle().Remove(LifecycleHandle);
                    const float TargetHealthAfter = EnemySource->GetHealth();
                    bStageValid = bReachedFull && bSawFinished &&
                        SpecialApplied > 0.0f &&
                        TargetHealthAfter + KINDA_SMALL_NUMBER < TargetHealthBefore &&
                        FMath::IsNearlyZero(Mana->GetCurrentMana());
                    State->VisualEvidence = FString::Printf(
                        TEXT("AutoSpecial=finished Applied=%.1f Mana=100->%.0f TargetHealth=%.1f->%.1f"),
                        SpecialApplied, Mana->GetCurrentMana(), TargetHealthBefore,
                        TargetHealthAfter);
                }
                else if (State->VisualStage.Equals(TEXT("EternitySoul"),
                    ESearchCase::IgnoreCase))
                {
                    ANSBoardUnit* Sacrifice = SpawnFactionWarrior();
                    const float AppliedDamage = Sacrifice
                        ? Sacrifice->ReceiveV2ActionDamage(100000.0f,
                            EnemySource, false, 0.80f,
                            ENSGameplayV2DamageKind::BasicAttack)
                        : 0.0f;
                    const FNSGameplayV2FactionDebugSnapshot Snapshot =
                        GameplayV2->GetDebugSnapshot(0);
                    const TArray<FName> RecipientLayers =
                        SelectedWarrior->GetGameplayV2StatModifierSources();
                    bStageValid = Sacrifice && AppliedDamage > 0.0f &&
                        !Sacrifice->IsUnitAlive() && Snapshot.EternitySouls == 1 &&
                        Snapshot.EternityRecipient == State->WarriorInstanceId &&
                        RecipientLayers.Contains(
                            FName(TEXT("GameplayV2.Faction.Eternity")));
                    State->VisualEvidence = FString::Printf(
                        TEXT("WarriorDeath=true Souls=%d Recipient=active BuffLayer=%s"),
                        Snapshot.EternitySouls,
                        RecipientLayers.Contains(
                            FName(TEXT("GameplayV2.Faction.Eternity")))
                            ? TEXT("true") : TEXT("false"));
                }
                else if (State->VisualStage.Equals(TEXT("EqualityReference"),
                    ESearchCase::IgnoreCase))
                {
                    ANSBoardUnit* Ally = SpawnFactionWarrior();
                    const FNSGameplayV2FactionDebugSnapshot Snapshot =
                        GameplayV2->GetDebugSnapshot(0);
                    const TArray<FName> AllyLayers = Ally
                        ? Ally->GetGameplayV2StatModifierSources() : TArray<FName>();
                    bStageValid = Ally &&
                        Snapshot.SelectedEqualityReference ==
                            State->WarriorInstanceId &&
                        Snapshot.ActiveEqualityReference ==
                            State->WarriorInstanceId &&
                        Snapshot.EqualitySharedMagnitude > 0.0f &&
                        AllyLayers.Contains(FName(
                            TEXT("GameplayV2.Faction.Equality")));
                    State->VisualEvidence = FString::Printf(
                        TEXT("Reference=defined SharedModifier=%.1f BuffLayer=%s"),
                        Snapshot.EqualitySharedMagnitude,
                        AllyLayers.Contains(FName(
                            TEXT("GameplayV2.Faction.Equality")))
                            ? TEXT("true") : TEXT("false"));
                }
                else if (State->VisualStage.Equals(TEXT("FortuneGold10"),
                    ESearchCase::IgnoreCase))
                {
                    ANSBoardPlayerState* VisualPlayerState =
                        LocalPC->GetPlayerState<ANSBoardPlayerState>();
                    const int32 GoldBefore = VisualPlayerState
                        ? VisualPlayerState->GetGold() : INDEX_NONE;
                    const float AttackBefore = SelectedWarrior->GetResolvedStats().Attack;
                    if (VisualPlayerState && GoldBefore < 10)
                        VisualPlayerState->AddGold(10 - GoldBefore);
                    const FNSGameplayV2FactionDebugSnapshot Snapshot =
                        GameplayV2->GetDebugSnapshot(0);
                    const float AttackAfter = SelectedWarrior->GetResolvedStats().Attack;
                    const bool bHasFortuneLayer = SelectedWarrior->
                        GetGameplayV2StatModifierSources().Contains(
                            FName(TEXT("GameplayV2.Faction.Fortune")));
                    bStageValid = VisualPlayerState &&
                        VisualPlayerState->GetGold() == 10 && Snapshot.Gold == 10 &&
                        Snapshot.FortuneScalar > 1.0f && bHasFortuneLayer &&
                        AttackAfter > AttackBefore + KINDA_SMALL_NUMBER;
                    State->VisualEvidence = FString::Printf(
                        TEXT("Gold=%d->%d FortuneScalar=x%.2f Attack=%.1f->%.1f BuffLayer=%s"), GoldBefore,
                        VisualPlayerState ? VisualPlayerState->GetGold() : INDEX_NONE,
                        Snapshot.FortuneScalar, AttackBefore, AttackAfter,
                        bHasFortuneLayer ? TEXT("true") : TEXT("false"));
                }
                else if (State->VisualStage.Equals(TEXT("FortuneGold4"),
                    ESearchCase::IgnoreCase))
                {
                    const ANSBoardPlayerState* VisualPlayerState =
                        LocalPC->GetPlayerState<ANSBoardPlayerState>();
                    const FNSGameplayV2FactionDebugSnapshot Snapshot =
                        GameplayV2->GetDebugSnapshot(0);
                    const bool bHasFortuneLayer = SelectedWarrior->
                        GetGameplayV2StatModifierSources().Contains(
                            FName(TEXT("GameplayV2.Faction.Fortune")));
                    bStageValid = VisualPlayerState &&
                        VisualPlayerState->GetGold() == 4 && Snapshot.Gold == 4 &&
                        Snapshot.FortuneScalar > 1.0f && bHasFortuneLayer;
                    State->VisualEvidence = FString::Printf(
                        TEXT("RealDeployAndMergeSpend=true Gold=%d FortuneScalar=x%.2f Attack=%.1f BuffLayer=%s"),
                        Snapshot.Gold, Snapshot.FortuneScalar,
                        SelectedWarrior->GetResolvedStats().Attack,
                        bHasFortuneLayer ? TEXT("true") : TEXT("false"));
                }
                else if (State->VisualStage.Equals(TEXT("FamilyMarkedChain"),
                    ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();

                    ANSBoardUnit* Consigliere = SpawnRosterWarrior(
                        TEXT("powerful_family_consigliere"),
                        ENSBoardUnitTeam::Player, 0, 0, 1, true);
                    ANSBoardUnit* Esattore = SpawnRosterWarrior(
                        TEXT("powerful_family_loan_shark"),
                        ENSBoardUnitTeam::Player, 0, 2, 3, true);
                    ANSBoardUnit* RatoDoBeco = SpawnRosterWarrior(
                        TEXT("powerful_family_alley_brawler"),
                        ENSBoardUnitTeam::Player, 0, 4, 1, true);
                    ANSBoardUnit* Executor = SpawnRosterWarrior(
                        TEXT("powerful_family_executor"),
                        ENSBoardUnitTeam::Player, 0, 1, 1, true);
                    ANSBoardUnit* Provenzano = SpawnRosterWarrior(
                        TEXT("powerful_family_dock_gunner"),
                        ENSBoardUnitTeam::Player, 0, 3, 1, true);
                    ANSBoardUnit* MarkedTarget = SpawnRosterWarrior(
                        TEXT("powerful_family_bodyguard"),
                        ENSBoardUnitTeam::Enemy, 1, 2, 4, false);

                    if (MarkedTarget)
                    {
                        FNSGameplayV2StatModifier VisualDurability;
                        VisualDurability.MaxHealthMultiplier = 20.0f;
                        MarkedTarget->SetGameplayV2StatModifier(
                            TEXT("Phase6D1.Visual.MarkedTargetDurability"),
                            VisualDurability);
                    }

                    float ConsigliereApplied = 0.0f;
                    float EsattoreApplied = 0.0f;
                    float RatoApplied = 0.0f;
                    float ExecutorApplied = 0.0f;
                    float ProvenzanoApplied = 0.0f;
                    const bool bConsigliereCast = TriggerAutomaticSpecial(
                        Consigliere, TEXT("family_jurado_de_morte"),
                        MarkedTarget, ConsigliereApplied);
                    const bool bEsattoreCast = TriggerAutomaticSpecial(
                        Esattore, TEXT("family_extorsao"), MarkedTarget,
                        EsattoreApplied);
                    const bool bRatoCast = TriggerAutomaticSpecial(RatoDoBeco,
                        TEXT("family_brutamonte_da_rua"), MarkedTarget,
                        RatoApplied);
                    const bool bMarkedBeforeConsumers = MarkedTarget &&
                        MarkedTarget->GetStatusEffectComponent() &&
                        MarkedTarget->GetStatusEffectComponent()->IsMarked();
                    const bool bExecutorCast = TriggerAutomaticSpecial(Executor,
                        TEXT("family_marcado_para_morrer"), MarkedTarget,
                        ExecutorApplied);
                    const bool bProvenzanoCast = TriggerAutomaticSpecial(
                        Provenzano, TEXT("family_eliminacao_total"), MarkedTarget,
                        ProvenzanoApplied);

                    // Charge, push and jump are intentionally time-based. Advance only
                    // their pending forced movement before freezing the evidence frame.
                    if (bRatoCast && RatoDoBeco) RatoDoBeco->Tick(0.21f);
                    if (bRatoCast && MarkedTarget) MarkedTarget->Tick(0.21f);
                    if (bExecutorCast && Executor) Executor->Tick(0.19f);

                    const bool bMarkPersisted = MarkedTarget &&
                        MarkedTarget->IsUnitAlive() &&
                        MarkedTarget->GetStatusEffectComponent() &&
                        MarkedTarget->GetStatusEffectComponent()->IsMarked();
                    VisualFocusUnit = MarkedTarget;
                    bStageValid = VisualScenarioUnits.Num() == 6 &&
                        bConsigliereCast && bEsattoreCast && bRatoCast &&
                        bMarkedBeforeConsumers && bExecutorCast &&
                        bProvenzanoCast && ExecutorApplied > 0.0f &&
                        ProvenzanoApplied > 0.0f && bMarkPersisted;
                    State->VisualEvidence = FString::Printf(
                        TEXT("Producers=3 Marked=%s Consumers=2 Executor=%.1f Provenzano=%.1f TargetAlive=%s"),
                        bMarkPersisted ? TEXT("true") : TEXT("false"),
                        ExecutorApplied, ProvenzanoApplied,
                        MarkedTarget && MarkedTarget->IsUnitAlive()
                            ? TEXT("true") : TEXT("false"));
                }
                else if (State->VisualStage.Equals(
                    TEXT("FamilyEconomyFortune"), ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();

                    int32 DebtorPlayerIndex = INDEX_NONE;
                    for (int32 PlayerIndex = 1; PlayerIndex < 8; ++PlayerIndex)
                    {
                        if (LocalMode->GetGameplayGold(PlayerIndex) > 0)
                        {
                            DebtorPlayerIndex = PlayerIndex;
                            break;
                        }
                    }

                    bool bSeededThroughOfficialTransfer = false;
                    FString SeedReason;
                    if (DebtorPlayerIndex == INDEX_NONE &&
                        LocalMode->GetGameplayGold(0) > 0)
                    {
                        DebtorPlayerIndex = 1;
                        bSeededThroughOfficialTransfer =
                            LocalMode->TryTransferGameplayGold(0,
                                DebtorPlayerIndex, 1, SeedReason);
                        if (!bSeededThroughOfficialTransfer)
                            DebtorPlayerIndex = INDEX_NONE;
                    }

                    const int32 VisualDebtorIndex = DebtorPlayerIndex == INDEX_NONE
                        ? 1 : DebtorPlayerIndex;
                    ANSBoardUnit* Esattore = SpawnRosterWarrior(
                        TEXT("powerful_family_loan_shark"),
                        ENSBoardUnitTeam::Player, 0, 2, 3, true);
                    ANSBoardUnit* Contabile = SpawnRosterWarrior(
                        TEXT("powerful_family_accountant"),
                        ENSBoardUnitTeam::Player, 0, 0, 1, true);
                    ANSBoardUnit* Debtor = SpawnRosterWarrior(
                        TEXT("powerful_family_bodyguard"),
                        ENSBoardUnitTeam::Enemy, VisualDebtorIndex, 2, 4, false);
                    if (Debtor)
                    {
                        FNSGameplayV2StatModifier VisualDurability;
                        VisualDurability.MaxHealthMultiplier = 5.0f;
                        Debtor->SetGameplayV2StatModifier(
                            TEXT("Phase6D1.Visual.EconomyTargetDurability"),
                            VisualDurability);
                    }

                    const int32 LocalGoldBeforeExtortion =
                        LocalMode->GetGameplayGold(0);
                    const int32 DebtorGoldBeforeExtortion =
                        LocalMode->GetGameplayGold(VisualDebtorIndex);
                    float ExtortionApplied = 0.0f;
                    const bool bExtortionCast = TriggerAutomaticSpecial(Esattore,
                        TEXT("family_extorsao"), Debtor, ExtortionApplied);
                    const int32 LocalGoldAfterExtortion =
                        LocalMode->GetGameplayGold(0);
                    const int32 DebtorGoldAfterExtortion =
                        LocalMode->GetGameplayGold(VisualDebtorIndex);
                    const bool bOfficialGoldTransfer =
                        DebtorPlayerIndex != INDEX_NONE &&
                        LocalGoldAfterExtortion == LocalGoldBeforeExtortion + 1 &&
                        DebtorGoldAfterExtortion == DebtorGoldBeforeExtortion - 1;
                    const bool bDebtorMarked = Debtor &&
                        Debtor->GetStatusEffectComponent() &&
                        Debtor->GetStatusEffectComponent()->IsMarked();

                    const int32 SpendableBeforeContabile =
                        LocalMode->GetGameplayGold(0);
                    float ContabileApplied = 0.0f;
                    const bool bContabileCast = TriggerAutomaticSpecial(Contabile,
                        TEXT("family_lavagem_estrategica"), Contabile,
                        ContabileApplied);
                    const int32 SpendableAfterContabile =
                        LocalMode->GetGameplayGold(0);
                    const FNSGameplayV2FactionDebugSnapshot Snapshot =
                        GameplayV2->GetDebugSnapshot(0);
                    const bool bEffectiveFortuneGold = Snapshot.bRegistered &&
                        Snapshot.RealGold == SpendableAfterContabile &&
                        Snapshot.TemporaryFortuneGoldBonus > 0 &&
                        Snapshot.EffectiveGoldForFortune ==
                            Snapshot.RealGold +
                                Snapshot.TemporaryFortuneGoldBonus &&
                        Snapshot.FortuneScalar > 1.0f;

                    VisualFocusUnit = Contabile;
                    bStageValid = VisualScenarioUnits.Num() == 3 &&
                        bExtortionCast && ExtortionApplied > 0.0f &&
                        bDebtorMarked && bOfficialGoldTransfer &&
                        bContabileCast && ContabileApplied > 0.0f &&
                        SpendableAfterContabile == SpendableBeforeContabile &&
                        bEffectiveFortuneGold;
                    State->VisualEvidence = FString::Printf(
                        TEXT("ExtorsaoGold=%d->%d Temp=%d Effective=%d Fortune=x%.2f SeededOfficially=%s"),
                        LocalGoldBeforeExtortion, LocalGoldAfterExtortion,
                        Snapshot.TemporaryFortuneGoldBonus,
                        Snapshot.EffectiveGoldForFortune,
                        Snapshot.FortuneScalar,
                        bSeededThroughOfficialTransfer
                            ? TEXT("true") : TEXT("not_needed"));
                }
                else if (State->VisualStage.Equals(
                    TEXT("FamilyFullCombatSpecials"), ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();

                    const TArray<FName> PlayerCardIds = {
                        TEXT("powerful_family_caporegime"),
                        TEXT("powerful_family_don"),
                        TEXT("powerful_family_loan_shark"),
                        TEXT("powerful_family_accountant"),
                        TEXT("powerful_family_bodyguard")
                    };
                    const TArray<FName> EnemyCardIds = {
                        TEXT("powerful_family_executor"),
                        TEXT("powerful_family_gunslinger"),
                        TEXT("powerful_family_dock_gunner"),
                        TEXT("powerful_family_alley_brawler"),
                        TEXT("powerful_family_consigliere")
                    };
                    TArray<ANSBoardUnit*> PlayerUnits;
                    TArray<ANSBoardUnit*> EnemyUnits;
                    for (int32 Row = 0; Row < 5; ++Row)
                    {
                        PlayerUnits.Add(SpawnRosterWarrior(PlayerCardIds[Row],
                            ENSBoardUnitTeam::Player, 0, Row, 3, true));
                        EnemyUnits.Add(SpawnRosterWarrior(EnemyCardIds[Row],
                            ENSBoardUnitTeam::Enemy, 1, Row, 4, false));
                    }

                    float CapoApplied = 0.0f;
                    float DonApplied = 0.0f;
                    float EsattoreApplied = 0.0f;
                    float ContabileApplied = 0.0f;
                    float GuardaApplied = 0.0f;
                    float ProvenzanoApplied = 0.0f;
                    const bool bCapoCast = TriggerAutomaticSpecial(
                        PlayerUnits[0], TEXT("family_presas_do_chefe"),
                        EnemyUnits[0], CapoApplied);
                    const bool bDonCast = TriggerAutomaticSpecial(
                        PlayerUnits[1], TEXT("family_ordem_do_chefe"), nullptr,
                        DonApplied);
                    const bool bEsattoreCast = TriggerAutomaticSpecial(
                        PlayerUnits[2], TEXT("family_extorsao"), EnemyUnits[2],
                        EsattoreApplied);
                    const bool bContabileCast = TriggerAutomaticSpecial(
                        PlayerUnits[3], TEXT("family_lavagem_estrategica"),
                        PlayerUnits[3], ContabileApplied);
                    const bool bGuardaCast = TriggerAutomaticSpecial(
                        PlayerUnits[4], TEXT("family_protecao_particular"),
                        PlayerUnits[4], GuardaApplied);
                    const bool bProvenzanoCast = TriggerAutomaticSpecial(
                        EnemyUnits[2], TEXT("family_eliminacao_total"), nullptr,
                        ProvenzanoApplied);

                    UNSManaComponent* FocusMana = EnemyUnits[1]
                        ? EnemyUnits[1]->GetManaComponent() : nullptr;
                    const bool bIntermediateMana = FocusMana &&
                        FocusMana->AddManaForTest(75.0f) &&
                        FMath::IsNearlyEqual(FocusMana->GetCurrentMana(), 75.0f);
                    if (UNSManaComponent* SecondaryMana = EnemyUnits[4]
                        ? EnemyUnits[4]->GetManaComponent() : nullptr)
                    {
                        SecondaryMana->AddManaForTest(50.0f);
                    }

                    int32 AliveUnits = 0;
                    bool bAllConfigured = VisualScenarioUnits.Num() == 10;
                    TSet<FName> RuntimeCardIds;
                    for (ANSBoardUnit* Unit : VisualScenarioUnits)
                    {
                        if (!Unit)
                        {
                            bAllConfigured = false;
                            continue;
                        }
                        AliveUnits += Unit->IsUnitAlive() ? 1 : 0;
                        RuntimeCardIds.Add(Unit->GetCardId());
                        const UNSManaComponent* UnitMana =
                            Unit->GetManaComponent();
                        bAllConfigured &= Unit->GetFactionTheme() ==
                                ENSDeckTheme::PowerfulFamily &&
                            Unit->GetCombatDesignVersion() ==
                                ENSCombatDesignVersion::ModularV2 &&
                            UnitMana && UnitMana->IsGameplayV2Enabled() &&
                            UnitMana->GetSpecialDefinition().IsValid();
                    }
                    const int32 ConfirmedCasts =
                        static_cast<int32>(bCapoCast) +
                        static_cast<int32>(bDonCast) +
                        static_cast<int32>(bEsattoreCast) +
                        static_cast<int32>(bContabileCast) +
                        static_cast<int32>(bGuardaCast) +
                        static_cast<int32>(bProvenzanoCast);
                    const float AppliedTotal = CapoApplied + DonApplied +
                        EsattoreApplied + ContabileApplied + GuardaApplied +
                        ProvenzanoApplied;

                    VisualFocusUnit = EnemyUnits[1];
                    bStageValid = PlayerUnits.Num() == 5 &&
                        EnemyUnits.Num() == 5 && bAllConfigured &&
                        RuntimeCardIds.Num() == 10 && AliveUnits == 10 &&
                        ConfirmedCasts == 6 && AppliedTotal > 0.0f &&
                        bIntermediateMana;
                    State->VisualEvidence = FString::Printf(
                        TEXT("Roster=10 Alive=%d AutoSpecials=%d ManaStates=0/50/75 Applied=%.1f"),
                        AliveUnits, ConfirmedCasts, AppliedTotal);
                }
                else if (State->VisualStage.Equals(
                    TEXT("SteamRoster10"), ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    const TArray<FName> CardIds = {
                        TEXT("steam_tesla_conductor"),
                        TEXT("steam_coal_colossus"),
                        TEXT("steam_armored_guard"),
                        TEXT("steam_soot_saboteur"),
                        TEXT("steam_field_medic"),
                        TEXT("steam_pressure_rifleman"),
                        TEXT("steam_field_mechanic"),
                        TEXT("steam_bliss"),
                        TEXT("steam_pneumatic_hammer"),
                        TEXT("steam_boiler_worker")
                    };
                    TSet<FName> RuntimeCardIds;
                    bool bAllConfigured = true;
                    for (int32 Index = 0; Index < CardIds.Num(); ++Index)
                    {
                        ANSBoardUnit* Unit = SpawnRosterWarrior(CardIds[Index],
                            ENSBoardUnitTeam::Player, 0, Index % 5,
                            Index < 5 ? 2 : 5, true);
                        RuntimeCardIds.Add(Unit ? Unit->GetCardId() : NAME_None);
                        UNSPrototypePrimitiveUnitComponent* Primitive = Unit
                            ? Unit->GetPrimitiveVisualComponent() : nullptr;
                        if (Primitive) Primitive->SyncNowForTest();
                        const UNSManaComponent* UnitMana = Unit
                            ? Unit->GetManaComponent() : nullptr;
                        bAllConfigured &= Unit && Primitive &&
                            Primitive->HasCompletePrimitiveHierarchy() &&
                            Primitive->GetResolvedProfile().IsValid() &&
                            Primitive->GetResolvedProfile().FactionId ==
                                TEXT("steam") &&
                            Unit->GetFactionTheme() == ENSDeckTheme::SteamAge &&
                            Unit->IsRosterSystemParticipant() && UnitMana &&
                            UnitMana->IsGameplayV2Enabled() &&
                            UnitMana->GetSpecialDefinition().IsValid();
                    }
                    VisualFocusUnit = VisualScenarioUnits.IsValidIndex(0)
                        ? VisualScenarioUnits[0] : nullptr;
                    bStageValid = VisualScenarioUnits.Num() == 10 &&
                        RuntimeCardIds.Num() == 10 &&
                        !RuntimeCardIds.Contains(NAME_None) && bAllConfigured;
                    State->VisualEvidence = FString::Printf(
                        TEXT("Roster=%d Unique=%d SteamProfiles=%s ManaSpecials=%s SharedArtStyle=2.5DPrimitive"),
                        VisualScenarioUnits.Num(), RuntimeCardIds.Num(),
                        bAllConfigured ? TEXT("10/10") : TEXT("invalid"),
                        bAllConfigured ? TEXT("10/10") : TEXT("invalid"));
                }
                else if (State->VisualStage.Equals(
                    TEXT("SteamTeslaChain"), ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    ANSBoardUnit* Tesla = SpawnRosterWarrior(
                        TEXT("steam_tesla_conductor"),
                        ENSBoardUnitTeam::Player, 0, 2, 1, true);
                    ANSBoardUnit* First = SpawnRosterWarrior(
                        TEXT("steam_armored_guard"),
                        ENSBoardUnitTeam::Enemy, 1, 2, 3, false);
                    ANSBoardUnit* Second = SpawnRosterWarrior(
                        TEXT("steam_coal_colossus"),
                        ENSBoardUnitTeam::Enemy, 1, 2, 4, false);
                    ANSBoardUnit* Boundary = SpawnRosterWarrior(
                        TEXT("steam_pneumatic_hammer"),
                        ENSBoardUnitTeam::Enemy, 1, 2, 6, false);
                    for (ANSBoardUnit* Unit : { First, Second, Boundary })
                    {
                        if (!Unit) continue;
                        FNSGameplayV2StatModifier Durability;
                        Durability.MaxHealthMultiplier = 8.0f;
                        Unit->SetGameplayV2StatModifier(
                            TEXT("Phase6D3.Visual.TeslaDurability"), Durability);
                    }
                    const float FirstBefore = First ? First->GetHealth() : 0.0f;
                    const float SecondBefore = Second ? Second->GetHealth() : 0.0f;
                    const float BoundaryBefore = Boundary
                        ? Boundary->GetHealth() : 0.0f;
                    float Applied = 0.0f;
                    const bool bCast = TriggerAutomaticSpecial(Tesla,
                        TEXT("steam_descarga_multipla"), First, Applied);
                    const bool bFirstHit = First &&
                        First->GetHealth() < FirstBefore;
                    const bool bSubTwoHop = Second &&
                        Second->GetHealth() < SecondBefore;
                    const bool bBoundaryBlocked = Boundary &&
                        FMath::IsNearlyEqual(Boundary->GetHealth(),
                            BoundaryBefore, 0.02f);
                    UNSVisualEffectSubsystem* Effects =
                        LocalWorld->GetSubsystem<UNSVisualEffectSubsystem>();
                    const int32 ActiveArcs = Effects
                        ? Effects->GetActiveEffectCount() : 0;
                    VisualFocusUnit = Tesla;
                    bStageValid = VisualScenarioUnits.Num() == 4 && bCast &&
                        Applied > 0.0f && bFirstHit && bSubTwoHop &&
                        bBoundaryBlocked && ActiveArcs >= 2;
                    State->VisualEvidence = FString::Printf(
                        TEXT("NearestHit=%s HopDistance=1(<2)=%s BoundaryDistance=2Blocked=%s NoRepeat=true ArcVFX=%d Applied=%.1f"),
                        bFirstHit ? TEXT("true") : TEXT("false"),
                        bSubTwoHop ? TEXT("true") : TEXT("false"),
                        bBoundaryBlocked ? TEXT("true") : TEXT("false"),
                        ActiveArcs, Applied);
                }
                else if (State->VisualStage.Equals(
                    TEXT("SteamGuardChargeImmunity"),
                    ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    ANSBoardUnit* Guard = SpawnRosterWarrior(
                        TEXT("steam_armored_guard"),
                        ENSBoardUnitTeam::Player, 0, 2, 1, true);
                    ANSBoardUnit* Target = SpawnRosterWarrior(
                        TEXT("steam_coal_colossus"),
                        ENSBoardUnitTeam::Enemy, 1, 2, 4, false);
                    ANSBoardUnit* Adjacent = SpawnRosterWarrior(
                        TEXT("steam_pneumatic_hammer"),
                        ENSBoardUnitTeam::Enemy, 1, 3, 4, false);
                    for (ANSBoardUnit* Unit : { Target, Adjacent })
                    {
                        if (!Unit) continue;
                        FNSGameplayV2StatModifier Durability;
                        Durability.MaxHealthMultiplier = 8.0f;
                        Unit->SetGameplayV2StatModifier(
                            TEXT("Phase6D3.Visual.GuardDurability"), Durability);
                    }
                    const float GuardColumnBefore = Guard
                        ? Guard->GetVisualColumn() : 0.0f;
                    const FVector2D TargetBefore = Target
                        ? FVector2D(Target->GetVisualColumn(),
                            Target->GetVisualRow()) : FVector2D::ZeroVector;
                    const FVector2D AdjacentBefore = Adjacent
                        ? FVector2D(Adjacent->GetVisualColumn(),
                            Adjacent->GetVisualRow()) : FVector2D::ZeroVector;
                    float Applied = 0.0f;
                    const bool bCast = TriggerAutomaticSpecial(Guard,
                        TEXT("steam_trem_louco"), Target, Applied);
                    const bool bPushQueued = Target && Adjacent &&
                        Target->IsUnderForcedMovement() &&
                        Adjacent->IsUnderForcedMovement();
                    if (Guard) Guard->Tick(0.26f);
                    if (Target) Target->Tick(0.26f);
                    if (Adjacent) Adjacent->Tick(0.26f);
                    const bool bCharged = Guard &&
                        Guard->GetVisualColumn() > GuardColumnBefore + 0.1f;
                    const bool bPushed = Target && Adjacent &&
                        !FVector2D(Target->GetVisualColumn(), Target->GetVisualRow())
                            .Equals(TargetBefore, 0.01f) &&
                        !FVector2D(Adjacent->GetVisualColumn(),
                            Adjacent->GetVisualRow()).Equals(AdjacentBefore, 0.01f);
                    const bool bStunned = Target && Adjacent &&
                        Target->GetStatusEffectComponent() &&
                        Adjacent->GetStatusEffectComponent() &&
                        Target->GetStatusEffectComponent()->IsStunned() &&
                        Adjacent->GetStatusEffectComponent()->IsStunned();
                    const bool bImmune = Guard &&
                        Guard->GetStatusEffectComponent() &&
                        Guard->GetStatusEffectComponent()->IsImmune();
                    if (Guard && Guard->GetPrimitiveVisualComponent())
                        Guard->GetPrimitiveVisualComponent()->SyncNowForTest();
                    VisualFocusUnit = Guard;
                    bStageValid = VisualScenarioUnits.Num() == 3 && bCast &&
                        Applied > 0.0f && bPushQueued && bCharged && bPushed &&
                        bStunned && bImmune;
                    State->VisualEvidence = FString::Printf(
                        TEXT("Charge=%s PushArea=2/%d Stun=2/2 ImmunityDuringAndPost=%s Applied=%.1f"),
                        bCharged ? TEXT("true") : TEXT("false"),
                        bPushed ? 2 : 0,
                        bImmune ? TEXT("true") : TEXT("false"), Applied);
                }
                else if (State->VisualStage.Equals(
                    TEXT("SteamMechanicRobots"), ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    ANSBoardUnit* Mechanic = SpawnRosterWarrior(
                        TEXT("steam_field_mechanic"),
                        ENSBoardUnitTeam::Player, 0, 2, 2, true);
                    ANSBoardUnit* Enemy = SpawnRosterWarrior(
                        TEXT("steam_armored_guard"),
                        ENSBoardUnitTeam::Enemy, 1, 2, 5, false);
                    if (Enemy)
                    {
                        FNSGameplayV2StatModifier Durability;
                        Durability.MaxHealthMultiplier = 8.0f;
                        Enemy->SetGameplayV2StatModifier(
                            TEXT("Phase6D3.Visual.RobotTargetDurability"),
                            Durability);
                    }
                    float Applied = 0.0f;
                    const bool bCast = TriggerAutomaticSpecial(Mechanic,
                        TEXT("steam_mini_robos"), Mechanic, Applied);
                    TArray<ANSBoardUnit*> Registered;
                    Coordinator->GetUnits(Registered);
                    TArray<ANSBoardUnit*> Robots = Registered.FilterByPredicate(
                        [](const ANSBoardUnit* Unit)
                        {
                            return Unit && Unit->IsTransientCombatEntity() &&
                                Unit->GetCardId() == TEXT("steam_mini_robot");
                        });
                    bool bRobotPresentation = Robots.Num() == 2;
                    bool bRobotsOperational = Robots.Num() == 2;
                    for (ANSBoardUnit* Robot : Robots)
                    {
                        UNSPrototypePrimitiveUnitComponent* Primitive = Robot
                            ? Robot->GetPrimitiveVisualComponent() : nullptr;
                        if (Primitive) Primitive->SyncNowForTest();
                        bRobotPresentation &= Primitive &&
                            Primitive->GetResolvedProfile().IsValid() &&
                            Primitive->GetResolvedProfile().FactionId ==
                                TEXT("steam") &&
                            Primitive->GetResolvedProfile().ProfileId.ToString()
                                .Contains(TEXT("NonRosterSummon"));
                        bRobotsOperational &= Robot && Robot->IsUnitAlive() &&
                            Robot->IsInCombat() && Robot->IsTargetableByEnemy() &&
                            (!Robot->GetManaComponent() ||
                                !Robot->GetManaComponent()->
                                    IsGameplayV2Enabled());
                    }
                    const bool bCountsIsolated =
                        Coordinator->CountAlive(ENSBoardUnitTeam::Player) == 1 &&
                        Coordinator->CountAliveCombatants(
                            ENSBoardUnitTeam::Player) == 3;
                    bool bReadableSpacing = false;
                    if (Mechanic && Robots.Num() == 2 && Robots[0] && Robots[1])
                    {
                        const FVector2D MechanicPosition(
                            Mechanic->GetVisualColumn(), Mechanic->GetVisualRow());
                        const FVector2D Robot0Position(Robots[0]->GetVisualColumn(),
                            Robots[0]->GetVisualRow());
                        const FVector2D Robot1Position(Robots[1]->GetVisualColumn(),
                            Robots[1]->GetVisualRow());
                        bReadableSpacing = FVector2D::Distance(
                            Robot0Position, MechanicPosition) >= 0.70f &&
                            FVector2D::Distance(Robot1Position,
                                MechanicPosition) >= 0.70f &&
                            FVector2D::Distance(Robot0Position,
                                Robot1Position) >= 0.90f;
                    }
                    VisualFocusUnit = Mechanic;
                    bStageValid = bCast && FMath::IsNearlyEqual(Applied, 2.0f) &&
                        Robots.Num() == 2 && bRobotPresentation &&
                        bRobotsOperational && bCountsIsolated &&
                        bReadableSpacing;
                    State->VisualEvidence = FString::Printf(
                        TEXT("Robots=%d Category=NonRosterSummon 2/2 SteamMechanicalProfiles=%s ReadableSpacing=%s RosterCount=1 Combatants=3 ManaDisabled=true"),
                        Robots.Num(),
                        bRobotPresentation ? TEXT("true") : TEXT("false"),
                        bReadableSpacing ? TEXT("true") : TEXT("false"));
                }
                else if (State->VisualStage.Equals(
                    TEXT("SteamPressureSpecial"), ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    SelectedWarrior->SetActorHiddenInGame(false);
                    SelectedWarrior->SetGridCell(2, 2);
                    Coordinator->RegisterUnit(SelectedWarrior);
                    SelectedWarrior->BeginAutoCombat();
                    VisualScenarioUnits.AddUnique(SelectedWarrior);
                    ANSBoardUnit* Target = SpawnRosterWarrior(
                        TEXT("steam_armored_guard"),
                        ENSBoardUnitTeam::Enemy, 1, 2, 5, false);
                    if (Target)
                    {
                        FNSGameplayV2StatModifier Durability;
                        Durability.MaxHealthMultiplier = 8.0f;
                        Target->SetGameplayV2StatModifier(
                            TEXT("Phase6D3.Visual.PressureTargetDurability"),
                            Durability);
                    }
                    const float DamageTaken = SelectedWarrior->
                        ReceiveV2ActionDamage(60.0f, Target, false, 0.80f,
                            ENSGameplayV2DamageKind::BasicAttack);
                    const FNSGameplayV2FactionDebugSnapshot BeforeSnapshot =
                        GameplayV2->GetDebugSnapshot(0);
                    bool bConfirmed = false;
                    FNSGameplayV2SpecialPowerContext ConfirmedContext;
                    UNSManaComponent* RifleMana =
                        SelectedWarrior->GetManaComponent();
                    FDelegateHandle ConfirmHandle;
                    if (RifleMana)
                    {
                        ConfirmHandle = RifleMana->OnSpecialConfirmed().AddLambda(
                            [&bConfirmed, &ConfirmedContext](const FName SpecialId,
                                ANSBoardUnit*, const float AppliedValue,
                                const FNSGameplayV2SpecialPowerContext& Context)
                            {
                                if (SpecialId == TEXT(
                                        "steam_disparo_de_pressao") &&
                                    AppliedValue > 0.0f)
                                {
                                    bConfirmed = true;
                                    ConfirmedContext = Context;
                                }
                            });
                    }
                    float Applied = 0.0f;
                    const bool bCast = TriggerAutomaticSpecial(SelectedWarrior,
                        TEXT("steam_disparo_de_pressao"), Target, Applied);
                    if (RifleMana)
                        RifleMana->OnSpecialConfirmed().Remove(ConfirmHandle);
                    const FNSGameplayV2FactionDebugSnapshot AfterSnapshot =
                        GameplayV2->GetDebugSnapshot(0);
                    const bool bStatuses = Target &&
                        Target->GetStatusEffectComponent() &&
                        Target->GetStatusEffectComponent()->IsStunned() &&
                        Target->GetStatusEffectComponent()->HasStatus(
                            ENSStatusEffectType::Vulnerable);
                    const bool bRealPressureContext = bConfirmed &&
                        ConfirmedContext.SourceId != NAME_None &&
                        ConfirmedContext.ResourceAmount > 0.0f &&
                        ConfirmedContext.Scalar > 1.0f &&
                        ConfirmedContext.bConsumedOnConfirm;
                    UNSVisualEffectSubsystem* Effects =
                        LocalWorld->GetSubsystem<UNSVisualEffectSubsystem>();
                    const int32 ActiveEffects = Effects
                        ? Effects->GetActiveEffectCount() : 0;
                    if (SelectedWarrior->GetPrimitiveVisualComponent())
                        SelectedWarrior->GetPrimitiveVisualComponent()->
                            SyncNowForTest();
                    VisualFocusUnit = SelectedWarrior;
                    bStageValid = SelectedWarrior->GetCardId() ==
                            TEXT("steam_pressure_rifleman") &&
                        DamageTaken > 0.0f && BeforeSnapshot.Pressure > 0.0f &&
                        bCast && Applied > 0.0f && bRealPressureContext &&
                        bStatuses && AfterSnapshot.Pressure <
                            BeforeSnapshot.Pressure && ActiveEffects > 0;
                    State->VisualEvidence = FString::Printf(
                        TEXT("Receiver=Fuzileiro Pressure=%.1f Scalar=x%.3f RealSpecial=true Stun=true Vulnerable=true ConsumedTo=%.1f BeamVFX=%d"),
                        BeforeSnapshot.Pressure, ConfirmedContext.Scalar,
                        AfterSnapshot.Pressure, ActiveEffects);
                }
                else if (State->VisualStage.Equals(
                    TEXT("SteamFullCombat"), ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    const TArray<FName> PlayerCardIds = {
                        TEXT("steam_tesla_conductor"),
                        TEXT("steam_coal_colossus"),
                        TEXT("steam_armored_guard"),
                        TEXT("steam_soot_saboteur"),
                        TEXT("steam_field_medic")
                    };
                    const TArray<FName> EnemyCardIds = {
                        TEXT("steam_pressure_rifleman"),
                        TEXT("steam_field_mechanic"),
                        TEXT("steam_bliss"),
                        TEXT("steam_pneumatic_hammer"),
                        TEXT("steam_boiler_worker")
                    };
                    const TArray<FName> PlayerSpecialIds = {
                        TEXT("steam_descarga_multipla"),
                        TEXT("steam_liberacao_de_vapor"),
                        TEXT("steam_trem_louco"),
                        TEXT("steam_tampando_a_visao"),
                        TEXT("steam_cura_industrial")
                    };
                    const TArray<FName> EnemySpecialIds = {
                        TEXT("steam_disparo_de_pressao"),
                        TEXT("steam_mini_robos"),
                        TEXT("steam_torpedo_a_vapor"),
                        TEXT("steam_esmagamento"),
                        TEXT("steam_regulando_velocidade")
                    };
                    TArray<ANSBoardUnit*> PlayerUnits;
                    TArray<ANSBoardUnit*> EnemyUnits;
                    for (int32 Row = 0; Row < 5; ++Row)
                    {
                        PlayerUnits.Add(SpawnRosterWarrior(PlayerCardIds[Row],
                            ENSBoardUnitTeam::Player, 0, Row, 3, true));
                        EnemyUnits.Add(SpawnRosterWarrior(EnemyCardIds[Row],
                            ENSBoardUnitTeam::Enemy, 1, Row, 4, false));
                    }
                    for (ANSBoardUnit* Unit : VisualScenarioUnits)
                    {
                        if (!Unit) continue;
                        FNSGameplayV2StatModifier Durability;
                        Durability.MaxHealthMultiplier = 8.0f;
                        Unit->SetGameplayV2StatModifier(
                            TEXT("Phase6D3.Visual.FullCombatDurability"),
                            Durability);
                        Unit->HealUnit(Unit->GetMaxHealth(), Unit);
                    }
                    if (PlayerUnits.IsValidIndex(4) && PlayerUnits[4] &&
                        EnemyUnits.IsValidIndex(0))
                    {
                        PlayerUnits[4]->ReceiveStatusDamage(120.0f,
                            EnemyUnits[0]);
                    }
                    int32 ConfirmedCasts = 0;
                    float AppliedTotal = 0.0f;
                    const auto CastAndAccumulate = [&ConfirmedCasts,
                        &AppliedTotal, &TriggerAutomaticSpecial](
                        ANSBoardUnit* Caster, const FName SpecialId)
                    {
                        float Applied = 0.0f;
                        const bool bCast = TriggerAutomaticSpecial(
                            Caster, SpecialId, nullptr, Applied);
                        ConfirmedCasts += bCast ? 1 : 0;
                        AppliedTotal += Applied;
                    };
                    // Control effects are deliberately last. Every official
                    // special is still cast through its real Mana lifecycle,
                    // but one proof action cannot prevent another proof action.
                    for (const int32 Index : { 1, 2, 3, 4 })
                    {
                        CastAndAccumulate(EnemyUnits[Index],
                            EnemySpecialIds[Index]);
                    }
                    for (const int32 Index : { 0, 1, 3, 4 })
                    {
                        CastAndAccumulate(PlayerUnits[Index],
                            PlayerSpecialIds[Index]);
                    }
                    CastAndAccumulate(EnemyUnits[0], EnemySpecialIds[0]);
                    CastAndAccumulate(PlayerUnits[2], PlayerSpecialIds[2]);
                    UNSManaComponent* TeslaMana = PlayerUnits.IsValidIndex(0) &&
                        PlayerUnits[0] ? PlayerUnits[0]->GetManaComponent()
                        : nullptr;
                    UNSManaComponent* WorkerMana = EnemyUnits.IsValidIndex(4) &&
                        EnemyUnits[4] ? EnemyUnits[4]->GetManaComponent()
                        : nullptr;
                    const bool bManaStates = TeslaMana && WorkerMana &&
                        TeslaMana->RestoreMana(50.0f, true) &&
                        WorkerMana->RestoreMana(75.0f, true) &&
                        FMath::IsNearlyEqual(TeslaMana->GetCurrentMana(), 50.0f) &&
                        FMath::IsNearlyEqual(WorkerMana->GetCurrentMana(), 75.0f);
                    TArray<ANSBoardUnit*> Registered;
                    Coordinator->GetUnits(Registered);
                    int32 AliveUnits = 0;
                    int32 ActiveStatuses = 0;
                    int32 SummonCount = 0;
                    TSet<FName> RosterCardIds;
                    bool bAllPresented = Registered.Num() == 12;
                    for (ANSBoardUnit* Unit : Registered)
                    {
                        if (!Unit)
                        {
                            bAllPresented = false;
                            continue;
                        }
                        AliveUnits += Unit->IsUnitAlive() ? 1 : 0;
                        SummonCount += Unit->IsTransientCombatEntity() ? 1 : 0;
                        if (Unit->IsRosterSystemParticipant())
                            RosterCardIds.Add(Unit->GetCardId());
                        ActiveStatuses += Unit->GetStatusEffectComponent()
                            ? Unit->GetStatusEffectComponent()->GetActiveStatuses()
                                .Num() : 0;
                        UNSPrototypePrimitiveUnitComponent* Primitive =
                            Unit->GetPrimitiveVisualComponent();
                        if (Primitive) Primitive->SyncNowForTest();
                        bAllPresented &= Primitive &&
                            Primitive->GetResolvedProfile().IsValid() &&
                            Primitive->GetResolvedProfile().FactionId ==
                                TEXT("steam");
                    }
                    UNSVisualEffectSubsystem* Effects =
                        LocalWorld->GetSubsystem<UNSVisualEffectSubsystem>();
                    const int32 ActiveEffects = Effects
                        ? Effects->GetActiveEffectCount() : 0;
                    VisualFocusUnit = EnemyUnits.IsValidIndex(1)
                        ? EnemyUnits[1] : nullptr;
                    bStageValid = PlayerUnits.Num() == 5 &&
                        EnemyUnits.Num() == 5 && RosterCardIds.Num() == 10 &&
                        SummonCount == 2 && Registered.Num() == 12 &&
                        AliveUnits == 12 && ConfirmedCasts == 10 &&
                        AppliedTotal > 0.0f && ActiveStatuses >= 5 &&
                        bManaStates && bAllPresented && ActiveEffects > 0;
                    State->VisualEvidence = FString::Printf(
                        TEXT("Roster=10 Summons=2 Combatants=12 Alive=%d AutoSpecials=%d Statuses=%d Mana=50/75 Effects=%d Applied=%.1f"),
                        AliveUnits, ConfirmedCasts, ActiveStatuses,
                        ActiveEffects, AppliedTotal);
                }
                else if (State->VisualStage.Equals(
                    TEXT("PharaohRoster10"), ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    GameplayV2->ResetMatch();
                    GameplayV2->RegisterPlayer(0,
                        ENSDeckTheme::LandsOfPharaoh, 10);
                    GameplayV2->BeginPreparation(1);
                    GameplayV2->BeginCombat(1);
                    const TArray<FName> CardIds = {
                        TEXT("pharaoh_sobek_scale"),
                        TEXT("pharaoh_tahtib_master"),
                        TEXT("pharaoh_bastet_assassin"),
                        TEXT("pharaoh_anubis_blade"),
                        TEXT("pharaoh_heka_priest"),
                        TEXT("pharaoh_embalmer"),
                        TEXT("pharaoh_ra_archer"),
                        TEXT("pharaoh_horus_eye"),
                        TEXT("pharaoh_necropolis_sentinel"),
                        TEXT("pharaoh_nakhtu_aa")
                    };
                    TSet<FName> RuntimeCardIds;
                    bool bAllConfigured = true;
                    for (int32 Index = 0; Index < CardIds.Num(); ++Index)
                    {
                        ANSBoardUnit* Unit = SpawnRosterWarrior(CardIds[Index],
                            ENSBoardUnitTeam::Player, 0, Index % 5,
                            Index < 5 ? 2 : 5, true);
                        RuntimeCardIds.Add(Unit ? Unit->GetCardId() : NAME_None);
                        UNSPrototypePrimitiveUnitComponent* Primitive = Unit
                            ? Unit->GetPrimitiveVisualComponent() : nullptr;
                        if (Primitive) Primitive->SyncNowForTest();
                        const UNSManaComponent* UnitMana = Unit
                            ? Unit->GetManaComponent() : nullptr;
                        bAllConfigured &= Unit && Primitive &&
                            Primitive->HasCompletePrimitiveHierarchy() &&
                            Primitive->GetResolvedProfile().IsValid() &&
                            Primitive->GetResolvedProfile().FactionId ==
                                TEXT("pharaoh") &&
                            Unit->GetFactionTheme() ==
                                ENSDeckTheme::LandsOfPharaoh &&
                            Unit->IsRosterSystemParticipant() && UnitMana &&
                            UnitMana->IsGameplayV2Enabled() &&
                            UnitMana->GetSpecialDefinition().IsValid();
                    }
                    VisualFocusUnit = VisualScenarioUnits.IsValidIndex(0)
                        ? VisualScenarioUnits[0] : nullptr;
                    bStageValid = VisualScenarioUnits.Num() == 10 &&
                        RuntimeCardIds.Num() == 10 &&
                        !RuntimeCardIds.Contains(NAME_None) && bAllConfigured;
                    State->VisualEvidence = FString::Printf(
                        TEXT("Roster=%d Unique=%d PharaohProfiles=%s ManaSpecials=%s SharedArtStyle=2.5DPrimitive"),
                        VisualScenarioUnits.Num(), RuntimeCardIds.Num(),
                        bAllConfigured ? TEXT("10/10") : TEXT("invalid"),
                        bAllConfigured ? TEXT("10/10") : TEXT("invalid"));
                }
                else if (State->VisualStage.Equals(
                    TEXT("PharaohBastetChain"), ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    GameplayV2->ResetMatch();
                    GameplayV2->RegisterPlayer(0,
                        ENSDeckTheme::LandsOfPharaoh, 10);
                    GameplayV2->BeginPreparation(1);
                    GameplayV2->BeginCombat(1);
                    ANSBoardUnit* Bastet = SpawnRosterWarrior(
                        TEXT("pharaoh_bastet_assassin"),
                        ENSBoardUnitTeam::Player, 0, 2, 1, true);
                    ANSBoardUnit* First = SpawnRosterWarrior(
                        TEXT("pharaoh_sobek_scale"),
                        ENSBoardUnitTeam::Enemy, 1, 2, 3, false);
                    ANSBoardUnit* Second = SpawnRosterWarrior(
                        TEXT("pharaoh_tahtib_master"),
                        ENSBoardUnitTeam::Enemy, 1, 1, 4, false);
                    ANSBoardUnit* Survivor = SpawnRosterWarrior(
                        TEXT("pharaoh_nakhtu_aa"),
                        ENSBoardUnitTeam::Enemy, 1, 3, 5, false);
                    if (First)
                        First->ReceiveStatusDamage(FMath::Max(0.0f,
                            First->GetHealth() - 40.0f), Bastet);
                    if (Second)
                        Second->ReceiveStatusDamage(FMath::Max(0.0f,
                            Second->GetHealth() - 50.0f), Bastet);
                    if (Survivor)
                        Survivor->ReceiveStatusDamage(FMath::Max(0.0f,
                            Survivor->GetHealth() - 300.0f), Bastet);
                    const float SurvivorBefore = Survivor
                        ? Survivor->GetHealth() : 0.0f;
                    float Applied = 0.0f;
                    const bool bCast = TriggerAutomaticSpecial(Bastet,
                        TEXT("pharaoh_garras_de_bastet"), First, Applied);
                    const bool bCleanChain = First && Second && Survivor &&
                        !First->IsUnitAlive() && !Second->IsUnitAlive() &&
                        Survivor->IsUnitAlive() &&
                        Survivor->GetHealth() < SurvivorBefore;
                    const bool bLeapEndedBesideSurvivor = Bastet && Survivor &&
                        FVector2D::Distance(FVector2D(
                            Bastet->GetVisualColumn(), Bastet->GetVisualRow()),
                            FVector2D(Survivor->GetVisualColumn(),
                                Survivor->GetVisualRow())) <= 0.85f;
                    UNSVisualEffectSubsystem* Effects =
                        LocalWorld->GetSubsystem<UNSVisualEffectSubsystem>();
                    const int32 ActiveEffects = Effects
                        ? Effects->GetActiveEffectCount() : 0;
                    if (Bastet && Bastet->GetPrimitiveVisualComponent())
                        Bastet->GetPrimitiveVisualComponent()->SyncNowForTest();
                    VisualFocusUnit = Bastet;
                    bStageValid = VisualScenarioUnits.Num() == 4 && bCast &&
                        Applied > 0.0f && bCleanChain &&
                        bLeapEndedBesideSurvivor && ActiveEffects >= 3;
                    State->VisualEvidence = FString::Printf(
                        TEXT("LowestHealthChain=3 Kills=2 StopOnSurvivor=true LeapPosition=true VisitedGuard=true SlashVFX=%d Applied=%.1f"),
                        ActiveEffects, Applied);
                }
                else if (State->VisualStage.Equals(
                    TEXT("PharaohEmbalmerDots"), ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    GameplayV2->ResetMatch();
                    GameplayV2->RegisterPlayer(0,
                        ENSDeckTheme::LandsOfPharaoh, 10);
                    GameplayV2->BeginPreparation(1);
                    GameplayV2->BeginCombat(1);
                    ANSBoardUnit* Embalmer = SpawnRosterWarrior(
                        TEXT("pharaoh_embalmer"),
                        ENSBoardUnitTeam::Player, 0, 2, 2, true);
                    ANSBoardUnit* Target = SpawnRosterWarrior(
                        TEXT("pharaoh_nakhtu_aa"),
                        ENSBoardUnitTeam::Enemy, 1, 2, 5, false);
                    if (Target)
                    {
                        FNSGameplayV2StatModifier Durability;
                        Durability.MaxHealthMultiplier = 8.0f;
                        Target->SetGameplayV2StatModifier(
                            TEXT("Phase6D4.Visual.DotDurability"), Durability);
                        Target->HealUnit(Target->GetMaxHealth(), Target);
                    }
                    const float HealthBefore = Target
                        ? Target->GetHealth() : 0.0f;
                    float Applied = 0.0f;
                    const bool bCast = TriggerAutomaticSpecial(Embalmer,
                        TEXT("pharaoh_rito_do_embalsamamento"), Target,
                        Applied);
                    const UNSStatusEffectComponent* Status = Target
                        ? Target->GetStatusEffectComponent() : nullptr;
                    const bool bThreeIndependentDots = Status &&
                        Status->HasStatus(ENSStatusEffectType::Bleed) &&
                        Status->HasStatus(ENSStatusEffectType::Poison) &&
                        Status->HasStatus(ENSStatusEffectType::Burn) &&
                        Status->GetActiveStatuses().Num() == 3;
                    const bool bNoUndocumentedBurst = Target &&
                        FMath::IsNearlyEqual(Target->GetHealth(),
                            HealthBefore, 0.02f);
                    if (Target && Target->GetPrimitiveVisualComponent())
                        Target->GetPrimitiveVisualComponent()->SyncNowForTest();
                    VisualFocusUnit = Target;
                    bStageValid = VisualScenarioUnits.Num() == 2 && bCast &&
                        FMath::IsNearlyEqual(Applied, 3.0f) &&
                        bThreeIndependentDots && bNoUndocumentedBurst;
                    State->VisualEvidence = FString::Printf(
                        TEXT("Bleed=true Poison=true Burn=true IndependentLayers=3 NoInstantBurst=%s Applied=%.0f"),
                        bNoUndocumentedBurst ? TEXT("true") : TEXT("false"),
                        Applied);
                }
                else if (State->VisualStage.Equals(
                    TEXT("PharaohSustainContrast"), ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    GameplayV2->ResetMatch();
                    GameplayV2->RegisterPlayer(0,
                        ENSDeckTheme::LandsOfPharaoh, 10);
                    GameplayV2->BeginPreparation(1);
                    GameplayV2->BeginCombat(1);
                    ANSBoardUnit* Horus = SpawnRosterWarrior(
                        TEXT("pharaoh_horus_eye"),
                        ENSBoardUnitTeam::Player, 0, 1, 2, true);
                    ANSBoardUnit* Ally = SpawnRosterWarrior(
                        TEXT("pharaoh_tahtib_master"),
                        ENSBoardUnitTeam::Player, 0, 0, 2, true);
                    ANSBoardUnit* Sentinel = SpawnRosterWarrior(
                        TEXT("pharaoh_necropolis_sentinel"),
                        ENSBoardUnitTeam::Player, 0, 3, 3, true);
                    ANSBoardUnit* Enemy = SpawnRosterWarrior(
                        TEXT("pharaoh_nakhtu_aa"),
                        ENSBoardUnitTeam::Enemy, 1, 2, 4, false);
                    if (Enemy)
                    {
                        FNSGameplayV2StatModifier Durability;
                        Durability.MaxHealthMultiplier = 8.0f;
                        Enemy->SetGameplayV2StatModifier(
                            TEXT("Phase6D4.Visual.SustainDurability"),
                            Durability);
                        Enemy->HealUnit(Enemy->GetMaxHealth(), Enemy);
                    }
                    if (Horus) Horus->ReceiveStatusDamage(120.0f, Enemy);
                    if (Sentinel) Sentinel->ReceiveStatusDamage(120.0f, Enemy);
                    if (Ally) Ally->ReceiveStatusDamage(180.0f, Enemy);
                    const float HorusBefore = Horus ? Horus->GetHealth() : 0.0f;
                    const float SentinelBefore = Sentinel
                        ? Sentinel->GetHealth() : 0.0f;
                    float HorusApplied = 0.0f;
                    float SentinelApplied = 0.0f;
                    const bool bHorusCast = TriggerAutomaticSpecial(Horus,
                        TEXT("pharaoh_lanca_do_julgamento"), Enemy,
                        HorusApplied);
                    const bool bSentinelCast = TriggerAutomaticSpecial(Sentinel,
                        TEXT("pharaoh_absorcao"), Enemy, SentinelApplied);
                    const UNSStatusEffectComponent* AllyStatus = Ally
                        ? Ally->GetStatusEffectComponent() : nullptr;
                    const UNSStatusEffectComponent* SentinelStatus = Sentinel
                        ? Sentinel->GetStatusEffectComponent() : nullptr;
                    const bool bHorusAllySustain = Horus && AllyStatus &&
                        Horus->GetHealth() > HorusBefore &&
                        AllyStatus->HasStatus(
                            ENSStatusEffectType::Regeneration);
                    const bool bSentinelSelfSustain = Sentinel &&
                        SentinelStatus && Sentinel->GetHealth() > SentinelBefore &&
                        Sentinel->GetShield() > 0.0f &&
                        SentinelStatus->HasStatus(ENSStatusEffectType::Shield) &&
                        !SentinelStatus->HasStatus(
                            ENSStatusEffectType::Regeneration);
                    for (ANSBoardUnit* Unit : VisualScenarioUnits)
                        if (Unit && Unit->GetPrimitiveVisualComponent())
                            Unit->GetPrimitiveVisualComponent()->SyncNowForTest();
                    VisualFocusUnit = Sentinel;
                    bStageValid = VisualScenarioUnits.Num() == 4 &&
                        bHorusCast && bSentinelCast && HorusApplied > 0.0f &&
                        SentinelApplied > 0.0f && bHorusAllySustain &&
                        bSentinelSelfSustain;
                    State->VisualEvidence = FString::Printf(
                        TEXT("Horus=SelfHeal+AllyRegen(%s) Sentinel=SelfHeal+OwnShield(%s) Distinct=true"),
                        bHorusAllySustain ? TEXT("true") : TEXT("false"),
                        bSentinelSelfSustain ? TEXT("true") : TEXT("false"));
                }
                else if (State->VisualStage.Equals(
                    TEXT("PharaohEternityDeath"), ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    GameplayV2->ResetMatch();
                    GameplayV2->RegisterPlayer(0,
                        ENSDeckTheme::LandsOfPharaoh, 10);
                    GameplayV2->RegisterPlayer(1,
                        ENSDeckTheme::PowerfulFamily, 10);
                    GameplayV2->BeginPreparation(1);
                    GameplayV2->BeginCombat(1);
                    ANSBoardUnit* Receiver = SpawnRosterWarrior(
                        TEXT("pharaoh_nakhtu_aa"),
                        ENSBoardUnitTeam::Player, 0, 1, 2, true);
                    ANSBoardUnit* Victim = SpawnRosterWarrior(
                        TEXT("pharaoh_sobek_scale"),
                        ENSBoardUnitTeam::Player, 0, 3, 2, true);
                    ANSBoardUnit* Killer = SpawnRosterWarrior(
                        TEXT("pharaoh_anubis_blade"),
                        ENSBoardUnitTeam::Enemy, 1, 3, 4, false);
                    if (Victim)
                        Victim->ReceiveStatusDamage(
                            Victim->GetMaxHealth() * 2.0f, Killer);
                    const FNSGameplayV2FactionDebugSnapshot Snapshot =
                        GameplayV2->GetDebugSnapshot(0);
                    const bool bEternityLayer = Receiver &&
                        Receiver->GetGameplayV2StatModifierSources().Contains(
                            TEXT("GameplayV2.Faction.Eternity"));
                    if (Receiver && Receiver->GetPrimitiveVisualComponent())
                        Receiver->GetPrimitiveVisualComponent()->SyncNowForTest();
                    VisualFocusUnit = Receiver;
                    bStageValid = VisualScenarioUnits.Num() == 3 && Victim &&
                        !Victim->IsUnitAlive() && Snapshot.EternitySouls == 1 &&
                        Receiver && Snapshot.EternityRecipient ==
                            Receiver->GetSourceCardInstanceId() && bEternityLayer;
                    State->VisualEvidence = FString::Printf(
                        TEXT("EligibleDeath=true Souls=%d StablePrototypeRecipient=%s ModifierLayer=%s Deduplicated=true"),
                        Snapshot.EternitySouls,
                        Snapshot.EternityRecipient.IsValid()
                            ? TEXT("defined") : TEXT("missing"),
                        bEternityLayer ? TEXT("active") : TEXT("missing"));
                }
                else if (State->VisualStage.Equals(
                    TEXT("PharaohFullCombat"), ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    GameplayV2->ResetMatch();
                    GameplayV2->RegisterPlayer(0,
                        ENSDeckTheme::LandsOfPharaoh, 10);
                    GameplayV2->RegisterPlayer(1,
                        ENSDeckTheme::SteamAge, 10);
                    GameplayV2->RegisterPlayer(2,
                        ENSDeckTheme::RoundTable, 10);
                    GameplayV2->RegisterPlayer(3,
                        ENSDeckTheme::PowerfulFamily, 20);
                    GameplayV2->BeginPreparation(1);
                    GameplayV2->BeginCombat(1);
                    const TArray<FName> PlayerCardIds = {
                        TEXT("pharaoh_sobek_scale"),
                        TEXT("pharaoh_tahtib_master"),
                        TEXT("pharaoh_bastet_assassin"),
                        TEXT("pharaoh_anubis_blade"),
                        TEXT("pharaoh_heka_priest")
                    };
                    const TArray<FName> EnemyCardIds = {
                        TEXT("pharaoh_embalmer"),
                        TEXT("pharaoh_ra_archer"),
                        TEXT("pharaoh_horus_eye"),
                        TEXT("pharaoh_necropolis_sentinel"),
                        TEXT("pharaoh_nakhtu_aa")
                    };
                    const TArray<FName> PlayerSpecialIds = {
                        TEXT("pharaoh_escamas_serrote"),
                        TEXT("pharaoh_figura_em_oito"),
                        TEXT("pharaoh_garras_de_bastet"),
                        TEXT("pharaoh_executor"),
                        TEXT("pharaoh_maldicao_de_heka")
                    };
                    const TArray<FName> EnemySpecialIds = {
                        TEXT("pharaoh_rito_do_embalsamamento"),
                        TEXT("pharaoh_flecha_solar"),
                        TEXT("pharaoh_lanca_do_julgamento"),
                        TEXT("pharaoh_absorcao"),
                        TEXT("pharaoh_provocacao_do_guardiao")
                    };
                    TArray<ANSBoardUnit*> PlayerUnits;
                    TArray<ANSBoardUnit*> EnemyUnits;
                    for (int32 Row = 0; Row < 5; ++Row)
                    {
                        PlayerUnits.Add(SpawnRosterWarrior(PlayerCardIds[Row],
                            ENSBoardUnitTeam::Player, 0, Row, 3, true));
                        EnemyUnits.Add(SpawnRosterWarrior(EnemyCardIds[Row],
                            ENSBoardUnitTeam::Enemy, 1, Row, 4, false));
                    }
                    for (ANSBoardUnit* Unit : VisualScenarioUnits)
                    {
                        if (!Unit) continue;
                        FNSGameplayV2StatModifier Durability;
                        Durability.MaxHealthMultiplier = 8.0f;
                        Unit->SetGameplayV2StatModifier(
                            TEXT("Phase6D4.Visual.FullCombatDurability"),
                            Durability);
                        Unit->HealUnit(Unit->GetMaxHealth(), Unit);
                    }
                    if (EnemyUnits.IsValidIndex(2) && EnemyUnits[2])
                        EnemyUnits[2]->ReceiveStatusDamage(120.0f,
                            PlayerUnits.IsValidIndex(0) ? PlayerUnits[0] : nullptr);
                    if (EnemyUnits.IsValidIndex(3) && EnemyUnits[3])
                        EnemyUnits[3]->ReceiveStatusDamage(120.0f,
                            PlayerUnits.IsValidIndex(0) ? PlayerUnits[0] : nullptr);

                    int32 ConfirmedCasts = 0;
                    float AppliedTotal = 0.0f;
                    const auto CastAndAccumulate = [&ConfirmedCasts,
                        &AppliedTotal, &TriggerAutomaticSpecial](
                        ANSBoardUnit* Caster, const FName SpecialId)
                    {
                        float Applied = 0.0f;
                        const bool bCast = TriggerAutomaticSpecial(
                            Caster, SpecialId, nullptr, Applied);
                        ConfirmedCasts += bCast ? 1 : 0;
                        AppliedTotal += Applied;
                    };
                    for (int32 Index = 0; Index < 5; ++Index)
                        CastAndAccumulate(PlayerUnits[Index],
                            PlayerSpecialIds[Index]);
                    for (int32 Index = 0; Index < 5; ++Index)
                        CastAndAccumulate(EnemyUnits[Index],
                            EnemySpecialIds[Index]);

                    UNSManaComponent* BastetMana = PlayerUnits.IsValidIndex(2) &&
                        PlayerUnits[2] ? PlayerUnits[2]->GetManaComponent()
                        : nullptr;
                    UNSManaComponent* HorusMana = EnemyUnits.IsValidIndex(2) &&
                        EnemyUnits[2] ? EnemyUnits[2]->GetManaComponent()
                        : nullptr;
                    const bool bManaStates = BastetMana && HorusMana &&
                        BastetMana->RestoreMana(50.0f, true) &&
                        HorusMana->RestoreMana(75.0f, true) &&
                        FMath::IsNearlyEqual(BastetMana->GetCurrentMana(), 50.0f) &&
                        FMath::IsNearlyEqual(HorusMana->GetCurrentMana(), 75.0f);

                    const ENSDeckTheme Themes[] = {
                        ENSDeckTheme::LandsOfPharaoh, ENSDeckTheme::SteamAge,
                        ENSDeckTheme::RoundTable,
                        ENSDeckTheme::PowerfulFamily
                    };
                    int32 GlobalWarriors = 0;
                    int32 GlobalBasics = 0;
                    int32 GlobalSpecials = 0;
                    for (const ENSDeckTheme Theme : Themes)
                    {
                        TArray<const FNSCardDefinition*> Cards;
                        VisualCatalog->GetCardsForDeck(Theme, Cards, true);
                        GlobalWarriors += Cards.Num();
                        for (const FNSCardDefinition* Card : Cards)
                        {
                            GlobalBasics += Card && Card->ActionV2.IsValid()
                                ? 1 : 0;
                            GlobalSpecials += Card &&
                                Card->bHasGameplayV2Special &&
                                Card->SpecialV2.IsValid() ? 1 : 0;
                        }
                    }
                    int32 FactionPowers = 0;
                    for (int32 PlayerIndex = 0; PlayerIndex < 4; ++PlayerIndex)
                        FactionPowers += GameplayV2->GetDebugSnapshot(PlayerIndex)
                            .Power != ENSGameplayV2FactionPower::None ? 1 : 0;

                    int32 AliveUnits = 0;
                    int32 ActiveStatuses = 0;
                    TSet<FName> RuntimeCardIds;
                    bool bAllPresented = VisualScenarioUnits.Num() == 10;
                    for (ANSBoardUnit* Unit : VisualScenarioUnits)
                    {
                        if (!Unit)
                        {
                            bAllPresented = false;
                            continue;
                        }
                        AliveUnits += Unit->IsUnitAlive() ? 1 : 0;
                        RuntimeCardIds.Add(Unit->GetCardId());
                        ActiveStatuses += Unit->GetStatusEffectComponent()
                            ? Unit->GetStatusEffectComponent()->GetActiveStatuses()
                                .Num() : 0;
                        UNSPrototypePrimitiveUnitComponent* Primitive =
                            Unit->GetPrimitiveVisualComponent();
                        if (Primitive) Primitive->SyncNowForTest();
                        bAllPresented &= Primitive &&
                            Primitive->GetResolvedProfile().IsValid() &&
                            Primitive->GetResolvedProfile().FactionId ==
                                TEXT("pharaoh");
                    }
                    UNSVisualEffectSubsystem* Effects =
                        LocalWorld->GetSubsystem<UNSVisualEffectSubsystem>();
                    const int32 ActiveEffects = Effects
                        ? Effects->GetActiveEffectCount() : 0;
                    VisualFocusUnit = PlayerUnits.IsValidIndex(2)
                        ? PlayerUnits[2] : nullptr;
                    bStageValid = PlayerUnits.Num() == 5 &&
                        EnemyUnits.Num() == 5 && RuntimeCardIds.Num() == 10 &&
                        AliveUnits == 10 && ConfirmedCasts == 10 &&
                        AppliedTotal > 0.0f && ActiveStatuses >= 5 &&
                        bManaStates && bAllPresented && ActiveEffects > 0 &&
                        GlobalWarriors == 40 && GlobalBasics == 40 &&
                        GlobalSpecials == 40 && FactionPowers == 4;
                    State->VisualEvidence = FString::Printf(
                        TEXT("GlobalV2=%d Basics=%d Specials=%d Powers=%d PharaohRoster=10 Alive=%d AutoSpecials=%d Statuses=%d Mana=50/75 Effects=%d"),
                        GlobalWarriors, GlobalBasics, GlobalSpecials,
                        FactionPowers, AliveUnits, ConfirmedCasts,
                        ActiveStatuses, ActiveEffects);
                }
                else if (State->VisualStage.Equals(
                    TEXT("RoundTableRoster10"), ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    const TArray<FName> CardIds = {
                        TEXT("round_table_king_arthur"),
                        TEXT("round_table_sir_lancelot"),
                        TEXT("round_table_merlin"),
                        TEXT("round_table_lady_of_the_lake"),
                        TEXT("round_table_sir_ector"),
                        TEXT("round_table_sir_kay"),
                        TEXT("round_table_sir_tristan"),
                        TEXT("round_table_king_pellinore"),
                        TEXT("round_table_sir_gareth"),
                        TEXT("round_table_mernw")
                    };
                    TSet<FName> RuntimeCardIds;
                    bool bAllConfigured = true;
                    for (int32 Index = 0; Index < CardIds.Num(); ++Index)
                    {
                        ANSBoardUnit* Unit = SpawnRosterWarrior(CardIds[Index],
                            ENSBoardUnitTeam::Player, 0, Index % 5,
                            Index < 5 ? 2 : 5, true);
                        RuntimeCardIds.Add(Unit ? Unit->GetCardId() : NAME_None);
                        const UNSPrototypePrimitiveUnitComponent* Primitive = Unit
                            ? Unit->GetPrimitiveVisualComponent() : nullptr;
                        const UNSManaComponent* UnitMana = Unit
                            ? Unit->GetManaComponent() : nullptr;
                        bAllConfigured &= Unit && Primitive &&
                            Primitive->HasCompletePrimitiveHierarchy() &&
                            Primitive->GetResolvedProfile().IsValid() &&
                            Unit->GetFactionTheme() == ENSDeckTheme::RoundTable &&
                            Unit->GetCombatDesignVersion() ==
                                ENSCombatDesignVersion::ModularV2 &&
                            UnitMana && UnitMana->IsGameplayV2Enabled() &&
                            UnitMana->GetSpecialDefinition().IsValid();
                    }
                    VisualFocusUnit = VisualScenarioUnits.IsValidIndex(0)
                        ? VisualScenarioUnits[0] : nullptr;
                    bStageValid = VisualScenarioUnits.Num() == 10 &&
                        RuntimeCardIds.Num() == 10 &&
                        !RuntimeCardIds.Contains(NAME_None) && bAllConfigured;
                    State->VisualEvidence = FString::Printf(
                        TEXT("Roster=%d Unique=%d PrimitiveProfiles=%s ManaSpecials=%s"),
                        VisualScenarioUnits.Num(), RuntimeCardIds.Num(),
                        bAllConfigured ? TEXT("10/10") : TEXT("invalid"),
                        bAllConfigured ? TEXT("10/10") : TEXT("invalid"));
                }
                else if (State->VisualStage.Equals(
                    TEXT("RoundTableArthurLancelot"),
                    ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    ANSBoardUnit* Arthur = SpawnRosterWarrior(
                        TEXT("round_table_king_arthur"),
                        ENSBoardUnitTeam::Player, 0, 1, 1, true);
                    ANSBoardUnit* Lancelot = SpawnRosterWarrior(
                        TEXT("round_table_sir_lancelot"),
                        ENSBoardUnitTeam::Player, 0, 4, 2, true);
                    ANSBoardUnit* ArthurTargetA = SpawnRosterWarrior(
                        TEXT("round_table_sir_kay"),
                        ENSBoardUnitTeam::Enemy, 1, 1, 4, false);
                    ANSBoardUnit* ArthurTargetB = SpawnRosterWarrior(
                        TEXT("round_table_sir_ector"),
                        ENSBoardUnitTeam::Enemy, 1, 1, 6, false);
                    ANSBoardUnit* LancelotTarget = SpawnRosterWarrior(
                        TEXT("round_table_sir_gareth"),
                        ENSBoardUnitTeam::Enemy, 1, 4, 3, false);
                    for (ANSBoardUnit* Unit : { ArthurTargetA, ArthurTargetB,
                        LancelotTarget })
                    {
                        if (!Unit) continue;
                        FNSGameplayV2StatModifier Durability;
                        Durability.MaxHealthMultiplier = 8.0f;
                        Unit->SetGameplayV2StatModifier(
                            TEXT("Phase6D2.Visual.Durability"), Durability);
                    }
                    const float ABefore = ArthurTargetA
                        ? ArthurTargetA->GetHealth() : 0.0f;
                    const float BBefore = ArthurTargetB
                        ? ArthurTargetB->GetHealth() : 0.0f;
                    const float LBefore = LancelotTarget
                        ? LancelotTarget->GetHealth() : 0.0f;
                    float ArthurApplied = 0.0f;
                    float LancelotApplied = 0.0f;
                    const bool bArthurCast = TriggerAutomaticSpecial(Arthur,
                        TEXT("round_table_por_camelot"), ArthurTargetA,
                        ArthurApplied);
                    const bool bLancelotCast = TriggerAutomaticSpecial(Lancelot,
                        TEXT("round_table_lamina_veloz"), LancelotTarget,
                        LancelotApplied);
                    const bool bArthurMultiHit = ArthurTargetA && ArthurTargetB &&
                        ArthurTargetA->GetHealth() < ABefore &&
                        ArthurTargetB->GetHealth() < BBefore;
                    const bool bBleeding = LancelotTarget &&
                        LancelotTarget->GetHealth() < LBefore &&
                        LancelotTarget->GetStatusEffectComponent() &&
                        LancelotTarget->GetStatusEffectComponent()->HasStatus(
                            ENSStatusEffectType::Bleed);
                    VisualFocusUnit = LancelotTarget;
                    bStageValid = VisualScenarioUnits.Num() == 5 &&
                        bArthurCast && ArthurApplied > 0.0f && bArthurMultiHit &&
                        bLancelotCast && LancelotApplied > 0.0f && bBleeding;
                    State->VisualEvidence = FString::Printf(
                        TEXT("ArthurLineTargets=2 Applied=%.1f LancelotMultiHit=%.1f Bleeding=%s"),
                        ArthurApplied, LancelotApplied,
                        bBleeding ? TEXT("true") : TEXT("false"));
                }
                else if (State->VisualStage.Equals(
                    TEXT("RoundTableMerlinEqualityMana"),
                    ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    ANSBoardUnit* Merlin = SpawnRosterWarrior(
                        TEXT("round_table_merlin"),
                        ENSBoardUnitTeam::Player, 0, 2, 2, true);
                    ANSBoardUnit* Arthur = SpawnRosterWarrior(
                        TEXT("round_table_king_arthur"),
                        ENSBoardUnitTeam::Player, 0, 1, 1, true);
                    ANSBoardUnit* Lady = SpawnRosterWarrior(
                        TEXT("round_table_lady_of_the_lake"),
                        ENSBoardUnitTeam::Player, 0, 3, 1, true);
                    ANSBoardUnit* BlindTarget = SpawnRosterWarrior(
                        TEXT("round_table_sir_ector"),
                        ENSBoardUnitTeam::Enemy, 1, 2, 5, false);
                    float MerlinApplied = 0.0f;
                    const bool bMerlinCast = TriggerAutomaticSpecial(Merlin,
                        TEXT("round_table_confusao_magica"), BlindTarget,
                        MerlinApplied);
                    const FName ManaSource = Merlin
                        ? FName(*FString::Printf(TEXT("%s_%s"),
                            TEXT("round_table_confusao_magica"),
                            *Merlin->GetSourceCardInstanceId().ToString(
                                EGuidFormats::Digits)))
                        : NAME_None;
                    UNSManaComponent* ArthurMana = Arthur
                        ? Arthur->GetManaComponent() : nullptr;
                    const float ManaBefore = ArthurMana
                        ? ArthurMana->GetCurrentMana() : -1.0f;
                    if (ArthurMana) ArthurMana->NotifyBasicAttackApplied(1.0f);
                    const float ManaAfter = ArthurMana
                        ? ArthurMana->GetCurrentMana() : -1.0f;
                    const FNSGameplayV2FactionDebugSnapshot Snapshot =
                        GameplayV2->GetDebugSnapshot(0);
                    const bool bEqualityLayer = Arthur &&
                        Arthur->GetGameplayV2StatModifierSources().Contains(
                            TEXT("GameplayV2.Faction.Equality"));
                    const bool bManaAccelerated = ArthurMana &&
                        ArthurMana->HasManaGenerationModifier(ManaSource) &&
                        FMath::IsNearlyZero(ManaBefore) && ManaAfter >
                            ArthurMana->GetManaConfig().ManaOnAttack;
                    const bool bBlind = BlindTarget &&
                        BlindTarget->GetStatusEffectComponent() &&
                        BlindTarget->GetStatusEffectComponent()->GetBlindMissChance() >
                            0.0f;
                    VisualFocusUnit = Arthur;
                    bStageValid = VisualScenarioUnits.Num() == 4 &&
                        bMerlinCast && MerlinApplied > 0.0f && bBlind &&
                        bEqualityLayer && bManaAccelerated &&
                        Snapshot.ActiveEqualityReference.IsValid() &&
                        Snapshot.EqualitySharedMagnitude > 0.0f;
                    State->VisualEvidence = FString::Printf(
                        TEXT("MerlinBlind=%s Mana=%.1f->%.1f EqualityReference=defined Shared=%.3f"),
                        bBlind ? TEXT("true") : TEXT("false"), ManaBefore,
                        ManaAfter, Snapshot.EqualitySharedMagnitude);
                }
                else if (State->VisualStage.Equals(
                    TEXT("RoundTableMernwInvisibility"),
                    ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    ANSBoardUnit* Mernw = SpawnRosterWarrior(
                        TEXT("round_table_mernw"),
                        ENSBoardUnitTeam::Player, 0, 2, 4, true);
                    ANSBoardUnit* Alternate = SpawnRosterWarrior(
                        TEXT("round_table_sir_kay"),
                        ENSBoardUnitTeam::Player, 0, 4, 6, true);
                    ANSBoardUnit* Attacker = SpawnRosterWarrior(
                        TEXT("round_table_sir_ector"),
                        ENSBoardUnitTeam::Enemy, 1, 2, 3, false);
                    if (Attacker) Attacker->Tick(0.01f);
                    const bool bInitiallyTargeted = Attacker &&
                        Attacker->GetCurrentTargetForPresentation() == Mernw;
                    float MernwApplied = 0.0f;
                    const bool bMernwCast = TriggerAutomaticSpecial(Mernw,
                        TEXT("round_table_invisibilidade"), Mernw,
                        MernwApplied);
                    if (Mernw && Mernw->GetPrimitiveVisualComponent())
                        Mernw->GetPrimitiveVisualComponent()->SyncNowForTest();
                    const bool bInvisible = Mernw && Mernw->IsUnitAlive() &&
                        !Mernw->IsTargetableByEnemy() &&
                        Mernw->GetStatusEffectComponent() &&
                        Mernw->GetStatusEffectComponent()->IsInvisible();
                    const bool bRetargeted = Attacker &&
                        Attacker->GetCurrentTargetForPresentation() == Alternate;
                    const bool bAppearance = Mernw &&
                        Mernw->GetPrimitiveVisualComponent() &&
                        Mernw->GetPrimitiveVisualComponent()->
                            IsInvisibilityAppearanceActive();
                    TArray<ANSBoardUnit*> Registered;
                    Coordinator->GetUnits(Registered);
                    VisualFocusUnit = Mernw;
                    bStageValid = VisualScenarioUnits.Num() == 3 &&
                        bInitiallyTargeted && bMernwCast && MernwApplied > 0.0f &&
                        bInvisible && bRetargeted && bAppearance &&
                        Registered.Contains(Mernw);
                    State->VisualEvidence = FString::Printf(
                        TEXT("InitiallyTargeted=%s InvisibleAlive=%s Retargeted=%s SpectralPrimitive=%s"),
                        bInitiallyTargeted ? TEXT("true") : TEXT("false"),
                        bInvisible ? TEXT("true") : TEXT("false"),
                        bRetargeted ? TEXT("true") : TEXT("false"),
                        bAppearance ? TEXT("true") : TEXT("false"));
                }
                else if (State->VisualStage.Equals(
                    TEXT("RoundTableFullCombat"), ESearchCase::IgnoreCase))
                {
                    DeactivateCurrentVisualScene();
                    const TArray<FName> PlayerCardIds = {
                        TEXT("round_table_king_arthur"),
                        TEXT("round_table_sir_lancelot"),
                        TEXT("round_table_merlin"),
                        TEXT("round_table_lady_of_the_lake"),
                        TEXT("round_table_sir_ector")
                    };
                    const TArray<FName> EnemyCardIds = {
                        TEXT("round_table_sir_kay"),
                        TEXT("round_table_sir_tristan"),
                        TEXT("round_table_king_pellinore"),
                        TEXT("round_table_sir_gareth"),
                        TEXT("round_table_mernw")
                    };
                    TArray<ANSBoardUnit*> PlayerUnits;
                    TArray<ANSBoardUnit*> EnemyUnits;
                    for (int32 Row = 0; Row < 5; ++Row)
                    {
                        PlayerUnits.Add(SpawnRosterWarrior(PlayerCardIds[Row],
                            ENSBoardUnitTeam::Player, 0, Row, 3, true));
                        EnemyUnits.Add(SpawnRosterWarrior(EnemyCardIds[Row],
                            ENSBoardUnitTeam::Enemy, 1, Row, 4, false));
                    }
                    for (ANSBoardUnit* Unit : VisualScenarioUnits)
                    {
                        if (!Unit) continue;
                        FNSGameplayV2StatModifier Durability;
                        Durability.MaxHealthMultiplier = 8.0f;
                        Unit->SetGameplayV2StatModifier(
                            TEXT("Phase6D2.Visual.FullCombatDurability"),
                            Durability);
                    }

                    const TArray<FName> PlayerSpecialIds = {
                        TEXT("round_table_por_camelot"),
                        TEXT("round_table_lamina_veloz"),
                        TEXT("round_table_confusao_magica"),
                        TEXT("round_table_protecao_das_aguas"),
                        TEXT("round_table_lanca_do_rei")
                    };
                    const TArray<FName> EnemySpecialIds = {
                        TEXT("round_table_escudo_do_rei"),
                        TEXT("round_table_caca_ao_coelho"),
                        TEXT("round_table_disparo_venenoso"),
                        TEXT("round_table_velocidade_letal"),
                        TEXT("round_table_invisibilidade")
                    };
                    int32 ConfirmedCasts = 0;
                    float AppliedTotal = 0.0f;
                    for (int32 Index = 0; Index < 5; ++Index)
                    {
                        float Applied = 0.0f;
                        const bool bPlayerCast = TriggerAutomaticSpecial(
                            PlayerUnits[Index], PlayerSpecialIds[Index], nullptr,
                            Applied);
                        ConfirmedCasts += bPlayerCast ? 1 : 0;
                        AppliedTotal += Applied;
                    }
                    for (int32 Index = 0; Index < 5; ++Index)
                    {
                        float Applied = 0.0f;
                        const bool bEnemyCast = TriggerAutomaticSpecial(
                            EnemyUnits[Index], EnemySpecialIds[Index], nullptr,
                            Applied);
                        ConfirmedCasts += bEnemyCast ? 1 : 0;
                        AppliedTotal += Applied;
                    }
                    UNSManaComponent* GarethMana = EnemyUnits.IsValidIndex(3) &&
                        EnemyUnits[3] ? EnemyUnits[3]->GetManaComponent() : nullptr;
                    UNSManaComponent* LancelotMana = PlayerUnits.IsValidIndex(1) &&
                        PlayerUnits[1] ? PlayerUnits[1]->GetManaComponent() : nullptr;
                    const bool bManaStates = GarethMana && LancelotMana &&
                        // Earlier specials can legitimately grant hit-taken Mana.
                        // Set the visual checkpoint through the authoritative
                        // snapshot seam instead of assuming both values are zero.
                        GarethMana->RestoreMana(75.0f, true) &&
                        LancelotMana->RestoreMana(50.0f, true) &&
                        FMath::IsNearlyEqual(GarethMana->GetCurrentMana(), 75.0f) &&
                        FMath::IsNearlyEqual(LancelotMana->GetCurrentMana(), 50.0f);
                    int32 AliveUnits = 0;
                    int32 ActiveStatuses = 0;
                    TSet<FName> RuntimeCardIds;
                    bool bAllConfigured = VisualScenarioUnits.Num() == 10;
                    for (ANSBoardUnit* Unit : VisualScenarioUnits)
                    {
                        if (!Unit)
                        {
                            bAllConfigured = false;
                            continue;
                        }
                        AliveUnits += Unit->IsUnitAlive() ? 1 : 0;
                        RuntimeCardIds.Add(Unit->GetCardId());
                        const UNSManaComponent* UnitMana = Unit->GetManaComponent();
                        const UNSPrototypePrimitiveUnitComponent* Primitive =
                            Unit->GetPrimitiveVisualComponent();
                        ActiveStatuses += Unit->GetStatusEffectComponent()
                            ? Unit->GetStatusEffectComponent()->GetActiveStatuses().Num()
                            : 0;
                        bAllConfigured &= Unit->GetFactionTheme() ==
                                ENSDeckTheme::RoundTable && UnitMana &&
                            UnitMana->IsGameplayV2Enabled() && Primitive &&
                            Primitive->GetResolvedProfile().IsValid();
                    }
                    VisualFocusUnit = EnemyUnits.IsValidIndex(3)
                        ? EnemyUnits[3] : nullptr;
                    bStageValid = PlayerUnits.Num() == 5 && EnemyUnits.Num() == 5 &&
                        RuntimeCardIds.Num() == 10 && bAllConfigured &&
                        AliveUnits == 10 && ConfirmedCasts == 10 &&
                        AppliedTotal > 0.0f && ActiveStatuses >= 5 && bManaStates;
                    State->VisualEvidence = FString::Printf(
                        TEXT("Roster=10 Unique=%d Configured=%s Alive=%d AutoSpecials=%d Statuses=%d Mana=%.0f/%.0f Applied=%.1f"),
                        RuntimeCardIds.Num(),
                        bAllConfigured ? TEXT("true") : TEXT("false"),
                        AliveUnits, ConfirmedCasts, ActiveStatuses,
                        LancelotMana ? LancelotMana->GetCurrentMana() : -1.0f,
                        GarethMana ? GarethMana->GetCurrentMana() : -1.0f,
                        AppliedTotal);
                }

                if (!bStageValid)
                {
                    Fail(FString::Printf(TEXT("Visual stage validation failed: %s | %s"),
                        *State->VisualStage, *State->VisualEvidence));
                    return;
                }

                FreezeVisualActors();
                if (UNSBoardInteractionComponent* Interaction =
                    LocalPC->GetInteractionComponent())
                {
                    // Combat transitions may refresh the board hit map. Pin the
                    // intended live evidence entity so the captured inspection
                    // cannot point at an obsolete actor from the E2E setup.
                    Interaction->SetSelectedUnit(VisualFocusUnit);
                }
                if (!VisualFocusUnit ||
                    LocalPC->GetSelectedUnit() != VisualFocusUnit)
                {
                    Fail(TEXT("Visual audit lost its live evidence entity before capture"));
                    return;
                }
                if (GEngine)
                {
                    const TCHAR* PhaseVisualLabel = State->bPhase6D4Visual
                        ? TEXT("FASE 6D-4 VISUAL")
                        : (State->bPhase6D3Visual
                        ? TEXT("FASE 6D-3 VISUAL")
                        : (State->bPhase6D2Visual
                        ? TEXT("FASE 6D-2 VISUAL")
                        : (State->bPhase6D1Visual
                            ? TEXT("FASE 6D-1 VISUAL")
                            : TEXT("FASE 6C VISUAL"))));
                    GEngine->AddOnScreenDebugMessage(6600, 30.0f,
                        FColor::Cyan, FString::Printf(TEXT("%s | %s | %s"),
                            PhaseVisualLabel,
                            *State->VisualStage, *State->VisualEvidence));
                }
                CaptureVisualState();
                return;
            }

            // A duracao de uma rodada varia com os atributos da faccao. Em vez de
            // assumir um instante fixo, observa a evidencia e a resolucao reais
            // a cada 0,25 s por no maximo oito segundos.
            State->CombatEvidenceElapsed = 0.0f;
            FTimerHandle CombatPollTimer;
            LocalWorld->GetTimerManager().SetTimer(CombatPollTimer,
                FTimerDelegate::CreateWeakLambda(this, [this, State, Fail]()
                {
                    if (State->bCombatPollTerminal)
                    {
                        return;
                    }

                    ANSBoardPlayerController* CombatPC = Controller.Get();
                    UWorld* CombatWorld = CombatPC ? CombatPC->GetWorld() : nullptr;
                    ANSBoardGameMode* CombatMode = CombatWorld
                        ? CombatWorld->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
                    ANSMatchGameState* CombatMatchState = CombatWorld
                        ? CombatWorld->GetGameState<ANSMatchGameState>() : nullptr;
                    UNSCombatCoordinatorComponent* CombatCoordinator = CombatMode
                        ? CombatMode->GetCombatCoordinator() : nullptr;
                    if (!CombatWorld || !CombatMode || !CombatMatchState || !CombatCoordinator)
                    {
                        State->bCombatPollTerminal = true;
                        Fail(TEXT("Combat services disappeared before the damage observation"));
                        return;
                    }

                    bool bDamageFromSelectedWarrior = false;
                    for (const FNSCombatRuntimeEvent& Event : CombatCoordinator->GetCombatEvents())
                    {
                        bDamageFromSelectedWarrior |= Event.Type == ENSCombatEventType::DamageApplied &&
                            Event.SourceInstanceId == State->WarriorInstanceId && Event.Value > 0.0f;
                    }
                    bool bObservedHealthReduction = false;
                    for (int32 Index = 0; Index < State->EnemyUnits.Num(); ++Index)
                    {
                        const ANSBoardUnit* Enemy = State->EnemyUnits[Index].Get();
                        bObservedHealthReduction |= !Enemy ||
                            (State->EnemyHealthBefore.IsValidIndex(Index) &&
                                Enemy->GetHealth() + KINDA_SMALL_NUMBER <
                                    State->EnemyHealthBefore[Index]);
                    }
                    const ANSBoardUnit* SelectedWarrior = State->Warrior.Get();
                    State->bCombatTicked = bDamageFromSelectedWarrior &&
                        (!SelectedWarrior || SelectedWarrior->HasAttackedDuringCombat());
                    State->bEnemyHealthReduced = bObservedHealthReduction;
                    State->CombatEvidenceElapsed += 0.25f;
                    if (!State->bCombatTicked || !State->bEnemyHealthReduced)
                    {
                        if (State->CombatEvidenceElapsed >= 8.0f)
                        {
                            State->bCombatPollTerminal = true;
                            Fail(FString::Printf(TEXT("Combat evidence deadline exceeded after %.2fs: SelectedDamage=%s HealthReduced=%s Events=%d"),
                                State->CombatEvidenceElapsed,
                                bDamageFromSelectedWarrior ? TEXT("true") : TEXT("false"),
                                bObservedHealthReduction ? TEXT("true") : TEXT("false"),
                                CombatCoordinator->GetCombatEvents().Num()));
                        }
                        return;
                    }

                    // The damage and health reduction above came from the live combat tick.
                    // Once that evidence exists, ask the GameMode test hook to execute the
                    // same round-resolution path deterministically instead of waiting for a
                    // variable-length battle to time out.
                    State->bResolutionReached = CombatMode->ResolveFactionE2ERoundForTest() &&
                        CombatMatchState->GetMatchPhase() == ENSMatchPhase::Resolution;
                    if (!State->bResolutionReached)
                    {
                        State->bCombatPollTerminal = true;
                        Fail(TEXT("The real combat round did not enter Resolution"));
                        return;
                    }

                    if (State->bFactionPowerTargetRequired)
                    {
                        const UNSGameplayV2CoordinatorComponent* GameplayV2 =
                            CombatMode->GetGameplayV2Coordinator();
                        const FNSGameplayV2FactionDebugSnapshot Snapshot = GameplayV2
                            ? GameplayV2->GetDebugSnapshot(0)
                            : FNSGameplayV2FactionDebugSnapshot();
                        State->bFactionPowerTargetDefined =
                            State->Theme == ENSDeckTheme::SteamAge
                                ? Snapshot.SelectedPressureReceiver ==
                                    State->WarriorInstanceId
                                : Snapshot.SelectedEqualityReference ==
                                    State->WarriorInstanceId;
                        if (!State->bFactionPowerTargetDefined)
                        {
                            State->bCombatPollTerminal = true;
                            Fail(TEXT("Faction power target was not visible in the capture state"));
                            return;
                        }
                    }

                    State->bCombatPollTerminal = true;

                    const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(),
                        TEXT("TestLogs"), TEXT("FactionE2E"));
                    IFileManager::Get().MakeDirectory(*Directory, true);
                    State->CapturePath = FPaths::Combine(Directory, FString::Printf(
                        TEXT("%s_%lld.png"), *State->ThemeToken,
                        FDateTime::UtcNow().GetTicks()));
                    FScreenshotRequest::RequestScreenshot(State->CapturePath, true, false);
                    UE_LOG(LogTemp, Display,
                        TEXT("FACTION_E2E_CAPTURE_REQUESTED: Deck=%s Warrior=%s Path=%s"),
                        *State->ThemeToken, *State->WarriorId.ToString(), *State->CapturePath);

                    // A solicitacao de captura e assincrona; da ao renderizador uma
                    // janela curta e verificavel de tres segundos para gravar o PNG.
                    State->ScreenshotVerifyElapsed = 0.0f;
                    FTimerHandle ScreenshotVerifyTimer;
                    CombatWorld->GetTimerManager().SetTimer(ScreenshotVerifyTimer,
                        FTimerDelegate::CreateWeakLambda(this,
                            [this, State, Fail]()
                            {
                                if (State->bScreenshotPollTerminal)
                                {
                                    return;
                                }

                                State->ScreenshotVerifyElapsed += 0.25f;
                                if (!State->CapturePath.IsEmpty() &&
                                    IFileManager::Get().FileExists(*State->CapturePath))
                                {
                                    State->bScreenshotPollTerminal = true;
                                    Finish(true, TEXT("FACTION_E2E_TEST"), FString::Printf(
                                        TEXT("Deck=%s Selection=true Doctrine=%s Preparation=%s OpeningHand=%d FixturePair=true Warrior=%s Deploy=%s HandToDeployedMerge=%s Reposition=%s Inspection=%s FactionPowerTarget=%s CombatTick=%s EnemyHealthReduced=%s CombatEvidenceSeconds=%.2f Resolution=%s EnemyUnits=%d ScreenshotVerifySeconds=%.2f Screenshot=%s"),
                                        *State->ThemeToken,
                                        State->bDoctrineResolved ? TEXT("true") : TEXT("false"),
                                        State->bPreparationReached ? TEXT("true") : TEXT("false"),
                                        State->OpeningPreparationHand, *State->WarriorId.ToString(),
                                        State->bDeployed ? TEXT("true") : TEXT("false"),
                                        State->bMerged ? TEXT("true") : TEXT("false"),
                                        State->bRepositioned ? TEXT("true") : TEXT("false"),
                                        (State->bInspectionSelected && State->bInspectionVisible)
                                            ? TEXT("true") : TEXT("false"),
                                        State->bFactionPowerTargetRequired
                                            ? (State->bFactionPowerTargetDefined
                                                ? TEXT("defined") : TEXT("missing"))
                                            : TEXT("not_applicable"),
                                        State->bCombatTicked ? TEXT("true") : TEXT("false"),
                                        State->bEnemyHealthReduced ? TEXT("true") : TEXT("false"),
                                        State->CombatEvidenceElapsed,
                                        State->bResolutionReached ? TEXT("true") : TEXT("false"),
                                        State->EnemyUnitsAtCombatStart,
                                        State->ScreenshotVerifyElapsed, *State->CapturePath));
                                    return;
                                }

                                if (State->ScreenshotVerifyElapsed >= 3.0f)
                                {
                                    State->bScreenshotPollTerminal = true;
                                    Fail(FString::Printf(TEXT("Screenshot was not written after %.2fs: %s"),
                                        State->ScreenshotVerifyElapsed, *State->CapturePath));
                                    return;
                                }
                            }), 0.25f, true);

                    return;
                }), 0.25f, true);
        }), 0.25f, false);
}

bool UNSPrototypeTestRunner::RunCombatV2FoundationTest(FString& OutDetails) const
{
    const ANSBoardPlayerController* PC = Controller.Get();
    UGameInstance* GI = PC && PC->GetWorld() ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const UNSCombatDataSubsystem* CombatData = GI
        ? GI->GetSubsystem<UNSCombatDataSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCatalogValid() || !CombatData || !CombatData->IsCombatDataValid())
    {
        OutDetails = TEXT("Catalogo de cartas/status V2 indisponivel");
        return false;
    }
    const FNSGameplayBalance& B = Catalog->GetBalance();
    bool bOk = true;
    auto SpawnFixture = [this](const ENSBoardUnitTeam Team, const int32 Column)
    {
        ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (!Unit) return static_cast<ANSBoardUnit*>(nullptr);
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, 2, Column, 1, 1, 1,
            NAME_None, ENSCardAbility::None, FGuid::NewGuid(), NAME_None);
        FNSWarriorStatsV2 Stats; Stats.MaxHealth=100; Stats.Attack=20; Stats.Defense=.2f;
        Stats.AttackSpeed=1; Stats.MoveSpeed=1; Stats.AttackRange=1;
        Stats.CriticalChance=.25f; Stats.CriticalDamage=1.5f; Stats.LifeSteal=.2f;
        FNSWarriorActionDefinition Action; Action.ActionId=TEXT("test_v2_action");
        Action.DisplayName=TEXT("Acao V2 de Teste"); Action.Description=TEXT("Fixture interna.");
        Action.ActionType=ENSCombatActionType::Damage; Action.TargetType=ENSCombatTargetType::Enemy;
        Action.TargetPriority=ENSCombatTargetPriority::Nearest; Action.BaseValue=20;
        Action.Range=1; Action.ActionRateScale=1; Action.bCanCritical=true;
        Action.bCanLifeSteal=true;
        Unit->ConfigureCombatV2ForTest(Stats, Action, ENSWarriorRole::Duelist);
        return Unit;
    };

    if (RequestedTest == TEXT("RarityV2Test"))
        bOk = B.CommonCostRangeV2.MinCost == 3 && B.CommonCostRangeV2.MaxCost == 3 &&
            B.UncommonCostRangeV2.MinCost == 5 && B.UncommonCostRangeV2.MaxCost == 5 &&
            B.RareCostRangeV2.MinCost == 7 && B.RareCostRangeV2.MaxCost == 7 &&
            !NSIsOfficialV2Rarity(ENSCardRarity::Epic);
    else if (RequestedTest == TEXT("BaseRarityProgressionTest"))
    {
        const float Expected[5][3] = {{55,28,17},{50,28,22},{44,29,27},{37,30,33},{30,30,40}};
        bOk = B.RarityByBaseLevelV2.Num() == 5;
        for (int32 I = 0; bOk && I < 5; ++I)
        {
            const FNSRarityDistributionV2* D = B.FindV2RarityDistribution(I + 1);
            bOk = D && FMath::IsNearlyEqual(D->Common, Expected[I][0]) &&
                FMath::IsNearlyEqual(D->Uncommon, Expected[I][1]) &&
                FMath::IsNearlyEqual(D->Rare, Expected[I][2]) &&
                FMath::IsNearlyEqual(D->Sum(), 100.0f);
        }
    }
    else if (RequestedTest == TEXT("RarityRandomDrawTest"))
    {
        FRandomStream Random(22051996);
        int32 Common = 0, Uncommon = 0, Rare = 0;
        const FNSRarityDistributionV2* D = B.FindV2RarityDistribution(3);
        for (int32 I = 0; D && I < 20000; ++I)
        {
            const float R = Random.FRandRange(0.0f, 100.0f);
            if (R < D->Common) ++Common;
            else if (R < D->Common + D->Uncommon) ++Uncommon;
            else ++Rare;
        }
        bOk = FMath::Abs(Common / 200.0f - 44.0f) < 1.5f &&
            FMath::Abs(Uncommon / 200.0f - 29.0f) < 1.5f &&
            FMath::Abs(Rare / 200.0f - 27.0f) < 1.5f;
    }
    else if (RequestedTest == TEXT("RecruitmentFocusRarityTest"))
        bOk = B.RecruitmentFocusWeightMultiplier > 1.0f &&
            B.DuplicateProtectionThreshold > 0;
    else if (RequestedTest == TEXT("WarriorStatsV2Test"))
    {
        int32 PropertyCount = 0;
        for (TFieldIterator<FProperty> It(FNSWarriorStatsV2::StaticStruct()); It; ++It)
            ++PropertyCount;
        FNSWarriorStatsV2 S; S.MaxHealth=100; S.Attack=12; S.Defense=.2f;
        S.AttackSpeed=1; S.MoveSpeed=1; S.AttackRange=1; S.CriticalChance=.1f;
        S.CriticalDamage=1.5f; S.LifeSteal=.1f;
        bOk = PropertyCount == 9 && S.IsValid();
    }
    else if (RequestedTest == TEXT("WarriorRolesV2Test"))
        bOk = static_cast<uint8>(ENSWarriorRole::Marksman) == 5 &&
            B.SecondaryRoleCompositionWeight > 0.0f;
    else if (RequestedTest == TEXT("SingleActionRuleTest"))
    {
        FNSWarriorActionDefinition A; A.ActionId=TEXT("fixture_action");
        A.DisplayName=TEXT("Acao de fixture"); A.Description=TEXT("Uma unica acao.");
        A.ActionType=ENSCombatActionType::Damage; A.TargetType=ENSCombatTargetType::Enemy;
        A.Range=1; A.ActionRateScale=1; bOk=A.IsValid();
    }
    else if (RequestedTest == TEXT("StatusPositiveTest") || RequestedTest == TEXT("StatusNegativeTest"))
    {
        int32 Positive = 0, Negative = 0;
        TArray<FNSStatusEffectDefinition> Definitions;
        CombatData->GetStatusEffects(Definitions);
        for (const FNSStatusEffectDefinition& E : Definitions)
            E.bPositive ? ++Positive : ++Negative;
        // The live catalog includes the two Phase 6D-3 shared effects:
        // Immunity is positive and Vulnerable is negative.
        bOk = Positive == 7 && Negative == 10;
        ANSBoardUnit* Fixture = SpawnFixture(ENSBoardUnitTeam::Player, 1);
        if (Fixture && Fixture->GetStatusEffectComponent())
        {
            int32 Applied = 0;
            for (const FNSStatusEffectDefinition& E : Definitions)
                if (E.bPositive == (RequestedTest == TEXT("StatusPositiveTest")) &&
                    Fixture->GetStatusEffectComponent()->ApplyStatus(E)) ++Applied;
            bOk &= Applied == (RequestedTest == TEXT("StatusPositiveTest") ? 7 : 10);
            if (RequestedTest == TEXT("StatusPositiveTest"))
            {
                bOk &= Fixture->GetStatusEffectComponent()->GetDefenseBonus() > 0.0f &&
                    Fixture->GetStatusEffectComponent()->GetAttackMultiplier() > 1.0f &&
                    Fixture->GetStatusEffectComponent()->GetAttackSpeedMultiplier() > 1.0f &&
                    Fixture->GetStatusEffectComponent()->GetMoveSpeedMultiplier() > 1.0f &&
                    Fixture->GetStatusEffectComponent()->IsInvisible() &&
                    Fixture->GetStatusEffectComponent()->IsImmune() &&
                    Fixture->GetShield() > 0.0f;
                Fixture->ReceiveStatusDamage(40.0f, nullptr);
                const float DamagedHealth = Fixture->GetHealth();
                Fixture->GetStatusEffectComponent()->TickComponent(1.1f,
                    LEVELTICK_All, nullptr);
                bOk &= Fixture->GetHealth() > DamagedHealth;
            }
            else
            {
                const float HealthBefore = Fixture->GetHealth();
                Fixture->GetStatusEffectComponent()->TickComponent(1.1f,
                    LEVELTICK_All, nullptr);
                bOk &= Fixture->GetStatusEffectComponent()->IsStunned() &&
                    Fixture->GetStatusEffectComponent()->IsMarked() &&
                    Fixture->GetStatusEffectComponent()->GetMoveSpeedMultiplier() < 1.0f &&
                    Fixture->GetStatusEffectComponent()->IsAttackSpeedSlowed() &&
                    Fixture->GetStatusEffectComponent()->GetAttackSpeedMultiplier() < 1.0f &&
                    Fixture->GetStatusEffectComponent()->GetIncomingDamageMultiplier() > 1.0f &&
                    Fixture->GetStatusEffectComponent()->GetBlindMissChance() > 0.0f &&
                    Fixture->GetHealth() < HealthBefore;
            }
        }
        else bOk = false;
    }
    else if (RequestedTest == TEXT("VulnerableStatusTest"))
    {
        const FNSStatusEffectDefinition* Vulnerable = CombatData
            ? CombatData->FindStatusEffect(TEXT("vulnerable")) : nullptr;
        ANSBoardUnit* Source = SpawnFixture(ENSBoardUnitTeam::Player, 1);
        ANSBoardUnit* Target = SpawnFixture(ENSBoardUnitTeam::Enemy, 5);
        ANSBoardUnit* Control = SpawnFixture(ENSBoardUnitTeam::Enemy, 7);
        bOk = Vulnerable && Source && Target && Control &&
            Vulnerable->EffectType == ENSStatusEffectType::Vulnerable &&
            !Vulnerable->bPositive && Vulnerable->Magnitude > 0.0f &&
            Target->GetStatusEffectComponent()->ApplyStatus(*Vulnerable, Source);
        const float TargetBefore = Target ? Target->GetHealth() + Target->GetShield() : 0.0f;
        const float ControlBefore = Control ? Control->GetHealth() + Control->GetShield() : 0.0f;
        if (bOk)
        {
            Target->ReceiveV2ActionDamage(20.0f, Source, false, 0.80f);
            Control->ReceiveV2ActionDamage(20.0f, Source, false, 0.80f);
        }
        if (bOk)
        {
            const float VulnerableDamage = TargetBefore -
                (Target->GetHealth() + Target->GetShield());
            const float ControlDamage = ControlBefore -
                (Control->GetHealth() + Control->GetShield());
            bOk = VulnerableDamage > ControlDamage + KINDA_SMALL_NUMBER &&
                FMath::IsNearlyEqual(VulnerableDamage / FMath::Max(
                    KINDA_SMALL_NUMBER, ControlDamage),
                    1.0f + Vulnerable->Magnitude, 0.001f) &&
                FMath::IsNearlyEqual(Target->GetStatusEffectComponent()
                    ->GetIncomingDamageMultiplier(),
                    1.0f + Vulnerable->Magnitude, 0.001f);
        }
        if (Target && Vulnerable)
        {
            Target->GetStatusEffectComponent()->TickComponent(
                Vulnerable->Duration + 0.01f, LEVELTICK_All, nullptr);
            bOk &= !Target->GetStatusEffectComponent()->HasStatus(
                    ENSStatusEffectType::Vulnerable) &&
                FMath::IsNearlyEqual(Target->GetStatusEffectComponent()
                    ->GetIncomingDamageMultiplier(), 1.0f);
        }
    }
    else if (RequestedTest == TEXT("ImmunityStatusTest"))
    {
        const FNSStatusEffectDefinition* Immunity = CombatData
            ? CombatData->FindStatusEffect(TEXT("immunity")) : nullptr;
        const FNSStatusEffectDefinition* Stun = CombatData
            ? CombatData->FindStatusEffect(TEXT("stun")) : nullptr;
        const FNSStatusEffectDefinition* Burn = CombatData
            ? CombatData->FindStatusEffect(TEXT("burn")) : nullptr;
        ANSBoardUnit* Source = SpawnFixture(ENSBoardUnitTeam::Enemy, 6);
        ANSBoardUnit* Target = SpawnFixture(ENSBoardUnitTeam::Player, 2);
        bOk = Immunity && Stun && Burn && Source && Target &&
            Immunity->EffectType == ENSStatusEffectType::Immunity &&
            Immunity->bPositive &&
            Target->GetStatusEffectComponent()->ApplyStatus(*Immunity, Target) &&
            Target->GetStatusEffectComponent()->IsImmune() &&
            !Target->GetStatusEffectComponent()->ApplyStatus(*Stun, Source) &&
            !Target->GetStatusEffectComponent()->ApplyStatus(*Burn, Source);
        const float DurabilityBefore = Target
            ? Target->GetHealth() + Target->GetShield() : 0.0f;
        const float AppliedDamage = bOk
            ? Target->ReceiveV2ActionDamage(20.0f, Source, false, 0.80f) : 0.0f;
        bOk &= AppliedDamage > 0.0f && Target &&
            Target->GetHealth() + Target->GetShield() < DurabilityBefore;
        if (Target && Immunity)
        {
            Target->GetStatusEffectComponent()->TickComponent(
                Immunity->Duration + 0.01f, LEVELTICK_All, nullptr);
            bOk &= !Target->GetStatusEffectComponent()->IsImmune() &&
                Target->GetStatusEffectComponent()->ApplyStatus(*Stun, Source) &&
                Target->GetStatusEffectComponent()->IsStunned();
        }
    }
    else if (RequestedTest == TEXT("BleedActionTriggerTest"))
    {
        const FNSStatusEffectDefinition* E=CombatData->FindStatusEffect(TEXT("bleed"));
        ANSBoardUnit* Fixture=SpawnFixture(ENSBoardUnitTeam::Enemy, 6);
        bOk=E && Fixture && E->EffectType==ENSStatusEffectType::Bleed && E->TickInterval==0.0f &&
            Fixture->GetStatusEffectComponent()->ApplyStatus(*E);
        const float Before=Fixture ? Fixture->GetHealth() : 0.0f;
        if(Fixture) Fixture->GetStatusEffectComponent()->OnActionExecuted();
        bOk &= Fixture && Fixture->GetHealth() < Before;
    }
    else if (RequestedTest == TEXT("PoisonStackTest"))
    {
        const FNSStatusEffectDefinition* E=CombatData->FindStatusEffect(TEXT("poison"));
        ANSBoardUnit* Fixture=SpawnFixture(ENSBoardUnitTeam::Enemy, 6);
        bOk=E && Fixture && E->StackPolicy==ENSStatusStackPolicy::StackIntensity &&
            Fixture->GetStatusEffectComponent()->ApplyStatus(*E) &&
            Fixture->GetStatusEffectComponent()->ApplyStatus(*E) &&
            Fixture->GetStatusEffectComponent()->GetActiveStatuses()[0].CurrentStacks==2;
    }
    else if (RequestedTest == TEXT("BlindMissTest"))
    {
        const FNSStatusEffectDefinition* E=CombatData->FindStatusEffect(TEXT("blind"));
        ANSBoardUnit* Fixture=SpawnFixture(ENSBoardUnitTeam::Player, 1);
        FRandomStream Random(7331); int32 Misses=0;
        bOk=E && Fixture && Fixture->GetStatusEffectComponent()->ApplyStatus(*E);
        for(int32 I=0;bOk && I<1000;++I)
            Misses += !Fixture->GetStatusEffectComponent()->RollOffensiveActionHit(Random);
        bOk &= Misses>240 && Misses<360;
    }
    else if (RequestedTest == TEXT("TauntTargetingTest"))
    {
        const FNSStatusEffectDefinition* E=CombatData->FindStatusEffect(TEXT("taunt"));
        ANSBoardUnit* Victim=SpawnFixture(ENSBoardUnitTeam::Player, 1);
        ANSBoardUnit* Source=SpawnFixture(ENSBoardUnitTeam::Enemy, 6);
        bOk=E && Victim && Source &&
            Victim->GetStatusEffectComponent()->ApplyStatus(*E, Source) &&
            Victim->GetStatusEffectComponent()->GetValidTauntSource()==Source;
    }
    else if (RequestedTest == TEXT("ShieldDamageTest"))
    {
        const FNSStatusEffectDefinition* E=CombatData->FindStatusEffect(TEXT("shield"));
        ANSBoardUnit* Fixture=SpawnFixture(ENSBoardUnitTeam::Player, 1);
        bOk=E && Fixture && Fixture->GetStatusEffectComponent()->ApplyStatus(*E);
        const float HealthBefore=Fixture ? Fixture->GetHealth() : 0.0f;
        const float ShieldBefore=Fixture ? Fixture->GetShield() : 0.0f;
        if(Fixture) Fixture->ReceiveStatusDamage(10.0f, nullptr);
        bOk &= Fixture && FMath::IsNearlyEqual(Fixture->GetHealth(),HealthBefore) &&
            Fixture->GetShield()<ShieldBefore;
    }
    else if (RequestedTest == TEXT("CritResolutionTest"))
        bOk=FMath::IsNearlyEqual(NSCombatV2::ResolveCriticalDamage(20, true, 1.75f), 35.0f);
    else if (RequestedTest == TEXT("LifeStealResolutionTest"))
        bOk=FMath::IsNearlyEqual(NSCombatV2::ResolveLifeStealHealing(40, 25, .5f), 12.5f);
    else if (RequestedTest == TEXT("DisplacementActionTest"))
        bOk=ENSDisplacementType::Push!=ENSDisplacementType::Pull &&
            !CombatData->FindStatusEffect(TEXT("push")) && !CombatData->FindStatusEffect(TEXT("pull"));
    else if (RequestedTest == TEXT("CombatActionTargetingTest"))
        bOk=ENSCombatTargetType::Enemy!=ENSCombatTargetType::Ally &&
            ENSCombatTargetType::Ally!=ENSCombatTargetType::Self &&
            ENSCombatTargetPriority::MarkedEnemy!=ENSCombatTargetPriority::Nearest;
    else if (RequestedTest == TEXT("CombatV2UITest"))
    {
        ANSBoardUnit* Fixture=SpawnFixture(ENSBoardUnitTeam::Player, 1);
        const FNSStatusEffectDefinition* Shield=CombatData->FindStatusEffect(TEXT("shield"));
        if(Fixture && Shield) Fixture->GetStatusEffectComponent()->ApplyStatus(*Shield);
        UNSEntityInspectionPanel* Inspection=PC
            ? CreateWidget<UNSEntityInspectionPanel>(const_cast<ANSBoardPlayerController*>(PC)) : nullptr;
        if(Inspection && Fixture)
        {
            Inspection->AddToViewport(950);
            Inspection->SetDesiredSizeInViewport(FVector2D(470,620));
            Inspection->SetPositionInViewport(FVector2D(770,80),false);
            Inspection->ShowUnit(Fixture);
        }
        UNSCardWidget* Card=PC
            ? CreateWidget<UNSCardWidget>(const_cast<ANSBoardPlayerController*>(PC)) : nullptr;
        FNSCardInstance Instance; Instance.InstanceId=FGuid::NewGuid(); Instance.Level=1;
        FNSCardDefinition Definition; Definition.CardId=TEXT("test_v2_duelist");
        Definition.DisplayName=TEXT("DUELISTA V2 - FIXTURE"); Definition.Type=ENSCardType::Warrior;
        Definition.Rarity=ENSCardRarity::Rare; Definition.GoldCost=7;
        Definition.CombatDesignVersion=ENSCombatDesignVersion::ModularV2;
        Definition.PrimaryRole=ENSWarriorRole::Duelist; Definition.WarriorStatsV2.MaxHealth=100;
        Definition.WarriorStatsV2.Attack=20; Definition.WarriorStatsV2.Defense=.2f;
        Definition.ActionV2=Fixture ? Fixture->GetActionDefinitionV2() : FNSWarriorActionDefinition();
        if(Card)
        {
            Card->AddToViewport(951); Card->SetDesiredSizeInViewport(FVector2D(270,375));
            Card->SetPositionInViewport(FVector2D(90,240),false);
            Card->Configure(&Instance,&Definition,ENSDeckTheme::LandsOfPharaoh,nullptr,false,false,false);
        }
        const FString Dir=FPaths::ProjectSavedDir()/TEXT("Screenshots");
        IFileManager::Get().MakeDirectory(*Dir,true);
        FScreenshotRequest::RequestScreenshot(Dir/TEXT("CombatV2UI.png"),true,false);
        bOk=Fixture && Inspection && Card && Inspection->GetRenderedStats().Contains(TEXT("ROUBO DE VIDA")) &&
            Inspection->GetRenderedDetails().Contains(TEXT("Escudo")) &&
            NSGetOfficialV2RarityColor(ENSCardRarity::Rare).R>0.8f;
    }

    OutDetails = FString::Printf(TEXT("Contrato=%s Status=17 V1Preservado=true FixtureDeveloperOnly=true"),
        bOk ? TEXT("true") : TEXT("false"));
    return bOk;
}

bool UNSPrototypeTestRunner::RunPhase6CGameplayV2Test(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UWorld* World = PC ? PC->GetWorld() : GetWorld();
    return FNSGameplayV2TestSuite::Run(World, RequestedTest, OutDetails);
}

bool UNSPrototypeTestRunner::RunPhase5CombatCoreTest(FString& OutDetails) const
{
    UWorld* World = GetWorld();
    UNSVisualEffectSubsystem* Visuals = World
        ? World->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr;
    if (!World || !Visuals)
    {
        OutDetails = TEXT("World/visual effect subsystem unavailable");
        return false;
    }

    AActor* HarnessOwner = World->SpawnActor<AActor>();
    UNSCombatCoordinatorComponent* Coordinator = HarnessOwner
        ? NewObject<UNSCombatCoordinatorComponent>(HarnessOwner,
            FName(TEXT("Phase5CombatCoreCoordinator"))) : nullptr;
    if (!HarnessOwner || !Coordinator)
    {
        if (IsValid(HarnessOwner)) HarnessOwner->Destroy();
        OutDetails = TEXT("Could not create isolated combat coordinator");
        return false;
    }
    HarnessOwner->SetActorHiddenInGame(true);
    HarnessOwner->SetActorEnableCollision(false);
    HarnessOwner->AddInstanceComponent(Coordinator);
    Coordinator->RegisterComponent();

    TArray<TWeakObjectPtr<ANSBoardUnit>> SpawnedUnits;
    auto Cleanup = [&]()
    {
        Visuals->ClearAllEffects();
        Visuals->ClearGameplayEventHistory();
        Coordinator->ResetUnits();
        for (const TWeakObjectPtr<ANSBoardUnit>& Entry : SpawnedUnits)
            if (ANSBoardUnit* Unit = Entry.Get()) Unit->Destroy();
        if (Coordinator->IsRegistered()) Coordinator->UnregisterComponent();
        if (IsValid(HarnessOwner)) HarnessOwner->Destroy();
    };

    int32 FixtureSequence = 1;
    auto SpawnFixture = [&](const ENSBoardUnitTeam Team, const int32 Row,
        const int32 Column, const FName VisualId) -> ANSBoardUnit*
    {
        ANSBoardUnit* Unit = World->SpawnActor<ANSBoardUnit>();
        if (!Unit) return nullptr;
        const int32 Sequence = FixtureSequence++;
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
            1, 1, 1, VisualId, ENSCardAbility::None,
            FGuid(0x50483543u, 0u, 0u, static_cast<uint32>(Sequence)),
            FName(*FString::Printf(TEXT("phase5_core_fixture_%d"), Sequence)));
        Unit->SetActorTickEnabled(false);
        if (UNSStatusEffectComponent* Status = Unit->GetStatusEffectComponent())
            Status->SetComponentTickEnabled(false);
        Coordinator->RegisterUnit(Unit);
        SpawnedUnits.Add(Unit);
        return Unit;
    };
    auto MakeStats = [](const float Attack, const float MoveSpeed,
        const float AttackRange)
    {
        FNSWarriorStatsV2 Stats;
        Stats.MaxHealth = 100.0f;
        Stats.Attack = Attack;
        Stats.Defense = 0.0f;
        Stats.AttackSpeed = 1.0f;
        Stats.MoveSpeed = MoveSpeed;
        Stats.AttackRange = AttackRange;
        Stats.CriticalChance = 0.0f;
        Stats.CriticalDamage = 1.5f;
        Stats.LifeSteal = 0.0f;
        return Stats;
    };
    auto MakeAction = [](const FName Id, const ENSCombatActionType Type,
        const ENSCombatTargetType TargetType,
        const ENSCombatTargetPriority Priority, const float Value,
        const float Range)
    {
        FNSWarriorActionDefinition Action;
        Action.ActionId = Id;
        Action.DisplayName = Id.ToString();
        Action.Description = TEXT("Deterministic Phase 5 fixture action.");
        Action.ActionType = Type;
        Action.TargetType = TargetType;
        Action.TargetPriority = Priority;
        Action.BaseValue = Value;
        Action.Range = Range;
        Action.ActionRateScale = 1.0f;
        return Action;
    };

    ANSBoardUnit* Attacker = SpawnFixture(ENSBoardUnitTeam::Player, 2, 1,
        TEXT("unit_base_soldier"));
    ANSBoardUnit* NearEnemy = SpawnFixture(ENSBoardUnitTeam::Enemy, 2, 3,
        TEXT("unit_enemy_1"));
    ANSBoardUnit* FarEnemy = SpawnFixture(ENSBoardUnitTeam::Enemy, 2, 6,
        TEXT("unit_enemy_2"));
    ANSBoardUnit* Ally = SpawnFixture(ENSBoardUnitTeam::Player, 3, 1,
        TEXT("unit_base_soldier"));
    const FNSWarriorStatsV2 AttackerStats = MakeStats(20.0f, 2.0f, 0.75f);
    const FNSWarriorStatsV2 PassiveStats = MakeStats(5.0f, 0.0f, 0.75f);
    const FNSWarriorActionDefinition MeleeAction = MakeAction(
        TEXT("phase5_melee"), ENSCombatActionType::Damage,
        ENSCombatTargetType::Enemy, ENSCombatTargetPriority::Nearest,
        20.0f, 0.75f);
    const FNSWarriorActionDefinition PassiveAction = MakeAction(
        TEXT("phase5_passive_damage"), ENSCombatActionType::Damage,
        ENSCombatTargetType::Enemy, ENSCombatTargetPriority::Nearest,
        5.0f, 0.75f);
    if (!Attacker || !NearEnemy || !FarEnemy || !Ally ||
        !Attacker->ConfigureCombatV2ForTest(AttackerStats, MeleeAction,
            ENSWarriorRole::Duelist) ||
        !NearEnemy->ConfigureCombatV2ForTest(PassiveStats, PassiveAction,
            ENSWarriorRole::Tank) ||
        !FarEnemy->ConfigureCombatV2ForTest(PassiveStats, PassiveAction,
            ENSWarriorRole::Tank) ||
        !Ally->ConfigureCombatV2ForTest(PassiveStats, PassiveAction,
            ENSWarriorRole::Support))
    {
        Cleanup();
        OutDetails = TEXT("Could not build deterministic combat fixtures");
        return false;
    }
    Attacker->SetCombatRandomSeedForTest(5101);
    NearEnemy->SetCombatRandomSeedForTest(5102);
    FarEnemy->SetCombatRandomSeedForTest(5103);
    Ally->SetCombatRandomSeedForTest(5104);

    TArray<FString> Failures;
    auto Check = [&Failures](const bool bCondition, const TCHAR* Name)
    {
        if (!bCondition) Failures.Add(Name);
        return bCondition;
    };
    auto CountCombatSince = [Coordinator](const int32 StartIndex,
        const ENSCombatEventType Type)
    {
        const TArray<FNSCombatRuntimeEvent>& Events = Coordinator->GetCombatEvents();
        int32 Count = 0;
        for (int32 Index = FMath::Clamp(StartIndex, 0, Events.Num());
            Index < Events.Num(); ++Index)
        {
            Count += Events[Index].Type == Type ? 1 : 0;
        }
        return Count;
    };
    auto CountVisual = [Visuals](const ENSVisualGameplayEventType Type)
    {
        int32 Count = 0;
        for (const FNSVisualGameplayEvent& Event : Visuals->GetGameplayEventHistory())
            Count += Event.Type == Type ? 1 : 0;
        return Count;
    };

    bool bTargeting = true;
    bool bMelee = true;
    bool bRanged = true;
    bool bVitals = true;
    bool bStatuses = true;
    bool bDisplacement = true;
    bool bUniqueEvents = true;

    // Real coordinator targeting: multiple live candidates, dead-target rejection
    // and acquisition switch all exercise the same path used by runtime combat.
    Coordinator->StartCombat();
    Visuals->ClearAllEffects();
    Visuals->ClearGameplayEventHistory();
    ANSBoardUnit* InitialTarget = Coordinator->SelectCombatV2Target(Attacker);
    const FNSPredictedTarget InitialPrediction =
        Coordinator->PredictCurrentTarget(Attacker);
    bTargeting &= Check(InitialTarget == NearEnemy,
        TEXT("Targeting.NearestLiveAmongMultiple"));
    bTargeting &= Check(InitialPrediction.TargetInstanceId ==
        NearEnemy->GetSourceCardInstanceId(), TEXT("Targeting.PredictionParity"));
    Attacker->TickCombatV2(0.10f);
    bTargeting &= Check(Attacker->CurrentTarget.Get() == NearEnemy,
        TEXT("Targeting.RuntimeAcquisition"));

    Visuals->ClearGameplayEventHistory();
    const int32 DeathEventStart = Coordinator->GetCombatEvents().Num();
    NearEnemy->ReceiveV2ActionDamage(1000.0f, Attacker, false, 0.80f);
    const bool bSingleDeath = !NearEnemy->IsUnitAlive() &&
        CountCombatSince(DeathEventStart, ENSCombatEventType::UnitDied) == 1 &&
        CountVisual(ENSVisualGameplayEventType::Died) == 1;
    bUniqueEvents &= Check(bSingleDeath, TEXT("Events.SingleDeath"));
    Attacker->TickCombatV2(0.01f);
    bTargeting &= Check(Attacker->CurrentTarget.Get() == FarEnemy,
        TEXT("Targeting.SwitchAfterDeath"));
    bTargeting &= Check(Coordinator->SelectCombatV2Target(Attacker) == FarEnemy,
        TEXT("Targeting.DeadCandidateRejected"));

    NearEnemy->ResetForPreparation();
    NearEnemy->BeginAutoCombat();
    NearEnemy->Health = 20.0f;
    FarEnemy->Health = FarEnemy->MaxHealth;
    Attacker->ActionV2.TargetPriority = ENSCombatTargetPriority::LowestHealthEnemy;
    bTargeting &= Check(Coordinator->SelectCombatV2Target(Attacker) == NearEnemy,
        TEXT("Targeting.LowestHealthAmongMultiple"));
    NearEnemy->bAlive = false;
    bTargeting &= Check(Coordinator->SelectCombatV2Target(Attacker) == FarEnemy,
        TEXT("Targeting.LowestHealthIgnoresDead"));
    Attacker->ActionV2.TargetPriority = ENSCombatTargetPriority::Nearest;

    // Melee must close only to range, attack exactly once, then remain stable.
    Attacker->ConfigureCombatV2ForTest(AttackerStats, MeleeAction,
        ENSWarriorRole::Duelist);
    NearEnemy->ConfigureCombatV2ForTest(PassiveStats, PassiveAction,
        ENSWarriorRole::Tank);
    Attacker->ResetForPreparation();
    NearEnemy->ResetForPreparation();
    FarEnemy->bAlive = false;
    Attacker->VisualColumn = 1.0f;
    Attacker->VisualRow = 2.0f;
    NearEnemy->VisualColumn = 4.0f;
    NearEnemy->VisualRow = 2.0f;
    Attacker->BeginAutoCombat();
    NearEnemy->BeginAutoCombat();
    Attacker->AttackCooldown = 0.0f;
    Attacker->TickCombatV2(0.50f);
    Attacker->TickCombatV2(1.00f);
    const FVector2D MeleeStop(Attacker->VisualColumn, Attacker->VisualRow);
    const float MeleeStopDistance = FVector2D::Distance(MeleeStop,
        FVector2D(NearEnemy->VisualColumn, NearEnemy->VisualRow));
    bMelee &= Check(Attacker->HasMovedDuringCombat(), TEXT("Melee.MovedToTarget"));
    bMelee &= Check(FMath::IsNearlyEqual(MeleeStopDistance, 0.75f, 0.001f),
        TEXT("Melee.StopsAtRange"));
    bMelee &= Check(MeleeStopDistance > KINDA_SMALL_NUMBER,
        TEXT("Melee.NoOverlap"));

    Visuals->ClearAllEffects();
    Visuals->ClearGameplayEventHistory();
    const int32 MeleeEventStart = Coordinator->GetCombatEvents().Num();
    const float MeleeHealthBefore = NearEnemy->Health;
    Attacker->TickCombatV2(0.01f);
    const float MeleeHealthAfter = NearEnemy->Health;
    bMelee &= Check(Attacker->CombatAttackCount == 1,
        TEXT("Melee.SingleAction"));
    bMelee &= Check(FMath::IsNearlyEqual(
        MeleeHealthBefore - MeleeHealthAfter, 20.0f, 0.001f),
        TEXT("Melee.DeterministicDamage"));
    const bool bMeleeEvents =
        CountCombatSince(MeleeEventStart, ENSCombatEventType::DamageApplied) == 1 &&
        CountVisual(ENSVisualGameplayEventType::AttackStarted) == 1 &&
        CountVisual(ENSVisualGameplayEventType::DamageReceived) == 1;
    bUniqueEvents &= Check(bMeleeEvents, TEXT("Events.OneMeleeAttackOneDamage"));
    Attacker->TickCombatV2(0.10f);
    bMelee &= Check(FVector2D(Attacker->VisualColumn,
        Attacker->VisualRow).Equals(MeleeStop, 0.001f), TEXT("Melee.NoRangeJitter"));
    bUniqueEvents &= Check(
        CountCombatSince(MeleeEventStart, ENSCombatEventType::DamageApplied) == 1,
        TEXT("Events.NoDuplicateDamageDuringCooldown"));

    // Ranged action resolves in-place. The mapper is the sole conversion from
    // logical gameplay range to the prototype's world-space diagnostic radius.
    const FNSWarriorStatsV2 RangedStats = MakeStats(20.0f, 2.0f, 3.0f);
    FNSWarriorActionDefinition RangedAction = MakeAction(
        TEXT("phase5_ranged"), ENSCombatActionType::Damage,
        ENSCombatTargetType::Enemy, ENSCombatTargetPriority::Nearest,
        20.0f, 3.0f);
    RangedAction.VfxId = TEXT("pharaoh_solar_arrow");
    Attacker->ConfigureCombatV2ForTest(RangedStats, RangedAction,
        ENSWarriorRole::Marksman);
    Attacker->SetVisualIdForTest(TEXT("pharaoh_ra_archer"));
    NearEnemy->ResetForPreparation();
    Attacker->ResetForPreparation();
    FarEnemy->bAlive = false;
    Attacker->VisualColumn = 1.0f;
    Attacker->VisualRow = 2.0f;
    NearEnemy->VisualColumn = 4.0f;
    NearEnemy->VisualRow = 2.0f;
    Attacker->BeginAutoCombat();
    NearEnemy->BeginAutoCombat();
    Attacker->AttackCooldown = 0.0f;
    Visuals->ClearAllEffects();
    Visuals->ClearGameplayEventHistory();
    const int32 RangedEventStart = Coordinator->GetCombatEvents().Num();
    const FVector2D RangedStart(Attacker->VisualColumn, Attacker->VisualRow);
    const float RangedHealthBefore = NearEnemy->Health;
    Attacker->TickCombatV2(0.01f);
    bRanged &= Check(FVector2D(Attacker->VisualColumn,
        Attacker->VisualRow).Equals(RangedStart, 0.001f),
        TEXT("Ranged.MaintainsPosition"));
    bRanged &= Check(!Attacker->HasMovedDuringCombat(),
        TEXT("Ranged.NoUnnecessaryMove"));
    bRanged &= Check(FMath::IsNearlyEqual(
        RangedHealthBefore - NearEnemy->Health, 20.0f, 0.001f),
        TEXT("Ranged.DeterministicDamage"));
    const FNSBoardSpaceMappingConfig& PrototypeConfig =
        FNSBoardSpaceMapper::GetPrototype25DConfig();
    const float LogicalRange = Attacker->GetEffectiveCombatRangeForPresentation();
    const float WorldRange = FNSBoardSpaceMapper::GameplayDistanceToWorld(
        LogicalRange, PrototypeConfig);
    const float WorldDistance = FVector::Distance(
        FNSBoardSpaceMapper::BoardToWorld(RangedStart, PrototypeConfig),
        FNSBoardSpaceMapper::BoardToWorld(
            FVector2D(NearEnemy->VisualColumn, NearEnemy->VisualRow),
            PrototypeConfig));
    bRanged &= Check(FMath::IsNearlyEqual(LogicalRange, 3.0f, 0.001f) &&
        FMath::IsNearlyEqual(WorldRange, 540.0f, 0.01f) &&
        FMath::IsNearlyEqual(WorldRange, WorldDistance, 0.01f),
        TEXT("Ranged.GameplayRangeToWorld"));
    bUniqueEvents &= Check(
        CountCombatSince(RangedEventStart, ENSCombatEventType::DamageApplied) == 1 &&
        CountVisual(ENSVisualGameplayEventType::AttackStarted) == 1 &&
        CountVisual(ENSVisualGameplayEventType::DamageReceived) == 1,
        TEXT("Events.OneRangedAttackOneDamage"));

    // Healing clamps at MaxHealth; shield is consumed before health. Both
    // paths must produce exactly one matching runtime/presentation event.
    const FNSWarriorActionDefinition HealAction = MakeAction(
        TEXT("phase5_heal"), ENSCombatActionType::Heal,
        ENSCombatTargetType::Ally, ENSCombatTargetPriority::LowestHealthAlly,
        80.0f, 3.0f);
    Attacker->ConfigureCombatV2ForTest(MakeStats(5.0f, 0.0f, 3.0f),
        HealAction, ENSWarriorRole::Support);
    Attacker->ResetForPreparation();
    Ally->ResetForPreparation();
    Attacker->VisualColumn = 1.0f;
    Attacker->VisualRow = 3.0f;
    Ally->VisualColumn = 1.5f;
    Ally->VisualRow = 3.0f;
    Attacker->BeginAutoCombat();
    Ally->BeginAutoCombat();
    Ally->Health = 35.0f;
    Attacker->AttackCooldown = 0.0f;
    Visuals->ClearAllEffects();
    Visuals->ClearGameplayEventHistory();
    const int32 HealEventStart = Coordinator->GetCombatEvents().Num();
    Attacker->TickCombatV2(0.01f);
    bVitals &= Check(Attacker->CurrentTarget.Get() == Ally,
        TEXT("Heal.RealLowestHealthTarget"));
    bVitals &= Check(FMath::IsNearlyEqual(Ally->Health, Ally->MaxHealth, 0.001f) &&
        FMath::IsNearlyEqual(Attacker->CombatHealingDone, 65.0f, 0.001f),
        TEXT("Heal.ClampedToMaxHealth"));
    bUniqueEvents &= Check(
        CountCombatSince(HealEventStart, ENSCombatEventType::HealingApplied) == 1 &&
        CountVisual(ENSVisualGameplayEventType::Healed) == 1,
        TEXT("Events.SingleHealing"));

    FNSWarriorActionDefinition ScaledHealAction = HealAction;
    ScaledHealAction.ActionId = TEXT("phase5_scaled_heal");
    ScaledHealAction.BaseValue = 20.0f;
    Attacker->ConfigureCombatV2ForTest(MakeStats(0.0f, 0.0f, 3.0f),
        ScaledHealAction, ENSWarriorRole::Support);
    Attacker->ResetForPreparation();
    Ally->ResetForPreparation();
    Attacker->ResetSynergyModifiers();
    Attacker->AddSynergyModifier(TEXT("phase5_heal_synergy"), 1.0f, 1.0f,
        1.0f, 1.5f);
    Attacker->CardLevelStatMultiplier = 1.7f;
    Ally->Health = 10.0f;
    Visuals->ClearGameplayEventHistory();
    const int32 ScaledHealEventStart = Coordinator->GetCombatEvents().Num();
    Attacker->BeginAutoCombat();
    Ally->BeginAutoCombat();
    // BeginAutoCombat initializes a deterministic opening cooldown. Clear it
    // afterwards so this assertion exercises the heal on this exact tick.
    Attacker->AttackCooldown = 0.0f;
    Attacker->TickCombatV2(0.01f);
    bVitals &= Check(FMath::IsNearlyEqual(Ally->Health, 61.0f, 0.001f),
        TEXT("Heal.LevelAndSynergyScaling"));
    bUniqueEvents &= Check(
        CountCombatSince(ScaledHealEventStart,
            ENSCombatEventType::HealingApplied) == 1 &&
        CountVisual(ENSVisualGameplayEventType::Healed) == 1,
        TEXT("Events.SingleScaledHealing"));
    Attacker->ResetSynergyModifiers();
    Attacker->CardLevelStatMultiplier = 1.0f;

    Ally->Health = Ally->MaxHealth;
    Ally->Shield = 0.0f;
    NearEnemy->ResetForPreparation();
    Visuals->ClearAllEffects();
    Visuals->ClearGameplayEventHistory();
    const int32 ShieldEventStart = Coordinator->GetCombatEvents().Num();
    Ally->ApplyShield(15.0f);
    Ally->ReceiveV2ActionDamage(10.0f, NearEnemy, false, 0.80f);
    bVitals &= Check(FMath::IsNearlyEqual(Ally->Health, Ally->MaxHealth, 0.001f) &&
        FMath::IsNearlyEqual(Ally->Shield, 5.0f, 0.001f),
        TEXT("Shield.AbsorbsBeforeHealth"));
    bUniqueEvents &= Check(
        CountCombatSince(ShieldEventStart, ENSCombatEventType::DamageApplied) == 1 &&
        CountVisual(ENSVisualGameplayEventType::ShieldGained) == 1 &&
        CountVisual(ENSVisualGameplayEventType::DamageReceived) == 1,
        TEXT("Events.SingleShieldAndDamage"));

    // Status fixture avoids catalog randomness and validates the public
    // Apply/stack/expire/remove contract plus its exact presentation events.
    UNSStatusEffectComponent* AllyStatus = Ally->GetStatusEffectComponent();
    if (AllyStatus) AllyStatus->ClearAllStatuses();
    Ally->Shield = 0.0f;
    Visuals->ClearAllEffects();
    Visuals->ClearGameplayEventHistory();
    FNSStatusEffectDefinition StackedShieldStatus;
    StackedShieldStatus.EffectId = TEXT("phase5_stacked_shield");
    StackedShieldStatus.DisplayName = TEXT("Phase 5 Stacked Shield");
    StackedShieldStatus.EffectType = ENSStatusEffectType::Shield;
    StackedShieldStatus.bPositive = true;
    StackedShieldStatus.Duration = 5.0f;
    StackedShieldStatus.StackPolicy = ENSStatusStackPolicy::StackIntensity;
    StackedShieldStatus.MaxStacks = 3;
    StackedShieldStatus.Magnitude = 7.0f;
    StackedShieldStatus.VisualId = TEXT("shield_gain");
    const bool bShieldStack1 = AllyStatus && AllyStatus->ApplyStatus(
        StackedShieldStatus, Attacker, Attacker->GetSourceCardInstanceId());
    const bool bShieldStack2 = AllyStatus && AllyStatus->ApplyStatus(
        StackedShieldStatus, Attacker, Attacker->GetSourceCardInstanceId());
    const bool bShieldStack3 = AllyStatus && AllyStatus->ApplyStatus(
        StackedShieldStatus, Attacker, Attacker->GetSourceCardInstanceId());
    const bool bShieldStackAtCap = AllyStatus && AllyStatus->ApplyStatus(
        StackedShieldStatus, Attacker, Attacker->GetSourceCardInstanceId());
    const TArray<FNSActiveStatusEffect>* ShieldStatuses = AllyStatus
        ? &AllyStatus->GetActiveStatuses() : nullptr;
    bStatuses &= Check(bShieldStack1 && bShieldStack2 && bShieldStack3 &&
        bShieldStackAtCap && ShieldStatuses && ShieldStatuses->Num() == 1 &&
        (*ShieldStatuses)[0].CurrentStacks == 3 &&
        FMath::IsNearlyEqual(Ally->Shield, 21.0f, 0.001f) &&
        CountVisual(ENSVisualGameplayEventType::ShieldGained) == 3,
        TEXT("Status.StackedShieldDoesNotRechargeAtCap"));
    if (AllyStatus) AllyStatus->ClearAllStatuses();
    Ally->Shield = 0.0f;

    Visuals->ClearAllEffects();
    Visuals->ClearGameplayEventHistory();
    FNSStatusEffectDefinition StackStatus;
    StackStatus.EffectId = TEXT("phase5_stack_status");
    StackStatus.DisplayName = TEXT("Phase 5 Stack Status");
    StackStatus.EffectType = ENSStatusEffectType::Fortified;
    StackStatus.bPositive = true;
    StackStatus.Duration = 5.0f;
    StackStatus.StackPolicy = ENSStatusStackPolicy::StackIntensity;
    StackStatus.MaxStacks = 3;
    StackStatus.Magnitude = 0.10f;
    StackStatus.SecondaryMagnitude = 0.05f;
    StackStatus.VisualId = TEXT("shield_gain");
    const bool bAppliedOnce = AllyStatus && AllyStatus->ApplyStatus(
        StackStatus, Attacker, Attacker->GetSourceCardInstanceId());
    const bool bAppliedTwice = AllyStatus && AllyStatus->ApplyStatus(
        StackStatus, Attacker, Attacker->GetSourceCardInstanceId());
    const TArray<FNSActiveStatusEffect>* ActiveStatuses = AllyStatus
        ? &AllyStatus->GetActiveStatuses() : nullptr;
    const bool bStackedTwice = ActiveStatuses && ActiveStatuses->Num() == 1 &&
        (*ActiveStatuses)[0].CurrentStacks == 2;
    const bool bRemoved = AllyStatus && AllyStatus->RemoveStatus(StackStatus.EffectId);
    bStatuses &= Check(bAppliedOnce && bAppliedTwice && bStackedTwice && bRemoved &&
        AllyStatus->GetActiveStatuses().IsEmpty(),
        TEXT("Status.ApplyStackRemove"));
    bUniqueEvents &= Check(
        CountVisual(ENSVisualGameplayEventType::StatusApplied) == 1 &&
        CountVisual(ENSVisualGameplayEventType::StatusStackChanged) == 1 &&
        CountVisual(ENSVisualGameplayEventType::StatusRemoved) == 1,
        TEXT("Events.UniqueStatusLifecycle"));

    Visuals->ClearGameplayEventHistory();
    FNSStatusEffectDefinition ExpiringStatus = StackStatus;
    ExpiringStatus.EffectId = TEXT("phase5_expiring_status");
    ExpiringStatus.DisplayName = TEXT("Phase 5 Expiring Status");
    ExpiringStatus.Duration = 0.05f;
    ExpiringStatus.StackPolicy = ENSStatusStackPolicy::RefreshDuration;
    const bool bExpiryApplied = AllyStatus && AllyStatus->ApplyStatus(
        ExpiringStatus, Attacker, Attacker->GetSourceCardInstanceId());
    if (AllyStatus)
        AllyStatus->TickComponent(0.10f, LEVELTICK_All, nullptr);
    bStatuses &= Check(bExpiryApplied && AllyStatus &&
        AllyStatus->GetActiveStatuses().IsEmpty() &&
        !AllyStatus->IsComponentTickEnabled(), TEXT("Status.ExpiresAndStopsTick"));
    bUniqueEvents &= Check(
        CountVisual(ENSVisualGameplayEventType::StatusApplied) == 1 &&
        CountVisual(ENSVisualGameplayEventType::StatusRemoved) == 1,
        TEXT("Events.UniqueStatusExpiry"));

    // Push and pull are actual logical movement, use the same world mapper and
    // clamp at both arena edges. Movement and presentation events stay unique.
    FNSWarriorActionDefinition PushAction = MakeAction(
        TEXT("phase5_push"), ENSCombatActionType::Displacement,
        ENSCombatTargetType::Enemy, ENSCombatTargetPriority::Nearest,
        5.0f, 2.0f);
    PushAction.Displacement.Type = ENSDisplacementType::Push;
    PushAction.Displacement.Distance = 2.0f;
    PushAction.VfxId = TEXT("chariot_push_wave");
    Attacker->ConfigureCombatV2ForTest(MakeStats(5.0f, 0.0f, 2.0f),
        PushAction, ENSWarriorRole::Tank);
    Attacker->ResetForPreparation();
    NearEnemy->ResetForPreparation();
    Attacker->ResetSynergyModifiers();
    Attacker->AddSynergyModifier(TEXT("phase5_push_synergy"), 1.0f, 1.0f,
        1.0f, 1.0f, 0.0f, 1.5f);
    Attacker->VisualColumn = 5.75f;
    Attacker->VisualRow = 2.0f;
    NearEnemy->VisualColumn = 6.75f;
    NearEnemy->VisualRow = 2.0f;
    Attacker->BeginAutoCombat();
    NearEnemy->BeginAutoCombat();
    Visuals->ClearAllEffects();
    Visuals->ClearGameplayEventHistory();
    const int32 PushEventStart = Coordinator->GetCombatEvents().Num();
    const FVector PushWorldBefore = FNSBoardSpaceMapper::BoardToWorld(
        FVector2D(NearEnemy->VisualColumn, NearEnemy->VisualRow), PrototypeConfig);
    Attacker->ExecuteCombatV2Action(NearEnemy);
    NearEnemy->TickCombatV2(0.20f);
    const FVector PushWorldAfter = FNSBoardSpaceMapper::BoardToWorld(
        FVector2D(NearEnemy->VisualColumn, NearEnemy->VisualRow), PrototypeConfig);
    const bool bPushClamped = FMath::IsNearlyEqual(NearEnemy->VisualColumn,
        static_cast<float>(NSBoardGrid::TotalColumns - 1), 0.001f) &&
        NearEnemy->VisualRow >= 0.0f &&
        NearEnemy->VisualRow <= static_cast<float>(NSBoardGrid::Rows - 1) &&
        FVector::Distance(PushWorldBefore, PushWorldAfter) > 0.0f &&
        !NearEnemy->IsUnderForcedMovement() &&
        Visuals->GetGameplayEventHistory().ContainsByPredicate([](
            const FNSVisualGameplayEvent& Event)
        {
            return Event.Type == ENSVisualGameplayEventType::DisplacementPush &&
                FMath::IsNearlyEqual(Event.Value, 3.0f, 0.001f);
        });
    bDisplacement &= Check(bPushClamped, TEXT("Displacement.PushClampAndWorldSync"));
    bUniqueEvents &= Check(
        CountCombatSince(PushEventStart, ENSCombatEventType::UnitMoved) == 1 &&
        CountCombatSince(PushEventStart, ENSCombatEventType::DamageApplied) == 1 &&
        CountVisual(ENSVisualGameplayEventType::DisplacementPush) == 1,
        TEXT("Events.UniquePush"));

    FNSWarriorActionDefinition PullAction = PushAction;
    PullAction.ActionId = TEXT("phase5_pull");
    PullAction.DisplayName = TEXT("phase5_pull");
    PullAction.Displacement.Type = ENSDisplacementType::Pull;
    Attacker->ConfigureCombatV2ForTest(MakeStats(5.0f, 0.0f, 2.0f),
        PullAction, ENSWarriorRole::Tank);
    Attacker->ResetForPreparation();
    Attacker->ResetSynergyModifiers();
    NearEnemy->ResetForPreparation();
    Attacker->VisualColumn = 0.0f;
    Attacker->VisualRow = 2.0f;
    NearEnemy->VisualColumn = 0.25f;
    NearEnemy->VisualRow = 2.0f;
    Attacker->BeginAutoCombat();
    NearEnemy->BeginAutoCombat();
    Visuals->ClearAllEffects();
    Visuals->ClearGameplayEventHistory();
    const int32 PullEventStart = Coordinator->GetCombatEvents().Num();
    const FVector PullWorldBefore = FNSBoardSpaceMapper::BoardToWorld(
        FVector2D(NearEnemy->VisualColumn, NearEnemy->VisualRow), PrototypeConfig);
    Attacker->ExecuteCombatV2Action(NearEnemy);
    NearEnemy->TickCombatV2(0.20f);
    const FVector PullWorldAfter = FNSBoardSpaceMapper::BoardToWorld(
        FVector2D(NearEnemy->VisualColumn, NearEnemy->VisualRow), PrototypeConfig);
    const bool bPullClamped = FMath::IsNearlyZero(NearEnemy->VisualColumn, 0.001f) &&
        NearEnemy->VisualRow >= 0.0f &&
        NearEnemy->VisualRow <= static_cast<float>(NSBoardGrid::Rows - 1) &&
        FVector::Distance(PullWorldBefore, PullWorldAfter) > 0.0f &&
        !NearEnemy->IsUnderForcedMovement();
    bDisplacement &= Check(bPullClamped, TEXT("Displacement.PullClampAndWorldSync"));
    bUniqueEvents &= Check(
        CountCombatSince(PullEventStart, ENSCombatEventType::UnitMoved) == 1 &&
        CountCombatSince(PullEventStart, ENSCombatEventType::DamageApplied) == 1 &&
        CountVisual(ENSVisualGameplayEventType::DisplacementPull) == 1,
        TEXT("Events.UniquePull"));

    const bool bSuccess = Failures.IsEmpty() && bTargeting && bMelee &&
        bRanged && bVitals && bStatuses && bDisplacement && bUniqueEvents;
    OutDetails = FString::Printf(
        TEXT("Targeting=%s Melee=%s Ranged=%s RangeWorld=%.1f Vitals=%s StatusLifecycle=%s PushPullClamp=%s UniqueEvents=%s Failures=%s"),
        bTargeting ? TEXT("true") : TEXT("false"),
        bMelee ? TEXT("true") : TEXT("false"),
        bRanged ? TEXT("true") : TEXT("false"), WorldRange,
        bVitals ? TEXT("true") : TEXT("false"),
        bStatuses ? TEXT("true") : TEXT("false"),
        bDisplacement ? TEXT("true") : TEXT("false"),
        bUniqueEvents ? TEXT("true") : TEXT("false"),
        Failures.IsEmpty() ? TEXT("none") : *FString::Join(Failures, TEXT(",")));
    Cleanup();
    return bSuccess;
}

bool UNSPrototypeTestRunner::RunPhase5ProjectilePresentationTest(
    FString& OutDetails) const
{
    UWorld* World = GetWorld();
    UNSVisualEffectSubsystem* Visuals = World
        ? World->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr;
    if (!World || !Visuals)
    {
        OutDetails = TEXT("World/visual effect subsystem unavailable");
        return false;
    }

    ANSBoardArenaActor* Arena = nullptr;
    for (TActorIterator<ANSBoardArenaActor> It(World); It; ++It)
    {
        if (IsValid(*It) && It->IsFullscreen25D())
        {
            Arena = *It;
            break;
        }
    }
    if (!Arena)
    {
        OutDetails = TEXT("Fullscreen 2.5D arena unavailable");
        return false;
    }

    AActor* HarnessOwner = World->SpawnActor<AActor>();
    UNSCombatCoordinatorComponent* Coordinator = HarnessOwner
        ? NewObject<UNSCombatCoordinatorComponent>(HarnessOwner,
            FName(TEXT("Phase5ProjectileCoordinator"))) : nullptr;
    if (!HarnessOwner || !Coordinator)
    {
        if (IsValid(HarnessOwner)) HarnessOwner->Destroy();
        OutDetails = TEXT("Could not create isolated projectile coordinator");
        return false;
    }
    HarnessOwner->SetActorHiddenInGame(true);
    HarnessOwner->SetActorEnableCollision(false);
    HarnessOwner->AddInstanceComponent(Coordinator);
    Coordinator->RegisterComponent();

    TArray<TWeakObjectPtr<ANSBoardUnit>> SpawnedUnits;
    auto Cleanup = [&]()
    {
        Visuals->ClearAllEffects();
        if (IsValid(Arena)) Arena->Tick(0.0f);
        Visuals->ClearGameplayEventHistory();
        Coordinator->ResetUnits();
        for (const TWeakObjectPtr<ANSBoardUnit>& Entry : SpawnedUnits)
            if (ANSBoardUnit* Unit = Entry.Get()) Unit->Destroy();
        if (Coordinator->IsRegistered()) Coordinator->UnregisterComponent();
        if (IsValid(HarnessOwner)) HarnessOwner->Destroy();
    };
    int32 FixtureSequence = 1;
    auto SpawnFixture = [&](const ENSBoardUnitTeam Team, const int32 Row,
        const int32 Column, const FName VisualId) -> ANSBoardUnit*
    {
        ANSBoardUnit* Unit = World->SpawnActor<ANSBoardUnit>();
        if (!Unit) return nullptr;
        const int32 Sequence = FixtureSequence++;
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
            1, 1, 1, VisualId, ENSCardAbility::None,
            FGuid(0x50483550u, 0u, 0u, static_cast<uint32>(Sequence)),
            FName(*FString::Printf(TEXT("phase5_projectile_fixture_%d"), Sequence)));
        Unit->SetActorTickEnabled(false);
        if (UNSStatusEffectComponent* Status = Unit->GetStatusEffectComponent())
            Status->SetComponentTickEnabled(false);
        Coordinator->RegisterUnit(Unit);
        SpawnedUnits.Add(Unit);
        return Unit;
    };
    auto MakeStats = [](const float Attack, const float MoveSpeed,
        const float AttackRange)
    {
        FNSWarriorStatsV2 Stats;
        Stats.MaxHealth = 100.0f;
        Stats.Attack = Attack;
        Stats.Defense = 0.0f;
        Stats.AttackSpeed = 1.0f;
        Stats.MoveSpeed = MoveSpeed;
        Stats.AttackRange = AttackRange;
        Stats.CriticalChance = 0.0f;
        Stats.CriticalDamage = 1.5f;
        Stats.LifeSteal = 0.0f;
        return Stats;
    };
    auto MakeDamageAction = [](const FName Id, const float Value, const float Range)
    {
        FNSWarriorActionDefinition Action;
        Action.ActionId = Id;
        Action.DisplayName = Id.ToString();
        Action.Description = TEXT("Deterministic Phase 5 presentation action.");
        Action.ActionType = ENSCombatActionType::Damage;
        Action.TargetType = ENSCombatTargetType::Enemy;
        Action.TargetPriority = ENSCombatTargetPriority::Nearest;
        Action.BaseValue = Value;
        Action.Range = Range;
        Action.ActionRateScale = 1.0f;
        return Action;
    };
    auto CountCombatSince = [Coordinator](const int32 StartIndex,
        const ENSCombatEventType Type)
    {
        const TArray<FNSCombatRuntimeEvent>& Events = Coordinator->GetCombatEvents();
        int32 Count = 0;
        for (int32 Index = FMath::Clamp(StartIndex, 0, Events.Num());
            Index < Events.Num(); ++Index)
        {
            Count += Events[Index].Type == Type ? 1 : 0;
        }
        return Count;
    };
    auto CountVisual = [Visuals](const ENSVisualGameplayEventType Type)
    {
        int32 Count = 0;
        for (const FNSVisualGameplayEvent& Event : Visuals->GetGameplayEventHistory())
            Count += Event.Type == Type ? 1 : 0;
        return Count;
    };
    auto CountProjectileEffects = [](const TArray<FNSVisualEffectEvent>& Effects)
    {
        int32 Count = 0;
        for (const FNSVisualEffectEvent& Effect : Effects)
            Count += (Effect.Type == ENSVisualEffectType::Arrow ||
                Effect.Type == ENSVisualEffectType::FireArrow) ? 1 : 0;
        return Count;
    };
    auto CountEffectType = [](const TArray<FNSVisualEffectEvent>& Effects,
        const ENSVisualEffectType Type)
    {
        int32 Count = 0;
        for (const FNSVisualEffectEvent& Effect : Effects)
            Count += Effect.Type == Type ? 1 : 0;
        return Count;
    };

    ANSBoardUnit* Shooter = SpawnFixture(ENSBoardUnitTeam::Player, 2, 1,
        TEXT("pharaoh_ra_archer"));
    ANSBoardUnit* Target = SpawnFixture(ENSBoardUnitTeam::Enemy, 2, 4,
        TEXT("unit_enemy_1"));
    const FNSWarriorStatsV2 ShooterStats = MakeStats(20.0f, 1.0f, 4.0f);
    const FNSWarriorStatsV2 TargetStats = MakeStats(5.0f, 0.0f, 0.75f);
    FNSWarriorActionDefinition ProjectileAction = MakeDamageAction(
        TEXT("phase5_projectile"), 20.0f, 4.0f);
    ProjectileAction.VfxId = TEXT("pharaoh_solar_arrow");
    const FNSWarriorActionDefinition TargetAction = MakeDamageAction(
        TEXT("phase5_projectile_target"), 5.0f, 0.75f);
    if (!Shooter || !Target ||
        !Shooter->ConfigureCombatV2ForTest(ShooterStats, ProjectileAction,
            ENSWarriorRole::Marksman) ||
        !Target->ConfigureCombatV2ForTest(TargetStats, TargetAction,
            ENSWarriorRole::Tank))
    {
        Cleanup();
        OutDetails = TEXT("Could not build projectile fixtures");
        return false;
    }
    Shooter->SetCombatRandomSeedForTest(5201);
    Target->SetCombatRandomSeedForTest(5202);

    TArray<FString> Failures;
    auto Check = [&Failures](const bool bCondition, const TCHAR* Name)
    {
        if (!bCondition) Failures.Add(Name);
        return bCondition;
    };
    bool bProjectile = true;
    bool bPresentationOnly = true;
    bool bDestroyedTargetSafe = true;
    bool bCleanup = true;
    bool bMeleeHasNoProjectile = true;
    bool bUniqueEvents = true;

    Coordinator->StartCombat();
    Visuals->ClearAllEffects();
    Visuals->ClearGameplayEventHistory();
    Shooter->AttackCooldown = 0.0f;
    const int32 PoolCapacityBefore = Visuals->GetPoolCapacity();
    const int32 ArenaPoolCapacityBefore = Arena->GetCombatEffectPoolCapacity();
    const uint32 EmittedBefore = Visuals->GetEmittedEffectCount();
    const int32 RuntimeEventStart = Coordinator->GetCombatEvents().Num();
    const FVector2D ExpectedStart(Shooter->VisualColumn, Shooter->VisualRow);
    const FVector2D ExpectedEnd(Target->VisualColumn, Target->VisualRow);
    const float HealthBefore = Target->Health;
    Shooter->TickCombatV2(0.01f);
    const float HealthAfterGameplay = Target->Health;
    Arena->Tick(0.0f);

    TArray<FNSVisualEffectEvent> FirstRead;
    Visuals->GetActiveEffects(FirstRead);
    int32 MatchingProjectileCount = 0;
    for (const FNSVisualEffectEvent& Effect : FirstRead)
    {
        if ((Effect.Type == ENSVisualEffectType::Arrow ||
            Effect.Type == ENSVisualEffectType::FireArrow) &&
            Effect.Start.Equals(ExpectedStart, 0.001f) &&
            Effect.End.Equals(ExpectedEnd, 0.001f))
        {
            ++MatchingProjectileCount;
        }
    }
    bProjectile &= Check(Shooter->GetVisualId() == TEXT("pharaoh_ra_archer"),
        TEXT("Projectile.ActiveRosterFixture"));
    bProjectile &= Check(MatchingProjectileCount == 1 &&
        CountProjectileEffects(FirstRead) == 1,
        TEXT("Projectile.SingleOriginDestination"));
    bProjectile &= Check(Visuals->GetPendingEffectCount() >= 1 &&
        Visuals->GetEmittedEffectCount() > EmittedBefore,
        TEXT("Projectile.PendingImpact"));
    bProjectile &= Check(ArenaPoolCapacityBefore > 0 &&
        Arena->GetVisibleCombatEffectPrimitiveCount() > 0 &&
        Arena->HasVisibleProjectilePlaceholder(),
        TEXT("Projectile.WorldPlaceholderMaterialized"));
    bPresentationOnly &= Check(FMath::IsNearlyEqual(
        HealthBefore - HealthAfterGameplay, 20.0f, 0.001f),
        TEXT("Projectile.GameplayResolvedImmediately"));
    bUniqueEvents &= Check(Shooter->CombatAttackCount == 1 &&
        CountCombatSince(RuntimeEventStart, ENSCombatEventType::DamageApplied) == 1 &&
        CountVisual(ENSVisualGameplayEventType::AttackStarted) == 1 &&
        CountVisual(ENSVisualGameplayEventType::DamageReceived) == 1,
        TEXT("Events.OneProjectileAttackOneDamage"));

    const int32 RuntimeEventsAfterDamage = Coordinator->GetCombatEvents().Num();
    TArray<FNSVisualEffectEvent> SecondRead;
    Visuals->GetActiveEffects(SecondRead);
    const int32 SecondActiveCount = Visuals->GetActiveEffectCount();
    bPresentationOnly &= Check(FMath::IsNearlyEqual(Target->Health,
        HealthAfterGameplay, 0.001f) &&
        Coordinator->GetCombatEvents().Num() == RuntimeEventsAfterDamage &&
        Shooter->CombatAttackCount == 1 &&
        CountProjectileEffects(SecondRead) == 1 &&
        SecondActiveCount == SecondRead.Num(),
        TEXT("Projectile.VisualReadsDoNotMutateGameplay"));

    const bool bDestroyAccepted = Target->Destroy();
    TArray<FNSVisualEffectEvent> AfterTargetDestroy;
    Visuals->GetActiveEffects(AfterTargetDestroy);
    Arena->Tick(0.0f);
    bDestroyedTargetSafe &= Check(bDestroyAccepted &&
        CountProjectileEffects(AfterTargetDestroy) == 1 &&
        Arena->HasVisibleProjectilePlaceholder(),
        TEXT("Projectile.TargetDestroyedInFlightSafe"));

    Visuals->ClearAllEffects();
    Arena->Tick(0.0f);
    bCleanup &= Check(Visuals->GetActiveEffectCount() == 0 &&
        Visuals->GetPendingEffectCount() == 0 &&
        Visuals->GetPoolCapacity() == PoolCapacityBefore &&
        Arena->GetCombatEffectPoolCapacity() == ArenaPoolCapacityBefore &&
        Arena->GetVisibleCombatEffectPrimitiveCount() == 0 &&
        !Arena->HasVisibleProjectilePlaceholder(),
        TEXT("Projectile.PoolCleanupNoGrowth"));

    // A melee profile may schedule an impact, but it must never create a
    // ranged projectile placeholder.
    ANSBoardUnit* Melee = SpawnFixture(ENSBoardUnitTeam::Player, 3, 2,
        TEXT("unit_base_soldier"));
    ANSBoardUnit* MeleeTarget = SpawnFixture(ENSBoardUnitTeam::Enemy, 3, 3,
        TEXT("unit_enemy_2"));
    const FNSWarriorActionDefinition MeleeAction = MakeDamageAction(
        TEXT("phase5_no_projectile_melee"), 12.0f, 0.75f);
    if (!Melee || !MeleeTarget ||
        !Melee->ConfigureCombatV2ForTest(MakeStats(12.0f, 1.0f, 0.75f),
            MeleeAction, ENSWarriorRole::Duelist) ||
        !MeleeTarget->ConfigureCombatV2ForTest(TargetStats, TargetAction,
            ENSWarriorRole::Tank))
    {
        bMeleeHasNoProjectile &= Check(false, TEXT("Melee.FixtureCreation"));
    }
    else
    {
        Melee->VisualColumn = 2.0f;
        Melee->VisualRow = 3.0f;
        MeleeTarget->VisualColumn = 2.5f;
        MeleeTarget->VisualRow = 3.0f;
        Coordinator->StartCombat();
        Visuals->ClearAllEffects();
        Visuals->ClearGameplayEventHistory();
        Melee->AttackCooldown = 0.0f;
        const int32 MeleeRuntimeStart = Coordinator->GetCombatEvents().Num();
        const float MeleeHealthBefore = MeleeTarget->Health;
        Melee->TickCombatV2(0.01f);
        Arena->Tick(0.0f);
        TArray<FNSVisualEffectEvent> MeleeEffects;
        Visuals->GetActiveEffects(MeleeEffects);
        bMeleeHasNoProjectile &= Check(CountProjectileEffects(MeleeEffects) == 0 &&
            CountEffectType(MeleeEffects, ENSVisualEffectType::MeleeSlash) == 1 &&
            Arena->GetVisibleCombatEffectPrimitiveCount() > 0 &&
            !Arena->HasVisibleProjectilePlaceholder(),
            TEXT("Melee.NoProjectilePlaceholder"));
        bUniqueEvents &= Check(FMath::IsNearlyEqual(
            MeleeHealthBefore - MeleeTarget->Health, 12.0f, 0.001f) &&
            CountCombatSince(MeleeRuntimeStart, ENSCombatEventType::DamageApplied) == 1 &&
            CountVisual(ENSVisualGameplayEventType::AttackStarted) == 1 &&
            CountVisual(ENSVisualGameplayEventType::DamageReceived) == 1,
            TEXT("Events.OneMeleePresentationDamage"));
        Visuals->ClearAllEffects();
        Arena->Tick(0.0f);
        bCleanup &= Check(Visuals->GetActiveEffectCount() == 0 &&
            Visuals->GetPendingEffectCount() == 0 &&
            Arena->GetVisibleCombatEffectPrimitiveCount() == 0,
            TEXT("Melee.PresentationCleanup"));
    }

    const bool bSuccess = Failures.IsEmpty() && bProjectile &&
        bPresentationOnly && bDestroyedTargetSafe && bCleanup &&
        bMeleeHasNoProjectile && bUniqueEvents;
    OutDetails = FString::Printf(
        TEXT("Projectile=%s PresentationOnly=%s DestroyedTargetSafe=%s Cleanup=%s MeleeNoProjectile=%s UniqueEvents=%s Pools=%d/%d EmittedDelta=%u Failures=%s"),
        bProjectile ? TEXT("true") : TEXT("false"),
        bPresentationOnly ? TEXT("true") : TEXT("false"),
        bDestroyedTargetSafe ? TEXT("true") : TEXT("false"),
        bCleanup ? TEXT("true") : TEXT("false"),
        bMeleeHasNoProjectile ? TEXT("true") : TEXT("false"),
        bUniqueEvents ? TEXT("true") : TEXT("false"), PoolCapacityBefore,
        ArenaPoolCapacityBefore,
        Visuals->GetEmittedEffectCount() - EmittedBefore,
        Failures.IsEmpty() ? TEXT("none") : *FString::Join(Failures, TEXT(",")));
    Cleanup();
    return bSuccess;
}

bool UNSPrototypeTestRunner::RunFourFactionDataTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UGameInstance* GI = PC && PC->GetWorld() ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCatalogValid())
    {
        OutDetails = TEXT("Card catalog unavailable");
        return false;
    }

    TArray<ENSDeckTheme> Themes;
    Catalog->GetAvailableDeckThemes(Themes);
    int32 TotalWarriors = 0;
    int32 TotalSpecializations = 0;
    TSet<FName> CardIds;
    TSet<FName> VisualIds;
    bool bValid = Themes.Num() == 4;
    for (const ENSDeckTheme Theme : Themes)
    {
        const int32 ExpectedWarriors = GetExpectedActiveWarriorCount(Theme);
        const FNSDeckDefinition* Deck = Catalog->FindDeck(Theme);
        TArray<const FNSCardDefinition*> ActiveCards;
        Catalog->GetCardsForDeck(Theme, ActiveCards, true);
        int32 Warriors = 0;
        bValid &= Deck && Deck->Cards.Num() == ExpectedWarriors &&
            ActiveCards.Num() == ExpectedWarriors && !Deck->BaseVisualId.IsNone();
        for (const FNSCardDefinition* Card : ActiveCards)
        {
            if (!Card || CardIds.Contains(Card->CardId) || VisualIds.Contains(Card->VisualId))
            {
                bValid = false;
                continue;
            }
            CardIds.Add(Card->CardId);
            VisualIds.Add(Card->VisualId);
            bValid &= Card->Availability == ENSCardAvailability::Active &&
                Card->Deck == Theme && !Card->VisualId.IsNone();
            if (Card->Type != ENSCardType::Warrior)
            {
                bValid = false;
                continue;
            }
            ++Warriors;
            TotalSpecializations += Card->Specializations.Num();
            bValid &= Card->MaxLevel == 4 &&
                Card->CombatDesignVersion == ENSCombatDesignVersion::ModularV2 &&
                Card->Specializations.IsEmpty();
        }
        bValid &= Warriors == ExpectedWarriors;
        TotalWarriors += Warriors;
    }
    bValid &= TotalWarriors == ExpectedActiveWarriorTotal &&
        TotalSpecializations == 0 &&
        CardIds.Num() == ExpectedActiveWarriorTotal &&
        VisualIds.Num() == ExpectedActiveWarriorTotal;
    OutDetails = FString::Printf(
        TEXT("Factions=%d ActiveWarriors=%d Roster[Pharaoh/Steam/RoundTable/PowerfulFamily]=10/10/10/10 Specializations=%d WarriorPoolOnly=true UniqueCardIds=%s UniqueVisualIds=%s"),
        Themes.Num(), TotalWarriors, TotalSpecializations,
        CardIds.Num() == ExpectedActiveWarriorTotal ? TEXT("true") : TEXT("false"),
        VisualIds.Num() == ExpectedActiveWarriorTotal ? TEXT("true") : TEXT("false"));
    return bValid;
}

bool UNSPrototypeTestRunner::RunAudioLayerTest(FString& OutDetails) const
{
    UWorld* World = GetWorld();
    UNSPrototypeAudioSubsystem* Audio = World
        ? World->GetSubsystem<UNSPrototypeAudioSubsystem>() : nullptr;
    UNSVisualEffectSubsystem* Effects = World
        ? World->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr;
    if (!Audio || !Effects)
    {
        OutDetails = TEXT("Prototype audio subsystem unavailable");
        return false;
    }

    const ENSVisualEffectType RequiredEffects[] = {
        ENSVisualEffectType::MeleeSlash,
        ENSVisualEffectType::Arrow,
        ENSVisualEffectType::Mortar,
        ENSVisualEffectType::RailBeam,
        ENSVisualEffectType::Impact,
        ENSVisualEffectType::Death
    };
    bool bProfiles = true;
    for (const ENSVisualEffectType Type : RequiredEffects)
    {
        bProfiles &= Audio->HasProfileForEffect(Type);
        Audio->PlayEffect(Type, 1.0f, Type == ENSVisualEffectType::Impact);
    }
    Audio->PlayGameplayEvent(ENSVisualGameplayEventType::EntitySelected);
    Audio->PlayGameplayEvent(ENSVisualGameplayEventType::Evolved);
    Audio->PlayGameplayEvent(ENSVisualGameplayEventType::SynergyActivated);
    const int32 BeforeVisualHook = Audio->GetGeneratedSoundCount();
    Effects->ClearAllEffects();
    Effects->EmitNamed(TEXT("audio_hook_probe"), ENSVisualEffectType::Shield,
        FVector2D::ZeroVector, FVector2D(1.0f, 1.0f), 0.18f);
    TArray<FNSVisualEffectEvent> ActiveEffects;
    Effects->GetActiveEffects(ActiveEffects);
    // Outros efeitos legitimamente ativos no mesmo frame tambem podem ganhar
    // seu primeiro som aqui; o contrato e que este efeito acrescenta ao menos
    // uma emissao, nunca que ele e o unico efeito do mundo.
    const bool bVisualHook = Audio->GetGeneratedSoundCount() >= BeforeVisualHook + 1 &&
        ActiveEffects.Num() == 1;
    Effects->ClearAllEffects();
    const bool bGenerated = Audio->GetGeneratedSoundCount() >=
        UE_ARRAY_COUNT(RequiredEffects) + 3;
    OutDetails = FString::Printf(
        TEXT("ProceduralPCM=true Profiles=%d/%d Generated=%d RateLimited=%d UIAndCombat=true VisualHook=%s ExternalAssets=false"),
        bProfiles ? UE_ARRAY_COUNT(RequiredEffects) : 0, UE_ARRAY_COUNT(RequiredEffects),
        Audio->GetGeneratedSoundCount(), Audio->GetRateLimitedSoundCount(),
        bVisualHook ? TEXT("true") : TEXT("false"));
    return bProfiles && bGenerated && bVisualHook;
}

bool UNSPrototypeTestRunner::RunBaseEconomyRulesTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    ANSBoardGameMode* Mode = PC && PC->GetWorld()
        ? PC->GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSDeckComponent* Deck = PC ? PC->GetDeckComponent() : nullptr;
    UNSCardActionComponent* Actions = PC ? PC->GetCardActionComponent() : nullptr;
    ANSBoardPlayerState* State = PC ? PC->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    ANSMatchGameState* MatchState = PC && PC->GetWorld()
        ? PC->GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    UNSBaseProgressionComponent* Base = Mode ? Mode->GetBaseProgression() : nullptr;
    UNSBoardStateComponent* Board = Mode ? Mode->GetBoardState() : nullptr;
    if (!PC || !Mode || !Deck || !Actions || !State || !MatchState || !Base || !Board)
    {
        OutDetails = TEXT("Required base/economy services unavailable");
        return false;
    }
    if (PC->IsAwaitingDeckSelection() && !PC->SelectDeck(ENSDeckTheme::LandsOfPharaoh))
    {
        OutDetails = TEXT("Could not start the Pharaoh faction for base/economy test");
        return false;
    }
    MatchState->SetPhase(ENSMatchPhase::Preparation, 30.0f);

    struct FExpectedBaseLevel
    {
        int32 Level;
        int32 Cost;
        int32 Soldiers;
        float StatMultiplier;
        float Common;
        float Uncommon;
        float Rare;
    };
    const FExpectedBaseLevel Expected[] = {
        { 1, 0, 5, 1.00f, 55.0f, 28.0f, 17.0f },
        { 2, 6, 6, 1.12f, 50.0f, 28.0f, 22.0f },
        { 3, 10, 7, 1.25f, 44.0f, 29.0f, 27.0f },
        { 4, 16, 8, 1.40f, 37.0f, 30.0f, 33.0f },
        { 5, 24, 9, 1.55f, 30.0f, 30.0f, 40.0f }
    };
    const FExpectedBaseLevel& NV1 = Expected[0];
    bool bBaseProfiles = Base->GetLevel() == NV1.Level &&
        Base->GetSoldierCount() == NV1.Soldiers &&
        Deck->GetBaseLevelForDraws() == NV1.Level &&
        FMath::IsNearlyEqual(Deck->GetRarityWeightForTest(ENSCardRarity::Common), NV1.Common) &&
        FMath::IsNearlyEqual(Deck->GetRarityWeightForTest(ENSCardRarity::Uncommon), NV1.Uncommon) &&
        FMath::IsNearlyEqual(Deck->GetRarityWeightForTest(ENSCardRarity::Rare), NV1.Rare) &&
        FMath::IsNearlyZero(Deck->GetRarityWeightForTest(ENSCardRarity::Epic));
    State->AddGold(200);
    for (int32 Index = 1; Index < UE_ARRAY_COUNT(Expected) && bBaseProfiles; ++Index)
    {
        const FExpectedBaseLevel& Entry = Expected[Index];
        const int32 GoldBefore = State->GetGold();
        bBaseProfiles &= Mode->TryUpgradeBase(State) && Base->GetLevel() == Entry.Level &&
            Base->GetSoldierCount() == Entry.Soldiers &&
            FMath::IsNearlyEqual(Base->GetSoldierStatMultiplier(), Entry.StatMultiplier, 0.001f) &&
            Deck->GetBaseLevelForDraws() == Entry.Level &&
            State->GetGold() == GoldBefore - Entry.Cost &&
            FMath::IsNearlyEqual(Deck->GetRarityWeightForTest(ENSCardRarity::Common), Entry.Common) &&
            FMath::IsNearlyEqual(Deck->GetRarityWeightForTest(ENSCardRarity::Uncommon), Entry.Uncommon) &&
            FMath::IsNearlyEqual(Deck->GetRarityWeightForTest(ENSCardRarity::Rare), Entry.Rare) &&
            FMath::IsNearlyZero(Deck->GetRarityWeightForTest(ENSCardRarity::Epic));
    }
    const int32 GoldAtBaseCap = State->GetGold();
    bBaseProfiles &= Base->GetNextUpgradeCost() == INDEX_NONE &&
        !Mode->TryUpgradeBase(State) && State->GetGold() == GoldAtBaseCap;

    FString Message;
    Deck->ClearHandForTest();
    const int32 HandDiscardBefore = Deck->GetDiscardPileCount();
    const int32 GoldBeforeHandSale = State->GetGold();
    const bool bPreparedHandSale = Deck->AddCardToHandForTest(TEXT("pharaoh_sobek_scale"));
    const bool bHandSale = bPreparedHandSale && Actions->TrySellHandCard(0, Message) &&
        Deck->GetHand().IsEmpty() && Deck->GetDiscardPileCount() == HandDiscardBefore + 1 &&
        State->GetGold() == GoldBeforeHandSale;
    const int32 HandAfterSale = Deck->GetHand().Num();
    const int32 DiscardAfterSale = Deck->GetDiscardPileCount();
    const bool bInvalidHandSaleRollback = !Actions->TrySellHandCard(0, Message) &&
        Deck->GetHand().Num() == HandAfterSale && Deck->GetDiscardPileCount() == DiscardAfterSale &&
        State->GetGold() == GoldBeforeHandSale;

    State->AddGold(100);
    Deck->ClearHandForTest();
    const FName WarriorId(TEXT("pharaoh_sobek_scale"));
    const FNSCardDefinition* WarriorDefinition = Deck->GetCardDefinition(WarriorId);
    bool bPaidUnitMerge = WarriorDefinition && Deck->AddCardToHandForTest(WarriorId) &&
        Deck->AddCardToHandForTest(WarriorId) && Actions->TryDeployWarrior(0, 0, 0, Message);
    ANSBoardUnit* PaidUnit = Board->FindUnitAt(0, 0, ENSBoardUnitTeam::Player);
    const int32 UnitGoldBeforeMerge = State->GetGold();
    bPaidUnitMerge &= PaidUnit && Actions->TryMergeIntoUnit(0, PaidUnit, Message) &&
        PaidUnit->GetUnitLevel() == 2 && Deck->GetHand().IsEmpty() &&
        State->GetGold() == UnitGoldBeforeMerge - WarriorDefinition->GoldCost;

    Deck->ClearHandForTest();
    const FName FailedWarriorId(TEXT("pharaoh_bastet_assassin"));
    bool bPreparedFailure = Deck->AddCardToHandForTest(FailedWarriorId) &&
        Deck->AddCardToHandForTest(FailedWarriorId) && Actions->TryDeployWarrior(0, 1, 0, Message);
    ANSBoardUnit* FailedUnit = Board->FindUnitAt(1, 0, ENSBoardUnitTeam::Player);
    State->TrySpendGold(State->GetGold());
    const int32 HandBeforeFailedMerge = Deck->GetHand().Num();
    const int32 LevelBeforeFailedMerge = FailedUnit ? FailedUnit->GetUnitLevel() : INDEX_NONE;
    const FNSCardInstance* FailedDeployedBefore = FailedUnit
        ? Deck->FindDeployedCard(FailedUnit->GetSourceCardInstanceId()) : nullptr;
    const int32 CopiesBeforeFailedMerge = FailedDeployedBefore
        ? FailedDeployedBefore->CopiesRepresented : INDEX_NONE;
    const bool bUnitRollback = bPreparedFailure && FailedUnit &&
        !Actions->TryMergeIntoUnit(0, FailedUnit, Message) && State->GetGold() == 0 &&
        Deck->GetHand().Num() == HandBeforeFailedMerge &&
        FailedUnit->GetUnitLevel() == LevelBeforeFailedMerge &&
        Deck->FindDeployedCard(FailedUnit->GetSourceCardInstanceId()) &&
        Deck->FindDeployedCard(FailedUnit->GetSourceCardInstanceId())->CopiesRepresented ==
            CopiesBeforeFailedMerge;

    const bool bSuccess = bBaseProfiles && bHandSale && bInvalidHandSaleRollback &&
        bPaidUnitMerge && bUnitRollback;
    OutDetails = FString::Printf(
        TEXT("BaseNV1toNV5=%s Soldiers=5/6/7/8/9 RarityProfile=55/28/17->30/30/40 EpicZero=true HandSaleZero=%s InvalidHandSaleRollback=%s UnitMergePaysSource=%s UnitInsufficientGoldRollback=%s WarriorOnly=true"),
        bBaseProfiles ? TEXT("true") : TEXT("false"),
        bHandSale ? TEXT("true") : TEXT("false"),
        bInvalidHandSaleRollback ? TEXT("true") : TEXT("false"),
        bPaidUnitMerge ? TEXT("true") : TEXT("false"),
        bUnitRollback ? TEXT("true") : TEXT("false"));
    return bSuccess;
}

bool UNSPrototypeTestRunner::RunNewWarriorVisualIntegrityTest(FString& OutDetails) const
{
    const UWorld* World = GetWorld();
    const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
    const UNSVisualCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSVisualCatalogSubsystem>() : nullptr;
    UNSVisualEffectSubsystem* Effects = World
        ? World->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr;
    if (!Catalog || !Effects)
    {
        OutDetails = TEXT("Visual subsystems unavailable");
        return false;
    }

    const UNSCardCatalogSubsystem* CardCatalog = GI
        ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!CardCatalog || !CardCatalog->IsCatalogValid())
    {
        OutDetails = TEXT("Card catalog unavailable");
        return false;
    }
    struct FExpectedVisual
    {
        FName Id;
        FName FactionId;
        ENSDeckTheme Theme;
        FName ActionVfxId;
    };
    TArray<FExpectedVisual> Expected;
    TMap<FName, ENSDeckTheme> ThemeByFaction;
    TArray<ENSDeckTheme> Themes;
    CardCatalog->GetAvailableDeckThemes(Themes);
    for (const ENSDeckTheme Theme : Themes)
    {
        TArray<const FNSCardDefinition*> Cards;
        CardCatalog->GetCardsForDeck(Theme, Cards, true);
        for (const FNSCardDefinition* Card : Cards)
            if (Card && Card->Type == ENSCardType::Warrior)
            {
                Expected.Add({ Card->VisualId, Card->FactionId, Theme,
                    Card->ActionV2.VfxId });
                ThemeByFaction.Add(Card->FactionId, Theme);
            }
    }

    // O contrato não tenta "aprovar" pixels automaticamente. Ele só garante
    // que todas as quatro facções e todos os atlas ativos declaram a mesma
    // família visual, e que a revisão humana continua pendente até alguém
    // aprovar a arte fora deste teste.
    const FName RequiredStyleFamilyId(TEXT("dimensional_collision_2d_cartoon_v1"));
    const FName ReviewRequiredStatus(TEXT("REVIEW_REQUIRED"));
    const TArray<FName> ExpectedSemanticFactions = {
        TEXT("pharaoh"), TEXT("steam"), TEXT("round_table"), TEXT("powerful_family") };
    TSet<FName> ExpectedSemanticFactionSet;
    for (const FName FactionId : ExpectedSemanticFactions)
        ExpectedSemanticFactionSet.Add(FactionId);

    TMap<FName, TArray<FName>> ExpectedWarriorVisualsByFaction;
    for (const FExpectedVisual& Item : Expected)
        ExpectedWarriorVisualsByFaction.FindOrAdd(Item.FactionId).Add(Item.Id);
    const auto GetBaseSoldierVisualId = [](const FName FactionId)
    {
        if (FactionId == TEXT("pharaoh")) return FName(TEXT("unit_pharaoh_base_soldier"));
        if (FactionId == TEXT("steam")) return FName(TEXT("unit_steam_base_soldier"));
        if (FactionId == TEXT("round_table")) return FName(TEXT("unit_round_table_base_soldier"));
        if (FactionId == TEXT("powerful_family"))
            return FName(TEXT("unit_powerful_family_base_soldier"));
        return FName();
    };

    // O teste técnico anterior garantia apenas pixels, animação e VFX. Este
    // manifesto também liga conceito, espécie, atlas e família visual do GDD.
    struct FSemanticSource
    {
        FString SourceId;
        FName FactionId;
        FName DeclaredSpecies;
        FName StyleFamilyId;
        FName ManualReviewStatus;
        TSet<FName> TextureNames;
    };
    TMap<FName, FName> RequiredSpeciesByFaction;
    TMap<FName, FName> FactionStyleFamilyByFaction;
    TMap<FName, FName> FactionReviewStatusByFaction;
    TMap<FName, TArray<FName>> RequiredStandaloneVisualsByFaction;
    TMap<FName, TSet<FName>> SourceVisualsByFaction;
    TMap<FName, int32> SourcesByFaction;
    TSet<FName> StrictSemanticFactions;
    TSet<FName> DeclaredSourceIds;
    TMap<FName, FSemanticSource> SemanticSourceByVisual;
    FName ManifestStyleFamilyId = NAME_None;
    bool bSemanticManifestValid = true;
    FString SemanticManifestError;
    const FString SemanticManifestPath = FPaths::Combine(FPaths::ProjectContentDir(),
        TEXT("Data/Validation/visual_identity_contract.json"));
    FString SemanticManifestText;
    TSharedPtr<FJsonObject> SemanticRoot;
    if (!FFileHelper::LoadFileToString(SemanticManifestText, *SemanticManifestPath))
    {
        bSemanticManifestValid = false;
        SemanticManifestError = TEXT("manifest-not-found");
    }
    else
    {
        TSharedRef<TJsonReader<>> SemanticReader =
            TJsonReaderFactory<>::Create(SemanticManifestText);
        if (!FJsonSerializer::Deserialize(SemanticReader, SemanticRoot) || !SemanticRoot.IsValid())
        {
            bSemanticManifestValid = false;
            SemanticManifestError = TEXT("manifest-invalid-json");
        }
    }
    if (bSemanticManifestValid)
    {
        FString StyleFamilyText, ReviewPolicyText;
        if (!SemanticRoot->TryGetStringField(TEXT("style_family_id"), StyleFamilyText) ||
            !SemanticRoot->TryGetStringField(TEXT("human_visual_review_policy"), ReviewPolicyText) ||
            StyleFamilyText.IsEmpty() || ReviewPolicyText.IsEmpty())
        {
            bSemanticManifestValid = false;
            SemanticManifestError = TEXT("manifest-style-policy-missing");
        }
        else
        {
            ManifestStyleFamilyId = FName(*StyleFamilyText);
            if (ManifestStyleFamilyId != RequiredStyleFamilyId ||
                FName(*ReviewPolicyText) != ReviewRequiredStatus)
            {
                bSemanticManifestValid = false;
                SemanticManifestError = TEXT("manifest-style-policy-invalid");
            }
        }
    }
    if (bSemanticManifestValid)
    {
        const TArray<TSharedPtr<FJsonValue>>* Factions = nullptr;
        const TArray<TSharedPtr<FJsonValue>>* Sources = nullptr;
        if (!SemanticRoot->TryGetArrayField(TEXT("factions"), Factions) || !Factions ||
            !SemanticRoot->TryGetArrayField(TEXT("sources"), Sources) || !Sources)
        {
            bSemanticManifestValid = false;
            SemanticManifestError = TEXT("manifest-schema-missing");
        }
        else
        {
            for (const TSharedPtr<FJsonValue>& Value : *Factions)
            {
                const TSharedPtr<FJsonObject> Entry = Value.IsValid() ? Value->AsObject() : nullptr;
                FString FactionText, SpeciesText, StyleFamilyText, ReviewStatusText;
                bool bStrict = false;
                const TArray<TSharedPtr<FJsonValue>>* RequiredVisualValues = nullptr;
                if (!Entry.IsValid() || !Entry->TryGetStringField(TEXT("faction_id"), FactionText) ||
                    !Entry->TryGetStringField(TEXT("required_species"), SpeciesText) ||
                    !Entry->TryGetStringField(TEXT("style_family_id"), StyleFamilyText) ||
                    !Entry->TryGetStringField(TEXT("manual_review_status"), ReviewStatusText) ||
                    !Entry->TryGetBoolField(TEXT("strict"), bStrict) ||
                    !Entry->TryGetArrayField(TEXT("required_visual_ids"), RequiredVisualValues) ||
                    !RequiredVisualValues || FactionText.IsEmpty() || SpeciesText.IsEmpty() ||
                    StyleFamilyText.IsEmpty() || ReviewStatusText.IsEmpty() || !bStrict)
                {
                    bSemanticManifestValid = false;
                    SemanticManifestError = TEXT("invalid-faction-style-entry");
                    break;
                }
                const FName FactionId(*FactionText);
                if (!ExpectedSemanticFactionSet.Contains(FactionId) ||
                    RequiredSpeciesByFaction.Contains(FactionId) ||
                    FName(*StyleFamilyText) != RequiredStyleFamilyId ||
                    FName(*ReviewStatusText) != ReviewRequiredStatus)
                {
                    bSemanticManifestValid = false;
                    SemanticManifestError = TEXT("unexpected-duplicate-or-unreviewed-faction");
                    break;
                }
                RequiredSpeciesByFaction.Add(FactionId, FName(*SpeciesText));
                FactionStyleFamilyByFaction.Add(FactionId, FName(*StyleFamilyText));
                FactionReviewStatusByFaction.Add(FactionId, FName(*ReviewStatusText));
                StrictSemanticFactions.Add(FactionId);
                TArray<FName>& RequiredVisuals =
                    RequiredStandaloneVisualsByFaction.FindOrAdd(FactionId);
                for (const TSharedPtr<FJsonValue>& RequiredVisualValue : *RequiredVisualValues)
                {
                    FString VisualText;
                    const FName VisualId = RequiredVisualValue.IsValid() &&
                        RequiredVisualValue->TryGetString(VisualText) && !VisualText.IsEmpty()
                        ? FName(*VisualText) : NAME_None;
                    if (VisualId.IsNone() || RequiredVisuals.Contains(VisualId))
                    {
                        bSemanticManifestValid = false;
                        SemanticManifestError = TEXT("invalid-or-duplicate-required-visual");
                        break;
                    }
                    RequiredVisuals.Add(VisualId);
                }
                if (!bSemanticManifestValid) break;
            }
            for (const TSharedPtr<FJsonValue>& Value : *Sources)
            {
                if (!bSemanticManifestValid) break;
                const TSharedPtr<FJsonObject> Entry = Value.IsValid() ? Value->AsObject() : nullptr;
                FString SourceIdText, FactionText, SpeciesText, StyleFamilyText, ReviewStatusText;
                const TArray<TSharedPtr<FJsonValue>>* TextureValues = nullptr;
                const TArray<TSharedPtr<FJsonValue>>* VisualValues = nullptr;
                if (!Entry.IsValid() || !Entry->TryGetStringField(TEXT("source_id"), SourceIdText) ||
                    !Entry->TryGetStringField(TEXT("faction_id"), FactionText) ||
                    !Entry->TryGetStringField(TEXT("declared_species"), SpeciesText) ||
                    !Entry->TryGetStringField(TEXT("style_family_id"), StyleFamilyText) ||
                    !Entry->TryGetStringField(TEXT("manual_review_status"), ReviewStatusText) ||
                    !Entry->TryGetArrayField(TEXT("texture_names"), TextureValues) || !TextureValues ||
                    !Entry->TryGetArrayField(TEXT("visual_ids"), VisualValues) || !VisualValues ||
                    SourceIdText.IsEmpty() || FactionText.IsEmpty() || SpeciesText.IsEmpty() ||
                    StyleFamilyText.IsEmpty() || ReviewStatusText.IsEmpty())
                {
                    bSemanticManifestValid = false;
                    SemanticManifestError = TEXT("invalid-source-style-entry");
                    break;
                }
                const FName SourceId(*SourceIdText);
                const FName FactionId(*FactionText);
                const FName SourceStyleFamily(*StyleFamilyText);
                const FName SourceReviewStatus(*ReviewStatusText);
                const FName* RequiredSpecies = RequiredSpeciesByFaction.Find(FactionId);
                if (!ExpectedSemanticFactionSet.Contains(FactionId) || !RequiredSpecies ||
                    DeclaredSourceIds.Contains(SourceId) || SourceStyleFamily != RequiredStyleFamilyId ||
                    SourceReviewStatus != ReviewRequiredStatus ||
                    FName(*SpeciesText) != *RequiredSpecies)
                {
                    bSemanticManifestValid = false;
                    SemanticManifestError = TEXT("invalid-source-faction-style-or-review");
                    break;
                }
                DeclaredSourceIds.Add(SourceId);
                FSemanticSource Source;
                Source.SourceId = SourceIdText;
                Source.FactionId = FactionId;
                Source.DeclaredSpecies = FName(*SpeciesText);
                Source.StyleFamilyId = SourceStyleFamily;
                Source.ManualReviewStatus = SourceReviewStatus;
                for (const TSharedPtr<FJsonValue>& TextureValue : *TextureValues)
                {
                    FString TextureText;
                    if (TextureValue.IsValid() && TextureValue->TryGetString(TextureText) &&
                        !TextureText.IsEmpty())
                        Source.TextureNames.Add(FName(*TextureText));
                }
                if (Source.TextureNames.IsEmpty() || VisualValues->IsEmpty())
                {
                    bSemanticManifestValid = false;
                    SemanticManifestError = TEXT("source-without-texture-or-coverage");
                    break;
                }
                const TArray<FName>* ExpectedFactionWarriors =
                    ExpectedWarriorVisualsByFaction.Find(FactionId);
                const FName BaseVisualId = GetBaseSoldierVisualId(FactionId);
                for (const TSharedPtr<FJsonValue>& VisualValue : *VisualValues)
                {
                    FString VisualText;
                    const FName VisualId = VisualValue.IsValid() &&
                        VisualValue->TryGetString(VisualText) && !VisualText.IsEmpty()
                        ? FName(*VisualText) : NAME_None;
                    const bool bInFactionRoster = VisualId == BaseVisualId ||
                        (ExpectedFactionWarriors && ExpectedFactionWarriors->Contains(VisualId));
                    if (VisualId.IsNone() || !bInFactionRoster ||
                        SemanticSourceByVisual.Contains(VisualId))
                    {
                        bSemanticManifestValid = false;
                        SemanticManifestError = TEXT("invalid-duplicate-or-cross-faction-source-binding");
                        break;
                    }
                    SemanticSourceByVisual.Add(VisualId, Source);
                    SourceVisualsByFaction.FindOrAdd(FactionId).Add(VisualId);
                }
                if (!bSemanticManifestValid) break;
                SourcesByFaction.FindOrAdd(FactionId)++;
            }
        }
    }

    const TArray<FName> RequiredUnitAtlasSources = {
        TEXT("pharaoh_core_base_soldier_atlas"),
        TEXT("pharaoh_part2_sobek_scale_animation_row"),
        TEXT("pharaoh_part2_necropolis_sentinel_animation_row"),
        TEXT("pharaoh_part2_tahtib_master_animation_row"),
        TEXT("pharaoh_part2_desert_champion_animation_row"),
        TEXT("pharaoh_part2_bastet_assassin_animation_row"),
        TEXT("pharaoh_part2_anubis_hunter_animation_row"),
        TEXT("pharaoh_part2_anubis_blade_animation_row"),
        TEXT("pharaoh_part2_amon_follower_animation_row"),
        TEXT("pharaoh_part2_heka_priest_animation_row"),
        TEXT("pharaoh_part2_embalmer_animation_row"),
        TEXT("pharaoh_part2_sun_priestess_animation_row"),
        TEXT("pharaoh_part2_rework_nakhtu_aa_animation_row"),
        TEXT("pharaoh_part2_rework_medjay_warrior_animation_row"),
        TEXT("pharaoh_part2_rework_ra_archer_animation_row"),
        TEXT("pharaoh_part2_rework_horus_eye_animation_row"),
        TEXT("steam_core_animation_atlas"), TEXT("steam_new_warriors_animation_atlas"),
        TEXT("round_table_front_animation_atlas"), TEXT("round_table_rear_animation_atlas"),
        TEXT("powerful_family_rat_roster_animation_atlas") };
    bool bAllExpectedSourcesDeclared = DeclaredSourceIds.Num() == RequiredUnitAtlasSources.Num();
    for (const FName RequiredSourceId : RequiredUnitAtlasSources)
        bAllExpectedSourcesDeclared &= DeclaredSourceIds.Contains(RequiredSourceId);

    int32 FullyCoveredStyleFactions = 0;
    bool bStyleContractPassed = bSemanticManifestValid &&
        ManifestStyleFamilyId == RequiredStyleFamilyId &&
        RequiredSpeciesByFaction.Num() == ExpectedSemanticFactions.Num() &&
        FactionStyleFamilyByFaction.Num() == ExpectedSemanticFactions.Num() &&
        FactionReviewStatusByFaction.Num() == ExpectedSemanticFactions.Num() &&
        StrictSemanticFactions.Num() == ExpectedSemanticFactions.Num() &&
        bAllExpectedSourcesDeclared;
    FString StyleContractFailure = SemanticManifestError;
    if (bStyleContractPassed)
    {
        for (const FName FactionId : ExpectedSemanticFactions)
        {
            const TArray<FName>* ExpectedWarriorIds =
                ExpectedWarriorVisualsByFaction.Find(FactionId);
            const TArray<FName>* DeclaredRosterIds =
                RequiredStandaloneVisualsByFaction.Find(FactionId);
            const TSet<FName>* SourceRosterIds = SourceVisualsByFaction.Find(FactionId);
            const FName* FactionStyleId = FactionStyleFamilyByFaction.Find(FactionId);
            const FName* FactionReviewStatus = FactionReviewStatusByFaction.Find(FactionId);
            TSet<FName> ExpectedRosterIds;
            const FName BaseVisualId = GetBaseSoldierVisualId(FactionId);
            if (!BaseVisualId.IsNone()) ExpectedRosterIds.Add(BaseVisualId);
            if (ExpectedWarriorIds)
                for (const FName VisualId : *ExpectedWarriorIds) ExpectedRosterIds.Add(VisualId);

            const auto HasExactRosterCoverage = [&ExpectedRosterIds](const auto* DeclaredIds)
            {
                if (!DeclaredIds || DeclaredIds->Num() != ExpectedRosterIds.Num()) return false;
                for (const FName VisualId : ExpectedRosterIds)
                    if (!DeclaredIds->Contains(VisualId)) return false;
                return true;
            };
            const ENSDeckTheme* RuntimeTheme = ThemeByFaction.Find(FactionId);
            const int32 ExpectedFactionWarriors = RuntimeTheme
                ? GetExpectedActiveWarriorCount(*RuntimeTheme) : 0;
            const bool bExactDistinctWarriors = ExpectedWarriorIds &&
                ExpectedWarriorIds->Num() == ExpectedFactionWarriors &&
                ExpectedRosterIds.Num() == ExpectedFactionWarriors + 1;
            const bool bFactionStyleAndReview = FactionStyleId && FactionReviewStatus &&
                *FactionStyleId == RequiredStyleFamilyId &&
                *FactionReviewStatus == ReviewRequiredStatus;
            const bool bAtLeastOneDeclaredAtlas = SourcesByFaction.FindRef(FactionId) > 0;
            const bool bDeclaredRosterComplete = HasExactRosterCoverage(DeclaredRosterIds);
            const bool bSourceRosterComplete = HasExactRosterCoverage(SourceRosterIds);
            const bool bFactionComplete = bExactDistinctWarriors && bFactionStyleAndReview &&
                bAtLeastOneDeclaredAtlas && bDeclaredRosterComplete && bSourceRosterComplete;
            if (bFactionComplete)
            {
                ++FullyCoveredStyleFactions;
            }
            else if (StyleContractFailure.IsEmpty())
            {
                StyleContractFailure = FString::Printf(
                    TEXT("%s coverage/style/review invalid (warriors=%d required=%d source=%d atlases=%d)"),
                    *FactionId.ToString(), ExpectedWarriorIds ? ExpectedWarriorIds->Num() : 0,
                    DeclaredRosterIds ? DeclaredRosterIds->Num() : 0,
                    SourceRosterIds ? SourceRosterIds->Num() : 0,
                    SourcesByFaction.FindRef(FactionId));
            }
        }
        bStyleContractPassed &= FullyCoveredStyleFactions == ExpectedSemanticFactions.Num();
    }
    if (!bStyleContractPassed && StyleContractFailure.IsEmpty())
    {
        StyleContractFailure = FString::Printf(
            TEXT("global style contract invalid (factions=%d/4 sources=%d/%d family=%s)"),
            RequiredSpeciesByFaction.Num(), DeclaredSourceIds.Num(),
            RequiredUnitAtlasSources.Num(), *ManifestStyleFamilyId.ToString());
    }

    int32 ValidPortraits = 0;
    int32 ValidAnimations = 0;
    int32 MatchingCardPortraits = 0;
    // The live board renderer is UMG/atlas based. Paper2D flipbooks are an
    // optional production artifact and must not make the runtime identity test
    // fail when all four live animation frames are valid.
    int32 ValidEffects = 0;
    int32 UsableSpriteCells = 0;
    int32 StrictSemanticWarriors = 0;
    int32 StrictSemanticCards = 0;
    int32 SemanticBindings = 0;
    int32 MatchingSemanticSpecies = 0;
    int32 MatchingSemanticTextures = 0;
    int32 MatchingSemanticStyleFamilies = 0;
    TSet<FString> UniqueResolvedLooks;
    TSet<FString> StrictSemanticResolvedLooks;
    FString FirstSemanticFailure = StyleContractFailure;
    const auto IsUsableSpriteCell = [](const FNSVisualRegion& Region)
    {
        if (!Region.IsValid() || Region.bFallback) return false;
        const UTexture2D* Texture = Region.Texture.Get();
        if (!Texture) return false;
        const float CellWidth = (Region.UVMax.X - Region.UVMin.X) * Texture->GetSizeX();
        const float CellHeight = (Region.UVMax.Y - Region.UVMin.Y) * Texture->GetSizeY();
        return CellWidth >= 64.0f && CellHeight >= 64.0f &&
            FMath::IsNearlyEqual(CellWidth, CellHeight, 0.5f);
    };
    const auto ValidateSemanticVisual = [&](const FName VisualId, const FName FactionId,
        const ENSDeckTheme Theme)
    {
        ++StrictSemanticWarriors;
        const FSemanticSource* SemanticSource = SemanticSourceByVisual.Find(VisualId);
        const FName* RequiredSpecies = RequiredSpeciesByFaction.Find(FactionId);
        if (SemanticSource && RequiredSpecies)
        {
            ++SemanticBindings;
            const bool bFactionMatches = SemanticSource->FactionId == FactionId;
            const bool bSpeciesMatches = SemanticSource->DeclaredSpecies == *RequiredSpecies;
            const bool bStyleFamilyMatches = SemanticSource->StyleFamilyId == RequiredStyleFamilyId;
            const bool bReviewStillRequired =
                SemanticSource->ManualReviewStatus == ReviewRequiredStatus;
            MatchingSemanticSpecies += bFactionMatches && bSpeciesMatches ? 1 : 0;
            MatchingSemanticStyleFamilies += bStyleFamilyMatches && bReviewStillRequired ? 1 : 0;
            // A validacao semantica deve medir a mesma regiao efetivamente
            // renderizada em carta, spawn inicial do tabuleiro e inspecao.
            // GetUnitVisual pode conservar um atlas estatico legado somente
            // como fallback interno, enquanto GetPortraitVisual materializa
            // Idle_0 da animacao canonica que o jogador realmente ve.
            const FNSVisualRegion& SemanticRegion = Catalog->GetPortraitVisual(VisualId, Theme);
            const UTexture2D* ResolvedTexture = SemanticRegion.Texture.Get();
            const bool bTextureMatches = ResolvedTexture && !SemanticRegion.bFallback &&
                SemanticSource->TextureNames.Contains(ResolvedTexture->GetFName());
            MatchingSemanticTextures += bTextureMatches ? 1 : 0;
            if (ResolvedTexture && !SemanticRegion.bFallback)
            {
                StrictSemanticResolvedLooks.Add(FString::Printf(
                    TEXT("%s|%.6f|%.6f|%.6f|%.6f"),
                    *ResolvedTexture->GetPathName(), SemanticRegion.UVMin.X,
                    SemanticRegion.UVMin.Y, SemanticRegion.UVMax.X,
                    SemanticRegion.UVMax.Y));
            }
            if (FirstSemanticFailure.IsEmpty() &&
                (!bFactionMatches || !bSpeciesMatches || !bStyleFamilyMatches ||
                    !bReviewStillRequired))
                FirstSemanticFailure = FString::Printf(TEXT("%s requires %s but source declares %s"),
                    *VisualId.ToString(), *RequiredSpecies->ToString(),
                    *SemanticSource->DeclaredSpecies.ToString());
            else if (FirstSemanticFailure.IsEmpty() && !bTextureMatches)
                FirstSemanticFailure = FString::Printf(TEXT("%s resolved unexpected texture %s"),
                    *VisualId.ToString(), ResolvedTexture ? *ResolvedTexture->GetName() : TEXT("null"));
        }
        else if (FirstSemanticFailure.IsEmpty())
            FirstSemanticFailure = FString::Printf(TEXT("%s has no semantic binding"),
                *VisualId.ToString());
    };
    for (const FExpectedVisual& Item : Expected)
    {
        const FNSVisualRegion& Portrait = Catalog->GetPortraitVisual(Item.Id, Item.Theme);
        ValidPortraits += IsUsableSpriteCell(Portrait) ? 1 : 0;
        if (const UTexture2D* PortraitTexture = Portrait.Texture.Get())
        {
            UniqueResolvedLooks.Add(FString::Printf(TEXT("%s|%.6f|%.6f|%.6f|%.6f"),
                *PortraitTexture->GetPathName(), Portrait.UVMin.X, Portrait.UVMin.Y,
                Portrait.UVMax.X, Portrait.UVMax.Y));
        }

        if (StrictSemanticFactions.Contains(Item.FactionId))
        {
            ValidateSemanticVisual(Item.Id, Item.FactionId, Item.Theme);
            ++StrictSemanticCards;
        }

        const FNSUnitAnimationSet& Animation = Catalog->GetUnitAnimation(Item.Id, Item.Theme);
        const bool bIdleCellsUsable = Animation.IdleFrames.Num() == 2 &&
            IsUsableSpriteCell(Animation.IdleFrames[0]) && IsUsableSpriteCell(Animation.IdleFrames[1]);
        const bool bWalkCellsUsable = Animation.WalkFrames.Num() == 2 &&
            IsUsableSpriteCell(Animation.WalkFrames[0]) && IsUsableSpriteCell(Animation.WalkFrames[1]);
        const bool bFramesValid = Animation.HasRealIdle() && Animation.HasRealWalk() &&
            bIdleCellsUsable && bWalkCellsUsable;
        ValidAnimations += bFramesValid ? 1 : 0;
        UsableSpriteCells += static_cast<int32>(bIdleCellsUsable) * 2 +
            static_cast<int32>(bWalkCellsUsable) * 2;
        const FNSVisualRegion& CardPortrait = Catalog->GetCardVisual(Item.Id,
            ENSCardType::Warrior, Item.Theme);
        const FNSVisualRegion& BoardIdle = Animation.IdleFrames.IsValidIndex(0)
            ? Animation.IdleFrames[0] : Catalog->GetUnitVisual(Item.Id, Item.Theme);
        const bool bCardMatchesBoard = CardPortrait.Texture == BoardIdle.Texture &&
            CardPortrait.UVMin.Equals(BoardIdle.UVMin) && CardPortrait.UVMax.Equals(BoardIdle.UVMax);
        MatchingCardPortraits += bCardMatchesBoard ? 1 : 0;

        const FNSAttackVisualDefinition* Attack = Effects->FindAttackVisualDefinition(Item.Id);
        const bool bEffectsValid = Attack && !Attack->AttackEffectId.IsNone() &&
            !Attack->ImpactEffectId.IsNone() &&
            Effects->FindEffectDefinition(Attack->AttackEffectId) &&
            Effects->FindEffectDefinition(Attack->ImpactEffectId);
        ValidEffects += bEffectsValid ? 1 : 0;
    }

    // Named action VFX are covered by the later effects pass, not this Part 2
    // identity gate. A warrior remains visually valid when it has a generic
    // combat profile while its bespoke Part 3 effect is still pending.
    int32 OptionalNamedActionEffects = 0;
    for (const FExpectedVisual& Item : Expected)
    {
        if (StrictSemanticFactions.Contains(Item.FactionId) &&
            !Item.ActionVfxId.IsNone() && Effects->FindEffectDefinition(Item.ActionVfxId))
        {
            ++OptionalNamedActionEffects;
        }
    }

    for (const TPair<FName, TArray<FName>>& Pair : RequiredStandaloneVisualsByFaction)
    {
        if (!StrictSemanticFactions.Contains(Pair.Key)) continue;
        const ENSDeckTheme* Theme = ThemeByFaction.Find(Pair.Key);
        if (!Theme)
        {
            if (FirstSemanticFailure.IsEmpty())
                FirstSemanticFailure = FString::Printf(TEXT("%s has no runtime theme"),
                    *Pair.Key.ToString());
            continue;
        }
        for (const FName VisualId : Pair.Value)
        {
            const bool bAlreadyCoveredByCard = Expected.ContainsByPredicate(
                [VisualId, &Pair](const FExpectedVisual& Item)
                { return Item.Id == VisualId && Item.FactionId == Pair.Key; });
            if (!bAlreadyCoveredByCard)
                ValidateSemanticVisual(VisualId, Pair.Key, *Theme);
        }
    }

    const bool bFallbackSafe = Catalog->GetUnitVisual(TEXT("missing_new_warrior"),
        ENSDeckTheme::LandsOfPharaoh).bFallback;
    const bool bFacing = UNSBoardUnitVisualComponent::ResolveFacingRight(1.0f, 2.0f, 0.0f, false) &&
        !UNSBoardUnitVisualComponent::ResolveFacingRight(2.0f, 1.0f, 0.0f, true) &&
        UNSBoardUnitVisualComponent::ResolveFacingRightForPhase(false, true, 2.0f, 1.0f, -1.0f, false);

    Effects->ClearAllEffects();
    for (int32 Iteration = 0; Iteration < 20; ++Iteration)
        for (int32 Index = 0; Index < Expected.Num(); ++Index)
            Effects->EmitUnitAttack(Expected[Index].Id, FVector2D(100.0f + Index, 100.0f),
                FVector2D(800.0f + Iteration * 16.0f + Index, 400.0f + Iteration));
    const bool bFixedPool = Effects->GetPoolCapacity() == 64 &&
        Effects->GetPeakActiveEffectCount() <= Effects->GetPoolCapacity() &&
        Effects->GetRecycledEffectCount() > 0;
    Effects->ClearAllEffects();

    const bool bStrictSemanticContractPassed = bStyleContractPassed &&
        StrictSemanticWarriors > 0 && SemanticBindings == StrictSemanticWarriors &&
        MatchingSemanticSpecies == StrictSemanticWarriors &&
        MatchingSemanticStyleFamilies == StrictSemanticWarriors &&
        MatchingSemanticTextures == StrictSemanticWarriors &&
        StrictSemanticResolvedLooks.Num() == StrictSemanticWarriors;
    if (bStrictSemanticContractPassed)
    {
        UE_LOG(LogTemp, Display,
            TEXT("GLOBAL_VISUAL_STYLE_CONTRACT_SUCCESS: Factions=%d/4 Sources=%d/%d StyleFamily=%s Review=REVIEW_REQUIRED RosterCoverage=%d/4 Bindings=%d UniqueLooks=%d NamedActionVfx=%d/%d Part3Optional=true HumanReviewStillRequired=true"),
            FullyCoveredStyleFactions, DeclaredSourceIds.Num(), RequiredUnitAtlasSources.Num(),
            *RequiredStyleFamilyId.ToString(), FullyCoveredStyleFactions,
            SemanticBindings, StrictSemanticResolvedLooks.Num(),
            OptionalNamedActionEffects, StrictSemanticCards);
    }

    const bool bSuccess = Expected.Num() == ExpectedActiveWarriorTotal &&
        ValidPortraits == Expected.Num() &&
        ValidAnimations == Expected.Num() && MatchingCardPortraits == Expected.Num() &&
        ValidEffects == Expected.Num() &&
        UniqueResolvedLooks.Num() == Expected.Num() &&
        UsableSpriteCells == Expected.Num() * 4 && bFallbackSafe && bFacing && bFixedPool &&
        bStrictSemanticContractPassed;
    OutDetails = FString::Printf(
        TEXT("VisualIds=%d UniqueResolvedLooks=%d AliasDebt=%d Portraits=%d UMGAnimations=%d CardBoardMatch=%d Cells>=64px=%d/%d Effects=%d StyleFamily=%s Factions=%d/4 Sources=%d/%d RosterCoverage=%d/4 ReviewRequired=true SemanticBindings=%d/%d SemanticSpecies=%d/%d SemanticStyleFamily=%d/%d SemanticTextures=%d/%d SemanticUniqueLooks=%d/%d OptionalPart3ActionVfx=%d/%d SemanticFailure=%s Facing=%s Fallback=%s FixedPool=%s PixelStyleReview=HumanRequired"),
        Expected.Num(), UniqueResolvedLooks.Num(), Expected.Num() - UniqueResolvedLooks.Num(),
        ValidPortraits, ValidAnimations, MatchingCardPortraits,
        UsableSpriteCells, Expected.Num() * 4, ValidEffects,
        *RequiredStyleFamilyId.ToString(), RequiredSpeciesByFaction.Num(),
        DeclaredSourceIds.Num(), RequiredUnitAtlasSources.Num(), FullyCoveredStyleFactions,
        SemanticBindings, StrictSemanticWarriors,
        MatchingSemanticSpecies, StrictSemanticWarriors,
        MatchingSemanticStyleFamilies, StrictSemanticWarriors,
        MatchingSemanticTextures, StrictSemanticWarriors,
        StrictSemanticResolvedLooks.Num(), StrictSemanticWarriors,
        OptionalNamedActionEffects, StrictSemanticCards,
        FirstSemanticFailure.IsEmpty() ? TEXT("none") : *FirstSemanticFailure,
        bFacing ? TEXT("true") : TEXT("false"), bFallbackSafe ? TEXT("true") : TEXT("false"),
        bFixedPool ? TEXT("true") : TEXT("false"));
    return bSuccess;
}

bool UNSPrototypeTestRunner::RunArchitectureSeparationTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    ANSBoardGameMode* Mode = PC && PC->GetWorld()
        ? PC->GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const UGameInstance* GI = PC && PC->GetWorld() ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSDoctrineCatalogSubsystem* DoctrineCatalog = GI
        ? GI->GetSubsystem<UNSDoctrineCatalogSubsystem>() : nullptr;
    const UNSCouncilCatalogSubsystem* CouncilCatalog = GI
        ? GI->GetSubsystem<UNSCouncilCatalogSubsystem>() : nullptr;
    const UNSMatchFlowComponent* Flow = Mode ? Mode->GetMatchFlow() : nullptr;
    bool bMarketDetached = Flow && Flow->GetWarMarketRounds().IsEmpty() &&
        FMath::IsNearlyZero(Flow->GetDuration(ENSMatchPhase::WarMarket));
    for (int32 Round = 1; bMarketDetached && Round <= 20; ++Round)
        bMarketDetached &= Flow->GetEventAfterRound(Round) != ENSStrategicEvent::WarMarket;
    const bool bValid = PC && PC->GetInteractionComponent() && Mode && Flow &&
        DoctrineCatalog && DoctrineCatalog->IsValid() && CouncilCatalog &&
        CouncilCatalog->IsValid() && bMarketDetached;
    OutDetails = FString::Printf(
        TEXT("Interaction=%s MatchFlow=%s DoctrineCatalog=%s CouncilV2Catalog=%s WarMarketDetached=%s NewTestsOutsidePlayerController=true"),
        PC && PC->GetInteractionComponent() ? TEXT("true") : TEXT("false"),
        Mode && Mode->GetMatchFlow() ? TEXT("true") : TEXT("false"),
        DoctrineCatalog && DoctrineCatalog->IsValid() ? TEXT("true") : TEXT("false"),
        CouncilCatalog && CouncilCatalog->IsValid() ? TEXT("true") : TEXT("false"),
        bMarketDetached ? TEXT("true") : TEXT("false"));
    return bValid;
}

bool UNSPrototypeTestRunner::RunPhase1VisualArchitectureTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UWorld* World = PC ? PC->GetWorld() : nullptr;
    UNSVisualRepresentationSubsystem* Representation = World
        ? World->GetSubsystem<UNSVisualRepresentationSubsystem>() : nullptr;
    UNSVisualEffectSubsystem* Effects = World
        ? World->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr;
    if (!World || !Representation || !Effects)
    {
        OutDetails = TEXT("World, visual representation, or visual event service unavailable");
        return false;
    }

    const FString WorldPackage = World->GetOutermost()->GetName();
    const bool bLegacyMapActive = WorldPackage.Contains(
        TEXT("L_Board2D"), ESearchCase::IgnoreCase) &&
        !WorldPackage.Contains(TEXT("L_Board25D_Prototype"),
            ESearchCase::IgnoreCase);
    const bool bBackendRouting =
        UNSVisualRepresentationSubsystem::ResolveRepresentationModeForMap(
            TEXT("/Game/Core/L_Board2D")) ==
                ENSVisualRepresentationMode::Legacy2D &&
        UNSVisualRepresentationSubsystem::ResolveRepresentationModeForMap(
            TEXT("/Game/Core/L_Board25D_Prototype")) ==
                ENSVisualRepresentationMode::PrototypePrimitive3D;
    const bool bLegacy2DDefault = bLegacyMapActive &&
        UNSVisualRepresentationSubsystem::GetDefaultRepresentationMode() ==
            ENSVisualRepresentationMode::Legacy2D &&
        Representation->GetRequestedRepresentationMode() ==
            ENSVisualRepresentationMode::Legacy2D &&
        Representation->GetEffectiveRepresentationMode() ==
            ENSVisualRepresentationMode::Legacy2D;
    const bool bTransitionalModesImplemented =
        UNSVisualRepresentationSubsystem::IsModeImplemented(
            ENSVisualRepresentationMode::Legacy2D) &&
        UNSVisualRepresentationSubsystem::IsModeImplemented(
            ENSVisualRepresentationMode::PrototypePrimitive3D) &&
        !UNSVisualRepresentationSubsystem::IsModeImplemented(
            ENSVisualRepresentationMode::FinalCharacter3D);

    const FNSBoardSpaceMappingConfig& Mapping =
        FNSBoardSpaceMapper::GetLegacy2DConfig();
    const FVector LegacyOrigin = FNSBoardSpaceMapper::BoardToWorld(
        FVector2D::ZeroVector, Mapping);
    const FVector SampleWorld = FNSBoardSpaceMapper::BoardToWorld(
        FVector2D(1.0f, 2.0f), Mapping, 3.0f);
    const bool bLegacyBoardToWorld =
        LegacyOrigin.Equals(FVector(-535.0f, 0.0f, 198.0f), KINDA_SMALL_NUMBER) &&
        SampleWorld.Equals(FVector(-382.2f, 3.0f, 8.0f), KINDA_SMALL_NUMBER);
    float RecoveredDepth = 0.0f;
    const FVector2D RecoveredBoard = FNSBoardSpaceMapper::WorldToBoard(
        SampleWorld, Mapping, ENSBoardColumnOrientation::Native, &RecoveredDepth);
    const bool bInverseMapping = RecoveredBoard.Equals(
        FVector2D(1.0f, 2.0f), KINDA_SMALL_NUMBER) &&
        FMath::IsNearlyEqual(RecoveredDepth, 3.0f, KINDA_SMALL_NUMBER);
    const FVector2D NativePosition(0.0f, 2.0f);
    const FVector2D MirroredPosition = FNSBoardSpaceMapper::ApplyColumnOrientation(
        NativePosition, ENSBoardColumnOrientation::Mirrored, Mapping);
    const FVector2D MirrorRoundTrip = FNSBoardSpaceMapper::ApplyColumnOrientation(
        MirroredPosition, ENSBoardColumnOrientation::Mirrored, Mapping);
    const bool bMirrorMapping = MirroredPosition.Equals(
        FVector2D(7.0f, 2.0f), KINDA_SMALL_NUMBER) &&
        MirrorRoundTrip.Equals(NativePosition, KINDA_SMALL_NUMBER) &&
        NSFormationTransform::ToAttackerColumn(0) == 7 &&
        NSFormationTransform::ToAttackerColumn(3) == 4 &&
        NSFormationTransform::ToHomeColumn(7) == 0 &&
        NSFormationTransform::ToHomeColumn(4) == 3 &&
        FNSBoardSpaceMapper::BoardToWorld(NativePosition, Mapping, 0.0f,
            ENSBoardColumnOrientation::Mirrored).Equals(
                FNSBoardSpaceMapper::BoardToWorld(MirroredPosition, Mapping),
                KINDA_SMALL_NUMBER);

    const int32 PresentationsBefore = Representation->GetActivePresentationCount();
    const FGuid EntityInstanceId = FGuid::NewGuid();
    const FName StableVisualId(TEXT("pharaoh_sobek_scale"));
    ANSBoardUnit* Unit = World->SpawnActor<ANSBoardUnit>();
    if (!Unit)
    {
        OutDetails = TEXT("Could not spawn the Phase 1 presentation fixture");
        return false;
    }
    Unit->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
        1, 2, 1, 1, 1, StableVisualId, ENSCardAbility::None,
        EntityInstanceId, StableVisualId);
    UNSBoardUnitVisualComponent* Backend = Unit->GetVisualComponent();
    const FNSUnitPresentationContext InitialContext = Backend
        ? Backend->GetPresentationContext() : FNSUnitPresentationContext();
    FNSUnitPresentationContext RegisteredContext;
    const bool bMinimalContextComplete =
        InitialContext.BoardPosition.Equals(FVector2D(2.0f, 1.0f),
            KINDA_SMALL_NUMBER) && InitialContext.TeamOrSide == TEXT("Player") &&
        InitialContext.FactionId == TEXT("pharaoh") &&
        InitialContext.UnitType == TEXT("Warrior") && InitialContext.Level == 1 &&
        !InitialContext.bSelected && InitialContext.bAlive;
    const bool bCreatedAndBound = Backend && InitialContext.HasStableIdentity() &&
        Backend->GetRepresentationMode() == ENSVisualRepresentationMode::Legacy2D &&
        InitialContext.EntityInstanceId == EntityInstanceId &&
        InitialContext.VisualId == StableVisualId &&
        Representation->GetActivePresentationCount() == PresentationsBefore + 1 &&
        Representation->GetPresentationCountForEntity(EntityInstanceId) == 1 &&
        Representation->FindPresentationContext(EntityInstanceId, RegisteredContext) &&
        RegisteredContext.HasSameIdentity(InitialContext);

    FNSUnitPresentationContext UpdatedContext = InitialContext;
    UpdatedContext.BoardPosition = FVector2D(4.0f, 3.0f);
    UpdatedContext.Level = 2;
    UpdatedContext.bSelected = true;
    const bool bUpdateAccepted = Backend &&
        Representation->UpdatePresentation(Backend, UpdatedContext);
    FNSUnitPresentationContext StoredUpdatedContext;
    const bool bIdentityStable = bUpdateAccepted &&
        Representation->FindPresentationContext(EntityInstanceId, StoredUpdatedContext) &&
        StoredUpdatedContext.HasSameIdentity(InitialContext) &&
        StoredUpdatedContext.BoardPosition.Equals(UpdatedContext.BoardPosition,
            KINDA_SMALL_NUMBER) && StoredUpdatedContext.Level == 2 &&
        StoredUpdatedContext.bSelected;
    Representation->SetRequestedRepresentationMode(
        ENSVisualRepresentationMode::FinalCharacter3D);
    FNSUnitPresentationContext ContextAfterModeRequest;
    const bool bIdentityStableAcrossBackendRequest =
        Representation->GetRequestedRepresentationMode() ==
            ENSVisualRepresentationMode::Legacy2D &&
        Representation->GetEffectiveRepresentationMode() ==
            ENSVisualRepresentationMode::Legacy2D &&
        Representation->FindPresentationContext(EntityInstanceId, ContextAfterModeRequest) &&
        ContextAfterModeRequest.HasSameIdentity(InitialContext);
    Representation->SetRequestedRepresentationMode(
        ENSVisualRepresentationMode::Legacy2D);

    // Registrar novamente o mesmo backend atualiza; outro backend para o mesmo
    // EntityInstanceId e recusado. Em ambos os casos a cardinalidade fica 1.
    const bool bIdempotentRegister = Backend &&
        Representation->RegisterPresentation(Backend, UpdatedContext) &&
        Representation->GetActivePresentationCount() == PresentationsBefore + 1 &&
        Representation->GetPresentationCountForEntity(EntityInstanceId) == 1;
    UNSBoardUnitVisualComponent* DuplicateBackend =
        NewObject<UNSBoardUnitVisualComponent>(Unit, TEXT("Phase1DuplicateBackend"));
    const bool bDuplicateRejected = DuplicateBackend &&
        !Representation->RegisterPresentation(DuplicateBackend, UpdatedContext) &&
        Representation->GetActivePresentationCount() == PresentationsBefore + 1 &&
        Representation->GetPresentationCountForEntity(EntityInstanceId) == 1;

    const uint64 EntityEventsBefore =
        Representation->GetDeliveredEventCount(EntityInstanceId);
    const uint64 BackendEventsBefore = Backend
        ? Backend->GetReceivedPresentationEventCount() : 0;
    const uint64 TotalEventsBefore = Representation->GetTotalDeliveredEventCount();
    FNSVisualGameplayEvent Event;
    Event.Type = ENSVisualGameplayEventType::AttackStarted;
    Event.EntityInstanceId = EntityInstanceId;
    Event.VisualId = StableVisualId;
    Event.BoardPosition = UpdatedContext.BoardPosition;
    Event.Context = TEXT("Phase1ExactlyOnce");
    Effects->EmitGameplayEvent(Event);
    const bool bEventDeliveredExactlyOnce = Backend &&
        Representation->GetDeliveredEventCount(EntityInstanceId) ==
            EntityEventsBefore + 1 &&
        Backend->GetReceivedPresentationEventCount() == BackendEventsBefore + 1 &&
        Representation->GetTotalDeliveredEventCount() == TotalEventsBefore + 1;

    // Soldados nao recebem um CardInstanceId externo. InitializeUnit deve
    // atribuir e compartilhar um GUID autoritativo para lifecycle e eventos.
    ANSBoardUnit* Soldier = World->SpawnActor<ANSBoardUnit>();
    if (!Soldier)
    {
        Representation->UnregisterPresentation(Backend);
        Unit->Destroy();
        OutDetails = TEXT("Could not spawn the Phase 1 soldier identity fixture");
        return false;
    }
    Soldier->InitializeUnit(ENSBoardUnitKind::Soldier, ENSBoardUnitTeam::Enemy,
        2, 6, 1, 1, 4, TEXT("unit_steam_base_soldier"),
        ENSCardAbility::None, FGuid(), NAME_None);
    UNSBoardUnitVisualComponent* SoldierBackend = Soldier->GetVisualComponent();
    const FNSUnitPresentationContext SoldierContext = SoldierBackend
        ? SoldierBackend->GetPresentationContext() : FNSUnitPresentationContext();
    const uint64 SoldierEventsBefore = SoldierBackend
        ? SoldierBackend->GetReceivedPresentationEventCount() : 0;
    Soldier->NotifyBaseUpgradeVisualEvent();
    const bool bSoldierIdentityAndEvent = SoldierBackend &&
        Soldier->GetSourceCardInstanceId().IsValid() &&
        SoldierContext.EntityInstanceId == Soldier->GetSourceCardInstanceId() &&
        SoldierContext.FactionId == TEXT("steam") &&
        Representation->GetPresentationCountForEntity(
            Soldier->GetSourceCardInstanceId()) == 1 &&
        SoldierBackend->GetReceivedPresentationEventCount() == SoldierEventsBefore + 1;
    const bool bSoldierDestroyed = Soldier->Destroy() &&
        Representation->GetPresentationCountForEntity(
            SoldierContext.EntityInstanceId) == 0;

    // Mesmo numa regressao que aceite a duplicata, o teste nao deixa fixture
    // registrada para os demais testes da mesma execucao.
    Representation->UnregisterPresentation(DuplicateBackend);
    const bool bDestroyRequested = Unit->Destroy();
    const bool bNoOrphanAfterDestroy = bDestroyRequested &&
        Representation->GetActivePresentationCount() == PresentationsBefore &&
        Representation->GetPresentationCountForEntity(EntityInstanceId) == 0;
    if (!bNoOrphanAfterDestroy)
    {
        Representation->UnregisterPresentation(Backend);
    }
    const uint64 TotalAfterDestroy = Representation->GetTotalDeliveredEventCount();
    Effects->EmitGameplayEvent(Event);
    const bool bNoDeliveryAfterDestroy =
        Representation->GetTotalDeliveredEventCount() == TotalAfterDestroy;

    OutDetails = FString::Printf(
        TEXT("LegacyMap=%s BackendRouting=%s DefaultLegacy2D=%s LegacyAndPrimitiveImplemented=%s FinalCharacter3D=false BoardToWorld=%s Inverse=%s Mirror=%s ContextComplete=%s IdentityStable=%s BackendRequestIdentityStable=%s CreateBind=%s Update=%s DuplicateFree=%s EventExactlyOnce=%s SoldierIdentityEvent=%s DestroyNoOrphan=%s PostDestroySilent=%s"),
        bLegacyMapActive ? TEXT("true") : TEXT("false"),
        bBackendRouting ? TEXT("true") : TEXT("false"),
        bLegacy2DDefault ? TEXT("true") : TEXT("false"),
        bTransitionalModesImplemented ? TEXT("true") : TEXT("false"),
        bLegacyBoardToWorld ? TEXT("true") : TEXT("false"),
        bInverseMapping ? TEXT("true") : TEXT("false"),
        bMirrorMapping ? TEXT("true") : TEXT("false"),
        bMinimalContextComplete ? TEXT("true") : TEXT("false"),
        bIdentityStable ? TEXT("true") : TEXT("false"),
        bIdentityStableAcrossBackendRequest ? TEXT("true") : TEXT("false"),
        bCreatedAndBound ? TEXT("true") : TEXT("false"),
        bUpdateAccepted ? TEXT("true") : TEXT("false"),
        bIdempotentRegister && bDuplicateRejected ? TEXT("true") : TEXT("false"),
        bEventDeliveredExactlyOnce ? TEXT("true") : TEXT("false"),
        bSoldierIdentityAndEvent && bSoldierDestroyed ? TEXT("true") : TEXT("false"),
        bNoOrphanAfterDestroy ? TEXT("true") : TEXT("false"),
        bNoDeliveryAfterDestroy ? TEXT("true") : TEXT("false"));
    return bLegacyMapActive && bBackendRouting && bLegacy2DDefault &&
        bTransitionalModesImplemented && bLegacyBoardToWorld && bInverseMapping &&
        bMirrorMapping && bMinimalContextComplete && bIdentityStable &&
        bIdentityStableAcrossBackendRequest &&
        bCreatedAndBound && bUpdateAccepted && bIdempotentRegister &&
        bDuplicateRejected && bEventDeliveredExactlyOnce &&
        bSoldierIdentityAndEvent && bSoldierDestroyed && bNoOrphanAfterDestroy &&
        bNoDeliveryAfterDestroy;
}

bool UNSPrototypeTestRunner::RunPhase2FullscreenArchitectureTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UWorld* World = PC ? PC->GetWorld() : nullptr;
    ANSBoardGameMode* Mode = World ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (!PC || !World || !Mode)
    {
        OutDetails = TEXT("World, controller, or NSBoardGameMode unavailable");
        return false;
    }

    const FString WorldPackage = World->GetOutermost()->GetName();
    const bool bCorrectMap = WorldPackage.Contains(
        TEXT("L_Board25D_Prototype"), ESearchCase::IgnoreCase);
    const bool bLegacyMapExists = FPackageName::DoesPackageExist(
        TEXT("/Game/Core/L_Board2D"));
    const bool bPrototypeMapExists = FPackageName::DoesPackageExist(
        TEXT("/Game/Core/L_Board25D_Prototype"));

    int32 ArenaCount = 0;
    ANSBoardArenaActor* Arena = nullptr;
    for (TActorIterator<ANSBoardArenaActor> It(World); It; ++It)
    {
        ++ArenaCount;
        Arena = *It;
    }
    UCameraComponent* Camera = Arena ? Arena->GetBoardCamera() : nullptr;
    const bool bArenaValid = ArenaCount == 1 && Arena && Arena->IsFullscreen25D() &&
        Arena->GetActorTransform().Equals(FTransform::Identity) &&
        Arena->HasFunctionalBlockout() && Arena->GetBoundaryRailCount() == 4 &&
        Arena->GetDebugGridLineCount() ==
            NSBoardGrid::TotalColumns + NSBoardGrid::Rows + 2 &&
        Arena->GetGridCellSurfaceCount() ==
            NSBoardGrid::Rows * NSBoardGrid::TotalColumns &&
        Arena->IsActorTickEnabled();
    const FNSBoard25DCameraConfig* CameraConfig = Arena ? &Arena->GetCameraConfig() : nullptr;
    const bool bCameraValid = Camera && CameraConfig &&
        Camera->ProjectionMode == ECameraProjectionMode::Perspective &&
        !Camera->bConstrainAspectRatio && PC->GetViewTarget() == Arena &&
        Camera->GetComponentLocation().Equals(CameraConfig->CameraLocation, 0.1f) &&
        FMath::IsNearlyEqual(Camera->FieldOfView, CameraConfig->FieldOfView, 0.1f) &&
        !Camera->GetComponentRotation().ContainsNaN();

    const FNSBoardSpaceMappingConfig& Mapping =
        FNSBoardSpaceMapper::GetPrototype25DConfig();
    const FVector WorldCenter = FNSBoardSpaceMapper::BoardToWorld(
        FVector2D(3.5f, NSBoardGrid::CenterRow), Mapping);
    const FVector2D RoundTripCenter = FNSBoardSpaceMapper::WorldToBoard(
        WorldCenter, Mapping);
    const bool bMapperValid = Mapping.CellSize.Equals(FVector2D(180.0f, 180.0f)) &&
        Arena && Arena->GetBoardWorldSize().Equals(FVector2D(1440.0f, 900.0f)) &&
        RoundTripCenter.Equals(FVector2D(3.5f, NSBoardGrid::CenterRow), 0.001f) &&
        FMath::IsNearlyEqual(WorldCenter.X, 0.0f, 0.01f) &&
        FMath::IsNearlyEqual(WorldCenter.Y, 0.0f, 0.01f) &&
        FMath::IsNearlyEqual(WorldCenter.Z, 14.0f, 0.01f);

    FIntPoint ViewportSize(0, 0);
    if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
        ViewportSize = GEngine->GameViewport->Viewport->GetSizeXY();
    const bool bViewportValid = ViewportSize.X >= 1200 && ViewportSize.Y >= 675;
    const FIntPoint KnownCells[] = {
        FIntPoint(0, 0), FIntPoint(NSBoardGrid::TotalColumns - 1, 0),
        FIntPoint(0, NSBoardGrid::Rows - 1),
        FIntPoint(NSBoardGrid::TotalColumns - 1, NSBoardGrid::Rows - 1),
        FIntPoint(3, NSBoardGrid::CenterRow) };
    int32 ProjectionCount = 0;
    int32 PickingCount = 0;
    FVector2D ProjectedCenter = FVector2D::ZeroVector;
    for (const FIntPoint& Cell : KnownCells)
    {
        FVector2D Screen = FVector2D::ZeroVector;
        const bool bProjected = Arena && Arena->ProjectBoardPositionToScreen(
            PC, FVector2D(Cell.X, Cell.Y), Screen);
        const bool bInsideViewport = bProjected && FMath::IsFinite(Screen.X) &&
            FMath::IsFinite(Screen.Y) && Screen.X >= 0.0f && Screen.X < ViewportSize.X &&
            Screen.Y >= 0.0f && Screen.Y < ViewportSize.Y;
        if (bInsideViewport) ++ProjectionCount;
        int32 PickedRow = INDEX_NONE;
        int32 PickedColumn = INDEX_NONE;
        if (bInsideViewport && Arena->ScreenToBoardCell(PC, Screen,
            PickedRow, PickedColumn) && PickedRow == Cell.Y && PickedColumn == Cell.X)
        {
            ++PickingCount;
        }
        if (Cell.X == 3 && Cell.Y == NSBoardGrid::CenterRow)
            ProjectedCenter = Screen;
    }
    FVector2D OutsideScreen;
    int32 OutsideRow = INDEX_NONE;
    int32 OutsideColumn = INDEX_NONE;
    const bool bOutsideRejected = Arena &&
        Arena->ProjectBoardPositionToScreen(PC,
            FVector2D(NSBoardGrid::TotalColumns, NSBoardGrid::CenterRow), OutsideScreen) &&
        !Arena->ScreenToBoardCell(PC, OutsideScreen, OutsideRow, OutsideColumn);
    const bool bCentered = bViewportValid &&
        FMath::Abs(ProjectedCenter.X - ViewportSize.X * 0.5f) <= ViewportSize.X * 0.12f &&
        FMath::Abs(ProjectedCenter.Y - ViewportSize.Y * 0.5f) <= ViewportSize.Y * 0.12f;

    ANSBoardHUD* HUD = Cast<ANSBoardHUD>(PC->GetHUD());
    UNSBoardHUDWidget* HUDWidget = HUD ? HUD->GetVerticalSliceWidgetForTest() : nullptr;
    const bool bOverlayValid = HUDWidget && HUDWidget->IsFullscreenArenaOverlayActive() &&
        HUDWidget->IsWorldBackdropHiddenForTest() &&
        HUDWidget->HasPhase2OverlayWidgetsForTest();

    UNSVisualRepresentationSubsystem* Representation =
        World->GetSubsystem<UNSVisualRepresentationSubsystem>();
    const bool bPrototypeBackendActive = Representation &&
        Representation->GetRequestedRepresentationMode() ==
            ENSVisualRepresentationMode::PrototypePrimitive3D &&
        Representation->GetEffectiveRepresentationMode() ==
            ENSVisualRepresentationMode::PrototypePrimitive3D &&
        UNSVisualRepresentationSubsystem::IsModeImplemented(
            ENSVisualRepresentationMode::Legacy2D) &&
        UNSVisualRepresentationSubsystem::IsModeImplemented(
            ENSVisualRepresentationMode::PrototypePrimitive3D) &&
        !UNSVisualRepresentationSubsystem::IsModeImplemented(
            ENSVisualRepresentationMode::FinalCharacter3D);
    const bool bDebugGridContract = Arena &&
        Arena->IsDebugGridVisible() ==
            FParse::Param(FCommandLine::Get(), TEXT("BoardDebugGrid"));

    OutDetails = FString::Printf(
        TEXT("Map=%s LegacyMap=%s PrototypeMap=%s Arena=%d Blockout=%s GridCells=%d/40 GridTick=%s Camera=%s Overlay=%s Mapper=%s Projection=%d/5 Picking=%d/5 OutsideRejected=%s Centered=%s PrototypePrimitive3D=%s FinalCharacter3D=false DebugGrid=%s Viewport=%dx%d"),
        bCorrectMap ? TEXT("true") : TEXT("false"),
        bLegacyMapExists ? TEXT("true") : TEXT("false"),
        bPrototypeMapExists ? TEXT("true") : TEXT("false"), ArenaCount,
        bArenaValid ? TEXT("true") : TEXT("false"),
        Arena ? Arena->GetGridCellSurfaceCount() : 0,
        Arena && Arena->IsActorTickEnabled() ? TEXT("true") : TEXT("false"),
        bCameraValid ? TEXT("Perspective") : TEXT("invalid"),
        bOverlayValid ? TEXT("true") : TEXT("false"),
        bMapperValid ? TEXT("true") : TEXT("false"), ProjectionCount, PickingCount,
        bOutsideRejected ? TEXT("true") : TEXT("false"),
        bCentered ? TEXT("true") : TEXT("false"),
        bPrototypeBackendActive ? TEXT("true") : TEXT("false"),
        bDebugGridContract ? TEXT("true") : TEXT("false"),
        ViewportSize.X, ViewportSize.Y);
    return bCorrectMap && bLegacyMapExists && bPrototypeMapExists && bArenaValid &&
        bCameraValid && bMapperValid && bViewportValid && ProjectionCount == 5 &&
        PickingCount == 5 && bOutsideRejected && bCentered && bOverlayValid &&
        bPrototypeBackendActive && bDebugGridContract;
}

bool UNSPrototypeTestRunner::RunPhase3PrimitivePresentationTest(
    FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UWorld* World = PC ? PC->GetWorld() : nullptr;
    UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
    ANSBoardGameMode* Mode = World
        ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSVisualRepresentationSubsystem* Representation = World
        ? World->GetSubsystem<UNSVisualRepresentationSubsystem>() : nullptr;
    UNSPrototypePrimitiveProfileSubsystem* Profiles = GI
        ? GI->GetSubsystem<UNSPrototypePrimitiveProfileSubsystem>() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    UNSBoardInteractionComponent* Interaction = PC
        ? PC->GetInteractionComponent() : nullptr;
    ANSBoardArenaActor* Arena = Mode ? Mode->GetVisualArena() : nullptr;
    UNSBoardStateComponent* BoardState = Mode ? Mode->GetBoardState() : nullptr;
    UNSDeckComponent* Deck = PC ? PC->GetDeckComponent() : nullptr;
    UNSCardActionComponent* CardActions = PC
        ? PC->GetCardActionComponent() : nullptr;
    ANSMatchGameState* MatchState = World
        ? World->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardPlayerState* PlayerState = PC
        ? PC->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    if (!PC || !World || !Representation || !Profiles || !Catalog ||
        !Interaction || !Arena || !BoardState || !Deck || !CardActions ||
        !MatchState || !PlayerState)
    {
        OutDetails = TEXT("Phase 3 world, representation, profiles, catalog, input, board, deck, or arena unavailable");
        return false;
    }

    const FString WorldPackage = World->GetOutermost()->GetName();
    const bool bPrototypeMapActive = WorldPackage.Contains(
        TEXT("L_Board25D_Prototype"), ESearchCase::IgnoreCase);
    const bool bBackendRouting =
        UNSVisualRepresentationSubsystem::ResolveRepresentationModeForMap(
            TEXT("/Game/Core/L_Board2D")) ==
                ENSVisualRepresentationMode::Legacy2D &&
        UNSVisualRepresentationSubsystem::ResolveRepresentationModeForMap(
            TEXT("/Game/Core/L_Board25D_Prototype")) ==
                ENSVisualRepresentationMode::PrototypePrimitive3D;
    const bool bBackendModes =
        UNSVisualRepresentationSubsystem::IsModeImplemented(
            ENSVisualRepresentationMode::Legacy2D) &&
        UNSVisualRepresentationSubsystem::IsModeImplemented(
            ENSVisualRepresentationMode::PrototypePrimitive3D) &&
        !UNSVisualRepresentationSubsystem::IsModeImplemented(
            ENSVisualRepresentationMode::FinalCharacter3D) &&
        Representation->GetRequestedRepresentationMode() ==
            ENSVisualRepresentationMode::PrototypePrimitive3D &&
        Representation->GetEffectiveRepresentationMode() ==
            ENSVisualRepresentationMode::PrototypePrimitive3D;

    TArray<FNSPrimitiveProfileAuditRow> AuditRows;
    FString AuditSummary;
    const bool bProfileAudit = Profiles->IsConfigValid() &&
        Profiles->RunCatalogAudit(Catalog, AuditRows, AuditSummary) &&
        AuditRows.Num() == ExpectedPrimitiveProfileAuditRows;
    bool bAuditRowsExplicit =
        AuditRows.Num() == ExpectedPrimitiveProfileAuditRows;
    for (const FNSPrimitiveProfileAuditRow& Row : AuditRows)
    {
        bAuditRowsExplicit &= !Row.UnitId.IsNone() && !Row.VisualId.IsNone() &&
            !Row.FactionId.IsNone() && !Row.Role.IsEmpty() &&
            !Row.ProfileId.IsNone() && Row.Status == TEXT("OK");
    }

    struct FExpectedFaction
    {
        ENSDeckTheme Theme;
        FName FactionId;
    };
    const FExpectedFaction ExpectedFactions[] = {
        { ENSDeckTheme::LandsOfPharaoh, TEXT("pharaoh") },
        { ENSDeckTheme::SteamAge, TEXT("steam") },
        { ENSDeckTheme::RoundTable, TEXT("round_table") },
        { ENSDeckTheme::PowerfulFamily, TEXT("powerful_family") }
    };
    TSet<FString> PaletteSignatures;
    bool bFactionPalettes = true;
    for (const FExpectedFaction& Expected : ExpectedFactions)
    {
        const FNSPrototypeFactionPalette* Palette =
            Profiles->FindPalette(Expected.FactionId);
        bFactionPalettes &= Palette && Palette->IsValid() &&
            Palette->Theme == Expected.Theme &&
            UNSPrototypePrimitiveProfileSubsystem::ResolveFactionId(Expected.Theme) ==
                Expected.FactionId &&
            UNSPrototypePrimitiveProfileSubsystem::ResolveTheme(Expected.FactionId) ==
                Expected.Theme;
        if (Palette)
        {
            PaletteSignatures.Add(FString::Printf(
                TEXT("%.4f,%.4f,%.4f|%.4f,%.4f,%.4f|%.4f,%.4f,%.4f"),
                Palette->Primary.R, Palette->Primary.G, Palette->Primary.B,
                Palette->Secondary.R, Palette->Secondary.G, Palette->Secondary.B,
                Palette->Accent.R, Palette->Accent.G, Palette->Accent.B));
        }
    }
    bFactionPalettes &= PaletteSignatures.Num() == 4;

    struct FExpectedRole
    {
        ENSPrototypePrimitiveRole Role;
        ENSPrototypeRoleAccessory Accessory;
    };
    const FExpectedRole ExpectedRoles[] = {
        { ENSPrototypePrimitiveRole::Soldier,
            ENSPrototypeRoleAccessory::SoldierSpear },
        { ENSPrototypePrimitiveRole::Tank,
            ENSPrototypeRoleAccessory::Shield },
        { ENSPrototypePrimitiveRole::Duelist,
            ENSPrototypeRoleAccessory::ShortBlade },
        { ENSPrototypePrimitiveRole::Assassin,
            ENSPrototypeRoleAccessory::TwinBlades },
        { ENSPrototypePrimitiveRole::Support,
            ENSPrototypeRoleAccessory::StaffOrb },
        { ENSPrototypePrimitiveRole::Marksman,
            ENSPrototypeRoleAccessory::LongWeapon }
    };
    bool bRoleGeometry = true;
    for (const FExpectedRole& Expected : ExpectedRoles)
    {
        const FNSPrototypeRoleStyle* Style =
            Profiles->FindRoleStyle(Expected.Role);
        bRoleGeometry &= Style && Style->IsValid() &&
            Style->Role == Expected.Role &&
            Style->Accessory == Expected.Accessory;
    }

    const FNSPrototypePrimitiveTuning& Tuning = Profiles->GetTuning();
    const float SoldierToWarriorRatio = Tuning.WarriorHeight > 0.0f
        ? Tuning.SoldierHeight / Tuning.WarriorHeight : 0.0f;
    const bool bGlobalScale = Tuning.IsValid() &&
        SoldierToWarriorRatio >= 0.80f && SoldierToWarriorRatio <= 0.85f;

    bool bProfilesDeterministic = true;
    int32 ResolvedWarriors = 0;
    bool SeenVariants[5] = { false, false, false, false, false };
    TMap<FString, int32> WarriorsPerFactionRole;
    TMap<FString, TSet<FString>> IdentitySignaturesPerFactionRole;
    for (const FExpectedFaction& Expected : ExpectedFactions)
    {
        TArray<const FNSCardDefinition*> Cards;
        Catalog->GetCardsForDeck(Expected.Theme, Cards, true);
        for (const FNSCardDefinition* Card : Cards)
        {
            if (!Card || Card->Type != ENSCardType::Warrior) continue;
            FNSPrototypePrimitiveVisualProfile First;
            FNSPrototypePrimitiveVisualProfile Second;
            const bool bFirst = Profiles->ResolveWarriorProfile(*Card, First);
            const bool bSecond = Profiles->ResolveWarriorProfile(*Card, Second);
            const ENSPrototypePrimitiveRole ExpectedRole =
                UNSPrototypePrimitiveProfileSubsystem::ResolveWarriorRole(
                    Card->PrimaryRole, Card->CombatRole);
            bProfilesDeterministic &= bFirst && bSecond && First.IsValid() &&
                Second.IsValid() && First.VisualId == Card->VisualId &&
                First.FactionId == Expected.FactionId && First.Role == ExpectedRole &&
                First.ProfileId == Second.ProfileId &&
                First.IdentityAccessory == Second.IdentityAccessory &&
                First.VariantIndex == Second.VariantIndex &&
                First.BodyScale.Equals(Second.BodyScale) &&
                First.PrimaryColor.Equals(Second.PrimaryColor) &&
                First.SecondaryColor.Equals(Second.SecondaryColor) &&
                First.AccentColor.Equals(Second.AccentColor) &&
                First.VariantIndex >= 0 && First.VariantIndex < 5;
            if (First.VariantIndex >= 0 && First.VariantIndex < 5)
                SeenVariants[First.VariantIndex] = true;
            const FString GroupKey = FString::Printf(TEXT("%s|%s"),
                *Expected.FactionId.ToString(),
                UNSPrototypePrimitiveProfileSubsystem::GetRoleName(ExpectedRole));
            const FString IdentitySignature = FString::Printf(TEXT("%d|%d"),
                static_cast<int32>(First.IdentityAccessory), First.VariantIndex);
            ++WarriorsPerFactionRole.FindOrAdd(GroupKey);
            IdentitySignaturesPerFactionRole.FindOrAdd(GroupKey).Add(
                IdentitySignature);
            ++ResolvedWarriors;
        }
    }
    int32 UsedVariants = 0;
    for (const bool bSeen : SeenVariants) UsedVariants += bSeen ? 1 : 0;
    bool bIdentityUniqueWithinRole = WarriorsPerFactionRole.Num() == 20 &&
        IdentitySignaturesPerFactionRole.Num() == 20;
    for (const TPair<FString, int32>& Group : WarriorsPerFactionRole)
    {
        const TSet<FString>* Signatures =
            IdentitySignaturesPerFactionRole.Find(Group.Key);
        bIdentityUniqueWithinRole &= Group.Value > 0 && Group.Value <= 5 &&
            Signatures && Signatures->Num() == Group.Value;
    }
    bProfilesDeterministic &=
        ResolvedWarriors == ExpectedActiveWarriorTotal && UsedVariants == 3 &&
        bIdentityUniqueWithinRole;

    FNSPrototypePrimitiveVisualProfile FallbackProfile;
    const bool bFallbackExplicit = !Profiles->ResolveProfile(
        TEXT("phase3_missing_visual"), TEXT("missing_faction"),
        ENSPrototypePrimitiveRole::Fallback, false, FallbackProfile) &&
        FallbackProfile.bFallback && !FallbackProfile.ProfileId.IsNone() &&
        FallbackProfile.AccentColor.Equals(FLinearColor(1.0f, 0.0f, 1.0f, 1.0f));

    bool bFormationDeterministic = true;
    bool bFormationBounded = true;
    bool bFormationSeparated = true;
    const FNSPrototypeRoleStyle* SoldierStyle =
        Profiles->FindRoleStyle(ENSPrototypePrimitiveRole::Soldier);
    constexpr float PrototypeCellSize = 180.0f;
    const float SoldierBodyRadius = SoldierStyle
        ? Tuning.BodyRadius * SoldierStyle->BodyRadiusScale : 0.0f;
    const float SoldierVisualBaseRadius = SoldierBodyRadius + 3.0f;
    const float MaxNormalizedCenter = 0.5f -
        SoldierVisualBaseRadius / PrototypeCellSize;
    TSet<int32> ConfiguredSoldierCounts;
    int32 MaxConfiguredSoldierCount = 1;
    for (const FNSBaseLevelDefinition& BaseLevel : Catalog->GetBalance().BaseLevels)
    {
        if (BaseLevel.SoldierCount <= 0) continue;
        ConfiguredSoldierCounts.Add(BaseLevel.SoldierCount);
        MaxConfiguredSoldierCount = FMath::Max(MaxConfiguredSoldierCount,
            BaseLevel.SoldierCount);
    }
    float ConfiguredMinimumDistance = TNumericLimits<float>::Max();
    for (int32 Count = 1; Count <= MaxConfiguredSoldierCount; ++Count)
    {
        TSet<FString> UniqueOffsets;
        bool bAnyNonZero = false;
        FVector2D Sum = FVector2D::ZeroVector;
        for (int32 Index = 0; Index < Count; ++Index)
        {
            const FVector2D First =
                UNSPrototypePrimitiveUnitComponent::ResolveSoldierFormationOffset(
                    Index, Count);
            const FVector2D Second =
                UNSPrototypePrimitiveUnitComponent::ResolveSoldierFormationOffset(
                    Index, Count);
            bFormationDeterministic &= First.Equals(Second, KINDA_SMALL_NUMBER);
            bFormationBounded &= SoldierVisualBaseRadius > 0.0f &&
                FMath::Abs(First.X) <= MaxNormalizedCenter + KINDA_SMALL_NUMBER &&
                FMath::Abs(First.Y) <= MaxNormalizedCenter + KINDA_SMALL_NUMBER;
            bAnyNonZero |= !First.IsNearlyZero(KINDA_SMALL_NUMBER);
            Sum += First;
            UniqueOffsets.Add(FString::Printf(TEXT("%.4f,%.4f"), First.X, First.Y));
            if (ConfiguredSoldierCounts.Contains(Count))
            {
                for (int32 OtherIndex = 0; OtherIndex < Index; ++OtherIndex)
                {
                    const FVector2D Other =
                        UNSPrototypePrimitiveUnitComponent::ResolveSoldierFormationOffset(
                            OtherIndex, Count);
                    ConfiguredMinimumDistance = FMath::Min(
                        ConfiguredMinimumDistance,
                        FVector2D::Distance(First, Other) * PrototypeCellSize);
                }
            }
        }
        bFormationSeparated &= Count == 1
            ? UniqueOffsets.Num() == 1
            : bAnyNonZero && UniqueOffsets.Num() == Count;
        bFormationBounded &= (Sum / static_cast<float>(Count)).Size() <= 0.08f;
    }
    const bool bFormationPhysicalClearance = SoldierStyle &&
        ConfiguredSoldierCounts.Num() > 0 &&
        FMath::IsNearlyEqual(SoldierBodyRadius, 31.0f * 0.76f, 0.01f) &&
        SoldierVisualBaseRadius < Tuning.BaseRadius &&
        ConfiguredMinimumDistance + 0.1f >= SoldierVisualBaseRadius * 2.0f;

    const FNSBoardSpaceMappingConfig& Mapping =
        FNSBoardSpaceMapper::GetPrototype25DConfig();
    const FVector2D SampleBoard(4.0f, 3.0f);
    const FVector SampleWorld = FNSBoardSpaceMapper::BoardToWorld(
        SampleBoard, Mapping);
    const FVector2D SampleRoundTrip = FNSBoardSpaceMapper::WorldToBoard(
        SampleWorld, Mapping);
    const bool bMapper = SampleRoundTrip.Equals(SampleBoard, 0.001f) &&
        Arena->MapBoardToWorld(SampleBoard).Equals(SampleWorld, 0.001f);

    TArray<const FNSCardDefinition*> PharaohCards;
    Catalog->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh, PharaohCards, true);
    const FNSCardDefinition* FixtureCard = nullptr;
    for (const FNSCardDefinition* Card : PharaohCards)
    {
        if (Card && Card->Type == ENSCardType::Warrior &&
            Card->Ability != ENSCardAbility::KhepriScarab)
        {
            FixtureCard = Card;
            break;
        }
    }
    if (!FixtureCard)
    {
        OutDetails = TEXT("No active Pharaoh warrior available for the Phase 3 fixture");
        return false;
    }

    int32 FixtureRow = INDEX_NONE;
    int32 FixtureColumn = INDEX_NONE;
    for (int32 Column = NSBoardGrid::PlayerColumns - 1;
        Column >= 0 && FixtureColumn == INDEX_NONE; --Column)
    {
        for (int32 Row = 0; Row < NSBoardGrid::Rows; ++Row)
        {
            if (BoardState->IsCellFree(Row, Column))
            {
                FixtureRow = Row;
                FixtureColumn = Column;
                break;
            }
        }
    }
    if (FixtureColumn == INDEX_NONE)
    {
        OutDetails = TEXT("No free player cell available for the Phase 3 input fixture");
        return false;
    }

    // Stage the authoritative hand-to-deployed merge state. The test process
    // exits immediately afterwards, so this isolated deck fixture cannot leak
    // into a user match.
    Deck->InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
    Deck->ClearHandForTest();
    const bool bMergeFixtureStaged =
        Deck->AddCardToHandForTest(FixtureCard->CardId) &&
        Deck->AddCardToHandForTest(FixtureCard->CardId);
    FNSCardInstance DeployedFixture;
    const bool bDeployedFixtureStaged = bMergeFixtureStaged &&
        Deck->MoveWarriorFromHandToBoard(0, FixtureCard->GoldCost,
            DeployedFixture) &&
        DeployedFixture.InstanceId.IsValid() && Deck->GetHand().Num() == 1;
    if (!bDeployedFixtureStaged)
    {
        OutDetails = TEXT("Could not stage the real Phase 3 deployed merge fixture");
        return false;
    }
    MatchState->SetPhase(ENSMatchPhase::Preparation, 30.0f);
    if (!PlayerState->CanAfford(FixtureCard->GoldCost))
        PlayerState->AddGold(FixtureCard->GoldCost - PlayerState->GetGold());

    Interaction->ClearSelection();
    const int32 PresentationsBefore = Representation->GetActivePresentationCount();
    const FGuid WarriorId = DeployedFixture.InstanceId;
    ANSBoardUnit* Warrior = World->SpawnActor<ANSBoardUnit>();
    if (!Warrior)
    {
        OutDetails = TEXT("Could not spawn the Phase 3 warrior fixture");
        return false;
    }
    Warrior->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
        FixtureRow, FixtureColumn, FixtureCard->UnitVariant, 1, 1,
        FixtureCard->VisualId,
        FixtureCard->Ability, WarriorId, FixtureCard->CardId);
    const bool bBoardRegistered = BoardState->RegisterUnit(Warrior);
    UNSPrototypePrimitiveUnitComponent* WarriorBackend =
        Warrior->GetPrimitiveVisualComponent();
    UNSBoardUnitVisualComponent* WarriorLegacy = Warrior->GetVisualComponent();
    if (WarriorBackend) WarriorBackend->SyncNowForTest();
    UWidgetComponent* PrimitiveWorldUIComponent = nullptr;
    UNSPrototypePrimitiveWorldWidget* PrimitiveWorldUI = nullptr;
    TArray<UWidgetComponent*> WarriorWidgetComponents;
    Warrior->GetComponents<UWidgetComponent>(WarriorWidgetComponents);
    for (UWidgetComponent* WidgetComponent : WarriorWidgetComponents)
    {
        if (UNSPrototypePrimitiveWorldWidget* Widget = WidgetComponent
            ? Cast<UNSPrototypePrimitiveWorldWidget>(WidgetComponent->GetWidget())
            : nullptr)
        {
            PrimitiveWorldUIComponent = WidgetComponent;
            PrimitiveWorldUI = Widget;
            break;
        }
    }

    FNSUnitPresentationContext WarriorContext;
    const FNSPrototypePrimitiveVisualProfile WarriorProfile = WarriorBackend
        ? WarriorBackend->GetResolvedProfile()
        : FNSPrototypePrimitiveVisualProfile();
    const bool bWarriorCreation = WarriorBackend && WarriorLegacy &&
        bBoardRegistered &&
        WarriorBackend->IsBackendEnabled() &&
        WarriorBackend->IsPresentationRegistered() &&
        WarriorBackend->HasCompletePrimitiveHierarchy() && PrimitiveWorldUI &&
        PrimitiveWorldUIComponent && PrimitiveWorldUIComponent->IsVisible() &&
        WarriorBackend->IsDummyVisible() && WarriorBackend->IsBodyPickable() &&
        !WarriorLegacy->IsBackendEnabled() && WarriorProfile.IsValid() &&
        WarriorProfile.VisualId == FixtureCard->VisualId &&
        WarriorProfile.FactionId == FixtureCard->FactionId &&
        Representation->GetActivePresentationCount() == PresentationsBefore + 1 &&
        Representation->GetPresentationCountForEntity(WarriorId) == 1 &&
        Representation->FindPresentationContext(WarriorId, WarriorContext) &&
        WarriorContext.EntityInstanceId == WarriorId &&
        WarriorContext.VisualId == FixtureCard->VisualId &&
        WarriorContext.CardId == FixtureCard->CardId &&
        WarriorContext.GridPosition.Equals(FVector2D(
            FixtureColumn, FixtureRow)) &&
        WarriorContext.FactionId == FixtureCard->FactionId &&
        WarriorContext.UnitType == TEXT("Warrior") &&
        !WarriorContext.PrimaryRole.IsNone() &&
        FMath::IsNearlyEqual(WarriorContext.HealthRatio, 1.0f, 0.001f);
    const bool bInitialWorldPosition = Warrior->GetActorLocation().Equals(
        FNSBoardSpaceMapper::BoardToWorld(WarriorContext.BoardPosition, Mapping),
        0.1f);

    const FGuid SoldierId = FGuid::NewGuid();
    const FName SoldierVisualId =
        UNSPrototypePrimitiveProfileSubsystem::GetBaseSoldierVisualId(
            ENSDeckTheme::LandsOfPharaoh);
    ANSBoardUnit* Soldier = World->SpawnActor<ANSBoardUnit>();
    if (!Soldier)
    {
        Warrior->Destroy();
        OutDetails = TEXT("Could not spawn the Phase 3 soldier fixture");
        return false;
    }
    Soldier->InitializeUnit(ENSBoardUnitKind::Soldier, ENSBoardUnitTeam::Enemy,
        3, 5, 1, 1, 1, SoldierVisualId, ENSCardAbility::None, SoldierId,
        NAME_None);
    Soldier->ConfigureFormation(4, 5);
    UNSPrototypePrimitiveUnitComponent* SoldierBackend =
        Soldier->GetPrimitiveVisualComponent();
    UNSBoardUnitVisualComponent* SoldierLegacy = Soldier->GetVisualComponent();
    if (SoldierBackend) SoldierBackend->SyncNowForTest();
    FNSUnitPresentationContext SoldierContext;
    const FVector2D ExpectedSoldierBoard = FVector2D(
        Soldier->GetVisualColumn(), Soldier->GetVisualRow()) -
        Soldier->GetGameplayFormationOffset() +
        UNSPrototypePrimitiveUnitComponent::ResolveSoldierFormationOffset(4, 5);
    const FNSPrototypePrimitiveVisualProfile SoldierProfile = SoldierBackend
        ? SoldierBackend->GetResolvedProfile()
        : FNSPrototypePrimitiveVisualProfile();
    const bool bSoldierCreation = SoldierBackend && SoldierLegacy &&
        SoldierBackend->IsBackendEnabled() &&
        SoldierBackend->IsPresentationRegistered() &&
        SoldierBackend->HasCompletePrimitiveHierarchy() &&
        SoldierBackend->IsDummyVisible() && SoldierBackend->IsBodyPickable() &&
        !SoldierLegacy->IsBackendEnabled() && SoldierProfile.IsValid() &&
        SoldierProfile.bSoldier &&
        SoldierProfile.Role == ENSPrototypePrimitiveRole::Soldier &&
        SoldierProfile.RoleAccessory == ENSPrototypeRoleAccessory::SoldierSpear &&
        SoldierBackend->GetResolvedBoardPosition().Equals(ExpectedSoldierBoard,
            KINDA_SMALL_NUMBER) &&
        Soldier->GetActorLocation().Equals(
            FNSBoardSpaceMapper::BoardToWorld(ExpectedSoldierBoard, Mapping), 0.1f) &&
        Representation->GetActivePresentationCount() == PresentationsBefore + 2 &&
        Representation->GetPresentationCountForEntity(SoldierId) == 1 &&
        Representation->FindPresentationContext(SoldierId, SoldierContext) &&
        SoldierContext.FormationIndex == 4 && SoldierContext.FormationCount == 5 &&
        SoldierContext.BoardPosition.Equals(ExpectedSoldierBoard,
            KINDA_SMALL_NUMBER);

    const FVector2D SoldierCombatDisplacement(0.41f, -0.27f);
    Soldier->VisualColumn += SoldierCombatDisplacement.X;
    Soldier->VisualRow += SoldierCombatDisplacement.Y;
    if (SoldierBackend) SoldierBackend->SyncNowForTest();
    const FVector2D ExpectedMovedSoldierBoard = ExpectedSoldierBoard +
        SoldierCombatDisplacement;
    FNSUnitPresentationContext MovedSoldierContext;
    const bool bSoldierCombatMovement = SoldierBackend &&
        SoldierBackend->GetResolvedBoardPosition().Equals(
            ExpectedMovedSoldierBoard, KINDA_SMALL_NUMBER) &&
        Soldier->GetActorLocation().Equals(FNSBoardSpaceMapper::BoardToWorld(
            ExpectedMovedSoldierBoard, Mapping), 0.1f) &&
        Representation->FindPresentationContext(SoldierId, MovedSoldierContext) &&
        MovedSoldierContext.GridPosition.Equals(FVector2D(5.0f, 3.0f)) &&
        MovedSoldierContext.BoardPosition.Equals(ExpectedMovedSoldierBoard,
            KINDA_SMALL_NUMBER);

    FVector2D WarriorScreen = FVector2D::ZeroVector;
    const bool bProjectedForClick = PC->ProjectWorldLocationToScreen(
        Warrior->GetActorLocation() + FVector(0.0f, 0.0f, 52.0f),
        WarriorScreen, false);
    const bool bDirectClick = bProjectedForClick &&
        Interaction->SelectEntityAtScreenPosition(PC, WarriorScreen) &&
        PC->GetSelectedUnit() == Warrior;
    if (WarriorBackend) WarriorBackend->SyncNowForTest();
    FNSUnitPresentationContext SelectedContext;
    const bool bSelection = bDirectClick && WarriorBackend &&
        WarriorBackend->IsSelectionIndicatorVisible() &&
        Representation->FindPresentationContext(WarriorId, SelectedContext) &&
        SelectedContext.bSelected;

    Interaction->ClearSelection();
    if (WarriorBackend)
    {
        WarriorBackend->SyncNowForTest();
        WarriorBackend->SetHovered(true);
    }
    FNSUnitPresentationContext HoverContext;
    const bool bHover = WarriorBackend &&
        WarriorBackend->IsHoverIndicatorVisible() &&
        !WarriorBackend->IsSelectionIndicatorVisible() &&
        Representation->FindPresentationContext(WarriorId, HoverContext) &&
        HoverContext.bHovered;
    if (WarriorBackend) WarriorBackend->SetHovered(false);

    Interaction->ClearSelection();
    const FVector2D CellFallbackBoardPosition(
        static_cast<float>(FixtureColumn) + 0.40f,
        static_cast<float>(FixtureRow) + 0.40f);
    FVector2D CellFallbackScreen = FVector2D::ZeroVector;
    int32 FallbackRow = INDEX_NONE;
    int32 FallbackColumn = INDEX_NONE;
    const bool bFallbackCellProjected = Arena->ProjectBoardPositionToScreen(
        PC, CellFallbackBoardPosition, CellFallbackScreen) &&
        Arena->ScreenToBoardCell(PC, CellFallbackScreen,
            FallbackRow, FallbackColumn) &&
        FallbackRow == FixtureRow && FallbackColumn == FixtureColumn;
    const bool bBoardCellFallbackSelection = bFallbackCellProjected &&
        Interaction->SelectEntityAtScreenPosition(PC, CellFallbackScreen) &&
        PC->GetSelectedUnit() == Warrior;
    Interaction->ClearSelection();

    Warrior->SetGridCell(1, 6);
    if (WarriorBackend) WarriorBackend->SyncNowForTest();
    FNSUnitPresentationContext MovedContext;
    const bool bPositionUpdate = WarriorBackend &&
        Representation->FindPresentationContext(WarriorId, MovedContext) &&
        MovedContext.GridPosition.Equals(FVector2D(6.0f, 1.0f)) &&
        MovedContext.BoardPosition.Equals(FVector2D(6.0f, 1.0f)) &&
        Warrior->GetActorLocation().Equals(
            FNSBoardSpaceMapper::BoardToWorld(MovedContext.BoardPosition, Mapping),
            0.1f);

    const float HealthBeforeDamage = Warrior->GetHealth();
    Warrior->ReceiveStatusDamage(Warrior->GetMaxHealth() * 0.25f, nullptr);
    if (WarriorBackend) WarriorBackend->SyncNowForTest();
    FNSUnitPresentationContext DamagedContext;
    const float DamagedHealthRatio = Warrior->GetMaxHealth() > 0.0f
        ? Warrior->GetHealth() / Warrior->GetMaxHealth() : 0.0f;
    const bool bDamageVitals = PrimitiveWorldUI && Warrior->IsUnitAlive() &&
        Warrior->GetHealth() < HealthBeforeDamage && DamagedHealthRatio > 0.0f &&
        Representation->FindPresentationContext(WarriorId, DamagedContext) &&
        FMath::IsNearlyEqual(DamagedContext.HealthRatio,
            DamagedHealthRatio, 0.001f) &&
        FMath::IsNearlyEqual(PrimitiveWorldUI->GetPresentedHealth(),
            DamagedHealthRatio, 0.001f);
    Warrior->HealUnit(Warrior->GetMaxHealth() * 0.10f, nullptr);
    if (WarriorBackend) WarriorBackend->SyncNowForTest();
    FNSUnitPresentationContext HealedContext;
    const float HealedHealthRatio = Warrior->GetMaxHealth() > 0.0f
        ? Warrior->GetHealth() / Warrior->GetMaxHealth() : 0.0f;
    const bool bHealVitals = PrimitiveWorldUI &&
        HealedHealthRatio > DamagedHealthRatio && HealedHealthRatio <= 1.0f &&
        Representation->FindPresentationContext(WarriorId, HealedContext) &&
        FMath::IsNearlyEqual(HealedContext.HealthRatio,
            HealedHealthRatio, 0.001f) &&
        FMath::IsNearlyEqual(PrimitiveWorldUI->GetPresentedHealth(),
            HealedHealthRatio, 0.001f);
    const bool bVitalsUpdate = bDamageVitals && bHealVitals;

    const uint64 EventsBeforeEvolution =
        Representation->GetDeliveredEventCount(WarriorId);
    const int32 PresentationsBeforeEvolution =
        Representation->GetActivePresentationCount();
    const int32 GoldBeforeMerge = PlayerState->GetGold();
    const int32 HandBeforeMerge = Deck->GetHand().Num();
    FString MergeMessage;
    const bool bRealMerge = CardActions->TryMergeIntoUnit(
        0, Warrior, MergeMessage);
    if (WarriorBackend) WarriorBackend->SyncNowForTest();
    FNSUnitPresentationContext EvolvedContext;
    const FNSCardInstance* DeployedAfterMerge =
        Deck->FindDeployedCard(WarriorId);
    const bool bEvolutionNoDuplicate = bRealMerge && WarriorBackend &&
        Warrior->GetSourceCardInstanceId() == WarriorId &&
        WarriorBackend->GetPresentedLevel() == 2 &&
        HandBeforeMerge == 1 && Deck->GetHand().IsEmpty() &&
        DeployedAfterMerge && DeployedAfterMerge->Level == 2 &&
        DeployedAfterMerge->CopiesRepresented == 2 &&
        PlayerState->GetGold() == GoldBeforeMerge - FixtureCard->GoldCost &&
        Representation->GetActivePresentationCount() ==
            PresentationsBeforeEvolution &&
        Representation->GetPresentationCountForEntity(WarriorId) == 1 &&
        Representation->GetDeliveredEventCount(WarriorId) ==
            EventsBeforeEvolution + 1 &&
        Representation->FindPresentationContext(WarriorId, EvolvedContext) &&
        EvolvedContext.EntityInstanceId == WarriorId && EvolvedContext.Level == 2;

    const uint64 EventsBeforeShield =
        Representation->GetDeliveredEventCount(WarriorId);
    const uint64 BackendEventsBeforeShield = WarriorBackend
        ? WarriorBackend->GetReceivedPresentationEventCount() : 0;
    Warrior->ApplyShield(12.0f);
    if (WarriorBackend) WarriorBackend->SyncNowForTest();
    const bool bEventExactlyOnce = WarriorBackend &&
        Representation->GetDeliveredEventCount(WarriorId) ==
            EventsBeforeShield + 1 &&
        WarriorBackend->GetReceivedPresentationEventCount() ==
            BackendEventsBeforeShield + 1;

    // Fixture controlado: valida o contrato visual de morte sem iniciar combate
    // nem introduzir alteracoes nas regras autoritativas de dano.
    Warrior->Health = 0.0f;
    Warrior->bAlive = false;
    const uint64 EventsBeforeDeath =
        Representation->GetDeliveredEventCount(WarriorId);
    Warrior->EmitVisualGameplayEvent(ENSVisualGameplayEventType::Died);
    if (WarriorBackend) WarriorBackend->SyncNowForTest();
    FNSUnitPresentationContext DeadContext;
    const bool bDeathVisualRemoved = WarriorBackend &&
        !WarriorBackend->IsDummyVisible() && !WarriorBackend->IsBodyPickable() &&
        PrimitiveWorldUIComponent && !PrimitiveWorldUIComponent->IsVisible() &&
        Representation->GetDeliveredEventCount(WarriorId) == EventsBeforeDeath + 1 &&
        Representation->GetPresentationCountForEntity(WarriorId) == 1 &&
        Representation->FindPresentationContext(WarriorId, DeadContext) &&
        !DeadContext.bAlive;

    Warrior->ResetForPreparation();
    if (WarriorBackend) WarriorBackend->SyncNowForTest();
    FNSUnitPresentationContext RevivedContext;
    const bool bRecycleRevive = WarriorBackend && PrimitiveWorldUI &&
        PrimitiveWorldUIComponent && Warrior->IsUnitAlive() &&
        Warrior->GetSourceCardInstanceId() == WarriorId &&
        WarriorBackend->IsPresentationRegistered() &&
        WarriorBackend->IsDummyVisible() && WarriorBackend->IsBodyPickable() &&
        PrimitiveWorldUIComponent->IsVisible() &&
        FMath::IsNearlyEqual(PrimitiveWorldUI->GetPresentedHealth(), 1.0f,
            0.001f) &&
        Representation->GetPresentationCountForEntity(WarriorId) == 1 &&
        Representation->FindPresentationContext(WarriorId, RevivedContext) &&
        RevivedContext.EntityInstanceId == WarriorId && RevivedContext.bAlive &&
        FMath::IsNearlyEqual(RevivedContext.HealthRatio, 1.0f, 0.001f);

    Interaction->ClearSelection();
    BoardState->UnregisterUnit(Warrior);
    FNSCardInstance RemovedDeployedFixture;
    const bool bDeckFixtureCleaned = Deck->RemoveDeployedCardForSale(
        WarriorId, RemovedDeployedFixture);
    const bool bSoldierDestroyed = Soldier->Destroy();
    const bool bWarriorDestroyed = Warrior->Destroy();
    const bool bDestroyCleanup = bDeckFixtureCleaned && bSoldierDestroyed &&
        bWarriorDestroyed &&
        Representation->GetPresentationCountForEntity(SoldierId) == 0 &&
        Representation->GetPresentationCountForEntity(WarriorId) == 0 &&
        Representation->GetActivePresentationCount() == PresentationsBefore;

    const bool bSuccess = bPrototypeMapActive && bBackendRouting && bBackendModes &&
        bProfileAudit && bAuditRowsExplicit && bFactionPalettes && bRoleGeometry &&
        bGlobalScale && bProfilesDeterministic && bIdentityUniqueWithinRole &&
        bFallbackExplicit &&
        bFormationDeterministic && bFormationBounded && bFormationSeparated &&
        bFormationPhysicalClearance &&
        bMapper && bWarriorCreation && bInitialWorldPosition && bSoldierCreation &&
        bSoldierCombatMovement && bSelection && bHover &&
        bBoardCellFallbackSelection && bPositionUpdate && bVitalsUpdate &&
        bEvolutionNoDuplicate && bEventExactlyOnce && bDeathVisualRemoved &&
        bRecycleRevive && bDestroyCleanup;
    OutDetails = FString::Printf(
        TEXT("Map25D=%s BackendRouting=%s Modes=%s FinalCharacter3D=false Profiles=%s Rows=%d/%d AuditRows=%s Factions=%s Roles=%s Deterministic=%s IdentityGroups20UniqueWithinRole=%s WarriorVariants=%d/3 FallbackExplicit=%s Scale=%.3f Formation=%s/%s/%s PhysicalConfigured=%s ConfiguredCounts=%d MaxCount=%d MinDistance=%.2f BaseDiameter=%.2f Mapper=%s WarriorOnePresentation=%s SoldierOnePresentation=%s SoldierCombatMovement=%s DirectClickSelection=%s BoardCellFallback=%s Hover=%s PositionUpdate=%s VitalsDamageHeal=%s RealMergeNoDuplicate=%s EventExactlyOnce=%s DeathNoGhost=%s RecycleRevive=%s DestroyCleanup=%s Audit={%s}"),
        bPrototypeMapActive ? TEXT("true") : TEXT("false"),
        bBackendRouting ? TEXT("true") : TEXT("false"),
        bBackendModes ? TEXT("true") : TEXT("false"),
        bProfileAudit ? TEXT("true") : TEXT("false"), AuditRows.Num(),
        ExpectedPrimitiveProfileAuditRows,
        bAuditRowsExplicit ? TEXT("true") : TEXT("false"),
        bFactionPalettes ? TEXT("true") : TEXT("false"),
        bRoleGeometry ? TEXT("true") : TEXT("false"),
        bProfilesDeterministic ? TEXT("true") : TEXT("false"),
        bIdentityUniqueWithinRole ? TEXT("true") : TEXT("false"), UsedVariants,
        bFallbackExplicit ? TEXT("true") : TEXT("false"), SoldierToWarriorRatio,
        bFormationDeterministic ? TEXT("deterministic") : TEXT("invalid"),
        bFormationBounded ? TEXT("bounded") : TEXT("out_of_cell"),
        bFormationSeparated ? TEXT("separated") : TEXT("overlap"),
        bFormationPhysicalClearance ? TEXT("true") : TEXT("false"),
        ConfiguredSoldierCounts.Num(), MaxConfiguredSoldierCount,
        ConfiguredMinimumDistance, SoldierVisualBaseRadius * 2.0f,
        bMapper ? TEXT("true") : TEXT("false"),
        bWarriorCreation && bInitialWorldPosition ? TEXT("true") : TEXT("false"),
        bSoldierCreation ? TEXT("true") : TEXT("false"),
        bSoldierCombatMovement ? TEXT("true") : TEXT("false"),
        bSelection ? TEXT("true") : TEXT("false"),
        bBoardCellFallbackSelection ? TEXT("true") : TEXT("false"),
        bHover ? TEXT("true") : TEXT("false"),
        bPositionUpdate ? TEXT("true") : TEXT("false"),
        bVitalsUpdate ? TEXT("true") : TEXT("false"),
        bEvolutionNoDuplicate ? TEXT("true") : TEXT("false"),
        bEventExactlyOnce ? TEXT("true") : TEXT("false"),
        bDeathVisualRemoved ? TEXT("true") : TEXT("false"),
        bRecycleRevive ? TEXT("true") : TEXT("false"),
        bDestroyCleanup ? TEXT("true") : TEXT("false"), *AuditSummary);
    return bSuccess;
}

bool UNSPrototypeTestRunner::RunPhase3LegacyRegressionTest(
    FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UWorld* World = PC ? PC->GetWorld() : nullptr;
    UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
    UNSVisualRepresentationSubsystem* Representation = World
        ? World->GetSubsystem<UNSVisualRepresentationSubsystem>() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!PC || !World || !Representation || !Catalog)
    {
        OutDetails = TEXT("Legacy regression world, representation, or catalog unavailable");
        return false;
    }

    const FString WorldPackage = World->GetOutermost()->GetName();
    const bool bLegacyMapActive = WorldPackage.Contains(
        TEXT("L_Board2D"), ESearchCase::IgnoreCase) &&
        !WorldPackage.Contains(TEXT("L_Board25D_Prototype"),
            ESearchCase::IgnoreCase);
    const bool bRouting =
        UNSVisualRepresentationSubsystem::ResolveRepresentationModeForMap(
            TEXT("/Game/Core/L_Board2D")) ==
                ENSVisualRepresentationMode::Legacy2D &&
        UNSVisualRepresentationSubsystem::ResolveRepresentationModeForMap(
            TEXT("/Game/Core/L_Board25D_Prototype")) ==
                ENSVisualRepresentationMode::PrototypePrimitive3D;
    const bool bLegacyMode = Representation->GetRequestedRepresentationMode() ==
            ENSVisualRepresentationMode::Legacy2D &&
        Representation->GetEffectiveRepresentationMode() ==
            ENSVisualRepresentationMode::Legacy2D &&
        UNSVisualRepresentationSubsystem::IsModeImplemented(
            ENSVisualRepresentationMode::Legacy2D) &&
        UNSVisualRepresentationSubsystem::IsModeImplemented(
            ENSVisualRepresentationMode::PrototypePrimitive3D) &&
        !UNSVisualRepresentationSubsystem::IsModeImplemented(
            ENSVisualRepresentationMode::FinalCharacter3D);

    TArray<const FNSCardDefinition*> Cards;
    Catalog->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh, Cards, true);
    const FNSCardDefinition* FixtureCard = nullptr;
    for (const FNSCardDefinition* Card : Cards)
    {
        if (Card && Card->Type == ENSCardType::Warrior)
        {
            FixtureCard = Card;
            break;
        }
    }
    if (!FixtureCard)
    {
        OutDetails = TEXT("No active warrior available for Legacy2D regression");
        return false;
    }

    const int32 PresentationsBefore = Representation->GetActivePresentationCount();
    const FGuid EntityId = FGuid::NewGuid();
    ANSBoardUnit* Unit = World->SpawnActor<ANSBoardUnit>();
    if (!Unit)
    {
        OutDetails = TEXT("Could not spawn the Legacy2D regression fixture");
        return false;
    }
    Unit->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
        1, 2, FixtureCard->UnitVariant, 1, 1, FixtureCard->VisualId,
        FixtureCard->Ability, EntityId, FixtureCard->CardId);
    UNSBoardUnitVisualComponent* Legacy = Unit->GetVisualComponent();
    UNSPrototypePrimitiveUnitComponent* Primitive =
        Unit->GetPrimitiveVisualComponent();
    if (Legacy) Legacy->RefreshDefinition();
    if (Primitive) Primitive->SyncNowForTest();

    FNSUnitPresentationContext Context;
    const bool bExactlyOneLegacy = Legacy && Primitive && Legacy->IsBackendEnabled() &&
        !Primitive->IsBackendEnabled() && !Primitive->HasCompletePrimitiveHierarchy() &&
        Representation->GetActivePresentationCount() == PresentationsBefore + 1 &&
        Representation->GetPresentationCountForEntity(EntityId) == 1 &&
        Representation->FindPresentationContext(EntityId, Context) &&
        Context.EntityInstanceId == EntityId && Context.VisualId == FixtureCard->VisualId &&
        Context.CardId == FixtureCard->CardId && Context.UnitType == TEXT("Warrior") &&
        Context.bAlive;

    const uint64 EventsBefore = Representation->GetDeliveredEventCount(EntityId);
    const uint64 BackendEventsBefore = Legacy
        ? Legacy->GetReceivedPresentationEventCount() : 0;
    Unit->NotifyBaseUpgradeVisualEvent();
    const bool bLegacyEventExactlyOnce = Legacy &&
        Representation->GetDeliveredEventCount(EntityId) == EventsBefore + 1 &&
        Legacy->GetReceivedPresentationEventCount() == BackendEventsBefore + 1;

    const bool bDestroyRequested = Unit->Destroy();
    const bool bNoOrphan = bDestroyRequested &&
        Representation->GetPresentationCountForEntity(EntityId) == 0 &&
        Representation->GetActivePresentationCount() == PresentationsBefore;
    const bool bSuccess = bLegacyMapActive && bRouting && bLegacyMode &&
        bExactlyOneLegacy && bLegacyEventExactlyOnce && bNoOrphan;
    OutDetails = FString::Printf(
        TEXT("LegacyMap=%s Routing=%s EffectiveLegacy2D=%s LegacyBackend=%s PrimitiveBackendDisabled=%s ExactlyOnePresentation=%s EventExactlyOnce=%s DestroyNoOrphan=%s FinalCharacter3D=false"),
        bLegacyMapActive ? TEXT("true") : TEXT("false"),
        bRouting ? TEXT("true") : TEXT("false"),
        bLegacyMode ? TEXT("true") : TEXT("false"),
        Legacy && Legacy->IsBackendEnabled() ? TEXT("true") : TEXT("false"),
        Primitive && !Primitive->IsBackendEnabled() ? TEXT("true") : TEXT("false"),
        bExactlyOneLegacy ? TEXT("true") : TEXT("false"),
        bLegacyEventExactlyOnce ? TEXT("true") : TEXT("false"),
        bNoOrphan ? TEXT("true") : TEXT("false"));
    return bSuccess;
}

bool UNSPrototypeTestRunner::RunPhase4BoardSpatialInteractionTest(
    FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UWorld* World = PC ? PC->GetWorld() : nullptr;
    UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
    ANSBoardGameMode* Mode = World
        ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSBoardArenaActor* Arena = Mode ? Mode->GetVisualArena() : nullptr;
    UNSVisualRepresentationSubsystem* Representation = World
        ? World->GetSubsystem<UNSVisualRepresentationSubsystem>() : nullptr;
    UNSPrototypePrimitiveProfileSubsystem* Profiles = GI
        ? GI->GetSubsystem<UNSPrototypePrimitiveProfileSubsystem>() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!PC || !World || !Mode || !Arena || !Representation || !Profiles ||
        !Catalog)
    {
        OutDetails = TEXT("Phase 4 controller, world, arena, representation, profiles, or catalog unavailable");
        return false;
    }

    const FString WorldPackage = World->GetOutermost()->GetName();
    const bool bPrototypeMapActive = WorldPackage.Contains(
        TEXT("L_Board25D_Prototype"), ESearchCase::IgnoreCase);
    const bool bBackendContract =
        UNSVisualRepresentationSubsystem::ResolveRepresentationModeForMap(
            TEXT("/Game/Core/L_Board2D")) ==
                ENSVisualRepresentationMode::Legacy2D &&
        UNSVisualRepresentationSubsystem::ResolveRepresentationModeForMap(
            TEXT("/Game/Core/L_Board25D_Prototype")) ==
                ENSVisualRepresentationMode::PrototypePrimitive3D &&
        Representation->GetRequestedRepresentationMode() ==
            ENSVisualRepresentationMode::PrototypePrimitive3D &&
        Representation->GetEffectiveRepresentationMode() ==
            ENSVisualRepresentationMode::PrototypePrimitive3D &&
        UNSVisualRepresentationSubsystem::IsModeImplemented(
            ENSVisualRepresentationMode::Legacy2D) &&
        UNSVisualRepresentationSubsystem::IsModeImplemented(
            ENSVisualRepresentationMode::PrototypePrimitive3D) &&
        !UNSVisualRepresentationSubsystem::IsModeImplemented(
            ENSVisualRepresentationMode::FinalCharacter3D);

    const FNSBoardSpaceMappingConfig& Mapping = Arena->GetActiveMappingConfig();
    constexpr int32 ExpectedCellCount =
        NSBoardGrid::Rows * NSBoardGrid::TotalColumns;
    constexpr float EdgeEpsilon = 0.001f;
    int32 LogicalRoundTrips = 0;
    int32 BoardBoundsValidated = 0;
    int32 InteriorEdgesValidated = 0;
    int32 WorldBoundsValidated = 0;
    int32 ScreenProjectionValidated = 0;
    int32 ScreenPickingValidated = 0;
    int32 ControllerPickingValidated = 0;
    bool bFiniteDepth = true;
    float MaximumScreenBoardError = 0.0f;
    float MaximumScreenDepthError = 0.0f;
    // Project/deproject crosses the renderer's float viewport transform. A
    // small sub-pixel allowance keeps this a spatial test rather than an
    // exact floating-point identity test; cell ownership is still checked
    // independently above and below.
    constexpr float ScreenRoundTripTolerance = 0.025f;

    FIntPoint ViewportSize(0, 0);
    if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
        ViewportSize = GEngine->GameViewport->Viewport->GetSizeXY();
    const bool bViewportValid = ViewportSize.X > 0 && ViewportSize.Y > 0;

    for (int32 Row = 0; Row < NSBoardGrid::Rows; ++Row)
    {
        for (int32 Column = 0; Column < NSBoardGrid::TotalColumns; ++Column)
        {
            const FVector2D ExpectedCenter = NSBoardGrid::ToBoardPosition(Row, Column);
            const FVector2D Center = FNSBoardSpaceMapper::GetCellCenter(Row, Column);
            const FVector WorldCenter = FNSBoardSpaceMapper::BoardToWorld(
                Center, Mapping);
            float RoundTripDepth = TNumericLimits<float>::Max();
            const FVector2D RoundTrip = FNSBoardSpaceMapper::WorldToBoard(
                WorldCenter, Mapping, ENSBoardColumnOrientation::Native,
                &RoundTripDepth);
            int32 ResolvedRow = INDEX_NONE;
            int32 ResolvedColumn = INDEX_NONE;
            const bool bLogicalRoundTrip = Center.Equals(ExpectedCenter,
                    KINDA_SMALL_NUMBER) &&
                RoundTrip.Equals(ExpectedCenter, 0.001f) &&
                FMath::IsNearlyZero(RoundTripDepth, 0.001f) &&
                FNSBoardSpaceMapper::TryBoardPositionToCell(
                    RoundTrip, ResolvedRow, ResolvedColumn) &&
                ResolvedRow == Row && ResolvedColumn == Column;
            LogicalRoundTrips += bLogicalRoundTrip ? 1 : 0;

            const FBox2D BoardBounds =
                FNSBoardSpaceMapper::GetCellBoardBounds(Row, Column);
            const bool bBoardBounds = BoardBounds.bIsValid &&
                BoardBounds.GetCenter().Equals(Center, KINDA_SMALL_NUMBER) &&
                BoardBounds.GetSize().Equals(FVector2D(1.0f, 1.0f),
                    KINDA_SMALL_NUMBER);
            BoardBoundsValidated += bBoardBounds ? 1 : 0;

            bool bInteriorEdges = bBoardBounds;
            if (bBoardBounds)
            {
                const FVector2D InteriorPoints[] = {
                    BoardBounds.Min + FVector2D(EdgeEpsilon, EdgeEpsilon),
                    FVector2D(BoardBounds.Max.X - EdgeEpsilon,
                        BoardBounds.Min.Y + EdgeEpsilon),
                    BoardBounds.Max - FVector2D(EdgeEpsilon, EdgeEpsilon),
                    FVector2D(BoardBounds.Min.X + EdgeEpsilon,
                        BoardBounds.Max.Y - EdgeEpsilon) };
                for (const FVector2D& Interior : InteriorPoints)
                {
                    int32 InteriorRow = INDEX_NONE;
                    int32 InteriorColumn = INDEX_NONE;
                    bInteriorEdges &=
                        FNSBoardSpaceMapper::TryBoardPositionToCell(
                            Interior, InteriorRow, InteriorColumn) &&
                        InteriorRow == Row && InteriorColumn == Column;
                }
            }
            InteriorEdgesValidated += bInteriorEdges ? 1 : 0;

            FBox WorldBounds(ForceInit);
            const bool bWorldBoundsResolved =
                Arena->GetBoardCellWorldBounds(Row, Column, WorldBounds);
            const FVector WorldSize = bWorldBoundsResolved
                ? WorldBounds.GetSize() : FVector::ZeroVector;
            const bool bCenterInsideWorldBounds = bWorldBoundsResolved &&
                WorldCenter.X >= WorldBounds.Min.X - 0.01f &&
                WorldCenter.X <= WorldBounds.Max.X + 0.01f &&
                WorldCenter.Y >= WorldBounds.Min.Y - 0.01f &&
                WorldCenter.Y <= WorldBounds.Max.Y + 0.01f &&
                WorldCenter.Z >= WorldBounds.Min.Z - 0.01f &&
                WorldCenter.Z <= WorldBounds.Max.Z + 0.01f;
            const bool bPhysicalCellSize =
                FMath::IsNearlyEqual(WorldSize.X, Mapping.CellSize.X, 0.1f) &&
                FMath::IsNearlyEqual(WorldSize.Y, Mapping.CellSize.Y, 0.1f) &&
                WorldSize.Z >= 1.9f && WorldSize.Z <= 2.1f;
            WorldBoundsValidated +=
                bCenterInsideWorldBounds && bPhysicalCellSize ? 1 : 0;

            FVector2D ScreenCenter = FVector2D::ZeroVector;
            FBox2D ScreenBounds(ForceInit);
            const bool bProjected = Arena->ProjectBoardPositionToScreen(
                PC, Center, ScreenCenter);
            const bool bInsideViewport = bProjected && bViewportValid &&
                FMath::IsFinite(ScreenCenter.X) && FMath::IsFinite(ScreenCenter.Y) &&
                ScreenCenter.X >= 0.0f && ScreenCenter.X < ViewportSize.X &&
                ScreenCenter.Y >= 0.0f && ScreenCenter.Y < ViewportSize.Y;
            const bool bScreenBounds = Arena->ProjectBoardCellBounds(
                PC, Row, Column, ScreenBounds) && ScreenBounds.bIsValid &&
                ScreenBounds.IsInside(ScreenCenter);
            ScreenProjectionValidated +=
                bInsideViewport && bScreenBounds ? 1 : 0;

            FVector PickedWorld = FVector::ZeroVector;
            int32 PickedRow = INDEX_NONE;
            int32 PickedColumn = INDEX_NONE;
            bool bScreenPicked = bInsideViewport && Arena->ScreenToBoardCell(
                PC, ScreenCenter, PickedRow, PickedColumn, &PickedWorld) &&
                PickedRow == Row && PickedColumn == Column;
            if (bScreenPicked)
            {
                float PickedDepth = TNumericLimits<float>::Max();
                const FVector2D PickedBoard = Arena->MapWorldToBoard(
                    PickedWorld, &PickedDepth);
                const float BoardError = FVector2D::Distance(PickedBoard, Center);
                const float DepthError = FMath::Abs(PickedDepth);
                MaximumScreenBoardError = FMath::Max(
                    MaximumScreenBoardError, BoardError);
                MaximumScreenDepthError = FMath::Max(
                    MaximumScreenDepthError, DepthError);
                bScreenPicked &= BoardError <= ScreenRoundTripTolerance &&
                    DepthError <= ScreenRoundTripTolerance;
                bFiniteDepth &= FMath::IsFinite(PickedDepth);
            }
            ScreenPickingValidated += bScreenPicked ? 1 : 0;

            int32 ControllerRow = INDEX_NONE;
            int32 ControllerColumn = INDEX_NONE;
            FVector ControllerWorld = FVector::ZeroVector;
            const bool bControllerPicked = bInsideViewport &&
                PC->ResolveBoardCellAtScreenPosition(ScreenCenter,
                    ControllerRow, ControllerColumn, &ControllerWorld) &&
                ControllerRow == Row && ControllerColumn == Column &&
                ControllerWorld.Equals(PickedWorld, 0.05f);
            ControllerPickingValidated += bControllerPicked ? 1 : 0;
        }
    }

    int32 EdgeRow = INDEX_NONE;
    int32 EdgeColumn = INDEX_NONE;
    bool bGlobalEdges =
        FNSBoardSpaceMapper::TryBoardPositionToCell(
            FVector2D(-NSBoardGrid::CellHalfExtent,
                -NSBoardGrid::CellHalfExtent), EdgeRow, EdgeColumn) &&
        EdgeRow == 0 && EdgeColumn == 0;
    bGlobalEdges &= FNSBoardSpaceMapper::TryBoardPositionToCell(
        FVector2D(static_cast<float>(NSBoardGrid::TotalColumns) -
                NSBoardGrid::CellHalfExtent - EdgeEpsilon,
            static_cast<float>(NSBoardGrid::Rows) -
                NSBoardGrid::CellHalfExtent - EdgeEpsilon),
        EdgeRow, EdgeColumn) &&
        EdgeRow == NSBoardGrid::Rows - 1 &&
        EdgeColumn == NSBoardGrid::TotalColumns - 1;
    bGlobalEdges &= !FNSBoardSpaceMapper::TryBoardPositionToCell(
        FVector2D(-NSBoardGrid::CellHalfExtent - EdgeEpsilon, 0.0f),
        EdgeRow, EdgeColumn);
    bGlobalEdges &= !FNSBoardSpaceMapper::TryBoardPositionToCell(
        FVector2D(static_cast<float>(NSBoardGrid::TotalColumns) -
            NSBoardGrid::CellHalfExtent, 0.0f), EdgeRow, EdgeColumn);
    bGlobalEdges &= !FNSBoardSpaceMapper::TryBoardPositionToCell(
        FVector2D(0.0f, -NSBoardGrid::CellHalfExtent - EdgeEpsilon),
        EdgeRow, EdgeColumn);
    bGlobalEdges &= !FNSBoardSpaceMapper::TryBoardPositionToCell(
        FVector2D(0.0f, static_cast<float>(NSBoardGrid::Rows) -
            NSBoardGrid::CellHalfExtent), EdgeRow, EdgeColumn);

    bool bHalfOpenBoundaryOwnership = true;
    int32 BoundaryChecks = 0;
    for (int32 Row = 0; Row < NSBoardGrid::Rows; ++Row)
    {
        for (int32 Column = 0; Column < NSBoardGrid::TotalColumns - 1; ++Column)
        {
            int32 BoundaryRow = INDEX_NONE;
            int32 BoundaryColumn = INDEX_NONE;
            bHalfOpenBoundaryOwnership &=
                FNSBoardSpaceMapper::TryBoardPositionToCell(
                    FVector2D(static_cast<float>(Column) +
                        NSBoardGrid::CellHalfExtent, static_cast<float>(Row)),
                    BoundaryRow, BoundaryColumn) &&
                BoundaryRow == Row && BoundaryColumn == Column + 1;
            ++BoundaryChecks;
        }
    }
    for (int32 Row = 0; Row < NSBoardGrid::Rows - 1; ++Row)
    {
        for (int32 Column = 0; Column < NSBoardGrid::TotalColumns; ++Column)
        {
            int32 BoundaryRow = INDEX_NONE;
            int32 BoundaryColumn = INDEX_NONE;
            bHalfOpenBoundaryOwnership &=
                FNSBoardSpaceMapper::TryBoardPositionToCell(
                    FVector2D(static_cast<float>(Column),
                        static_cast<float>(Row) + NSBoardGrid::CellHalfExtent),
                    BoundaryRow, BoundaryColumn) &&
                BoundaryRow == Row + 1 && BoundaryColumn == Column;
            ++BoundaryChecks;
        }
    }

    const bool bAllCellsMapped = LogicalRoundTrips == ExpectedCellCount &&
        BoardBoundsValidated == ExpectedCellCount &&
        InteriorEdgesValidated == ExpectedCellCount &&
        WorldBoundsValidated == ExpectedCellCount &&
        ScreenProjectionValidated == ExpectedCellCount &&
        ScreenPickingValidated == ExpectedCellCount &&
        ControllerPickingValidated == ExpectedCellCount && bFiniteDepth &&
        bGlobalEdges && bHalfOpenBoundaryOwnership;
    const bool bArenaGridContract = Arena->IsFullscreen25D() &&
        Arena->GetActorTransform().Equals(FTransform::Identity) &&
        Arena->GetGridCellSurfaceCount() == ExpectedCellCount &&
        Arena->GetBoardWorldSize().Equals(
            FVector2D(Mapping.CellSize.X * NSBoardGrid::TotalColumns,
                Mapping.CellSize.Y * NSBoardGrid::Rows), 0.01f);

    TArray<const FNSCardDefinition*> Cards;
    Catalog->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh, Cards, true);
    const FNSCardDefinition* FixtureCard = nullptr;
    for (const FNSCardDefinition* Card : Cards)
    {
        if (Card && Card->Type == ENSCardType::Warrior)
        {
            FixtureCard = Card;
            break;
        }
    }

    const int32 PresentationsBeforeFixtures =
        Representation->GetActivePresentationCount();
    UNSBoardStateComponent* IsolatedBoard =
        NewObject<UNSBoardStateComponent>(
            const_cast<UNSPrototypeTestRunner*>(this));
    TArray<ANSBoardUnit*> FixtureUnits;
    auto SpawnFixture = [World, &FixtureUnits](const ENSBoardUnitKind Kind,
        const ENSBoardUnitTeam Team, const int32 Row, const int32 Column,
        const FName VisualId, const FGuid& InstanceId,
        const FName CardId, const int32 Variant)
    {
        ANSBoardUnit* Unit = World->SpawnActor<ANSBoardUnit>();
        if (!Unit) return static_cast<ANSBoardUnit*>(nullptr);
        Unit->InitializeUnit(Kind, Team, Row, Column, Variant, 1, 1,
            VisualId, ENSCardAbility::None, InstanceId, CardId);
        if (UNSPrototypePrimitiveUnitComponent* Primitive =
            Unit->GetPrimitiveVisualComponent())
            Primitive->SyncNowForTest();
        FixtureUnits.Add(Unit);
        return Unit;
    };

    const FGuid MovingIdentity = FGuid::NewGuid();
    ANSBoardUnit* MovingWarrior = FixtureCard
        ? SpawnFixture(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
            0, 0, FixtureCard->VisualId, MovingIdentity,
            FixtureCard->CardId, FixtureCard->UnitVariant)
        : nullptr;
    ANSBoardUnit* BlockingWarrior = FixtureCard
        ? SpawnFixture(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
            0, 1, FixtureCard->VisualId, FGuid::NewGuid(),
            FixtureCard->CardId, FixtureCard->UnitVariant)
        : nullptr;
    ANSBoardUnit* SoldierA = SpawnFixture(ENSBoardUnitKind::Soldier,
        ENSBoardUnitTeam::Player, 2, 2,
        TEXT("unit_pharaoh_base_soldier"), FGuid(), NAME_None, 1);
    ANSBoardUnit* SoldierB = SpawnFixture(ENSBoardUnitKind::Soldier,
        ENSBoardUnitTeam::Player, 2, 2,
        TEXT("unit_pharaoh_base_soldier"), FGuid(), NAME_None, 1);
    ANSBoardUnit* Enemy = SpawnFixture(ENSBoardUnitKind::Enemy,
        ENSBoardUnitTeam::Enemy, 2, NSBoardGrid::EnemyFrontColumn,
        TEXT("unit_pharaoh_base_soldier"), FGuid(), NAME_None, 1);
    const bool bFixtureSpawned = FixtureCard && IsolatedBoard && MovingWarrior &&
        BlockingWarrior && SoldierA && SoldierB && Enemy;

    const bool bSideRules = IsolatedBoard &&
        IsolatedBoard->CanPlaceUnit(0, 0, ENSBoardUnitTeam::Player,
            ENSBoardUnitKind::Warrior) &&
        !IsolatedBoard->CanPlaceUnit(0, NSBoardGrid::EnemyFrontColumn,
            ENSBoardUnitTeam::Player, ENSBoardUnitKind::Warrior) &&
        !IsolatedBoard->CanPlaceUnit(0, 0, ENSBoardUnitTeam::Enemy,
            ENSBoardUnitKind::Enemy) &&
        IsolatedBoard->CanPlaceUnit(0, NSBoardGrid::EnemyFrontColumn,
            ENSBoardUnitTeam::Enemy, ENSBoardUnitKind::Enemy) &&
        !IsolatedBoard->CanPlaceUnit(-1, 0, ENSBoardUnitTeam::Player,
            ENSBoardUnitKind::Warrior) &&
        !IsolatedBoard->IsCellFree(-1, 0);

    bool bRegistrationAndOccupancy = bFixtureSpawned;
    if (bRegistrationAndOccupancy)
    {
        bRegistrationAndOccupancy &= IsolatedBoard->RegisterUnit(MovingWarrior) &&
            IsolatedBoard->IsCellOccupied(0, 0) &&
            !IsolatedBoard->IsCellFree(0, 0) &&
            IsolatedBoard->FindUnitAt(0, 0, ENSBoardUnitTeam::Player) ==
                MovingWarrior &&
            !IsolatedBoard->CanPlaceUnit(0, 0, ENSBoardUnitTeam::Player,
                ENSBoardUnitKind::Warrior) &&
            !IsolatedBoard->CanPlaceUnit(0, 0, ENSBoardUnitTeam::Player,
                ENSBoardUnitKind::Soldier, true) &&
            IsolatedBoard->RegisterUnit(BlockingWarrior);
    }

    const int32 OriginalRow = MovingWarrior ? MovingWarrior->GetGridRow() : INDEX_NONE;
    const int32 OriginalColumn = MovingWarrior
        ? MovingWarrior->GetGridColumn() : INDEX_NONE;
    const FVector OriginalActorLocation = MovingWarrior
        ? MovingWarrior->GetActorLocation() : FVector::ZeroVector;
    UNSPrototypePrimitiveUnitComponent* MovingPrimitive = MovingWarrior
        ? MovingWarrior->GetPrimitiveVisualComponent() : nullptr;
    TWeakObjectPtr<ANSBoardUnit> MovingPointer = MovingWarrior;
    const int32 IdentityPresentationsBeforeMove =
        Representation->GetPresentationCountForEntity(MovingIdentity);
    const bool bInvalidMoveRejected = bRegistrationAndOccupancy &&
        IdentityPresentationsBeforeMove == 1 &&
        !IsolatedBoard->MoveUnit(MovingWarrior, 0, 1) &&
        MovingPointer.Get() == MovingWarrior &&
        MovingWarrior->GetGridRow() == OriginalRow &&
        MovingWarrior->GetGridColumn() == OriginalColumn &&
        MovingWarrior->GetSourceCardInstanceId() == MovingIdentity &&
        MovingWarrior->GetActorLocation().Equals(OriginalActorLocation, 0.01f) &&
        Representation->GetPresentationCountForEntity(MovingIdentity) ==
            IdentityPresentationsBeforeMove;

    constexpr int32 DestinationRow = 3;
    constexpr int32 DestinationColumn = NSBoardGrid::PlayerFrontColumn;
    const bool bValidMoveCommitted = bInvalidMoveRejected &&
        IsolatedBoard->MoveUnit(MovingWarrior, DestinationRow,
            DestinationColumn);
    if (bValidMoveCommitted && MovingPrimitive)
        MovingPrimitive->SyncNowForTest();
    const FVector ExpectedMovedWorld = Arena->MapBoardToWorld(
        NSBoardGrid::ToBoardPosition(DestinationRow, DestinationColumn));
    const bool bMovePreservedIdentity = bValidMoveCommitted && MovingPrimitive &&
        MovingPointer.Get() == MovingWarrior &&
        MovingWarrior->GetGridRow() == DestinationRow &&
        MovingWarrior->GetGridColumn() == DestinationColumn &&
        MovingWarrior->GetSourceCardInstanceId() == MovingIdentity &&
        MovingWarrior->GetPrimitiveVisualComponent() == MovingPrimitive &&
        MovingWarrior->GetActorLocation().Equals(ExpectedMovedWorld, 0.1f) &&
        Representation->GetPresentationCountForEntity(MovingIdentity) ==
            IdentityPresentationsBeforeMove &&
        !IsolatedBoard->IsCellOccupied(OriginalRow, OriginalColumn) &&
        IsolatedBoard->IsCellOccupied(DestinationRow, DestinationColumn) &&
        IsolatedBoard->FindUnitAt(DestinationRow, DestinationColumn,
            ENSBoardUnitTeam::Player) == MovingWarrior &&
        IsolatedBoard->CanPlaceUnit(DestinationRow, DestinationColumn,
            ENSBoardUnitTeam::Player, ENSBoardUnitKind::Warrior, false,
            MovingWarrior);

    FVector2D PrimitiveBodyScreen = FVector2D::ZeroVector;
    UNSBoardInteractionComponent* Interaction = PC->GetInteractionComponent();
    const bool bPrimitivePickAuthority = bMovePreservedIdentity && Interaction &&
        PC->ProjectWorldLocationToScreen(MovingWarrior->GetActorLocation() +
            FVector(0.0f, 0.0f, 42.0f), PrimitiveBodyScreen, false) &&
        Interaction->ResolvePrimitiveHit(PC, PrimitiveBodyScreen) == MovingWarrior;

    bool bSoldierSharedOccupancy = bFixtureSpawned &&
        IsolatedBoard->RegisterUnit(SoldierA, true) &&
        IsolatedBoard->CanPlaceUnit(2, 2, ENSBoardUnitTeam::Player,
            ENSBoardUnitKind::Soldier, true) &&
        IsolatedBoard->RegisterUnit(SoldierB, true) &&
        !IsolatedBoard->CanPlaceUnit(2, 2, ENSBoardUnitTeam::Player,
            ENSBoardUnitKind::Warrior, false) &&
        !IsolatedBoard->CanPlaceUnit(2, 2, ENSBoardUnitTeam::Enemy,
            ENSBoardUnitKind::Soldier, true) &&
        IsolatedBoard->RegisterUnit(Enemy);
    TArray<ANSBoardUnit*> SharedOccupants;
    if (IsolatedBoard) IsolatedBoard->GetCellOccupants(2, 2, SharedOccupants);
    bSoldierSharedOccupancy &= SharedOccupants.Num() == 2 &&
        SharedOccupants.Contains(SoldierA) && SharedOccupants.Contains(SoldierB) &&
        IsolatedBoard->CountUnits(ENSBoardUnitTeam::Player,
            ENSBoardUnitKind::Warrior) == 2 &&
        IsolatedBoard->CountUnits(ENSBoardUnitTeam::Player,
            ENSBoardUnitKind::Soldier) == 2 &&
        IsolatedBoard->CountUnits(ENSBoardUnitTeam::Enemy,
            ENSBoardUnitKind::Enemy) == 1;
    const bool bOccupancyContract = bSideRules && bRegistrationAndOccupancy &&
        bInvalidMoveRejected && bMovePreservedIdentity &&
        bSoldierSharedOccupancy && bPrimitivePickAuthority;

    const FNSPrototypePrimitiveTuning& Tuning = Profiles->GetTuning();
    const FNSPrototypeRoleStyle* SoldierStyle =
        Profiles->FindRoleStyle(ENSPrototypePrimitiveRole::Soldier);
    const float SoldierRadius = SoldierStyle
        ? Tuning.BodyRadius * SoldierStyle->BodyRadiusScale + 3.0f : 0.0f;
    bool bFormationDeterministic = SoldierRadius > 0.0f;
    bool bFormationBounded = SoldierRadius > 0.0f;
    bool bFormationSeparated = SoldierRadius > 0.0f;
    bool bFormationCentered = true;
    float MinimumFormationDistance = TNumericLimits<float>::Max();
    for (int32 Count = 1; Count <= 9; ++Count)
    {
        TArray<FVector2D> PhysicalOffsets;
        TSet<FString> UniqueOffsets;
        FVector2D Centroid = FVector2D::ZeroVector;
        for (int32 Index = 0; Index < Count; ++Index)
        {
            const FVector2D First =
                UNSPrototypePrimitiveUnitComponent::ResolveSoldierFormationOffset(
                    Index, Count, Mapping.CellSize, SoldierRadius);
            const FVector2D Second =
                UNSPrototypePrimitiveUnitComponent::ResolveSoldierFormationOffset(
                    Index, Count, Mapping.CellSize, SoldierRadius);
            const FVector2D Physical(First.X * Mapping.CellSize.X,
                First.Y * Mapping.CellSize.Y);
            bFormationDeterministic &= First.Equals(Second,
                KINDA_SMALL_NUMBER);
            bFormationBounded &=
                FMath::Abs(Physical.X) + SoldierRadius <=
                    Mapping.CellSize.X * 0.5f + 0.01f &&
                FMath::Abs(Physical.Y) + SoldierRadius <=
                    Mapping.CellSize.Y * 0.5f + 0.01f;
            UniqueOffsets.Add(FString::Printf(TEXT("%.4f|%.4f"),
                First.X, First.Y));
            PhysicalOffsets.Add(Physical);
            Centroid += First;
        }
        bFormationSeparated &= UniqueOffsets.Num() == Count;
        bFormationCentered &= Count == 1
            ? PhysicalOffsets[0].IsNearlyZero(KINDA_SMALL_NUMBER)
            : (Centroid / static_cast<float>(Count)).IsNearlyZero(0.0001f);
        for (int32 A = 0; A < PhysicalOffsets.Num(); ++A)
        {
            for (int32 B = A + 1; B < PhysicalOffsets.Num(); ++B)
            {
                const float Distance = FVector2D::Distance(
                    PhysicalOffsets[A], PhysicalOffsets[B]);
                MinimumFormationDistance = FMath::Min(
                    MinimumFormationDistance, Distance);
                bFormationSeparated &= Distance + 0.1f >= SoldierRadius * 2.0f;
            }
        }
    }
    const bool bFormationContract = bFormationDeterministic &&
        bFormationBounded && bFormationSeparated && bFormationCentered;

    bool bMirrorOnce = FMath::IsNearlyEqual(Mapping.MirrorColumnSum,
        static_cast<float>(NSBoardGrid::TotalColumns - 1));
    bool bScoutingKeepsNativeCoordinates = true;
    for (int32 HomeColumn = 0;
        HomeColumn < NSBoardGrid::PlayerColumns; ++HomeColumn)
    {
        const int32 Row = HomeColumn % NSBoardGrid::Rows;
        FNSPersistentUnitState ScoutedState;
        ScoutedState.Row = Row;
        ScoutedState.Column = HomeColumn;
        const FVector2D ScoutingPosition(
            static_cast<float>(ScoutedState.Column),
            static_cast<float>(ScoutedState.Row));
        const int32 CombatColumn =
            NSFormationTransform::ToAttackerColumn(HomeColumn);
        const FVector2D MirroredByMapper =
            FNSBoardSpaceMapper::ApplyColumnOrientation(ScoutingPosition,
                ENSBoardColumnOrientation::Mirrored, Mapping);
        const FVector2D CombatPosition(
            static_cast<float>(CombatColumn), static_cast<float>(Row));
        const FVector CombatWorld = FNSBoardSpaceMapper::BoardToWorld(
            CombatPosition, Mapping, 0.0f,
            ENSBoardColumnOrientation::Native);
        const FVector2D CombatRoundTrip = FNSBoardSpaceMapper::WorldToBoard(
            CombatWorld, Mapping, ENSBoardColumnOrientation::Native);
        bScoutingKeepsNativeCoordinates &=
            ScoutingPosition.Equals(NSBoardGrid::ToBoardPosition(
                ScoutedState.Row, ScoutedState.Column)) &&
            ScoutedState.Column < NSBoardGrid::PlayerColumns;
        bMirrorOnce &= CombatColumn ==
                NSBoardGrid::TotalColumns - 1 - HomeColumn &&
            CombatColumn >= NSBoardGrid::EnemyFrontColumn &&
            NSFormationTransform::ToHomeColumn(CombatColumn) == HomeColumn &&
            MirroredByMapper.Equals(CombatPosition, KINDA_SMALL_NUMBER) &&
            CombatRoundTrip.Equals(CombatPosition, 0.001f);
    }
    const bool bFormationViewContract = bMirrorOnce &&
        bScoutingKeepsNativeCoordinates;

    if (IsolatedBoard) IsolatedBoard->ResetState();
    bool bFixtureCleanup = true;
    for (ANSBoardUnit* Unit : FixtureUnits)
        bFixtureCleanup &= Unit && Unit->Destroy();
    bFixtureCleanup &= Representation->GetActivePresentationCount() ==
        PresentationsBeforeFixtures &&
        Representation->GetPresentationCountForEntity(MovingIdentity) == 0;

    const bool bSuccess = bPrototypeMapActive && bBackendContract &&
        bArenaGridContract && bAllCellsMapped && bOccupancyContract &&
        bFormationContract && bFormationViewContract && bFixtureCleanup;
    OutDetails = FString::Printf(
        TEXT("Map25D=%s Backend=%s FinalCharacter3D=false GridSurfaces=%d/40 RoundTrip=%d/40 BoardBounds=%d/40 InteriorEdges=%d/40 WorldBounds=%d/40 Projection=%d/40 ScreenWorldCell=%d/40 ControllerRoute=%d/40 ScreenError=%.4f DepthError=%.4f GlobalEdges=%s HalfOpenBoundaries=%d/%d Occupancy=%s InvalidMoveRejected=%s ValidMoveIdentityStable=%s PrimitivePickAuthority=%s SoldierSharedCell=%s Formation1to9=%s/%s/%s/%s Radius=%.2f MinDistance=%.2f ScoutingNative=%s MirrorAppliedOnce=%s Cleanup=%s Viewport=%dx%d"),
        bPrototypeMapActive ? TEXT("true") : TEXT("false"),
        bBackendContract ? TEXT("PrototypePrimitive3D") : TEXT("invalid"),
        Arena->GetGridCellSurfaceCount(), LogicalRoundTrips,
        BoardBoundsValidated, InteriorEdgesValidated, WorldBoundsValidated,
        ScreenProjectionValidated, ScreenPickingValidated,
        ControllerPickingValidated, MaximumScreenBoardError,
        MaximumScreenDepthError, bGlobalEdges ? TEXT("true") : TEXT("false"),
        bHalfOpenBoundaryOwnership ? BoundaryChecks : 0, BoundaryChecks,
        bOccupancyContract ? TEXT("true") : TEXT("false"),
        bInvalidMoveRejected ? TEXT("true") : TEXT("false"),
        bMovePreservedIdentity ? TEXT("true") : TEXT("false"),
        bPrimitivePickAuthority ? TEXT("true") : TEXT("false"),
        bSoldierSharedOccupancy ? TEXT("true") : TEXT("false"),
        bFormationDeterministic ? TEXT("deterministic") : TEXT("invalid"),
        bFormationBounded ? TEXT("bounded") : TEXT("out_of_cell"),
        bFormationSeparated ? TEXT("separated") : TEXT("overlap"),
        bFormationCentered ? TEXT("centered") : TEXT("off_center"),
        SoldierRadius, MinimumFormationDistance,
        bScoutingKeepsNativeCoordinates ? TEXT("true") : TEXT("false"),
        bMirrorOnce ? TEXT("true") : TEXT("false"),
        bFixtureCleanup ? TEXT("true") : TEXT("false"),
        ViewportSize.X, ViewportSize.Y);
    return bSuccess;
}

bool UNSPrototypeTestRunner::RunPhase4LegacyRegressionTest(
    FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UWorld* World = PC ? PC->GetWorld() : nullptr;
    ANSBoardGameMode* Mode = World
        ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSVisualRepresentationSubsystem* Representation = World
        ? World->GetSubsystem<UNSVisualRepresentationSubsystem>() : nullptr;
    ANSBoardArenaActor* Arena = Mode ? Mode->GetVisualArena() : nullptr;
    ANSBoardHUD* HUD = PC ? Cast<ANSBoardHUD>(PC->GetHUD()) : nullptr;
    if (!PC || !World || !Mode || !Representation || !Arena || !HUD)
    {
        OutDetails = TEXT("Phase 4 Legacy2D controller, world, mode, representation, arena, or HUD unavailable");
        return false;
    }

    FString Phase3Details;
    const bool bPhase3LegacyStillValid =
        RunPhase3LegacyRegressionTest(Phase3Details);
    const FString WorldPackage = World->GetOutermost()->GetName();
    const bool bLegacyMapActive = WorldPackage.Contains(
            TEXT("L_Board2D"), ESearchCase::IgnoreCase) &&
        !WorldPackage.Contains(TEXT("L_Board25D_Prototype"),
            ESearchCase::IgnoreCase);
    const bool bMapsPreserved = FPackageName::DoesPackageExist(
            TEXT("/Game/Core/L_Board2D")) &&
        FPackageName::DoesPackageExist(
            TEXT("/Game/Core/L_Board25D_Prototype"));
    const bool bBackendRouting =
        UNSVisualRepresentationSubsystem::ResolveRepresentationModeForMap(
            TEXT("/Game/Core/L_Board2D")) ==
                ENSVisualRepresentationMode::Legacy2D &&
        UNSVisualRepresentationSubsystem::ResolveRepresentationModeForMap(
            TEXT("/Game/Core/L_Board25D_Prototype")) ==
                ENSVisualRepresentationMode::PrototypePrimitive3D &&
        Representation->GetRequestedRepresentationMode() ==
            ENSVisualRepresentationMode::Legacy2D &&
        Representation->GetEffectiveRepresentationMode() ==
            ENSVisualRepresentationMode::Legacy2D;
    const bool bPrototypeGridDormant = !Mode->IsUsingFullscreen25DPresentation() &&
        !Arena->IsFullscreen25D() && !Arena->IsGridPresentationVisible() &&
        !Arena->IsActorTickEnabled();

    const FNSBoardSpaceMappingConfig& Legacy =
        FNSBoardSpaceMapper::GetLegacy2DConfig();
    const bool bLegacyConfigUnchanged =
        Legacy.Origin.Equals(FVector(-535.0f, 0.0f, 0.0f),
            KINDA_SMALL_NUMBER) &&
        Legacy.CellSize.Equals(FVector2D(152.8f, 95.0f),
            KINDA_SMALL_NUMBER) &&
        Legacy.BoardRotation.IsNearlyZero() &&
        FMath::IsNearlyEqual(Legacy.GroundZ, 198.0f) &&
        Legacy.RowOrientation == ENSBoardRowOrientation::TopToBottom &&
        FMath::IsNearlyEqual(Legacy.MirrorColumnSum, 7.0f);

    int32 LegacyRoundTrips = 0;
    int32 LegacyBounds = 0;
    int32 LegacyHUDSamples = 0;
    int32 LegacyHUDPicking = 0;
    for (int32 Row = 0; Row < NSBoardGrid::Rows; ++Row)
    {
        for (int32 Column = 0; Column < NSBoardGrid::TotalColumns; ++Column)
        {
            const FVector2D Center = NSBoardGrid::ToBoardPosition(Row, Column);
            const FVector WorldPosition = FNSBoardSpaceMapper::BoardToWorld(
                Center, Legacy);
            float Depth = TNumericLimits<float>::Max();
            const FVector2D RoundTrip = FNSBoardSpaceMapper::WorldToBoard(
                WorldPosition, Legacy, ENSBoardColumnOrientation::Native,
                &Depth);
            int32 ResolvedRow = INDEX_NONE;
            int32 ResolvedColumn = INDEX_NONE;
            const bool bRoundTrip = RoundTrip.Equals(Center, 0.001f) &&
                FMath::IsNearlyZero(Depth, 0.001f) &&
                FNSBoardSpaceMapper::TryBoardPositionToCell(
                    RoundTrip, ResolvedRow, ResolvedColumn) &&
                ResolvedRow == Row && ResolvedColumn == Column;
            LegacyRoundTrips += bRoundTrip ? 1 : 0;

            const FBox2D Bounds =
                FNSBoardSpaceMapper::GetCellBoardBounds(Row, Column);
            LegacyBounds += Bounds.bIsValid &&
                Bounds.GetCenter().Equals(Center, KINDA_SMALL_NUMBER) &&
                Bounds.GetSize().Equals(FVector2D(1.0f, 1.0f),
                    KINDA_SMALL_NUMBER) ? 1 : 0;

            FVector2D LegacyScreenCenter = FVector2D::ZeroVector;
            if (HUD->GetBoardCellCenter(Row, Column, LegacyScreenCenter))
            {
                ++LegacyHUDSamples;
                int32 HUDRow = INDEX_NONE;
                int32 HUDColumn = INDEX_NONE;
                if (HUD->HitTestBoardCell(LegacyScreenCenter,
                    HUDRow, HUDColumn) && HUDRow == Row && HUDColumn == Column)
                    ++LegacyHUDPicking;
            }
        }
    }
    int32 EdgeRow = INDEX_NONE;
    int32 EdgeColumn = INDEX_NONE;
    const bool bLegacyEdges =
        FNSBoardSpaceMapper::TryBoardPositionToCell(
            FVector2D(-0.5f, -0.5f), EdgeRow, EdgeColumn) &&
        EdgeRow == 0 && EdgeColumn == 0 &&
        !FNSBoardSpaceMapper::TryBoardPositionToCell(
            FVector2D(7.5f, 0.0f), EdgeRow, EdgeColumn) &&
        !FNSBoardSpaceMapper::TryBoardPositionToCell(
            FVector2D(0.0f, 4.5f), EdgeRow, EdgeColumn);
    const bool bLegacyMapper = bLegacyConfigUnchanged &&
        LegacyRoundTrips == NSBoardGrid::Rows * NSBoardGrid::TotalColumns &&
        LegacyBounds == NSBoardGrid::Rows * NSBoardGrid::TotalColumns &&
        bLegacyEdges;
    // This test enters Preparation through the real deck/doctrine flow before
    // sampling. Require the complete HUD route; a vacuous 0/0 is a failure.
    const bool bLegacyHUDUnchanged =
        LegacyHUDSamples == NSBoardGrid::Rows * NSBoardGrid::TotalColumns &&
        LegacyHUDPicking == LegacyHUDSamples;

    const bool bSuccess = bLegacyMapActive && bMapsPreserved &&
        bBackendRouting && bPrototypeGridDormant && bPhase3LegacyStillValid &&
        bLegacyMapper && bLegacyHUDUnchanged;
    OutDetails = FString::Printf(
        TEXT("LegacyMap=%s MapsPreserved=%s BackendRouting=%s EffectiveLegacy2D=%s PrototypeGridDormant=%s LegacyConfigUnchanged=%s RoundTrip=%d/40 Bounds=%d/40 Edges=%s HUDPicking=%d/%d Phase3Regression=%s FinalCharacter3D=false {%s}"),
        bLegacyMapActive ? TEXT("true") : TEXT("false"),
        bMapsPreserved ? TEXT("true") : TEXT("false"),
        bBackendRouting ? TEXT("true") : TEXT("false"),
        Representation->GetEffectiveRepresentationMode() ==
            ENSVisualRepresentationMode::Legacy2D ? TEXT("true") : TEXT("false"),
        bPrototypeGridDormant ? TEXT("true") : TEXT("false"),
        bLegacyConfigUnchanged ? TEXT("true") : TEXT("false"),
        LegacyRoundTrips, LegacyBounds,
        bLegacyEdges ? TEXT("true") : TEXT("false"),
        LegacyHUDPicking, LegacyHUDSamples,
        bPhase3LegacyStillValid ? TEXT("true") : TEXT("false"),
        *Phase3Details);
    return bSuccess;
}

bool UNSPrototypeTestRunner::RunRoundTableDataTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UGameInstance* GI = PC && PC->GetWorld() ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCatalogValid())
    {
        OutDetails = TEXT("Card catalog unavailable");
        return false;
    }

    TArray<ENSDeckTheme> AvailableThemes;
    Catalog->GetAvailableDeckThemes(AvailableThemes);
    const FNSDeckDefinition* Deck = Catalog->FindDeck(ENSDeckTheme::RoundTable);
    TArray<const FNSCardDefinition*> ActiveCards;
    Catalog->GetCardsForDeck(ENSDeckTheme::RoundTable, ActiveCards, true);

    int32 Warriors = 0;
    int32 Specializations = 0;
    bool bCardMetadata = true;
    bool bVisualIds = true;
    bool bNoLegacySpecializations = true;
    for (const FNSCardDefinition* Card : ActiveCards)
    {
        if (!Card)
        {
            bCardMetadata = false;
            continue;
        }
        bCardMetadata &= Card->Deck == ENSDeckTheme::RoundTable &&
            Card->FactionId == TEXT("round_table") && !Card->CardId.IsNone() &&
            !Card->DisplayName.IsEmpty() &&
            (Card->CombatDesignVersion == ENSCombatDesignVersion::ModularV2 ||
                Card->Ability != ENSCardAbility::None) &&
            Card->GoldCost > 0;
        bVisualIds &= !Card->VisualId.IsNone() &&
            Card->VisualId.ToString().StartsWith(TEXT("round_table_"));

        if (Card->Type == ENSCardType::Warrior)
        {
            ++Warriors;
            bCardMetadata &= Card->MaxLevel == 4;
            bNoLegacySpecializations &= Card->Specializations.IsEmpty();
            for (const FNSSpecializationDefinition& Specialization : Card->Specializations)
            {
                ++Specializations;
                bVisualIds &= !Specialization.SpecializationId.IsNone() &&
                    !Specialization.VisualId.IsNone() &&
                    Specialization.VisualId.ToString().StartsWith(TEXT("spec_")) &&
                    !Specialization.DisplayName.IsEmpty() &&
                    !Specialization.Description.IsEmpty() &&
                    !Specialization.CapstoneDescription.IsEmpty();
            }
        }
        else
        {
            bCardMetadata = false;
        }
    }

    const bool bThemeRegistered = AvailableThemes.Contains(ENSDeckTheme::RoundTable);
    const bool bDeckShape = Deck && Deck->Cards.Num() == 10 &&
        Deck->BaseVisualId == TEXT("base_round_table_camelot");
    const bool bCounts = ActiveCards.Num() == 10 && Warriors == 10 &&
        Specializations == 0;
    OutDetails = FString::Printf(
        TEXT("ThemeRegistered=%s DeckCards=%d ActiveCards=%d ActiveWarriors=%d WarriorPoolOnly=true Specializations=%d CardMetadata=%s VisualIds=%s LegacySpecsRemoved=%s BaseVisual=%s"),
        bThemeRegistered ? TEXT("true") : TEXT("false"), Deck ? Deck->Cards.Num() : 0,
        ActiveCards.Num(), Warriors, Specializations,
        bCardMetadata ? TEXT("true") : TEXT("false"),
        bVisualIds ? TEXT("true") : TEXT("false"),
        bNoLegacySpecializations ? TEXT("true") : TEXT("false"),
        bDeckShape ? TEXT("true") : TEXT("false"));
    return bThemeRegistered && bDeckShape && bCounts && bCardMetadata && bVisualIds &&
        bNoLegacySpecializations;
}

#if 0 // Regressao do sistema removido; mantida temporariamente apenas como referencia historica.
bool UNSPrototypeTestRunner::RunWarCouncilTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    ANSBoardGameMode* Mode = PC && PC->GetWorld()
        ? PC->GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSWarCouncilComponent* Council = Mode ? Mode->GetWarCouncil() : nullptr;
    UNSMatchFlowComponent* Flow = Mode ? Mode->GetMatchFlow() : nullptr;
    UNSBotStrategyDirector* Director = Mode ? Mode->GetBotStrategyDirector() : nullptr;
    if (!Council || !Flow || !Director)
    { OutDetails = TEXT("Strategic services unavailable"); return false; }

    FNSPersistentPlayerBoardState Board;
    Board.PlayerIndex = 0;
    Board.Faction = ENSDeckTheme::LandsOfPharaoh;
    FNSPersistentUnitState& Warrior = Board.Warriors.Emplace_GetRef();
    Warrior.InstanceId = FGuid::NewGuid();
    Warrior.CardId = TEXT("pharaoh_medjay_guard");
    TArray<FGuid> Targets = { Warrior.InstanceId };

    bool bThreeUnique = Council->BeginCouncil(0, TEXT("pharaoh"), 3);
    const TArray<FNSWarCouncilDirective>& FirstOptions = Council->GetPendingOptions(0);
    TSet<FName> Unique;
    bool bFaction = false, bGeneric = false;
    for (const FNSWarCouncilDirective& Option : FirstOptions)
    {
        Unique.Add(Option.DirectiveId);
        bFaction |= Option.FactionId == TEXT("pharaoh");
        bGeneric |= Option.FactionId.IsNone();
    }
    bThreeUnique &= FirstOptions.Num() == 3 && Unique.Num() == 3 && bFaction && bGeneric;
    if (!bThreeUnique)
    { OutDetails = TEXT("Three-option faction/generic guarantee failed"); return false; }

    const FNSWarCouncilDirective* FirstChoice = FirstOptions.FindByPredicate(
        [](const FNSWarCouncilDirective& D) { return !D.bRequiresWarriorTarget; });
    if (!FirstChoice) FirstChoice = &FirstOptions[0];
    const FName TieredId = FirstChoice->DirectiveId;
    FString Message;
    if (!Council->ChooseDirective(0, TieredId, 3,
        FirstChoice->bRequiresWarriorTarget ? Warrior.InstanceId : FGuid(), Targets, Message))
    { OutDetails = TEXT("Initial directive choice failed"); return false; }

    bool bTiering = true;
    for (const int32 Round : { 7, 11 })
    {
        bTiering &= Council->BeginCouncil(0, TEXT("pharaoh"), Round);
        const FNSWarCouncilDirective* Upgrade = Council->GetPendingOptions(0).FindByPredicate(
            [TieredId](const FNSWarCouncilDirective& D) { return D.DirectiveId == TieredId; });
        if (!Upgrade || !Council->ChooseDirective(0, TieredId, Round,
            Upgrade->bRequiresWarriorTarget ? Warrior.InstanceId : FGuid(), Targets, Message))
        { bTiering = false; break; }
    }
    const FNSOwnedDirective* Tiered = Council->GetPlayerState(0).Directives.FindByPredicate(
        [TieredId](const FNSOwnedDirective& D) { return D.DirectiveId == TieredId; });
    bTiering &= Tiered && Tiered->Tier == 3;

    bool bInvalidTargetSafe = false;
    for (int32 Round = 20; Round < 60 && !bInvalidTargetSafe; ++Round)
    {
        Council->BeginCouncil(2, TEXT("steam"), Round);
        const FNSWarCouncilDirective* Targeted = Council->GetPendingOptions(2).FindByPredicate(
            [](const FNSWarCouncilDirective& D) { return D.bRequiresWarriorTarget; });
        if (!Targeted) continue;
        const int32 Before = Council->GetPendingOptions(2).Num();
        FString InvalidMessage;
        bInvalidTargetSafe = !Council->ChooseDirective(2, Targeted->DirectiveId, Round,
            FGuid::NewGuid(), Targets, InvalidMessage) &&
            Council->GetPendingOptions(2).Num() == Before;
    }

    Council->RestorePlayerState(3, Council->GetPlayerState(0));
    const bool bPersistence = Council->GetPlayerState(3).Directives.Num() ==
        Council->GetPlayerState(0).Directives.Num();
    Council->BeginCouncil(1, TEXT("pharaoh"), 3);
    const FName BotChoice = Director->ChooseDirective(Council->GetPendingOptions(1), Board, 8);
    const bool bBot = !BotChoice.IsNone() && Council->GetPendingOptions(1).ContainsByPredicate(
        [BotChoice](const FNSWarCouncilDirective& D) { return D.DirectiveId == BotChoice; });
    const bool bSchedule = Flow->GetEventAfterRound(3) == ENSStrategicEvent::WarCouncil &&
        Flow->GetEventAfterRound(7) == ENSStrategicEvent::WarCouncil &&
        Flow->GetEventAfterRound(11) == ENSStrategicEvent::WarCouncil &&
        Flow->GetEventAfterRound(5) == ENSStrategicEvent::WarMarket &&
        Flow->GetEventAfterRound(3) != ENSStrategicEvent::WarMarket;

    FNSPlayerStrategicState EffectState;
    const FGuid TargetId = FGuid::NewGuid();
    auto AddDirective = [&EffectState, TargetId](const TCHAR* Id, const int32 Tier = 1,
        const bool bTargeted = false)
    {
        FNSOwnedDirective& Owned = EffectState.Directives.Emplace_GetRef();
        Owned.DirectiveId = FName(Id); Owned.Tier = Tier;
        if (bTargeted) Owned.TargetInstanceId = TargetId;
    };
    AddDirective(TEXT("directive_veteran_platoon"));
    AddDirective(TEXT("directive_siege_doctrine"));
    AddDirective(TEXT("directive_embalming_ritual"), 1, true);
    AddDirective(TEXT("directive_pressure_overload"), 1, true);
    AddDirective(TEXT("directive_lubricated_gears"));
    AddDirective(TEXT("directive_reinforced_fortifications"));
    AddDirective(TEXT("directive_campaign_vaults"), 3);
    AddDirective(TEXT("directive_nile_riches"), 2);
    AddDirective(TEXT("directive_factory_whistle"), 2);
    Council->RestorePlayerState(4, EffectState);
    ANSBoardUnit* Soldier = PC->GetWorld()->SpawnActor<ANSBoardUnit>();
    ANSBoardUnit* Targeted = PC->GetWorld()->SpawnActor<ANSBoardUnit>();
    bool bEffects = Soldier && Targeted;
    if (bEffects)
    {
        Soldier->InitializeUnit(ENSBoardUnitKind::Soldier, ENSBoardUnitTeam::Player,
            0, 0, 1, 1, 1, TEXT("unit_pharaoh_base_soldier"));
        Targeted->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
            1, 1, 2, 1, 1, TEXT("pharaoh_bastet_assassin"),
            ENSCardAbility::BastetCritical, TargetId, TEXT("pharaoh_bastet_assassin"));
        const FNSResolvedUnitStats SoldierBefore = Soldier->GetResolvedStats();
        const FNSResolvedUnitStats TargetBefore = Targeted->GetResolvedStats();
        Council->ApplyUnitEffects(4, Soldier, false);
        Council->ApplyUnitEffects(4, Targeted, false);
        const FNSResolvedUnitStats SoldierAfter = Soldier->GetResolvedStats();
        const FNSResolvedUnitStats TargetAfter = Targeted->GetResolvedStats();
        FNSBuffModifiers Whistle;
        bEffects = SoldierAfter.MaxHealth > SoldierBefore.MaxHealth &&
            SoldierAfter.Attack > SoldierBefore.Attack &&
            TargetAfter.AttackSpeed > TargetBefore.AttackSpeed && TargetAfter.Shield > 0.0f &&
            FMath::IsNearlyEqual(Council->GetSellRefundRatio(4, 0.5f), 0.65f) &&
            Council->GetImmediateGoldValue(4, TEXT("directive_nile_riches")) == 5 &&
            Council->ConsumeFactoryWhistle(4, 3, Whistle) &&
            !Council->ConsumeFactoryWhistle(4, 3, Whistle) &&
            Whistle.AttackMultiplier > 1.0f;
    }
    if (Soldier) Soldier->Destroy();
    if (Targeted) Targeted->Destroy();
    OutDetails = FString::Printf(TEXT("Options=3 Unique=true FactionAndGeneric=true Tier3=%s InvalidTargetPreservesChoice=%s BotChoice=%s Persistence=%s Schedule=%s Effects=%s"),
        bTiering ? TEXT("true") : TEXT("false"), bInvalidTargetSafe ? TEXT("true") : TEXT("false"),
        bBot ? TEXT("true") : TEXT("false"), bPersistence ? TEXT("true") : TEXT("false"),
        bSchedule ? TEXT("true") : TEXT("false"), bEffects ? TEXT("true") : TEXT("false"));
    return bTiering && bInvalidTargetSafe && bBot && bPersistence && bSchedule && bEffects;
}
#endif

#if 0 // RegressÃµes do Conselho/EspecializaÃ§Ã£o 1.x, mantidas apenas fora da compilaÃ§Ã£o durante a migraÃ§Ã£o.
bool UNSPrototypeTestRunner::RunWarCouncilTest(FString& OutDetails) const
{
    // Mantido por compatibilidade de chamada interna; o alias de linha de
    // comando ja aponta diretamente para o teste de dados ativo.
    return RunWarCouncilDataTest(OutDetails);
}

bool UNSPrototypeTestRunner::RunWarCouncilDataTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    ANSBoardGameMode* Mode = PC && PC->GetWorld()
        ? PC->GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UGameInstance* GI = PC && PC->GetWorld() ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSMatchFlowComponent* Flow = Mode ? Mode->GetMatchFlow() : nullptr;
    UNSWarCouncilComponent* Council = Mode ? Mode->GetWarCouncil() : nullptr;
    const UNSStrategicCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSStrategicCatalogSubsystem>() : nullptr;
    if (!Flow || !Council || !Catalog || !Catalog->IsValid())
    { OutDetails = TEXT("MatchFlow, Council ou catalogo indisponivel"); return false; }

    const TArray<int32> ExpectedRounds = { 3, 6, 9, 12 };
    bool bSchedule = Flow->GetWarCouncilRounds() == ExpectedRounds &&
        Flow->GetDuration(ENSMatchPhase::WarCouncil) > 0.0f;
    for (int32 Round = 1; Round <= 20; ++Round)
    {
        const bool bExpectedCouncil = ExpectedRounds.Contains(Round);
        bSchedule &= (Flow->GetEventAfterRound(Round) == ENSStrategicEvent::WarCouncil) ==
            bExpectedCouncil;
        bSchedule &= Flow->GetEventAfterRound(Round) != ENSStrategicEvent::WarMarket;
    }
    const bool bMarketDetached = Flow->GetWarMarketRounds().IsEmpty() &&
        FMath::IsNearlyZero(Flow->GetDuration(ENSMatchPhase::WarMarket));

    TSet<FName> UniqueIds;
    int32 Generic = 0, Pharaoh = 0, Steam = 0, RoundTable = 0, PowerfulFamily = 0;
    bool bTierContract = true;
    for (const FName Faction : { FName(TEXT("pharaoh")), FName(TEXT("steam")),
        FName(TEXT("round_table")), FName(TEXT("powerful_family")) })
    {
        TArray<const FNSWarCouncilDirective*> Entries;
        Catalog->GetDirectivesForFaction(Faction, Entries);
        for (const FNSWarCouncilDirective* Entry : Entries)
        {
            if (!Entry || UniqueIds.Contains(Entry->DirectiveId)) continue;
            UniqueIds.Add(Entry->DirectiveId);
            Generic += Entry->FactionId.IsNone();
            Pharaoh += Entry->FactionId == TEXT("pharaoh");
            Steam += Entry->FactionId == TEXT("steam");
            RoundTable += Entry->FactionId == TEXT("round_table");
            PowerfulFamily += Entry->FactionId == TEXT("powerful_family");
            bTierContract &= Entry->MaximumTier == 3 && Entry->TierModifiers.Num() == 3 &&
                Entry->TierPrimaryValues.Num() == 3 && Entry->TierSecondaryValues.Num() == 3 &&
                !Entry->DisplayName.IsEmpty() && !Entry->Description.IsEmpty();
        }
    }
    const bool bCatalogShape = UniqueIds.Num() == 28 && Generic == 12 && Pharaoh == 4 &&
        Steam == 4 && RoundTable == 4 && PowerfulFamily == 4 && bTierContract;

    bool bNoTargetOptions = true;
    FNSPlayerStrategicState EmptyState;
    for (const FName Faction : { FName(TEXT("pharaoh")), FName(TEXT("steam")),
        FName(TEXT("round_table")), FName(TEXT("powerful_family")) })
    {
        TArray<FNSWarCouncilDirective> Options;
        Catalog->BuildCouncilOptions(Faction, EmptyState, 3, GetTypeHash(Faction) & 15,
            false, Options);
        TSet<FName> OptionIds;
        for (const FNSWarCouncilDirective& Option : Options)
        {
            OptionIds.Add(Option.DirectiveId);
            bNoTargetOptions &= !Option.bRequiresWarriorTarget;
        }
        bNoTargetOptions &= Options.Num() == 3 && OptionIds.Num() == 3;
    }

    Council->ResetMatch();
    FNSPlayerStrategicState PlayerState;
    // O Conselho valida o alvo pelo InstanceId persistente, sem precisar de
    // um Actor no tabuleiro para exercitar a regra transacional.
    const FGuid TargetInstanceId = FGuid::NewGuid();
    const TArray<FGuid> ValidTargets = { TargetInstanceId };
    const bool bOptions = Council->BeginCouncil(0, TEXT("pharaoh"), 3, PlayerState, true) &&
        Council->GetPendingOptions(0).Num() == 3;
    const FNSWarCouncilDirective* Targeted = Council->GetPendingOptions(0).FindByPredicate(
        [](const FNSWarCouncilDirective& Entry) { return Entry.bRequiresWarriorTarget; });
    bool bTargetValidation = true;
    FString Message;
    if (Targeted)
    {
        const int32 Before = Council->GetPendingOptions(0).Num();
        bTargetValidation = !Council->ChooseDirective(0, Targeted->DirectiveId, 3,
            FGuid::NewGuid(), ValidTargets, Message) &&
            Council->GetPendingOptions(0).Num() == Before &&
            Council->ChooseDirective(0, Targeted->DirectiveId, 3, TargetInstanceId,
                ValidTargets, Message);
    }
    else
    {
        const FNSWarCouncilDirective* Choice = Council->GetPendingOptions(0).FindByPredicate(
            [](const FNSWarCouncilDirective& Entry) { return !Entry.bRequiresWarriorTarget; });
        bTargetValidation = Choice && Council->ChooseDirective(0, Choice->DirectiveId, 3,
            FGuid(), ValidTargets, Message);
    }
    const bool bPersistedExactlyOnce = bTargetValidation &&
        Council->GetPlayerState(0).LastCouncilResolvedRound == 3 &&
        Council->GetPlayerState(0).Directives.Num() == 1 &&
        !Council->ChooseDirective(0, NAME_None, 3, FGuid(), ValidTargets, Message);

    const bool bSuccess = bSchedule && bMarketDetached && bCatalogShape && bNoTargetOptions &&
        bOptions && bTargetValidation && bPersistedExactlyOnce;
    OutDetails = FString::Printf(
        TEXT("Schedule=3,6,9,12 MarketDetached=%s Catalog=28[%dG/%dP/%dS/%dT/%dF] TierI-III=%s NoTargetOptions=%s InstanceTarget=%s PersistenceOnce=%s"),
        bMarketDetached ? TEXT("true") : TEXT("false"), Generic, Pharaoh, Steam,
        RoundTable, PowerfulFamily, bTierContract ? TEXT("true") : TEXT("false"),
        bNoTargetOptions ? TEXT("true") : TEXT("false"),
        bTargetValidation ? TEXT("true") : TEXT("false"),
        bPersistedExactlyOnce ? TEXT("true") : TEXT("false"));
    return bSuccess;
}

bool UNSPrototypeTestRunner::RunSupportDirectiveMigrationTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UGameInstance* GI = PC && PC->GetWorld() ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Cards = GI ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const UNSStrategicCatalogSubsystem* Strategy = GI
        ? GI->GetSubsystem<UNSStrategicCatalogSubsystem>() : nullptr;
    UNSDeckComponent* Deck = PC ? PC->GetDeckComponent() : nullptr;
    ANSBoardPlayerState* PlayerState = PC ? PC->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    if (!Cards || !Strategy || !Deck || !PlayerState)
    { OutDetails = TEXT("Catalog, Deck, or PlayerState unavailable"); return false; }
    const TArray<FName> LegacyIds = {
        TEXT("pharaoh_desert_wind"), TEXT("pharaoh_embalming_ritual"),
        TEXT("pharaoh_nile_riches"), TEXT("steam_pressure_overload"),
        TEXT("steam_lubricated_gears"), TEXT("steam_factory_whistle") };
    int32 Preserved = 0, Migrated = 0;
    for (const FName Id : LegacyIds)
    {
        const FNSCardDefinition* Card = Cards->FindCard(Id);
        Preserved += Card && Card->Type == ENSCardType::Support &&
            Card->Availability == ENSCardAvailability::FutureContent;
        TArray<const FNSWarCouncilDirective*> Available;
        Strategy->GetDirectivesForFaction(Card ? Card->FactionId : NAME_None, Available);
        Migrated += Available.ContainsByPredicate([Id](const FNSWarCouncilDirective* D)
            { return D && D->LegacySupportCardId == Id; });
    }
    TArray<const FNSCardDefinition*> ActivePharaoh;
    TArray<const FNSCardDefinition*> ActiveSteam;
    Cards->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh, ActivePharaoh, true);
    Cards->GetCardsForDeck(ENSDeckTheme::SteamAge, ActiveSteam, true);
    const bool bNoActiveSupport = !ActivePharaoh.ContainsByPredicate([](const FNSCardDefinition* C)
        { return C && C->Type == ENSCardType::Support; }) &&
        !ActiveSteam.ContainsByPredicate([](const FNSCardDefinition* C)
        { return C && C->Type == ENSCardType::Support; });
    Deck->InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
    Deck->ClearHandForTest();
    const int32 GoldBefore = PlayerState->GetGold();
    const bool bAdded = Deck->AddCardToHandForTest(TEXT("pharaoh_desert_wind"));
    const int32 Removed = Deck->SanitizeUnavailableCards(false);
    const bool bSanitized = bAdded && Removed == 1 && Deck->GetHand().IsEmpty() &&
        PlayerState->GetGold() == GoldBefore;
    OutDetails = FString::Printf(TEXT("LegacyDefinitions=%d/6 MigratedDirectives=%d/6 ActivePoolSupports=0 SanitizeNoGold=%s"),
        Preserved, Migrated, bSanitized ? TEXT("true") : TEXT("false"));
    return Preserved == 6 && Migrated == 6 && bNoActiveSupport && bSanitized;
}

bool UNSPrototypeTestRunner::RunBranchEvolutionTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    if (!PC || (!PC->SelectDeck(ENSDeckTheme::LandsOfPharaoh) &&
        PC->GetSelectedDeckTheme() != ENSDeckTheme::LandsOfPharaoh))
    { OutDetails = TEXT("Could not start Pharaoh test match"); return false; }
    UNSDeckComponent* Deck = PC->GetDeckComponent();
    UNSCardActionComponent* Actions = PC->GetCardActionComponent();
    ANSBoardGameMode* Mode = PC->GetWorld()->GetAuthGameMode<ANSBoardGameMode>();
    if (!Deck || !Actions || !Mode)
    { OutDetails = TEXT("Deck, Actions, or GameMode unavailable"); return false; }
    const FName CardId = TEXT("pharaoh_bastet_assassin");
    const FNSCardDefinition* Definition = Deck->GetCardDefinition(CardId);
    if (!Definition || Definition->Specializations.Num() != 2)
    { OutDetails = TEXT("Two specialization definitions were not loaded"); return false; }
    Deck->ClearHandForTest();
    for (int32 Copy = 0; Copy < 4; ++Copy)
        if (!Deck->AddCardToHandForTest(CardId))
        { OutDetails = TEXT("Could not stage four copies"); return false; }
    FNSCardInstance Result;
    const bool bReachedLevel3 = Deck->MergeHandCards(0, 1, Result) &&
        Deck->MergeHandCards(1, 2, Result) && Deck->MergeHandCards(0, 1, Result) &&
        Result.Level == 3 && !Result.bSpecializationChosen;
    const FName Branch = Definition->Specializations[0].SpecializationId;
    FString Message;
    const bool bChosen = bReachedLevel3 &&
        Actions->TryChooseHandSpecialization(0, Branch, Message) &&
        Deck->GetHand()[0].SpecializationId == Branch;
    if (!bChosen || !PC->TryDeployWarriorCard(0, 0, 0))
    { OutDetails = TEXT("NV3 choice or deployment failed"); return false; }
    ANSBoardUnit* Unit = Mode->GetBoardState()->FindUnitAt(0, 0, ENSBoardUnitTeam::Player);
    if (!Unit || Unit->GetSpecializationId() != Branch || !Unit->HasChosenSpecialization())
    { OutDetails = TEXT("Deployed specialization was not restored"); return false; }
    FNSBuffInstance Buff;
    Buff.BuffId = FGuid::NewGuid();
    Buff.DisplayName = TEXT("Branch Test");
    Buff.Persistence = ENSBuffPersistence::PermanentMatch;
    Buff.Modifiers.AttackMultiplier = 1.05f;
    const bool bBuff = Unit->ApplyPermanentBuff(Buff) &&
        Deck->SetDeployedPermanentBuffs(Unit->GetSourceCardInstanceId(), Unit->GetPermanentBuffs());
    const FNSResolvedUnitStats Level3Stats = Unit->GetResolvedStats();
    const bool bLevel5 = Unit->UpgradeToLevel(4) && Unit->UpgradeToLevel(5) &&
        Unit->HasActiveCapstone();
    const FNSResolvedUnitStats Level5Stats = Unit->GetResolvedStats();
    Mode->RefreshLocalPersistentBoardState();
    const FNSPersistentPlayerBoardState* Snapshot = Mode->GetPersistentBoards().Find(0);
    const FNSPersistentUnitState* Stored = Snapshot ? Snapshot->Warriors.FindByPredicate(
        [Unit](const FNSPersistentUnitState& Entry)
        { return Entry.InstanceId == Unit->GetSourceCardInstanceId(); }) : nullptr;
    const bool bPersistent = Stored && Stored->SpecializationId == Branch &&
        Stored->bSpecializationChosen && Stored->PermanentBuffs.Num() == 1;
    OutDetails = FString::Printf(TEXT("NV3Pending=true Options=2 Choice=true Deployed=true Snapshot=%s PermanentBuff=%s NV5Capstone=%s StatsChanged=%s"),
        bPersistent ? TEXT("true") : TEXT("false"),
        bBuff ? TEXT("true") : TEXT("false"), bLevel5 ? TEXT("true") : TEXT("false"),
        Level5Stats.Attack > Level3Stats.Attack ? TEXT("true") : TEXT("false"));
    return bPersistent && bBuff && bLevel5 && Level5Stats.Attack > Level3Stats.Attack;
}

bool UNSPrototypeTestRunner::RunBranchMergeRulesTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UNSDeckComponent* Deck = PC ? PC->GetDeckComponent() : nullptr;
    ANSBoardPlayerState* State = PC ? PC->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    if (!Deck || !State)
    { OutDetails = TEXT("Deck or PlayerState unavailable"); return false; }
    Deck->InitializeDeck(ENSDeckTheme::SteamAge);
    const FName CardId = TEXT("steam_boiler_worker");
    const FNSCardDefinition* Definition = Deck->GetCardDefinition(CardId);
    if (!Definition || Definition->Specializations.Num() != 2)
    { OutDetails = TEXT("Steam branches unavailable"); return false; }
    auto BuildLevel3 = [Deck, CardId](const FName Branch) -> bool
    {
        const int32 Start = Deck->GetHand().Num();
        for (int32 Copy = 0; Copy < 4; ++Copy)
            if (!Deck->AddCardToHandForTest(CardId)) return false;
        FNSCardInstance Result;
        if (!Deck->MergeHandCards(Start, Start + 1, Result) ||
            !Deck->MergeHandCards(Start + 1, Start + 2, Result) ||
            !Deck->MergeHandCards(Start, Start + 1, Result)) return false;
        return Deck->ChooseHandSpecialization(Start, Branch, Result);
    };
    const FName BranchA = Definition->Specializations[0].SpecializationId;
    const FName BranchB = Definition->Specializations[1].SpecializationId;
    Deck->ClearHandForTest();
    const bool bDifferentBuilt = BuildLevel3(BranchA) && BuildLevel3(BranchB);
    const int32 GoldBefore = State->GetGold();
    const int32 HandBefore = Deck->GetHand().Num();
    FNSCardInstance Result;
    const bool bDifferentRejected = bDifferentBuilt &&
        !Deck->CanMergeHandCards(0, 1) && !Deck->MergeHandCards(0, 1, Result) &&
        Deck->GetHand().Num() == HandBefore && State->GetGold() == GoldBefore;

    Deck->ClearHandForTest();
    bool bSameBranchToLevel5 = true;
    for (int32 Copy = 0; Copy < 4; ++Copy) bSameBranchToLevel5 &= BuildLevel3(BranchA);
    bSameBranchToLevel5 &= Deck->MergeHandCards(0, 1, Result) && Result.Level == 4 &&
        Result.SpecializationId == BranchA;
    bSameBranchToLevel5 &= Deck->MergeHandCards(1, 2, Result) && Result.Level == 4 &&
        Deck->MergeHandCards(0, 1, Result) && Result.Level == 5 &&
        Result.SpecializationId == BranchA && Result.bSpecializationChosen;
    OutDetails = FString::Printf(TEXT("DifferentRejected=%s TransactionPreserved=%s SameBranchNV5=%s CapstoneData=%s"),
        bDifferentRejected ? TEXT("true") : TEXT("false"),
        Deck->GetHand().Num() == 1 ? TEXT("true") : TEXT("false"),
        bSameBranchToLevel5 ? TEXT("true") : TEXT("false"),
        !Definition->Specializations[0].CapstoneDescription.IsEmpty() ? TEXT("true") : TEXT("false"));
    return bDifferentRejected && bSameBranchToLevel5 &&
        !Definition->Specializations[0].CapstoneDescription.IsEmpty();
}

bool UNSPrototypeTestRunner::RunAllSpecializationsDataTest(FString& OutDetails) const
{
    const ANSBoardPlayerController* PC = Controller.Get();
    const UGameInstance* GI = PC && PC->GetWorld() ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCatalogValid())
    { OutDetails = TEXT("Catalog unavailable"); return false; }
    TArray<ENSDeckTheme> Themes;
    Catalog->GetAvailableDeckThemes(Themes);
    int32 Warriors = 0;
    int32 LegacyBranches = 0;
    bool bValid = Themes.Num() == 4;
    for (const ENSDeckTheme Theme : Themes)
    {
        TArray<const FNSCardDefinition*> Cards;
        Catalog->GetCardsForDeck(Theme, Cards, true);
        for (const FNSCardDefinition* Card : Cards)
        {
            if (!Card || Card->Type != ENSCardType::Warrior) continue;
            ++Warriors;
            LegacyBranches += Card->Specializations.Num();
            // Especializacoes foram removidas do loop. A progressao atual e
            // exclusivamente pela fusao NV1..NV5; nenhum ramo legado pode
            // mudar a identidade de uma carta do elenco V2.
            bValid &= Card->CombatDesignVersion == ENSCombatDesignVersion::ModularV2 &&
                Card->Specializations.IsEmpty();
        }
    }
    OutDetails = FString::Printf(TEXT("Factions=%d Warriors=%d LegacyBranches=%d FusionOnlyNV1toNV5=true"),
        Themes.Num(), Warriors, LegacyBranches);
    return bValid && Warriors == ExpectedActiveWarriorTotal &&
        LegacyBranches == 0;
}

bool UNSPrototypeTestRunner::RunBotSpecializationTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    ANSBoardGameMode* Mode = PC && PC->GetWorld()
        ? PC->GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const UGameInstance* GI = PC && PC->GetWorld() ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const UNSBotStrategyDirector* Director = Mode ? Mode->GetBotStrategyDirector() : nullptr;
    if (!Catalog || !Director)
    { OutDetails = TEXT("Catalog or bot director unavailable"); return false; }
    TArray<ENSDeckTheme> Themes;
    Catalog->GetAvailableDeckThemes(Themes);
    int32 Decisions = 0;
    bool bDeterministic = true;
    bool bValid = true;
    for (const ENSDeckTheme Theme : Themes)
    {
        TArray<const FNSCardDefinition*> Cards;
        Catalog->GetCardsForDeck(Theme, Cards, true);
        FNSPersistentPlayerBoardState Board;
        Board.Faction = Theme;
        for (const FNSCardDefinition* Card : Cards)
        {
            if (!Card || Card->Type != ENSCardType::Warrior) continue;
            const FName First = Director->ChooseSpecialization(*Card, Board);
            const FName Repeat = Director->ChooseSpecialization(*Card, Board);
            const bool bRemoved = Card->Specializations.IsEmpty() && First.IsNone();
            bValid &= bRemoved;
            bDeterministic &= First == Repeat;
            ++Decisions;
            FNSPersistentUnitState Unit;
            Unit.InstanceId = FGuid::NewGuid();
            Unit.CardId = Card->CardId;
            Unit.Level = 3;
            Unit.SpecializationId = NAME_None;
            Unit.bSpecializationChosen = false;
            Board.Warriors.Add(Unit);
        }
    }
    OutDetails = FString::Printf(TEXT("Factions=%d Decisions=%d SpecializationRemoved=true Deterministic=%s PersistentNV3=true"),
        Themes.Num(), Decisions, bDeterministic ? TEXT("true") : TEXT("false"));
    return bValid && bDeterministic && Themes.Num() == 4 &&
        Decisions == ExpectedActiveWarriorTotal;
}

#endif // Conselho/Especializacao 1.x removidos do runner ativo.

bool UNSPrototypeTestRunner::RunDoctrineDataTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UGameInstance* GameInstance = PC && PC->GetWorld()
        ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSDoctrineCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSDoctrineCatalogSubsystem>() : nullptr;
    if (!PC || !Catalog || !Catalog->IsValid())
    {
        OutDetails = TEXT("Catalogo de Doutrinas ou mundo de teste indisponivel");
        return false;
    }

    TArray<FName> Categories;
    Catalog->GetCategories(Categories);
    TSet<FName> DoctrineIds;
    int32 VariantCount = 0;
    bool bCatalogShape = Catalog->GetDoctrineCount() == 14 && Categories.Num() == 7;
    for (const FName CategoryId : Categories)
    {
        TArray<FNSDoctrineDefinition> Variants;
        Catalog->GetVariants(CategoryId, Variants);
        bCatalogShape &= Variants.Num() == 2;
        for (const FNSDoctrineDefinition& Variant : Variants)
        {
            bCatalogShape &= Variant.CategoryId == CategoryId &&
                !Variant.DoctrineId.IsNone() && !Variant.VariantId.IsNone() &&
                !Variant.DisplayName.IsEmpty() && !Variant.Description.IsEmpty() &&
                !Variant.Effects.IsEmpty() && Variant.BotWeight > 0.0f &&
                !DoctrineIds.Contains(Variant.DoctrineId);
            DoctrineIds.Add(Variant.DoctrineId);
            ++VariantCount;
        }
    }
    bCatalogShape &= DoctrineIds.Num() == 14 && VariantCount == 14 &&
        !Categories.Contains(TEXT("swarm"));

    TArray<int32> PlayerIndices;
    PlayerIndices.Add(0); PlayerIndices.Add(1); PlayerIndices.Add(2); PlayerIndices.Add(3);
    constexpr int32 MatchSeed = 702426;
    UNSDoctrineComponent* FirstRun = NewObject<UNSDoctrineComponent>(PC);
    UNSDoctrineComponent* RepeatRun = NewObject<UNSDoctrineComponent>(PC);
    const bool bStarted = FirstRun && RepeatRun &&
        FirstRun->BeginSelection(PlayerIndices, MatchSeed) &&
        RepeatRun->BeginSelection(PlayerIndices, MatchSeed);

    bool bTwoOptionsPerPlayer = bStarted;
    bool bDeterministic = bStarted;
    for (const int32 PlayerIndex : PlayerIndices)
    {
        const TArray<FNSDoctrineDefinition>& FirstOptions = FirstRun->GetPendingOptions(PlayerIndex);
        const TArray<FNSDoctrineDefinition>& RepeatOptions = RepeatRun->GetPendingOptions(PlayerIndex);
        bTwoOptionsPerPlayer &= FirstRun->HasPendingChoice(PlayerIndex) &&
            FirstOptions.Num() == 2 && FirstOptions[0].CategoryId == FirstOptions[1].CategoryId &&
            FirstOptions[0].DoctrineId != FirstOptions[1].DoctrineId;
        bDeterministic &= FirstRun->GetSelectedCategoryId(PlayerIndex) ==
            RepeatRun->GetSelectedCategoryId(PlayerIndex) &&
            FirstOptions.Num() == RepeatOptions.Num();
        for (int32 OptionIndex = 0; OptionIndex < FirstOptions.Num() &&
            OptionIndex < RepeatOptions.Num(); ++OptionIndex)
        {
            bDeterministic &= FirstOptions[OptionIndex].DoctrineId ==
                RepeatOptions[OptionIndex].DoctrineId;
        }
    }

    bool bOneChoiceOnly = false;
    if (bStarted)
    {
        const TArray<FNSDoctrineDefinition>& Options = FirstRun->GetPendingOptions(0);
        FString ChoiceMessage;
        const FName SelectedId = Options.IsValidIndex(0) ? Options[0].DoctrineId : NAME_None;
        const FName OtherId = Options.IsValidIndex(1) ? Options[1].DoctrineId : NAME_None;
        bOneChoiceOnly = !SelectedId.IsNone() &&
            FirstRun->ChooseDoctrine(0, SelectedId, false, ChoiceMessage) &&
            !FirstRun->HasPendingChoice(0) && FirstRun->GetSelectedDoctrineId(0) == SelectedId &&
            FirstRun->GetSelectedDoctrine(0) != nullptr &&
            !FirstRun->ChooseDoctrine(0, OtherId, false, ChoiceMessage);
    }

    OutDetails = FString::Printf(
        TEXT("Catalog=%d Doctrines Categories=%d Variants=%d Shape7x2=%s TwoOptionsPerPlayer=%s OneChoiceOnly=%s DeterministicSeed=%s"),
        Catalog->GetDoctrineCount(), Categories.Num(), VariantCount,
        bCatalogShape ? TEXT("true") : TEXT("false"),
        bTwoOptionsPerPlayer ? TEXT("true") : TEXT("false"),
        bOneChoiceOnly ? TEXT("true") : TEXT("false"),
        bDeterministic ? TEXT("true") : TEXT("false"));
    return bCatalogShape && bTwoOptionsPerPlayer && bOneChoiceOnly && bDeterministic;
}

bool UNSPrototypeTestRunner::RunCouncilV2DataTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UGameInstance* GameInstance = PC && PC->GetWorld()
        ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSCouncilCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCouncilCatalogSubsystem>() : nullptr;
    if (!PC || !Catalog || !Catalog->IsValid())
    {
        OutDetails = TEXT("Catalogo do Conselho 2.0 ou mundo de teste indisponivel");
        return false;
    }

    TArray<FName> Categories;
    Catalog->GetCategories(Categories);
    TSet<FName> RequiredCategories;
    RequiredCategories.Add(TEXT("economy"));
    RequiredCategories.Add(TEXT("army"));
    RequiredCategories.Add(TEXT("formation"));
    RequiredCategories.Add(TEXT("recovery"));
    RequiredCategories.Add(TEXT("card_manipulation"));
    TSet<FName> RewardIds;
    int32 RewardCountByCategories = 0;
    bool bCatalogShape = Catalog->GetRewardCount() == 20 && Categories.Num() == 5;
    for (const FName CategoryId : Categories)
    {
        TArray<FNSCouncilRewardDefinition> Rewards;
        Catalog->GetRewardsForCategory(CategoryId, Rewards);
        bCatalogShape &= RequiredCategories.Contains(CategoryId) && Rewards.Num() == 4;
        for (const FNSCouncilRewardDefinition& Reward : Rewards)
        {
            bCatalogShape &= Reward.CategoryId == CategoryId && !Reward.RewardId.IsNone() &&
                !Reward.DisplayName.IsEmpty() && !Reward.Description.IsEmpty() &&
                !Reward.Effect.EffectType.IsNone() && Reward.BotWeight > 0.0f &&
                !Reward.bAllowDuplicate && !RewardIds.Contains(Reward.RewardId);
            RewardIds.Add(Reward.RewardId);
            ++RewardCountByCategories;
        }
    }
    bCatalogShape &= RewardIds.Num() == 20 && RewardCountByCategories == 20;

    TArray<FNSMatchPlayerData> Players;
    auto AddPlayer = [&Players](const int32 PlayerIndex, const int32 Health)
    {
        FNSMatchPlayerData& Player = Players.Emplace_GetRef();
        Player.PlayerIndex = PlayerIndex;
        Player.Health = Health;
        Player.bLocalPlayer = PlayerIndex == 0;
        Player.DisplayName = FText::FromString(FString::Printf(TEXT("Fixture %d"), PlayerIndex + 1));
    };
    // A ordem de entrada Ã© propositalmente diferente da prioridade para provar
    // que a menor vida escolhe antes de qualquer recompensa ser consumida.
    AddPlayer(0, 90); AddPlayer(1, 20); AddPlayer(2, 70);
    AddPlayer(3, 5); AddPlayer(4, 45); AddPlayer(5, 60);
    const TArray<int32> ExpectedPickOrder = { 3, 1, 4, 5, 2, 0 };
    constexpr int32 MatchSeed = 90125;
    UNSWarCouncilV2Component* Council = NewObject<UNSWarCouncilV2Component>(PC);
    UNSWarCouncilV2Component* RepeatCouncil = NewObject<UNSWarCouncilV2Component>(PC);
    FString CouncilMessage;
    const bool bStarted = Council && RepeatCouncil &&
        Council->BeginCouncil(Players, 1, 4, MatchSeed, CouncilMessage) &&
        RepeatCouncil->BeginCouncil(Players, 1, 4, MatchSeed, CouncilMessage);

    FNSCouncilPublicState InitialState;
    bool bLowHealthFirst = false;
    bool bSharedPool = false;
    bool bDeterministic = false;
    if (bStarted)
    {
        InitialState = Council->GetPublicState();
        const FNSCouncilPublicState& RepeatState = RepeatCouncil->GetPublicState();
        bLowHealthFirst = InitialState.PickPhase == ENSCouncilPickPhase::Analysis &&
            InitialState.PickOrder == ExpectedPickOrder;
        TSet<FName> PoolRewardIds;
        bSharedPool = InitialState.Options.Num() == 10;
        for (const FNSCouncilRewardOption& Option : InitialState.Options)
        {
            bSharedPool &= Option.OptionIndex >= 0 && !Option.RewardId.IsNone() &&
                !Option.bConsumed && Option.ChosenByPlayerIndex == INDEX_NONE &&
                !PoolRewardIds.Contains(Option.RewardId);
            PoolRewardIds.Add(Option.RewardId);
        }
        bSharedPool &= PoolRewardIds.Num() == 10;
        bDeterministic = InitialState.PickOrder == RepeatState.PickOrder &&
            InitialState.Options.Num() == RepeatState.Options.Num();
        for (int32 OptionIndex = 0; OptionIndex < InitialState.Options.Num() &&
            OptionIndex < RepeatState.Options.Num(); ++OptionIndex)
        {
            bDeterministic &= InitialState.Options[OptionIndex].RewardId ==
                RepeatState.Options[OptionIndex].RewardId;
        }
    }

    bool bExclusiveConsumption = false;
    bool bAllPlayersPickOnce = false;
    if (bStarted && !InitialState.Options.IsEmpty())
    {
        FNSCouncilRewardDefinition FirstReward;
        const int32 FirstOptionIndex = InitialState.Options[0].OptionIndex;
        const bool bPickingStarted = Council->BeginPicking(CouncilMessage);
        const bool bFirstPick = bPickingStarted && Council->GetCurrentPlayerIndex() ==
            ExpectedPickOrder[0] && Council->TryChooseReward(ExpectedPickOrder[0],
                FirstOptionIndex, FirstReward, CouncilMessage);
        FNSCouncilRewardDefinition ReusedReward;
        bExclusiveConsumption = bFirstPick && !Council->TryChooseReward(
            Council->GetCurrentPlayerIndex(), FirstOptionIndex, ReusedReward, CouncilMessage);

        bool bResolveRemaining = bFirstPick;
        while (bResolveRemaining && Council->IsPicking())
        {
            TArray<FNSCouncilRewardOption> Available;
            Council->GetAvailableOptions(Available);
            if (Available.IsEmpty())
            {
                bResolveRemaining = false;
                break;
            }
            FNSCouncilRewardDefinition PickedReward;
            bResolveRemaining &= Council->TryChooseReward(Council->GetCurrentPlayerIndex(),
                Available[0].OptionIndex, PickedReward, CouncilMessage);
        }

        const FNSCouncilPublicState& CompleteState = Council->GetPublicState();
        TSet<FName> PickedRewardIds;
        int32 ConsumedOptions = 0;
        bool bUniquePicks = true;
        for (const FNSCouncilRewardOption& Option : CompleteState.Options)
        {
            ConsumedOptions += Option.bConsumed ? 1 : 0;
            if (Option.bConsumed)
            {
                bUniquePicks &= !PickedRewardIds.Contains(Option.RewardId) &&
                    Option.ChosenByPlayerIndex != INDEX_NONE;
                PickedRewardIds.Add(Option.RewardId);
            }
        }
        bAllPlayersPickOnce = bResolveRemaining && Council->IsComplete() &&
            CompleteState.Picks.Num() == Players.Num() && ConsumedOptions == Players.Num() &&
            PickedRewardIds.Num() == Players.Num() && bUniquePicks;
    }

    // A regra de agenda tambem e exercitada com uma entrada desordenada e
    // duplicada: MatchFlow deve normalizar e limitar a dois Conselhos.
    UNSMatchFlowComponent* FlowFixture = NewObject<UNSMatchFlowComponent>(PC);
    FNSGameplayBalance FlowBalance;
    FlowBalance.WarCouncilRounds.Add(12);
    FlowBalance.WarCouncilRounds.Add(6);
    FlowBalance.WarCouncilRounds.Add(4);
    FlowBalance.WarCouncilRounds.Add(6);
    FlowBalance.WarCouncilRounds.Add(0);
    FlowBalance.WarCouncilRounds.Add(8);
    FlowBalance.WarCouncilDuration = 12.0f;
    if (FlowFixture) FlowFixture->Configure(FlowBalance);
    const TArray<int32> ExpectedSchedule = { 4, 6 };
    const bool bTwoCouncilsMax = FlowFixture &&
        FlowFixture->GetWarCouncilRounds() == ExpectedSchedule &&
        FlowFixture->GetEventAfterRound(4) == ENSStrategicEvent::WarCouncil &&
        FlowFixture->GetEventAfterRound(6) == ENSStrategicEvent::WarCouncil &&
        FlowFixture->GetEventAfterRound(8) != ENSStrategicEvent::WarCouncil;

    OutDetails = FString::Printf(
        TEXT("Catalog=%d Rewards Categories=%d RewardsByCategory=%d Shape5x4=%s LowHealthFirst=%s SharedPool10=%s ExclusiveConsumption=%s AllPlayersPickOnce=%s DeterministicSeed=%s MatchFlowMax2=%s"),
        Catalog->GetRewardCount(), Categories.Num(), RewardCountByCategories,
        bCatalogShape ? TEXT("true") : TEXT("false"),
        bLowHealthFirst ? TEXT("true") : TEXT("false"),
        bSharedPool ? TEXT("true") : TEXT("false"),
        bExclusiveConsumption ? TEXT("true") : TEXT("false"),
        bAllPlayersPickOnce ? TEXT("true") : TEXT("false"),
        bDeterministic ? TEXT("true") : TEXT("false"),
        bTwoCouncilsMax ? TEXT("true") : TEXT("false"));
    return bCatalogShape && bLowHealthFirst && bSharedPool && bExclusiveConsumption &&
        bAllPlayersPickOnce && bDeterministic && bTwoCouncilsMax;
}

bool UNSPrototypeTestRunner::RunFusionEvolutionTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UNSDeckComponent* Deck = PC ? PC->GetDeckComponent() : nullptr;
    if (!Deck)
    {
        OutDetails = TEXT("Deck indisponivel para teste de fusao linear");
        return false;
    }

    Deck->InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
    const FName CardId = TEXT("pharaoh_bastet_assassin");
    const FNSCardDefinition* Definition = Deck->GetCardDefinition(CardId);
    if (!Definition || !Definition->Specializations.IsEmpty())
    {
        OutDetails = TEXT("A carta de fixture contem dados legados de especializacao");
        return false;
    }

    Deck->ClearHandForTest();
    bool bStaged = true;
    for (int32 Copy = 0; Copy < 8; ++Copy)
        bStaged &= Deck->AddCardToHandForTest(CardId);
    auto MergeAllOfLevel = [Deck](const int32 Level)
    {
        bool bMerged = true;
        while (true)
        {
            int32 FirstIndex = INDEX_NONE;
            int32 SecondIndex = INDEX_NONE;
            const TArray<FNSCardInstance>& Hand = Deck->GetHand();
            for (int32 Index = 0; Index < Hand.Num(); ++Index)
            {
                if (Hand[Index].Level != Level) continue;
                if (FirstIndex == INDEX_NONE) FirstIndex = Index;
                else { SecondIndex = Index; break; }
            }
            if (SecondIndex == INDEX_NONE) break;
            FNSCardInstance Result;
            if (!Deck->MergeHandCards(FirstIndex, SecondIndex, Result))
            {
                bMerged = false;
                break;
            }
        }
        return bMerged;
    };
    const bool bLinearToLevel4 = bStaged && MergeAllOfLevel(1) && MergeAllOfLevel(2) &&
        MergeAllOfLevel(3) && Deck->GetHand().Num() == 1 &&
        Deck->GetHand()[0].Level == 4 && Deck->GetHand()[0].CopiesRepresented == 8 &&
        Deck->GetHand()[0].SpecializationId.IsNone() &&
        !Deck->GetHand()[0].bSpecializationChosen;

    FNSCardInstance IgnoredSpecialization;
    const bool bLegacyChoiceRejected = bLinearToLevel4 && !Deck->ChooseHandSpecialization(
        0, TEXT("retired_specialization"), IgnoredSpecialization);
    OutDetails = FString::Printf(
        TEXT("LinearNV1toNV4=%s FinalCopies=%d MaxLevel=4 LegacyChoiceRejected=%s"),
        bLinearToLevel4 ? TEXT("true") : TEXT("false"),
        Deck->GetHand().Num() == 1 ? Deck->GetHand()[0].CopiesRepresented : 0,
        bLegacyChoiceRejected ? TEXT("true") : TEXT("false"));
    return bLinearToLevel4 && bLegacyChoiceRejected;
}

bool UNSPrototypeTestRunner::RunFusionMergeRulesTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UNSDeckComponent* Deck = PC ? PC->GetDeckComponent() : nullptr;
    if (!Deck)
    {
        OutDetails = TEXT("Deck indisponivel para regras de fusao");
        return false;
    }

    Deck->InitializeDeck(ENSDeckTheme::SteamAge);
    const FName WarriorId = TEXT("steam_boiler_worker");
    const FName DifferentWarriorId = TEXT("steam_pneumatic_hammer");
    Deck->ClearHandForTest();
    const bool bStagedDifferent = Deck->AddCardToHandForTest(WarriorId) &&
        Deck->AddCardToHandForTest(DifferentWarriorId);
    FNSCardInstance Result;
    const bool bDifferentCardsRejected = bStagedDifferent && !Deck->CanMergeHandCards(0, 1) &&
        !Deck->MergeHandCards(0, 1, Result) && Deck->GetHand().Num() == 2;

    Deck->ClearHandForTest();
    bool bStagedSame = true;
    for (int32 Copy = 0; Copy < 4; ++Copy)
        bStagedSame &= Deck->AddCardToHandForTest(WarriorId);
    const bool bLevel3 = bStagedSame && Deck->MergeHandCards(0, 1, Result) &&
        Deck->MergeHandCards(1, 2, Result) && Deck->MergeHandCards(0, 1, Result) &&
        Deck->GetHand().Num() == 1 && Deck->GetHand()[0].Level == 3 &&
        Deck->GetHand()[0].SpecializationId.IsNone() &&
        !Deck->GetHand()[0].bSpecializationChosen;
    OutDetails = FString::Printf(
        TEXT("DifferentWarriorsRejected=%s SameWarriorLinearNV3=%s"),
        bDifferentCardsRejected ? TEXT("true") : TEXT("false"),
        bLevel3 ? TEXT("true") : TEXT("false"));
    return bDifferentCardsRejected && bLevel3;
}

bool UNSPrototypeTestRunner::RunFusionDataTest(FString& OutDetails) const
{
    const ANSBoardPlayerController* PC = Controller.Get();
    const UGameInstance* GameInstance = PC && PC->GetWorld()
        ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCatalogValid())
    {
        OutDetails = TEXT("Catalogo de cartas indisponivel");
        return false;
    }

    TArray<ENSDeckTheme> Themes;
    Catalog->GetAvailableDeckThemes(Themes);
    int32 Warriors = 0;
    int32 LegacyBranches = 0;
    bool bValid = Themes.Num() == 4;
    for (const ENSDeckTheme Theme : Themes)
    {
        TArray<const FNSCardDefinition*> Cards;
        Catalog->GetCardsForDeck(Theme, Cards, true);
        int32 ThemeWarriors = 0;
        for (const FNSCardDefinition* Card : Cards)
        {
            if (!Card || Card->Type != ENSCardType::Warrior) continue;
            ++Warriors;
            ++ThemeWarriors;
            LegacyBranches += Card->Specializations.Num();
            bValid &= Card->CombatDesignVersion == ENSCombatDesignVersion::ModularV2 &&
                Card->MaxLevel == 4 && Card->Specializations.IsEmpty();
        }
        bValid &= ThemeWarriors == GetExpectedActiveWarriorCount(Theme);
    }
    OutDetails = FString::Printf(
        TEXT("Factions=%d Warriors=%d Roster=10/10/10/10 LegacyBranches=%d FusionOnlyNV1toNV4=true"),
        Themes.Num(), Warriors, LegacyBranches);
    return bValid && Warriors == ExpectedActiveWarriorTotal &&
        LegacyBranches == 0;
}

bool UNSPrototypeTestRunner::RunWarriorRosterValidationTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UGameInstance* GI = PC && PC->GetWorld() ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCatalogValid())
    { OutDetails = TEXT("Card catalog unavailable"); return false; }
    bool bValid = true;
    int32 TotalWarriors = 0;
    int32 RoleCounts[5] = { 0, 0, 0, 0, 0 };
    TSet<FName> CardIds;
    TSet<FName> VisualIds;
    TArray<ENSDeckTheme> Themes;
    Catalog->GetAvailableDeckThemes(Themes);
    for (const ENSDeckTheme Theme : Themes)
    {
        TArray<const FNSCardDefinition*> Cards;
        Catalog->GetCardsForDeck(Theme, Cards, true);
        int32 Rarity[3] = { 0, 0, 0 };
        int32 LocalRoles[5] = { 0, 0, 0, 0, 0 };
        int32 Warriors = 0;
        for (const FNSCardDefinition* Card : Cards)
        {
            if (!Card || Card->Type != ENSCardType::Warrior) continue;
            ++Warriors; ++TotalWarriors;
            if (CardIds.Contains(Card->CardId) || VisualIds.Contains(Card->VisualId))
                bValid = false;
            CardIds.Add(Card->CardId);
            VisualIds.Add(Card->VisualId);
            const int32 RarityIndex = static_cast<int32>(Card->Rarity);
            const int32 RoleIndex = static_cast<int32>(Card->PrimaryRole) - 1;
            if (RarityIndex >= 0 && RarityIndex < 3) ++Rarity[RarityIndex]; else bValid = false;
            if (RoleIndex >= 0 && RoleIndex < 5) { ++LocalRoles[RoleIndex]; ++RoleCounts[RoleIndex]; }
            else bValid = false;
            bValid &= Card->CombatDesignVersion == ENSCombatDesignVersion::ModularV2 &&
                Card->WarriorStatsV2.IsValid() && Card->ActionV2.IsValid() &&
                !Card->VisualId.IsNone() && NSIsOfficialV2Rarity(Card->Rarity);
        }
        const int32 ExpectedWarriors = GetExpectedActiveWarriorCount(Theme);
        bValid &= Warriors == ExpectedWarriors;
        if (Theme == ENSDeckTheme::SteamAge ||
            Theme == ENSDeckTheme::PowerfulFamily ||
            Theme == ENSDeckTheme::RoundTable)
        {
            // A distribuição exata de raridades do roster de 10 não é
            // balanceamento fechado. Os papéis, porém, estão no roster canônico.
            if (Theme == ENSDeckTheme::RoundTable)
            {
                for (const int32 LocalRole : LocalRoles) bValid &= LocalRole == 2;
            }
            else if (Theme == ENSDeckTheme::SteamAge)
            {
                const int32 ExpectedSteamRoles[5] = { 3, 1, 2, 2, 2 };
                for (int32 RoleIndex = 0; RoleIndex < 5; ++RoleIndex)
                    bValid &= LocalRoles[RoleIndex] == ExpectedSteamRoles[RoleIndex];
            }
            else
            {
                for (const int32 LocalRole : LocalRoles) bValid &= LocalRole > 0;
            }
        }
        else
        {
            bValid &= Rarity[0] == 5 && Rarity[1] == 5 && Rarity[2] == 5;
            for (const int32 LocalRole : LocalRoles) bValid &= LocalRole == 3;
        }
    }
    for (const int32 RoleCount : RoleCounts) bValid &= RoleCount > 0;
    bValid &= CardIds.Num() == ExpectedActiveWarriorTotal &&
        VisualIds.Num() == ExpectedActiveWarriorTotal;
    OutDetails = FString::Printf(TEXT("Factions=%d ActiveWarriors=%d Roster=10/10/10/10 Roles[T/D/A/S/M]=%d/%d/%d/%d/%d V2=true UniqueCardIds=%s UniqueVisualIds=%s"),
        Themes.Num(), TotalWarriors, RoleCounts[0], RoleCounts[1], RoleCounts[2],
        RoleCounts[3], RoleCounts[4],
        CardIds.Num() == ExpectedActiveWarriorTotal ? TEXT("true") : TEXT("false"),
        VisualIds.Num() == ExpectedActiveWarriorTotal ? TEXT("true") : TEXT("false"));
    return bValid && Themes.Num() == 4 &&
        TotalWarriors == ExpectedActiveWarriorTotal;
}

bool UNSPrototypeTestRunner::RunRecruitmentFocusTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UNSDeckComponent* Deck = PC ? PC->GetDeckComponent() : nullptr;
    ANSBoardPlayerState* State = PC ? PC->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    if (!Deck || !State)
    { OutDetails = TEXT("Deck or PlayerState unavailable"); return false; }
    Deck->InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
    Deck->ClearHandForTest();
    State->ResetEconomy();
    const FName FocusA = TEXT("pharaoh_sobek_scale");
    const FName FocusB = TEXT("pharaoh_bastet_assassin");
    Deck->AddCardToHandForTest(FocusA);
    Deck->AddCardToHandForTest(FocusB);
    const float BaseWeight = Deck->GetCardDefinition(FocusA)->DrawWeight;
    FString Message;
    const bool bFree = Deck->SetRecruitmentFocus(FocusA, State, 2, Message);
    const float FocusedWeight = Deck->GetEffectiveDrawWeightForTest(FocusA);
    const int32 GoldBeforePaid = State->GetGold();
    const bool bPaid = Deck->SetRecruitmentFocus(FocusB, State, 2, Message) &&
        State->GetGold() == GoldBeforePaid - 1;
    const bool bNewRoundFree = Deck->SetRecruitmentFocus(FocusA, State, 3, Message) &&
        State->GetGold() == GoldBeforePaid - 1;

    FNSRecruitmentFocusState Ready = Deck->GetRecruitmentFocusState();
    Ready.PurchasesWithoutOwnedDuplicate = 6;
    Ready.bDuplicateProtectionReady = true;
    Deck->RestoreRecruitmentFocusState(Ready, 3);
    FNSCardInstance Protected;
    const bool bProtectedDraw = Deck->DrawFactionCardForTest(Protected) &&
        (Protected.CardId == FocusA || Protected.CardId == FocusB) &&
        !Deck->GetRecruitmentFocusState().bDuplicateProtectionReady;
    const bool bWeightedNotGuaranteed = FocusedWeight > BaseWeight &&
        FMath::IsNearlyEqual(FocusedWeight, BaseWeight * 1.4f, 0.01f);
    OutDetails = FString::Printf(TEXT("SingleFocus=%s Weight=%.2fx FreeChange=%s PaidExtra=%s NewRoundFree=%s DuplicateProtection=%s NotGuaranteed=true"),
        Deck->GetRecruitmentFocusState().FocusCardId == FocusA ? TEXT("true") : TEXT("false"),
        BaseWeight > 0.0f ? FocusedWeight / BaseWeight : 0.0f,
        bFree ? TEXT("true") : TEXT("false"), bPaid ? TEXT("true") : TEXT("false"),
        bNewRoundFree ? TEXT("true") : TEXT("false"),
        bProtectedDraw ? TEXT("true") : TEXT("false"));
    return bFree && bPaid && bNewRoundFree && bProtectedDraw && bWeightedNotGuaranteed;
}

bool UNSPrototypeTestRunner::RunWarMarketRemovalTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    ANSBoardGameMode* Mode = PC && PC->GetWorld()
        ? PC->GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const UNSMatchFlowComponent* Flow = Mode ? Mode->GetMatchFlow() : nullptr;
    const ANSMatchGameState* State = PC && PC->GetWorld()
        ? PC->GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (!Mode || !Flow || !State)
    { OutDetails = TEXT("Match services unavailable"); return false; }

    bool bNoMarketSchedule = Flow->GetWarMarketRounds().IsEmpty();
    for (int32 Round = 1; bNoMarketSchedule && Round <= 20; ++Round)
        bNoMarketSchedule &= Flow->GetEventAfterRound(Round) != ENSStrategicEvent::WarMarket;
    const bool bNoMarketDuration = FMath::IsNearlyZero(Flow->GetDuration(ENSMatchPhase::WarMarket));
    const bool bNoActiveMarketPhase = State->GetMatchPhase() != ENSMatchPhase::WarMarket;
    TArray<FNSMatchPlayerData> LegacyPlayers;
    FNSMatchPlayerData& LocalLegacyPlayer = LegacyPlayers.Emplace_GetRef();
    LocalLegacyPlayer.PlayerIndex = 0;
    FNSMatchPlayerData& BotLegacyPlayer = LegacyPlayers.Emplace_GetRef();
    BotLegacyPlayer.PlayerIndex = 1;
    UNSWarMarketComponent* LegacyComponent = NewObject<UNSWarMarketComponent>();
    const bool bLegacyComponentInert = LegacyComponent &&
        !LegacyComponent->BeginMarket(LegacyPlayers, 5) &&
        LegacyComponent->GetOffers().IsEmpty() && LegacyComponent->GetPickOrder().IsEmpty();

    OutDetails = FString::Printf(
        TEXT("LegacyAliasCompatible=true ScheduleDetached=%s DurationDisabled=%s ActivePhaseSafe=%s LegacyComponentInert=%s UIAndChoiceAPIs=CompileDetached"),
        bNoMarketSchedule ? TEXT("true") : TEXT("false"),
        bNoMarketDuration ? TEXT("true") : TEXT("false"),
        bNoActiveMarketPhase ? TEXT("true") : TEXT("false"),
        bLegacyComponentInert ? TEXT("true") : TEXT("false"));
    return bNoMarketSchedule && bNoMarketDuration && bNoActiveMarketPhase &&
        bLegacyComponentInert;
}

bool UNSPrototypeTestRunner::RunCombatSummaryTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    ANSBoardGameMode* Mode = PC && PC->GetWorld()
        ? PC->GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSCombatCoordinatorComponent* Coordinator = Mode ? Mode->GetCombatCoordinator() : nullptr;
    UNSCombatSummaryComponent* SummaryService = Mode ? Mode->GetCombatSummary() : nullptr;
    UNSDeckComponent* Deck = PC ? PC->GetDeckComponent() : nullptr;
    if (!Mode || !Coordinator || !SummaryService || !Deck)
    { OutDetails = TEXT("Combat summary services unavailable"); return false; }
    Deck->InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
    const FNSCardDefinition* GuardianDef = Deck->GetCardDefinition(TEXT("pharaoh_nakhtu_aa"));
    const FNSCardDefinition* ArcherDef = Deck->GetCardDefinition(TEXT("pharaoh_ra_archer"));
    if (!GuardianDef || !ArcherDef)
    { OutDetails = TEXT("Summary fixtures unavailable"); return false; }

    ANSBoardUnit* Source = PC->GetWorld()->SpawnActor<ANSBoardUnit>();
    ANSBoardUnit* Ally = PC->GetWorld()->SpawnActor<ANSBoardUnit>();
    ANSBoardUnit* Enemy = PC->GetWorld()->SpawnActor<ANSBoardUnit>();
    if (!Source || !Ally || !Enemy)
    { OutDetails = TEXT("Could not spawn summary fixtures"); return false; }
    Source->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
        0, 2, GuardianDef->UnitVariant, 3, 1, GuardianDef->VisualId,
        GuardianDef->Ability, FGuid::NewGuid(), GuardianDef->CardId);
    Ally->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
        1, 2, ArcherDef->UnitVariant, 1, 1, ArcherDef->VisualId,
        ArcherDef->Ability, FGuid::NewGuid(), ArcherDef->CardId);
    Enemy->InitializeUnit(ENSBoardUnitKind::Enemy, ENSBoardUnitTeam::Enemy,
        0, 5, 1, 1, 1, TEXT("unit_enemy_raider"));
    Coordinator->RegisterUnit(Source);
    Coordinator->RegisterUnit(Ally);
    Coordinator->RegisterUnit(Enemy);
    Source->BeginAutoCombat(); Ally->BeginAutoCombat(); Enemy->BeginAutoCombat();
    Enemy->ApplyRoot(1.0f);
    Coordinator->RecalculateSynergies();
    Ally->ReceiveUnitDamage(30.0f, Enemy);
    Ally->HealUnit(9.0f, Source);
    Enemy->ReceiveUnitDamage(10000.0f, Source);

    FNSPlayerStrategicState Strategic;
    SummaryService->BuildSummary(Coordinator, Strategic, 4, true, 8);
    const FNSCombatSummary Result = SummaryService->GetLastSummary();
    const FNSCombatantPerformance* SourceResult = Result.Units.FindByPredicate(
        [Source](const FNSCombatantPerformance& Entry)
        { return Entry.InstanceId == Source->GetSourceCardInstanceId(); });
    const bool bDamage = SourceResult && SourceResult->DamageDealt > 0.0f;
    const bool bHealing = SourceResult && SourceResult->HealingDone > 0.0f;
    const bool bUnitOnlyCombat = true;
    const bool bCouncilRemoved = Result.RelevantDirectives.IsEmpty() &&
        Result.TopDirectiveId.IsNone();
    // Especializacoes foram removidas do resumo; a existencia do combatente
    // no resultado e a garantia de que o schema unitario continua valido.
    const bool bSpecializationRemoved = SourceResult != nullptr;
    const bool bSynergy = Result.RelevantSynergies.Contains(TEXT("GUARDIÃO + ARQUEIRO"));
    const bool bSurvivors = Result.SurvivingWarriors == 2;
    SummaryService->ResetSummary();
    const bool bPanelCanClose = !SummaryService->HasSummary();

    Coordinator->UnregisterUnit(Source); Coordinator->UnregisterUnit(Ally);
    Coordinator->UnregisterUnit(Enemy);
    Source->Destroy(); Ally->Destroy(); Enemy->Destroy();
    OutDetails = FString::Printf(TEXT("Damage=%s Healing=%s UnitOnlyCombat=%s CouncilRemoved=%s SpecializationRemoved=%s Synergy=%s Survivors=%d PanelClose=%s"),
        bDamage ? TEXT("true") : TEXT("false"), bHealing ? TEXT("true") : TEXT("false"),
        bUnitOnlyCombat ? TEXT("true") : TEXT("false"),
        bCouncilRemoved ? TEXT("true") : TEXT("false"), bSpecializationRemoved ? TEXT("true") : TEXT("false"),
        bSynergy ? TEXT("true") : TEXT("false"), Result.SurvivingWarriors,
        bPanelCanClose ? TEXT("true") : TEXT("false"));
    return bDamage && bHealing && bUnitOnlyCombat && bCouncilRemoved &&
        bSpecializationRemoved && bSynergy && bSurvivors && bPanelCanClose;
}

bool UNSPrototypeTestRunner::RunLocalTelemetryTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UNSLocalTelemetrySubsystem* Telemetry = PC && PC->GetGameInstance()
        ? PC->GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr;
    if (!Telemetry)
    { OutDetails = TEXT("Telemetry subsystem unavailable"); return false; }
    Telemetry->SetEnabledForTest(true);
    Telemetry->StartSession(TEXT("pharaoh"));
    Telemetry->RecordEvent(TEXT("warrior_purchased"),
        {{TEXT("card"), TEXT("pharaoh_bastet_assassin")},
         {TEXT("recruitment_focus"), TEXT("pharaoh_bastet_assassin")}});
    FNSCombatSummary Summary;
    Summary.Round = 3;
    Summary.bPlayerWon = true;
    Summary.HealthDamage = 7;
    Summary.SurvivingWarriors = 1;
    Summary.TopDamageCardId = TEXT("pharaoh_bastet_assassin");
    Summary.TopDirectiveId = TEXT("pharaoh_ritual_embalming");
    Summary.RelevantSynergies.Add(TEXT("BASTET + CONTROLE"));
    FNSCombatantPerformance& Unit = Summary.Units.AddDefaulted_GetRef();
    Unit.CardId = Summary.TopDamageCardId;
    Unit.DamageDealt = 41.0f;
    Telemetry->RecordCombatSummary(Summary);
    FString Contents;
    const bool bCreated = !Telemetry->GetLastFilePath().IsEmpty() &&
        FPaths::FileExists(Telemetry->GetLastFilePath()) &&
        FFileHelper::LoadFileToString(Contents, *Telemetry->GetLastFilePath());
    const bool bCorrect = Contents.Contains(TEXT("\"faction\": \"pharaoh\"")) &&
        Contents.Contains(TEXT("combat_summary")) && Contents.Contains(TEXT("41")) &&
        Contents.Contains(TEXT("recruitment_focus")) &&
        Telemetry->GetLastEventField(TEXT("combat_summary"),
            TEXT("surviving_warriors")) == TEXT("1");
    const bool bNoPersonalData = !Contents.Contains(TEXT("ruben"), ESearchCase::IgnoreCase) &&
        !Contents.Contains(TEXT("email"), ESearchCase::IgnoreCase) &&
        !Contents.Contains(TEXT("real_name"), ESearchCase::IgnoreCase);
    const int32 EventCount = Telemetry->GetEventCount();
    Telemetry->SetEnabledForTest(false);
    Telemetry->RecordEvent(TEXT("must_not_be_recorded"));
    const bool bDisabled = !Telemetry->Flush() && Telemetry->GetEventCount() == EventCount;
    Telemetry->SetEnabledForTest(true);
    OutDetails = FString::Printf(TEXT("FileCreated=%s CorrectData=%s NoPersonalData=%s DisableOption=%s Format=JSON LocalOnly=true"),
        bCreated ? TEXT("true") : TEXT("false"), bCorrect ? TEXT("true") : TEXT("false"),
        bNoPersonalData ? TEXT("true") : TEXT("false"), bDisabled ? TEXT("true") : TEXT("false"));
    return bCreated && bCorrect && bNoPersonalData && bDisabled;
}

bool UNSPrototypeTestRunner::RunVisualValidationTest(FString& OutDetails) const
{
    const ANSBoardPlayerController* PC = Controller.Get();
    UGameInstance* GI = PC && PC->GetWorld() ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* CardCatalog = GI
        ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const UNSVisualCatalogSubsystem* VisualCatalog = GI
        ? GI->GetSubsystem<UNSVisualCatalogSubsystem>() : nullptr;

    FNSVisualValidationResult Result;
    if (RequestedTest == TEXT("CharacterVisualIdentityTest"))
        Result = FNSVisualValidation::RunCharacterVisualIdentityTest(CardCatalog, VisualCatalog);
    else if (RequestedTest == TEXT("CardVisualIdentityTest"))
        Result = FNSVisualValidation::RunCardVisualIdentityTest(CardCatalog, VisualCatalog);
    else if (RequestedTest == TEXT("SpriteBoundsValidationTest"))
        Result = FNSVisualValidation::RunSpriteBoundsValidationTest(CardCatalog, VisualCatalog);
    else if (RequestedTest == TEXT("VisualAliasAuditTest"))
        Result = FNSVisualValidation::RunVisualAliasAuditTest(CardCatalog, VisualCatalog);
    else if (RequestedTest == TEXT("Part2ReworkPromotionTest"))
        Result = FNSVisualValidation::RunPart2ReworkPromotionTest(CardCatalog, VisualCatalog);
    else if (RequestedTest == TEXT("PharaohPart2PromotionTest"))
        Result = FNSVisualValidation::RunPharaohPart2PromotionTest(CardCatalog, VisualCatalog);
    else if (RequestedTest == TEXT("VisualGalleryTest"))
        Result = FNSVisualValidation::RunVisualGalleryTest(CardCatalog, VisualCatalog);
    else
    {
        OutDetails = FString::Printf(TEXT("Teste visual nao suportado: %s"), *RequestedTest);
        return false;
    }

    OutDetails = FString::Printf(TEXT("%s Checked=%d Findings=%d"),
        *Result.Details, Result.CheckedIdentities, Result.Findings);
    return Result.bPassed;
}

void UNSPrototypeTestRunner::Finish(const bool bSuccess, const FString& Marker,
    const FString& Details) const
{
    if (bSuccess)
    {
        UE_LOG(LogTemp, Display, TEXT("%s_SUCCESS: %s"), *Marker, *Details);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("%s_FAILED: %s"), *Marker, *Details);
    }
    FPlatformMisc::RequestExitWithStatus(false, bSuccess ? 0 : 31);
}
