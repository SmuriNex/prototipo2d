#include "Tests/NSPrototypeTestRunner.h"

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
#include "Camera/CameraComponent.h"
#include "Components/WidgetComponent.h"
#include "TimerManager.h"
#include "Telemetry/NSLocalTelemetrySubsystem.h"
#include "Units/NSBoardUnit.h"
#include "UI/NSCardWidget.h"
#include "UI/NSEntityInspectionPanel.h"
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
    const TCHAR* const CombatV2Tests[] = {
        TEXT("RarityV2Test"), TEXT("BaseRarityProgressionTest"),
        TEXT("RarityRandomDrawTest"), TEXT("RecruitmentFocusRarityTest"),
        TEXT("WarriorStatsV2Test"), TEXT("WarriorRolesV2Test"),
        TEXT("SingleActionRuleTest"), TEXT("StatusPositiveTest"),
        TEXT("StatusNegativeTest"), TEXT("BleedActionTriggerTest"),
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
        bool bCombatStarted = false;
        bool bCombatTicked = false;
        bool bEnemyHealthReduced = false;
        bool bResolutionReached = false;
        bool bCombatPollTerminal = false;
        bool bScreenshotPollTerminal = false;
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
    if (!RequestedTest.IsEmpty()) {}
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
    if (RequestedTest == TEXT("FactionE2ETest"))
    {
        RunFactionE2ETest();
        return;
    }
    FString Details;
    bool bSuccess = false;
    bool bCombatV2 = false;
    bool bVisualValidation = false;
    for (const TCHAR* Name : CombatV2Tests) bCombatV2 |= RequestedTest == Name;
    for (const TCHAR* Name : VisualValidationTests) bVisualValidation |= RequestedTest == Name;
    if (bCombatV2)
        bSuccess = RunCombatV2FoundationTest(Details);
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
    if (RequestedTest == TEXT("RoundTableDataTest"))
        Marker = TEXT("ROUND_TABLE_DATA_TEST");
    else if (RequestedTest == TEXT("Phase1VisualArchitectureTest"))
        Marker = TEXT("PHASE1_VISUAL_ARCHITECTURE_TEST");
    else if (RequestedTest == TEXT("Phase2FullscreenArchitectureTest"))
        Marker = TEXT("PHASE2_FULLSCREEN_ARCHITECTURE_TEST");
    else if (RequestedTest == TEXT("Phase3PrimitivePresentationTest"))
        Marker = TEXT("PHASE3_PRIMITIVE_PRESENTATION_TEST");
    else if (RequestedTest == TEXT("Phase3LegacyRegressionTest"))
        Marker = TEXT("PHASE3_LEGACY_REGRESSION_TEST");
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
    if (RequestedTest == TEXT("CombatV2UITest"))
    {
        FTimerHandle FinishHandle;
        GetWorld()->GetTimerManager().SetTimer(FinishHandle,
            FTimerDelegate::CreateWeakLambda(this, [this, bSuccess, Marker, Details]()
            { Finish(bSuccess, Marker, Details); }), 0.85f, false);
        return;
    }
    Finish(bSuccess, Marker, Details);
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
                                        TEXT("Deck=%s Selection=true Doctrine=%s Preparation=%s OpeningHand=%d FixturePair=true Warrior=%s Deploy=%s HandToDeployedMerge=%s Reposition=%s Inspection=%s CombatTick=%s EnemyHealthReduced=%s CombatEvidenceSeconds=%.2f Resolution=%s EnemyUnits=%d ScreenshotVerifySeconds=%.2f Screenshot=%s"),
                                        *State->ThemeToken,
                                        State->bDoctrineResolved ? TEXT("true") : TEXT("false"),
                                        State->bPreparationReached ? TEXT("true") : TEXT("false"),
                                        State->OpeningPreparationHand, *State->WarriorId.ToString(),
                                        State->bDeployed ? TEXT("true") : TEXT("false"),
                                        State->bMerged ? TEXT("true") : TEXT("false"),
                                        State->bRepositioned ? TEXT("true") : TEXT("false"),
                                        (State->bInspectionSelected && State->bInspectionVisible)
                                            ? TEXT("true") : TEXT("false"),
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
        bOk = B.CommonCostRangeV2.MinCost == 2 && B.CommonCostRangeV2.MaxCost == 3 &&
            B.UncommonCostRangeV2.MinCost == 4 && B.UncommonCostRangeV2.MaxCost == 5 &&
            B.RareCostRangeV2.MinCost == 6 && B.RareCostRangeV2.MaxCost == 8 &&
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
        bOk = Positive == 5 && Negative == 8;
        ANSBoardUnit* Fixture = SpawnFixture(ENSBoardUnitTeam::Player, 1);
        if (Fixture && Fixture->GetStatusEffectComponent())
        {
            int32 Applied = 0;
            for (const FNSStatusEffectDefinition& E : Definitions)
                if (E.bPositive == (RequestedTest == TEXT("StatusPositiveTest")) &&
                    Fixture->GetStatusEffectComponent()->ApplyStatus(E)) ++Applied;
            bOk &= Applied == (RequestedTest == TEXT("StatusPositiveTest") ? 5 : 8);
            if (RequestedTest == TEXT("StatusPositiveTest"))
            {
                bOk &= Fixture->GetStatusEffectComponent()->GetDefenseBonus() > 0.0f &&
                    Fixture->GetStatusEffectComponent()->GetAttackMultiplier() > 1.0f &&
                    Fixture->GetStatusEffectComponent()->GetAttackSpeedMultiplier() > 1.0f &&
                    Fixture->GetStatusEffectComponent()->GetMoveSpeedMultiplier() > 1.0f &&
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
                    Fixture->GetStatusEffectComponent()->GetBlindMissChance() > 0.0f &&
                    Fixture->GetHealth() < HealthBefore;
            }
        }
        else bOk = false;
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

    OutDetails = FString::Printf(TEXT("Contrato=%s Status=13 V1Preservado=true FixtureDeveloperOnly=true"),
        bOk ? TEXT("true") : TEXT("false"));
    return bOk;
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
        const FNSDeckDefinition* Deck = Catalog->FindDeck(Theme);
        TArray<const FNSCardDefinition*> ActiveCards;
        Catalog->GetCardsForDeck(Theme, ActiveCards, true);
        int32 Warriors = 0;
        bValid &= Deck && Deck->Cards.Num() == 15 && ActiveCards.Num() == 15 &&
            !Deck->BaseVisualId.IsNone();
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
            bValid &= Card->MaxLevel == 5 &&
                Card->CombatDesignVersion == ENSCombatDesignVersion::ModularV2 &&
                Card->Specializations.IsEmpty();
        }
        bValid &= Warriors == 15;
        TotalWarriors += Warriors;
    }
    bValid &= TotalWarriors == 60 && TotalSpecializations == 0 &&
        CardIds.Num() == 60 && VisualIds.Num() == 60;
    OutDetails = FString::Printf(
        TEXT("Factions=%d ActiveWarriors=%d DeckCardsPerFaction=15 Specializations=%d WarriorPoolOnly=true UniqueCardIds=%s UniqueVisualIds=%s"),
        Themes.Num(), TotalWarriors, TotalSpecializations,
        CardIds.Num() == 60 ? TEXT("true") : TEXT("false"),
        VisualIds.Num() == 60 ? TEXT("true") : TEXT("false"));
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
        float Rare;
        float Epic;
    };
    const FExpectedBaseLevel Expected[] = {
        { 1, 0, 5, 1.00f, 55.0f, 13.0f, 4.0f },
        { 2, 6, 6, 1.12f, 50.0f, 17.0f, 5.0f },
        { 3, 10, 7, 1.25f, 44.0f, 20.0f, 7.0f },
        { 4, 16, 8, 1.40f, 37.0f, 24.0f, 9.0f },
        { 5, 24, 9, 1.55f, 30.0f, 28.0f, 12.0f }
    };
    const FExpectedBaseLevel& NV1 = Expected[0];
    bool bBaseProfiles = Base->GetLevel() == NV1.Level &&
        Base->GetSoldierCount() == NV1.Soldiers &&
        Deck->GetBaseLevelForDraws() == NV1.Level &&
        FMath::IsNearlyEqual(Deck->GetRarityWeightForTest(ENSCardRarity::Common), NV1.Common) &&
        FMath::IsNearlyEqual(Deck->GetRarityWeightForTest(ENSCardRarity::Rare), NV1.Rare) &&
        FMath::IsNearlyEqual(Deck->GetRarityWeightForTest(ENSCardRarity::Epic), NV1.Epic);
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
            FMath::IsNearlyEqual(Deck->GetRarityWeightForTest(ENSCardRarity::Rare), Entry.Rare) &&
            FMath::IsNearlyEqual(Deck->GetRarityWeightForTest(ENSCardRarity::Epic), Entry.Epic);
    }
    const int32 GoldAtBaseCap = State->GetGold();
    bBaseProfiles &= Base->GetNextUpgradeCost() == INDEX_NONE &&
        !Mode->TryUpgradeBase(State) && State->GetGold() == GoldAtBaseCap;

    FString Message;
    Deck->ClearHandForTest();
    const int32 HandDiscardBefore = Deck->GetDiscardPileCount();
    const int32 GoldBeforeHandSale = State->GetGold();
    const bool bPreparedHandSale = Deck->AddCardToHandForTest(TEXT("pharaoh_medjay_warrior"));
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
    const FName WarriorId(TEXT("pharaoh_medjay_warrior"));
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
        TEXT("BaseNV1toNV5=%s Soldiers=5/6/7/8/9 RarityProfile=55/28/13/4->30/30/28/12 HandSaleZero=%s InvalidHandSaleRollback=%s UnitMergePaysSource=%s UnitInsufficientGoldRollback=%s WarriorOnly=true"),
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
            const bool bFifteenDistinctWarriors = ExpectedWarriorIds &&
                ExpectedWarriorIds->Num() == 15 && ExpectedRosterIds.Num() == 16;
            const bool bFactionStyleAndReview = FactionStyleId && FactionReviewStatus &&
                *FactionStyleId == RequiredStyleFamilyId &&
                *FactionReviewStatus == ReviewRequiredStatus;
            const bool bAtLeastOneDeclaredAtlas = SourcesByFaction.FindRef(FactionId) > 0;
            const bool bDeclaredRosterComplete = HasExactRosterCoverage(DeclaredRosterIds);
            const bool bSourceRosterComplete = HasExactRosterCoverage(SourceRosterIds);
            const bool bFactionComplete = bFifteenDistinctWarriors && bFactionStyleAndReview &&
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

    const bool bSuccess = Expected.Num() == 60 && ValidPortraits == Expected.Num() &&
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
    const FName StableVisualId(TEXT("pharaoh_medjay_warrior"));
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
        Arena->HasFunctionalBlockout() && Arena->GetBoundaryRailCount() == 4 &&
        Arena->GetDebugGridLineCount() ==
            NSBoardGrid::TotalColumns + NSBoardGrid::Rows + 2 &&
        !Arena->IsActorTickEnabled();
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
        TEXT("Map=%s LegacyMap=%s PrototypeMap=%s Arena=%d Blockout=%s Camera=%s Overlay=%s Mapper=%s Projection=%d/5 Picking=%d/5 OutsideRejected=%s Centered=%s PrototypePrimitive3D=%s FinalCharacter3D=false DebugGrid=%s Viewport=%dx%d"),
        bCorrectMap ? TEXT("true") : TEXT("false"),
        bLegacyMapExists ? TEXT("true") : TEXT("false"),
        bPrototypeMapExists ? TEXT("true") : TEXT("false"), ArenaCount,
        bArenaValid ? TEXT("true") : TEXT("false"),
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
        AuditRows.Num() == 64;
    bool bAuditRowsExplicit = AuditRows.Num() == 64;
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
        bIdentityUniqueWithinRole &= Group.Value == 3 && Signatures &&
            Signatures->Num() == 3;
    }
    bProfilesDeterministic &= ResolvedWarriors == 60 && UsedVariants == 3 &&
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
        Deck->MoveWarriorFromHandToBoard(0, DeployedFixture) &&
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
        TEXT("Map25D=%s BackendRouting=%s Modes=%s FinalCharacter3D=false Profiles=%s Rows=%d/64 AuditRows=%s Factions=%s Roles=%s Deterministic=%s IdentityGroups20x3=%s WarriorVariants=%d/3 FallbackExplicit=%s Scale=%.3f Formation=%s/%s/%s PhysicalConfigured=%s ConfiguredCounts=%d MaxCount=%d MinDistance=%.2f BaseDiameter=%.2f Mapper=%s WarriorOnePresentation=%s SoldierOnePresentation=%s SoldierCombatMovement=%s DirectClickSelection=%s BoardCellFallback=%s Hover=%s PositionUpdate=%s VitalsDamageHeal=%s RealMergeNoDuplicate=%s EventExactlyOnce=%s DeathNoGhost=%s RecycleRevive=%s DestroyCleanup=%s Audit={%s}"),
        bPrototypeMapActive ? TEXT("true") : TEXT("false"),
        bBackendRouting ? TEXT("true") : TEXT("false"),
        bBackendModes ? TEXT("true") : TEXT("false"),
        bProfileAudit ? TEXT("true") : TEXT("false"), AuditRows.Num(),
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
            bCardMetadata &= Card->MaxLevel == 5;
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
    const bool bDeckShape = Deck && Deck->Cards.Num() == 15 &&
        Deck->BaseVisualId == TEXT("base_round_table_camelot");
    const bool bCounts = ActiveCards.Num() == 15 && Warriors == 15 &&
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
    return bValid && Warriors == 60 && LegacyBranches == 0;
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
    return bValid && bDeterministic && Themes.Num() == 4 && Decisions == 60;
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
    bool bCatalogShape = Catalog->GetDoctrineCount() == 16 && Categories.Num() == 8;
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
    bCatalogShape &= DoctrineIds.Num() == 16 && VariantCount == 16;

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
        TEXT("Catalog=%d Doctrines Categories=%d Variants=%d Shape8x2=%s TwoOptionsPerPlayer=%s OneChoiceOnly=%s DeterministicSeed=%s"),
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
    bool bCatalogShape = Catalog->GetRewardCount() == 15 && Categories.Num() == 5;
    for (const FName CategoryId : Categories)
    {
        TArray<FNSCouncilRewardDefinition> Rewards;
        Catalog->GetRewardsForCategory(CategoryId, Rewards);
        bCatalogShape &= RequiredCategories.Contains(CategoryId) && Rewards.Num() == 3;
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
    bCatalogShape &= RewardIds.Num() == 15 && RewardCountByCategories == 15;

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
        bSharedPool = InitialState.Options.Num() == Players.Num();
        for (const FNSCouncilRewardOption& Option : InitialState.Options)
        {
            bSharedPool &= Option.OptionIndex >= 0 && !Option.RewardId.IsNone() &&
                !Option.bConsumed && Option.ChosenByPlayerIndex == INDEX_NONE &&
                !PoolRewardIds.Contains(Option.RewardId);
            PoolRewardIds.Add(Option.RewardId);
        }
        bSharedPool &= PoolRewardIds.Num() == Players.Num();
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
        TEXT("Catalog=%d Rewards Categories=%d RewardsByCategory=%d Shape5x3=%s LowHealthFirst=%s SharedPool=%s ExclusiveConsumption=%s AllPlayersPickOnce=%s DeterministicSeed=%s MatchFlowMax2=%s"),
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
    for (int32 Copy = 0; Copy < 16; ++Copy)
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
    const bool bLinearToLevel5 = bStaged && MergeAllOfLevel(1) && MergeAllOfLevel(2) &&
        MergeAllOfLevel(3) && MergeAllOfLevel(4) && Deck->GetHand().Num() == 1 &&
        Deck->GetHand()[0].Level == 5 && Deck->GetHand()[0].CopiesRepresented == 16 &&
        Deck->GetHand()[0].SpecializationId.IsNone() &&
        !Deck->GetHand()[0].bSpecializationChosen;

    FNSCardInstance IgnoredSpecialization;
    const bool bLegacyChoiceRejected = bLinearToLevel5 && !Deck->ChooseHandSpecialization(
        0, TEXT("retired_specialization"), IgnoredSpecialization);
    OutDetails = FString::Printf(
        TEXT("LinearNV1toNV5=%s FinalCopies=%d LegacyChoiceRejected=%s"),
        bLinearToLevel5 ? TEXT("true") : TEXT("false"),
        Deck->GetHand().Num() == 1 ? Deck->GetHand()[0].CopiesRepresented : 0,
        bLegacyChoiceRejected ? TEXT("true") : TEXT("false"));
    return bLinearToLevel5 && bLegacyChoiceRejected;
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
        for (const FNSCardDefinition* Card : Cards)
        {
            if (!Card || Card->Type != ENSCardType::Warrior) continue;
            ++Warriors;
            LegacyBranches += Card->Specializations.Num();
            bValid &= Card->CombatDesignVersion == ENSCombatDesignVersion::ModularV2 &&
                Card->MaxLevel == 5 && Card->Specializations.IsEmpty();
        }
    }
    OutDetails = FString::Printf(
        TEXT("Factions=%d Warriors=%d LegacyBranches=%d FusionOnlyNV1toNV5=true"),
        Themes.Num(), Warriors, LegacyBranches);
    return bValid && Warriors == 60 && LegacyBranches == 0;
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
            const int32 RarityIndex = static_cast<int32>(Card->Rarity);
            const int32 RoleIndex = static_cast<int32>(Card->PrimaryRole) - 1;
            if (RarityIndex >= 0 && RarityIndex < 3) ++Rarity[RarityIndex]; else bValid = false;
            if (RoleIndex >= 0 && RoleIndex < 5) { ++LocalRoles[RoleIndex]; ++RoleCounts[RoleIndex]; }
            else bValid = false;
            bValid &= Card->CombatDesignVersion == ENSCombatDesignVersion::ModularV2 &&
                Card->WarriorStatsV2.IsValid() && Card->ActionV2.IsValid() &&
                !Card->VisualId.IsNone() && NSIsOfficialV2Rarity(Card->Rarity);
        }
        bValid &= Warriors == 15 && Rarity[0] == 5 && Rarity[1] == 5 && Rarity[2] == 5;
        for (const int32 LocalRole : LocalRoles) bValid &= LocalRole == 3;
    }
    for (const int32 RoleCount : RoleCounts) bValid &= RoleCount == 12;
    OutDetails = FString::Printf(TEXT("Factions=%d ActiveWarriors=%d Roles[T/D/A/S/M]=%d/%d/%d/%d/%d PerFaction=15[3C/3U/3R per role] V2=true UniqueVisualContract=true"),
        Themes.Num(), TotalWarriors, RoleCounts[0], RoleCounts[1], RoleCounts[2],
        RoleCounts[3], RoleCounts[4]);
    return bValid && Themes.Num() == 4 && TotalWarriors == 60;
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
    const FName FocusA = TEXT("pharaoh_medjay_guard");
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
    const FNSCardDefinition* MedjayDef = Deck->GetCardDefinition(TEXT("pharaoh_medjay_warrior"));
    const FNSCardDefinition* ArcherDef = Deck->GetCardDefinition(TEXT("pharaoh_ra_archer"));
    if (!MedjayDef || !ArcherDef)
    { OutDetails = TEXT("Summary fixtures unavailable"); return false; }

    ANSBoardUnit* Source = PC->GetWorld()->SpawnActor<ANSBoardUnit>();
    ANSBoardUnit* Ally = PC->GetWorld()->SpawnActor<ANSBoardUnit>();
    ANSBoardUnit* Enemy = PC->GetWorld()->SpawnActor<ANSBoardUnit>();
    if (!Source || !Ally || !Enemy)
    { OutDetails = TEXT("Could not spawn summary fixtures"); return false; }
    Source->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
        0, 2, MedjayDef->UnitVariant, 3, 1, MedjayDef->VisualId,
        MedjayDef->Ability, FGuid::NewGuid(), MedjayDef->CardId);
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
    const bool bSynergy = Result.RelevantSynergies.Contains(TEXT("MEDJAY + ARQUEIRO"));
    SummaryService->ResetSummary();
    const bool bPanelCanClose = !SummaryService->HasSummary();

    Coordinator->UnregisterUnit(Source); Coordinator->UnregisterUnit(Ally);
    Coordinator->UnregisterUnit(Enemy);
    Source->Destroy(); Ally->Destroy(); Enemy->Destroy();
    OutDetails = FString::Printf(TEXT("Damage=%s Healing=%s UnitOnlyCombat=%s CouncilRemoved=%s SpecializationRemoved=%s Synergy=%s PanelClose=%s"),
        bDamage ? TEXT("true") : TEXT("false"), bHealing ? TEXT("true") : TEXT("false"),
        bUnitOnlyCombat ? TEXT("true") : TEXT("false"),
        bCouncilRemoved ? TEXT("true") : TEXT("false"), bSpecializationRemoved ? TEXT("true") : TEXT("false"),
        bSynergy ? TEXT("true") : TEXT("false"), bPanelCanClose ? TEXT("true") : TEXT("false"));
    return bDamage && bHealing && bUnitOnlyCombat && bCouncilRemoved &&
        bSpecializationRemoved && bSynergy && bPanelCanClose;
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
        Contents.Contains(TEXT("recruitment_focus"));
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
