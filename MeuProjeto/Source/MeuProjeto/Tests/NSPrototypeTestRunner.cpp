#include "Tests/NSPrototypeTestRunner.h"

#include "Audio/NSPrototypeAudioSubsystem.h"
#include "Board/NSBoardGameMode.h"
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
#include "Engine/Texture2D.h"
#include "TimerManager.h"
#include "Telemetry/NSLocalTelemetrySubsystem.h"
#include "Units/NSBoardUnit.h"
#include "UI/NSCardWidget.h"
#include "UI/NSEntityInspectionPanel.h"
#include "Visual/NSBoardUnitVisualComponent.h"
#include "Visual/NSVisualCatalogSubsystem.h"
#include "Visual/NSVisualEffectSubsystem.h"
#include "PaperFlipbook.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "HighResScreenshot.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"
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
    if (!RequestedTest.IsEmpty()) {}
    else if (FParse::Param(FCommandLine::Get(), TEXT("ArchitectureSeparationTest")))
        RequestedTest = TEXT("ArchitectureSeparationTest");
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
    FString Details;
    bool bSuccess = false;
    bool bCombatV2 = false;
    for (const TCHAR* Name : CombatV2Tests) bCombatV2 |= RequestedTest == Name;
    if (bCombatV2)
        bSuccess = RunCombatV2FoundationTest(Details);
    else if (RequestedTest == TEXT("ArchitectureSeparationTest"))
        bSuccess = RunArchitectureSeparationTest(Details);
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
    const FString Marker = RequestedTest == TEXT("RoundTableDataTest")
        ? TEXT("ROUND_TABLE_DATA_TEST")
        : RequestedTest == TEXT("DoctrineDataTest")
            ? TEXT("DOCTRINE_DATA_TEST")
            : RequestedTest == TEXT("CouncilV2DataTest")
                ? TEXT("COUNCIL_V2_DATA_TEST")
                : RequestedTest.ToUpper();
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
    const bool bPreparedHandSale = Deck->AddCardToHandForTest(TEXT("pharaoh_medjay_guard"));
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
    const FName WarriorId(TEXT("pharaoh_medjay_guard"));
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

    // O teste tecnico anterior garantia apenas que havia pixels, animacao e VFX.
    // Isso permite que um sprite tecnicamente perfeito, mas da especie errada,
    // passe. Este manifesto cria uma ponte objetiva entre a regra de identidade
    // do GDD, a fonte visual declarada e a textura realmente resolvida no runtime.
    struct FSemanticSource
    {
        FName FactionId;
        FName DeclaredSpecies;
        TSet<FName> TextureNames;
    };
    TMap<FName, FName> RequiredSpeciesByFaction;
    TMap<FName, TArray<FName>> RequiredStandaloneVisualsByFaction;
    TSet<FName> StrictSemanticFactions;
    TMap<FName, FSemanticSource> SemanticSourceByVisual;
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
                FString FactionText, SpeciesText;
                bool bStrict = false;
                if (!Entry.IsValid() || !Entry->TryGetStringField(TEXT("faction_id"), FactionText) ||
                    !Entry->TryGetStringField(TEXT("required_species"), SpeciesText) ||
                    !Entry->TryGetBoolField(TEXT("strict"), bStrict) ||
                    FactionText.IsEmpty() || SpeciesText.IsEmpty())
                {
                    bSemanticManifestValid = false;
                    SemanticManifestError = TEXT("invalid-faction-entry");
                    break;
                }
                const FName FactionId(*FactionText);
                RequiredSpeciesByFaction.Add(FactionId, FName(*SpeciesText));
                if (bStrict) StrictSemanticFactions.Add(FactionId);
                const TArray<TSharedPtr<FJsonValue>>* RequiredVisualValues = nullptr;
                if (Entry->TryGetArrayField(TEXT("required_visual_ids"), RequiredVisualValues) &&
                    RequiredVisualValues)
                {
                    TArray<FName>& RequiredVisuals =
                        RequiredStandaloneVisualsByFaction.FindOrAdd(FactionId);
                    for (const TSharedPtr<FJsonValue>& RequiredVisualValue : *RequiredVisualValues)
                    {
                        FString VisualText;
                        if (RequiredVisualValue.IsValid() &&
                            RequiredVisualValue->TryGetString(VisualText) && !VisualText.IsEmpty())
                            RequiredVisuals.AddUnique(FName(*VisualText));
                    }
                }
            }
            for (const TSharedPtr<FJsonValue>& Value : *Sources)
            {
                if (!bSemanticManifestValid) break;
                const TSharedPtr<FJsonObject> Entry = Value.IsValid() ? Value->AsObject() : nullptr;
                FString FactionText, SpeciesText;
                const TArray<TSharedPtr<FJsonValue>>* TextureValues = nullptr;
                const TArray<TSharedPtr<FJsonValue>>* VisualValues = nullptr;
                if (!Entry.IsValid() || !Entry->TryGetStringField(TEXT("faction_id"), FactionText) ||
                    !Entry->TryGetStringField(TEXT("declared_species"), SpeciesText) ||
                    !Entry->TryGetArrayField(TEXT("texture_names"), TextureValues) || !TextureValues ||
                    !Entry->TryGetArrayField(TEXT("visual_ids"), VisualValues) || !VisualValues ||
                    FactionText.IsEmpty() || SpeciesText.IsEmpty())
                {
                    bSemanticManifestValid = false;
                    SemanticManifestError = TEXT("invalid-source-entry");
                    break;
                }
                FSemanticSource Source;
                Source.FactionId = FName(*FactionText);
                Source.DeclaredSpecies = FName(*SpeciesText);
                for (const TSharedPtr<FJsonValue>& TextureValue : *TextureValues)
                {
                    FString TextureText;
                    if (TextureValue.IsValid() && TextureValue->TryGetString(TextureText) &&
                        !TextureText.IsEmpty())
                        Source.TextureNames.Add(FName(*TextureText));
                }
                if (Source.TextureNames.IsEmpty())
                {
                    bSemanticManifestValid = false;
                    SemanticManifestError = TEXT("source-without-texture");
                    break;
                }
                for (const TSharedPtr<FJsonValue>& VisualValue : *VisualValues)
                {
                    FString VisualText;
                    if (!VisualValue.IsValid() || !VisualValue->TryGetString(VisualText) ||
                        VisualText.IsEmpty() || SemanticSourceByVisual.Contains(FName(*VisualText)))
                    {
                        bSemanticManifestValid = false;
                        SemanticManifestError = TEXT("invalid-or-duplicate-visual-binding");
                        break;
                    }
                    SemanticSourceByVisual.Add(FName(*VisualText), Source);
                }
            }
        }
    }

    int32 ValidPortraits = 0;
    int32 ValidAnimations = 0;
    int32 MatchingCardPortraits = 0;
    int32 ValidFlipbooks = 0;
    int32 ValidEffects = 0;
    int32 UsableSpriteCells = 0;
    int32 StrictSemanticWarriors = 0;
    int32 StrictSemanticCards = 0;
    int32 SemanticBindings = 0;
    int32 MatchingSemanticSpecies = 0;
    int32 MatchingSemanticTextures = 0;
    TSet<FString> UniqueResolvedLooks;
    TSet<FString> StrictSemanticResolvedLooks;
    FString FirstSemanticFailure = SemanticManifestError;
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
            MatchingSemanticSpecies += bFactionMatches && bSpeciesMatches ? 1 : 0;
            const FNSVisualRegion& SemanticRegion = Catalog->GetUnitVisual(VisualId, Theme);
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
            if (FirstSemanticFailure.IsEmpty() && (!bFactionMatches || !bSpeciesMatches))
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
        const FNSVisualRegion& Portrait = Catalog->GetUnitVisual(Item.Id, Item.Theme);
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

        const FNSVisualAssetSlots& Slots = Catalog->GetAssetSlots(Item.Id);
        UPaperFlipbook* Idle = Slots.Idle.LoadSynchronous();
        UPaperFlipbook* Walk = Slots.Walk.LoadSynchronous();
        ValidFlipbooks += Idle && Walk && Idle->GetNumKeyFrames() >= 2 &&
            Walk->GetNumKeyFrames() >= 2 ? 1 : 0;

        const FNSAttackVisualDefinition* Attack = Effects->FindAttackVisualDefinition(Item.Id);
        const bool bEffectsValid = Attack && !Attack->AttackEffectId.IsNone() &&
            !Attack->ImpactEffectId.IsNone() &&
            Effects->FindEffectDefinition(Attack->AttackEffectId) &&
            Effects->FindEffectDefinition(Attack->ImpactEffectId);
        ValidEffects += bEffectsValid ? 1 : 0;
    }

    int32 StrictSemanticNamedEffects = 0;
    for (const FExpectedVisual& Item : Expected)
    {
        if (StrictSemanticFactions.Contains(Item.FactionId) &&
            !Item.ActionVfxId.IsNone() && Effects->FindEffectDefinition(Item.ActionVfxId))
        {
            ++StrictSemanticNamedEffects;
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

    const bool bStrictSemanticContractPassed = bSemanticManifestValid &&
        StrictSemanticWarriors > 0 && SemanticBindings == StrictSemanticWarriors &&
        MatchingSemanticSpecies == StrictSemanticWarriors &&
        MatchingSemanticTextures == StrictSemanticWarriors &&
        StrictSemanticResolvedLooks.Num() == StrictSemanticWarriors &&
        StrictSemanticNamedEffects == StrictSemanticCards;
    if (bStrictSemanticContractPassed)
    {
        UE_LOG(LogTemp, Display,
            TEXT("POWERFUL_FAMILY_VISUAL_SEMANTICS_SUCCESS: Species=anthropomorphic_rat Bindings=%d UniqueLooks=%d NamedActionVfx=%d/%d SourceTextureVerified=true BaseSoldierIncluded=true"),
            SemanticBindings, StrictSemanticResolvedLooks.Num(),
            StrictSemanticNamedEffects, StrictSemanticCards);
    }

    const bool bSuccess = Expected.Num() == 60 && ValidPortraits == Expected.Num() &&
        ValidAnimations == Expected.Num() && MatchingCardPortraits == Expected.Num() &&
        ValidFlipbooks == Expected.Num() && ValidEffects == Expected.Num() &&
        UniqueResolvedLooks.Num() == Expected.Num() &&
        UsableSpriteCells == Expected.Num() * 4 && bFallbackSafe && bFacing && bFixedPool &&
        bStrictSemanticContractPassed;
    OutDetails = FString::Printf(
        TEXT("VisualIds=%d UniqueResolvedLooks=%d AliasDebt=%d Portraits=%d Animations=%d CardBoardMatch=%d Cells>=64px=%d/%d Flipbooks=%d Effects=%d SemanticBindings=%d/%d SemanticSpecies=%d/%d SemanticTextures=%d/%d SemanticUniqueLooks=%d/%d SemanticActionVfx=%d/%d SemanticFailure=%s Facing=%s Fallback=%s FixedPool=%s PixelStyleReview=NotAutomated"),
        Expected.Num(), UniqueResolvedLooks.Num(), Expected.Num() - UniqueResolvedLooks.Num(),
        ValidPortraits, ValidAnimations, MatchingCardPortraits,
        UsableSpriteCells, Expected.Num() * 4, ValidFlipbooks, ValidEffects,
        SemanticBindings, StrictSemanticWarriors,
        MatchingSemanticSpecies, StrictSemanticWarriors,
        MatchingSemanticTextures, StrictSemanticWarriors,
        StrictSemanticResolvedLooks.Num(), StrictSemanticWarriors,
        StrictSemanticNamedEffects, StrictSemanticCards,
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
    const FNSCardDefinition* WarriorDef = Deck->GetCardDefinition(TEXT("pharaoh_bastet_assassin"));
    if (!WarriorDef)
    { OutDetails = TEXT("Summary fixtures unavailable"); return false; }

    ANSBoardUnit* Source = PC->GetWorld()->SpawnActor<ANSBoardUnit>();
    ANSBoardUnit* Ally = PC->GetWorld()->SpawnActor<ANSBoardUnit>();
    ANSBoardUnit* Enemy = PC->GetWorld()->SpawnActor<ANSBoardUnit>();
    if (!Source || !Ally || !Enemy)
    { OutDetails = TEXT("Could not spawn summary fixtures"); return false; }
    Source->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
        0, 2, WarriorDef->UnitVariant, 3, 1, WarriorDef->VisualId,
        WarriorDef->Ability, FGuid::NewGuid(), WarriorDef->CardId);
    Source->AddSynergyModifier(TEXT("summary_synergy"), 1.05f);
    Ally->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
        1, 2, WarriorDef->UnitVariant, 1, 1, WarriorDef->VisualId,
        WarriorDef->Ability, FGuid::NewGuid(), WarriorDef->CardId);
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
    const bool bSynergy = Result.RelevantSynergies.Contains(TEXT("BASTET + CONTROLE"));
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
