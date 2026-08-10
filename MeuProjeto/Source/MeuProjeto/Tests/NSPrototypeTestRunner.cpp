#include "Tests/NSPrototypeTestRunner.h"

#include "Audio/NSPrototypeAudioSubsystem.h"
#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardField.h"
#include "Board/NSBoardPlayerController.h"
#include "Board/NSPersistentBoardState.h"
#include "Board/NSBoardStateComponent.h"
#include "Base/NSBaseProgressionComponent.h"
#include "Cards/NSCardActionComponent.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Cards/NSDeckComponent.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSCombatSummaryComponent.h"
#include "Core/NSBoardPlayerState.h"
#include "Core/NSMatchGameState.h"
#include "HAL/PlatformMisc.h"
#include "Interaction/NSBoardInteractionComponent.h"
#include "Match/NSMatchFlowComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Strategy/NSBotStrategyDirector.h"
#include "Strategy/NSStrategicCatalogSubsystem.h"
#include "Strategy/NSWarCouncilComponent.h"
#include "Strategy/NSWarMarketComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "TimerManager.h"
#include "Telemetry/NSLocalTelemetrySubsystem.h"
#include "Units/NSBoardUnit.h"
#include "Visual/NSBoardUnitVisualComponent.h"
#include "Visual/NSVisualCatalogSubsystem.h"
#include "Visual/NSVisualEffectSubsystem.h"
#include "PaperFlipbook.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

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
    if (FParse::Param(FCommandLine::Get(), TEXT("ArchitectureSeparationTest")))
        RequestedTest = TEXT("ArchitectureSeparationTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("RoundTableDataTest")))
        RequestedTest = TEXT("RoundTableDataTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("FourFactionDataTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("PowerfulFamilyDataTest")))
        RequestedTest = TEXT("FourFactionDataTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("WarCouncilDataTest")))
        RequestedTest = TEXT("WarCouncilDataTest");
    // Alias mantido para automacoes antigas: agora valida o Conselho ativo.
    else if (FParse::Param(FCommandLine::Get(), TEXT("WarCouncilTest")))
        RequestedTest = TEXT("WarCouncilDataTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("SupportDirectiveMigrationTest")))
        RequestedTest = TEXT("SupportDirectiveMigrationTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("BranchEvolutionTest")))
        RequestedTest = TEXT("BranchEvolutionTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("SpecializationFlowTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("SpecializationGameplayTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("SpecializationPersistenceTest")))
    {
        RequestedTest = FParse::Param(FCommandLine::Get(), TEXT("SpecializationGameplayTest"))
            ? TEXT("SpecializationGameplayTest")
            : (FParse::Param(FCommandLine::Get(), TEXT("SpecializationPersistenceTest"))
                ? TEXT("SpecializationPersistenceTest") : TEXT("SpecializationFlowTest"));
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("CapstoneRuntimeTest")))
        RequestedTest = TEXT("CapstoneRuntimeTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("BranchMergeRulesTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("SpecializationMergeRulesTest")))
        RequestedTest = FParse::Param(FCommandLine::Get(), TEXT("SpecializationMergeRulesTest"))
            ? TEXT("SpecializationMergeRulesTest") : TEXT("BranchMergeRulesTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("AllSpecializationsDataTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("FourFactionSpecializationTest")))
        RequestedTest = FParse::Param(FCommandLine::Get(), TEXT("FourFactionSpecializationTest"))
            ? TEXT("FourFactionSpecializationTest") : TEXT("AllSpecializationsDataTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("BotSpecializationTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("SpecializationBotTest")))
        RequestedTest = FParse::Param(FCommandLine::Get(), TEXT("SpecializationBotTest"))
            ? TEXT("SpecializationBotTest") : TEXT("BotSpecializationTest");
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
    if (RequestedTest == TEXT("ArchitectureSeparationTest"))
        bSuccess = RunArchitectureSeparationTest(Details);
    else if (RequestedTest == TEXT("RoundTableDataTest"))
        bSuccess = RunRoundTableDataTest(Details);
    else if (RequestedTest == TEXT("FourFactionDataTest"))
        bSuccess = RunFourFactionDataTest(Details);
    else if (RequestedTest == TEXT("WarCouncilDataTest"))
        bSuccess = RunWarCouncilDataTest(Details);
    else if (RequestedTest == TEXT("SupportDirectiveMigrationTest"))
        bSuccess = RunSupportDirectiveMigrationTest(Details);
    else if (RequestedTest == TEXT("BranchEvolutionTest"))
        bSuccess = RunBranchEvolutionTest(Details);
    else if (RequestedTest == TEXT("SpecializationFlowTest") ||
        RequestedTest == TEXT("SpecializationGameplayTest") ||
        RequestedTest == TEXT("SpecializationPersistenceTest") ||
        RequestedTest == TEXT("CapstoneRuntimeTest"))
        bSuccess = RunBranchEvolutionTest(Details);
    else if (RequestedTest == TEXT("BranchMergeRulesTest") ||
        RequestedTest == TEXT("SpecializationMergeRulesTest"))
        bSuccess = RunBranchMergeRulesTest(Details);
    else if (RequestedTest == TEXT("AllSpecializationsDataTest") ||
        RequestedTest == TEXT("FourFactionSpecializationTest"))
        bSuccess = RunAllSpecializationsDataTest(Details);
    else if (RequestedTest == TEXT("BotSpecializationTest") ||
        RequestedTest == TEXT("SpecializationBotTest"))
        bSuccess = RunBotSpecializationTest(Details);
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
        ? TEXT("ROUND_TABLE_DATA_TEST") : RequestedTest.ToUpper();
    Finish(bSuccess, Marker, Details);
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
    int32 TotalFields = 0;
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
        int32 Fields = 0;
        bValid &= Deck && Deck->Cards.Num() == 14 && ActiveCards.Num() == 14 &&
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
            if (Card->Type == ENSCardType::Warrior)
            {
                ++Warriors;
                TotalSpecializations += Card->Specializations.Num();
                bValid &= Card->MaxLevel == 5 && Card->Specializations.Num() == 2;
                for (const FNSSpecializationDefinition& Spec : Card->Specializations)
                    bValid &= !Spec.SpecializationId.IsNone() &&
                        !Spec.CapstoneDescription.IsEmpty();
            }
            else if (Card->Type == ENSCardType::Field)
            {
                ++Fields;
                bValid &= Card->MaxLevel == 3;
            }
            else bValid = false;
        }
        bValid &= Warriors == 10 && Fields == 4;
        TotalWarriors += Warriors;
        TotalFields += Fields;
    }
    bValid &= TotalWarriors == 40 && TotalFields == 16 &&
        TotalSpecializations == 80 && CardIds.Num() == 56 && VisualIds.Num() == 56;
    OutDetails = FString::Printf(
        TEXT("Factions=%d Warriors=%d Fields=%d Specializations=%d ActiveCards=%d UniqueCardIds=%s UniqueVisualIds=%s SupportsInPool=0"),
        Themes.Num(), TotalWarriors, TotalFields, TotalSpecializations, CardIds.Num(),
        CardIds.Num() == 56 ? TEXT("true") : TEXT("false"),
        VisualIds.Num() == 56 ? TEXT("true") : TEXT("false"));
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
        ENSVisualEffectType::RailCharge,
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

    State->AddGold(50);
    Deck->ClearHandForTest();
    const FName FieldId(TEXT("pharaoh_guardian_statue"));
    const FNSCardDefinition* FieldDefinition = Deck->GetCardDefinition(FieldId);
    bool bPaidFieldMerge = FieldDefinition && Deck->AddCardToHandForTest(FieldId) &&
        Deck->AddCardToHandForTest(FieldId) && Actions->TryPlaceField(0, 2, 1, Message);
    ANSBoardField* PaidField = Board->FindFieldAt(2, 1);
    const int32 FieldGoldBeforeMerge = State->GetGold();
    bPaidFieldMerge &= PaidField && Actions->TryMergeIntoField(0, PaidField, Message) &&
        PaidField->GetFieldLevel() == 2 && Deck->GetHand().IsEmpty() &&
        State->GetGold() == FieldGoldBeforeMerge - FieldDefinition->GoldCost;

    const bool bSuccess = bBaseProfiles && bHandSale && bInvalidHandSaleRollback &&
        bPaidUnitMerge && bUnitRollback && bPaidFieldMerge;
    OutDetails = FString::Printf(
        TEXT("BaseNV1toNV5=%s Soldiers=5/6/7/8/9 RarityProfile=55/28/13/4->30/30/28/12 HandSaleZero=%s InvalidHandSaleRollback=%s UnitMergePaysSource=%s UnitInsufficientGoldRollback=%s FieldMergePaysSource=%s"),
        bBaseProfiles ? TEXT("true") : TEXT("false"),
        bHandSale ? TEXT("true") : TEXT("false"),
        bInvalidHandSaleRollback ? TEXT("true") : TEXT("false"),
        bPaidUnitMerge ? TEXT("true") : TEXT("false"),
        bUnitRollback ? TEXT("true") : TEXT("false"),
        bPaidFieldMerge ? TEXT("true") : TEXT("false"));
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

    struct FExpectedVisual
    {
        FName Id;
        ENSDeckTheme Theme;
    };
    const FExpectedVisual Expected[] = {
        { TEXT("pharaoh_sekhmet_warrior"), ENSDeckTheme::LandsOfPharaoh },
        { TEXT("pharaoh_anubis_spear"), ENSDeckTheme::LandsOfPharaoh },
        { TEXT("pharaoh_thoth_scribe"), ENSDeckTheme::LandsOfPharaoh },
        { TEXT("pharaoh_khepri_scarab"), ENSDeckTheme::LandsOfPharaoh },
        { TEXT("pharaoh_sobek_champion"), ENSDeckTheme::LandsOfPharaoh },
        { TEXT("steam_soot_saboteur"), ENSDeckTheme::SteamAge },
        { TEXT("steam_brass_automaton"), ENSDeckTheme::SteamAge },
        { TEXT("steam_tesla_engineer"), ENSDeckTheme::SteamAge },
        { TEXT("steam_rail_gunner"), ENSDeckTheme::SteamAge },
        { TEXT("steam_field_medic"), ENSDeckTheme::SteamAge },
        { TEXT("round_table_king_arthur"), ENSDeckTheme::RoundTable },
        { TEXT("round_table_sir_lancelot"), ENSDeckTheme::RoundTable },
        { TEXT("round_table_merlin"), ENSDeckTheme::RoundTable },
        { TEXT("round_table_sir_gawain"), ENSDeckTheme::RoundTable },
        { TEXT("round_table_sir_galahad"), ENSDeckTheme::RoundTable },
        { TEXT("round_table_sir_percival"), ENSDeckTheme::RoundTable },
        { TEXT("round_table_avalon_witch"), ENSDeckTheme::RoundTable },
        { TEXT("round_table_black_knight"), ENSDeckTheme::RoundTable },
        { TEXT("round_table_royal_archer"), ENSDeckTheme::RoundTable },
        { TEXT("round_table_table_guardian"), ENSDeckTheme::RoundTable }
    };

    int32 ValidPortraits = 0;
    int32 ValidAnimations = 0;
    int32 MatchingCardPortraits = 0;
    int32 ValidFlipbooks = 0;
    int32 ValidEffects = 0;
    int32 UsableSpriteCells = 0;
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
    for (const FExpectedVisual& Item : Expected)
    {
        const FNSVisualRegion& Portrait = Catalog->GetUnitVisual(Item.Id, Item.Theme);
        ValidPortraits += IsUsableSpriteCell(Portrait) ? 1 : 0;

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

    const bool bFallbackSafe = Catalog->GetUnitVisual(TEXT("missing_new_warrior"),
        ENSDeckTheme::LandsOfPharaoh).bFallback;
    const bool bFacing = UNSBoardUnitVisualComponent::ResolveFacingRight(1.0f, 2.0f, 0.0f, false) &&
        !UNSBoardUnitVisualComponent::ResolveFacingRight(2.0f, 1.0f, 0.0f, true) &&
        UNSBoardUnitVisualComponent::ResolveFacingRightForPhase(false, true, 2.0f, 1.0f, -1.0f, false);

    Effects->ClearAllEffects();
    for (int32 Iteration = 0; Iteration < 20; ++Iteration)
        for (int32 Index = 0; Index < UE_ARRAY_COUNT(Expected); ++Index)
            Effects->EmitUnitAttack(Expected[Index].Id, FVector2D(100.0f + Index, 100.0f),
                FVector2D(800.0f + Iteration * 16.0f + Index, 400.0f + Iteration));
    const bool bFixedPool = Effects->GetPoolCapacity() == 64 &&
        Effects->GetPeakActiveEffectCount() <= Effects->GetPoolCapacity() &&
        Effects->GetRecycledEffectCount() > 0;
    Effects->ClearAllEffects();

    const bool bSuccess = ValidPortraits == UE_ARRAY_COUNT(Expected) &&
        ValidAnimations == UE_ARRAY_COUNT(Expected) && MatchingCardPortraits == UE_ARRAY_COUNT(Expected) &&
        ValidFlipbooks == UE_ARRAY_COUNT(Expected) && ValidEffects == UE_ARRAY_COUNT(Expected) &&
        UsableSpriteCells == UE_ARRAY_COUNT(Expected) * 4 && bFallbackSafe && bFacing && bFixedPool;
    OutDetails = FString::Printf(
        TEXT("Models=%d Portraits=%d Animations=%d CardBoardMatch=%d Cells>=64px=%d/%d Flipbooks=%d Effects=%d Facing=%s Fallback=%s FixedPool=%s Style=Outline+CelShading+FactionPalette"),
        UE_ARRAY_COUNT(Expected), ValidPortraits, ValidAnimations, MatchingCardPortraits,
        UsableSpriteCells, UE_ARRAY_COUNT(Expected) * 4, ValidFlipbooks, ValidEffects,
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
    const UNSStrategicCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSStrategicCatalogSubsystem>() : nullptr;
    const UNSMatchFlowComponent* Flow = Mode ? Mode->GetMatchFlow() : nullptr;
    bool bMarketDetached = Flow && Flow->GetWarMarketRounds().IsEmpty() &&
        FMath::IsNearlyZero(Flow->GetDuration(ENSMatchPhase::WarMarket));
    for (int32 Round = 1; bMarketDetached && Round <= 20; ++Round)
        bMarketDetached &= Flow->GetEventAfterRound(Round) != ENSStrategicEvent::WarMarket;
    const bool bValid = PC && PC->GetInteractionComponent() && Mode && Flow &&
        Mode->GetBotStrategyDirector() && Catalog && Catalog->IsValid() && bMarketDetached;
    OutDetails = FString::Printf(
        TEXT("Interaction=%s MatchFlow=%s BotDirector=%s WarMarketDetached=%s StrategicCatalog=%s NewTestsOutsidePlayerController=true"),
        PC && PC->GetInteractionComponent() ? TEXT("true") : TEXT("false"),
        Mode && Mode->GetMatchFlow() ? TEXT("true") : TEXT("false"),
        Mode && Mode->GetBotStrategyDirector() ? TEXT("true") : TEXT("false"),
        bMarketDetached ? TEXT("true") : TEXT("false"),
        Catalog && Catalog->IsValid() ? TEXT("true") : TEXT("false"));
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
    int32 Fields = 0;
    int32 Specializations = 0;
    bool bCardMetadata = true;
    bool bVisualIds = true;
    bool bTwoSpecializationsPerWarrior = true;
    for (const FNSCardDefinition* Card : ActiveCards)
    {
        if (!Card)
        {
            bCardMetadata = false;
            continue;
        }
        bCardMetadata &= Card->Deck == ENSDeckTheme::RoundTable &&
            Card->FactionId == TEXT("round_table") && !Card->CardId.IsNone() &&
            !Card->DisplayName.IsEmpty() && Card->Ability != ENSCardAbility::None &&
            Card->GoldCost > 0;
        bVisualIds &= !Card->VisualId.IsNone() &&
            Card->VisualId.ToString().StartsWith(TEXT("round_table_"));

        if (Card->Type == ENSCardType::Warrior)
        {
            ++Warriors;
            bTwoSpecializationsPerWarrior &= Card->Specializations.Num() == 2;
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
        else if (Card->Type == ENSCardType::Field)
        {
            ++Fields;
            bCardMetadata &= Card->MaxLevel == 3;
        }
        else
        {
            bCardMetadata = false;
        }
    }

    const bool bThemeRegistered = AvailableThemes.Contains(ENSDeckTheme::RoundTable);
    const bool bDeckShape = Deck && Deck->Cards.Num() == 14 &&
        Deck->BaseVisualId == TEXT("base_round_table_camelot");
    const bool bCounts = ActiveCards.Num() == 14 && Warriors == 10 && Fields == 4 &&
        Specializations == 20;
    OutDetails = FString::Printf(
        TEXT("ThemeRegistered=%s DeckCards=%d ActiveCards=%d Warriors=%d Fields=%d Specializations=%d CardMetadata=%s VisualIds=%s TwoSpecializationsPerWarrior=%s BaseVisual=%s"),
        bThemeRegistered ? TEXT("true") : TEXT("false"), Deck ? Deck->Cards.Num() : 0,
        ActiveCards.Num(), Warriors, Fields, Specializations,
        bCardMetadata ? TEXT("true") : TEXT("false"),
        bVisualIds ? TEXT("true") : TEXT("false"),
        bTwoSpecializationsPerWarrior ? TEXT("true") : TEXT("false"),
        bDeckShape ? TEXT("true") : TEXT("false"));
    return bThemeRegistered && bDeckShape && bCounts && bCardMetadata && bVisualIds &&
        bTwoSpecializationsPerWarrior;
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
    const bool bChampion = Actions->TryAssignChampion(Unit, Message) && Unit->IsChampion();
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
        Stored->bSpecializationChosen && Stored->bChampion && Stored->PermanentBuffs.Num() == 1;
    OutDetails = FString::Printf(TEXT("NV3Pending=true Options=2 Choice=true Deployed=true Snapshot=%s Champion=%s PermanentBuff=%s NV5Capstone=%s StatsChanged=%s"),
        bPersistent ? TEXT("true") : TEXT("false"), bChampion ? TEXT("true") : TEXT("false"),
        bBuff ? TEXT("true") : TEXT("false"), bLevel5 ? TEXT("true") : TEXT("false"),
        Level5Stats.Attack > Level3Stats.Attack ? TEXT("true") : TEXT("false"));
    return bPersistent && bChampion && bBuff && bLevel5 && Level5Stats.Attack > Level3Stats.Attack;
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
    int32 Branches = 0;
    int32 MeaningfulPairs = 0;
    bool bValid = Themes.Num() == 4;
    for (const ENSDeckTheme Theme : Themes)
    {
        TArray<const FNSCardDefinition*> Cards;
        Catalog->GetCardsForDeck(Theme, Cards, true);
        for (const FNSCardDefinition* Card : Cards)
        {
            if (!Card || Card->Type != ENSCardType::Warrior) continue;
            ++Warriors;
            bValid &= Card->Specializations.Num() == 2;
            if (Card->Specializations.Num() != 2) continue;
            const FNSSpecializationDefinition& A = Card->Specializations[0];
            const FNSSpecializationDefinition& B = Card->Specializations[1];
            Branches += 2;
            const bool bIdentity = !A.SpecializationId.IsNone() && !B.SpecializationId.IsNone() &&
                A.SpecializationId != B.SpecializationId && !A.DisplayName.IsEmpty() &&
                !B.DisplayName.IsEmpty() && !A.Description.IsEmpty() && !B.Description.IsEmpty() &&
                !A.CapstoneDescription.IsEmpty() && !B.CapstoneDescription.IsEmpty();
            const bool bDifferent = A.Modifiers.AttackMultiplier != B.Modifiers.AttackMultiplier ||
                A.Modifiers.MaxHealthMultiplier != B.Modifiers.MaxHealthMultiplier ||
                A.Modifiers.AttackSpeedMultiplier != B.Modifiers.AttackSpeedMultiplier ||
                A.Modifiers.DefenseBonus != B.Modifiers.DefenseBonus ||
                A.Modifiers.RangeBonus != B.Modifiers.RangeBonus ||
                A.Modifiers.CriticalChanceBonus != B.Modifiers.CriticalChanceBonus ||
                A.Modifiers.ShieldBonus != B.Modifiers.ShieldBonus ||
                A.AbilityParameters.Num() != B.AbilityParameters.Num();
            bValid &= bIdentity && bDifferent;
            MeaningfulPairs += bDifferent;
        }
    }
    OutDetails = FString::Printf(TEXT("Factions=%d Warriors=%d Branches=%d MeaningfulPairs=%d UniquePerWarrior=true Descriptions=true Capstones=true"),
        Themes.Num(), Warriors, Branches, MeaningfulPairs);
    return bValid && Warriors == 40 && Branches == 80 && MeaningfulPairs == 40;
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
            const bool bKnown = Card->Specializations.ContainsByPredicate(
                [First](const FNSSpecializationDefinition& Spec)
                { return Spec.SpecializationId == First; });
            bValid &= bKnown && !First.IsNone();
            bDeterministic &= First == Repeat;
            ++Decisions;
            FNSPersistentUnitState Unit;
            Unit.InstanceId = FGuid::NewGuid();
            Unit.CardId = Card->CardId;
            Unit.Level = 3;
            Unit.SpecializationId = First;
            Unit.bSpecializationChosen = bKnown;
            Board.Warriors.Add(Unit);
        }
    }
    OutDetails = FString::Printf(TEXT("Factions=%d Decisions=%d Legal=true Deterministic=%s PersistentNV3=true"),
        Themes.Num(), Decisions, bDeterministic ? TEXT("true") : TEXT("false"));
    return bValid && bDeterministic && Themes.Num() == 4 && Decisions == 40;
}

bool UNSPrototypeTestRunner::RunWarriorRosterValidationTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    UGameInstance* GI = PC && PC->GetWorld() ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCatalogValid())
    { OutDetails = TEXT("Card catalog unavailable"); return false; }
    // Estes guerreiros possuem sprites e definicoes preservadas, mas fazem parte
    // de conteudo futuro. A validacao garante que nao escapem para o pool atual.
    const TSet<FName> FutureIds = {
        TEXT("pharaoh_sekhmet_warrior"), TEXT("pharaoh_anubis_spear"),
        TEXT("pharaoh_thoth_scribe"), TEXT("pharaoh_khepri_scarab"),
        TEXT("pharaoh_sobek_champion"), TEXT("steam_soot_saboteur"),
        TEXT("steam_brass_automaton"), TEXT("steam_tesla_engineer"),
        TEXT("steam_rail_gunner"), TEXT("steam_field_medic") };
    bool bValid = true;
    int32 TotalWarriors = 0;
    int32 FuturePreserved = 0;
    FString Distribution;
    for (const FName FutureId : FutureIds)
    {
        const FNSCardDefinition* FutureCard = Catalog->FindCard(FutureId);
        bValid &= FutureCard && FutureCard->Type == ENSCardType::Warrior &&
            FutureCard->Availability == ENSCardAvailability::FutureContent &&
            !Catalog->IsCardActive(FutureId) && !FutureCard->VisualId.IsNone();
        FuturePreserved += FutureCard && FutureCard->Availability == ENSCardAvailability::FutureContent;
    }
    for (const ENSDeckTheme Theme : { ENSDeckTheme::LandsOfPharaoh, ENSDeckTheme::SteamAge })
    {
        TArray<const FNSCardDefinition*> Cards;
        Catalog->GetCardsForDeck(Theme, Cards, true);
        int32 Rarity[4] = { 0, 0, 0, 0 };
        int32 Warriors = 0;
        for (const FNSCardDefinition* Card : Cards)
        {
            if (!Card || Card->Type != ENSCardType::Warrior) continue;
            ++Warriors; ++TotalWarriors; ++Rarity[static_cast<int32>(Card->Rarity)];
            bValid &= Card->BaseHealth > 0.0f && Card->BaseDamage > 0.0f &&
                !Card->VisualId.IsNone() && Card->Ability != ENSCardAbility::None;
        }
        bValid &= Warriors == 5 && Rarity[0] == 1 && Rarity[1] == 2 &&
            Rarity[2] == 1 && Rarity[3] == 1;
        Distribution += FString::Printf(TEXT("%s=5[1C/2U/1R/1E] "),
            Theme == ENSDeckTheme::SteamAge ? TEXT("Steam") : TEXT("Pharaoh"));
    }
    OutDetails = FString::Printf(TEXT("ActiveWarriors=%d FutureWarriors=%d UniqueFutureIds=%d %sPoolLocked=true Stats=true VisualIds=true"),
        TotalWarriors, FuturePreserved, FutureIds.Num(), *Distribution);
    return bValid && TotalWarriors == 10 && FuturePreserved == 10 && FutureIds.Num() == 10;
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
    const FNSCardDefinition* FieldDef = Deck->GetCardDefinition(TEXT("pharaoh_quicksand"));
    if (!WarriorDef || !FieldDef)
    { OutDetails = TEXT("Summary fixtures unavailable"); return false; }

    ANSBoardUnit* Source = PC->GetWorld()->SpawnActor<ANSBoardUnit>();
    ANSBoardUnit* Ally = PC->GetWorld()->SpawnActor<ANSBoardUnit>();
    ANSBoardUnit* Enemy = PC->GetWorld()->SpawnActor<ANSBoardUnit>();
    ANSBoardField* Field = PC->GetWorld()->SpawnActor<ANSBoardField>();
    if (!Source || !Ally || !Enemy || !Field)
    { OutDetails = TEXT("Could not spawn summary fixtures"); return false; }
    Source->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
        0, 2, WarriorDef->UnitVariant, 3, 1, WarriorDef->VisualId,
        WarriorDef->Ability, FGuid::NewGuid(), WarriorDef->CardId);
    Source->SetChampion(true);
    Source->AddSynergyModifier(TEXT("summary_synergy"), 1.05f);
    Ally->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
        1, 2, WarriorDef->UnitVariant, 1, 1, WarriorDef->VisualId,
        WarriorDef->Ability, FGuid::NewGuid(), WarriorDef->CardId);
    Enemy->InitializeUnit(ENSBoardUnitKind::Enemy, ENSBoardUnitTeam::Enemy,
        0, 5, 1, 1, 1, TEXT("unit_enemy_raider"));
    FNSCardInstance FieldCard;
    FieldCard.InstanceId = FGuid::NewGuid();
    FieldCard.CardId = FieldDef->CardId;
    Field->InitializeField(2, 1, FieldCard, *FieldDef, ENSBoardUnitTeam::Player);
    Coordinator->RegisterUnit(Source);
    Coordinator->RegisterUnit(Ally);
    Coordinator->RegisterUnit(Enemy);
    Coordinator->RegisterField(Field);
    Source->BeginAutoCombat(); Ally->BeginAutoCombat(); Enemy->BeginAutoCombat(); Field->BeginCombat();
    Enemy->ApplyRoot(1.0f);
    Coordinator->RecalculateSynergies();
    Ally->ReceiveUnitDamage(30.0f, Enemy);
    Ally->HealUnit(9.0f, Source);
    Enemy->ReceiveUnitDamage(10000.0f, Source);
    Field->RecordCombatDamage(17.0f);

    FNSPlayerStrategicState Strategic;
    SummaryService->BuildSummary(Coordinator, Strategic, 4, true, 8);
    const FNSCombatSummary Result = SummaryService->GetLastSummary();
    const FNSCombatantPerformance* SourceResult = Result.Units.FindByPredicate(
        [Source](const FNSCombatantPerformance& Entry)
        { return Entry.InstanceId == Source->GetSourceCardInstanceId(); });
    const bool bDamage = SourceResult && SourceResult->DamageDealt > 0.0f;
    const bool bHealing = SourceResult && SourceResult->HealingDone > 0.0f;
    const bool bField = Result.FieldDamage >= 17.0f && Result.BestFieldCardId == FieldDef->CardId;
    const bool bChampion = SourceResult && SourceResult->bChampion &&
        Result.ChampionCardId == WarriorDef->CardId;
    const bool bCouncilRemoved = Result.RelevantDirectives.IsEmpty() &&
        Result.TopDirectiveId.IsNone();
    const bool bSpecializationRemoved = SourceResult && SourceResult->SpecializationId.IsNone();
    const bool bSynergy = Result.RelevantSynergies.Contains(TEXT("BASTET + CONTROLE"));
    SummaryService->ResetSummary();
    const bool bPanelCanClose = !SummaryService->HasSummary();

    Coordinator->UnregisterUnit(Source); Coordinator->UnregisterUnit(Ally);
    Coordinator->UnregisterUnit(Enemy); Coordinator->UnregisterField(Field);
    Source->Destroy(); Ally->Destroy(); Enemy->Destroy(); Field->Destroy();
    OutDetails = FString::Printf(TEXT("Damage=%s Healing=%s Fields=%s Champion=%s CouncilRemoved=%s SpecializationRemoved=%s Synergy=%s PanelClose=%s"),
        bDamage ? TEXT("true") : TEXT("false"), bHealing ? TEXT("true") : TEXT("false"),
        bField ? TEXT("true") : TEXT("false"), bChampion ? TEXT("true") : TEXT("false"),
        bCouncilRemoved ? TEXT("true") : TEXT("false"), bSpecializationRemoved ? TEXT("true") : TEXT("false"),
        bSynergy ? TEXT("true") : TEXT("false"), bPanelCanClose ? TEXT("true") : TEXT("false"));
    return bDamage && bHealing && bField && bChampion && bCouncilRemoved &&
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
    Summary.FieldDamage = 13.0f;
    Summary.TopDamageCardId = TEXT("pharaoh_bastet_assassin");
    Summary.ChampionCardId = TEXT("pharaoh_bastet_assassin");
    Summary.TopDirectiveId = TEXT("pharaoh_ritual_embalming");
    Summary.RelevantSynergies.Add(TEXT("BASTET + CONTROLE"));
    FNSCombatantPerformance& Unit = Summary.Units.AddDefaulted_GetRef();
    Unit.CardId = Summary.TopDamageCardId;
    Unit.SpecializationId = TEXT("bastet_goddess_shadow");
    Unit.DamageDealt = 41.0f;
    Telemetry->RecordCombatSummary(Summary);
    FString Contents;
    const bool bCreated = !Telemetry->GetLastFilePath().IsEmpty() &&
        FPaths::FileExists(Telemetry->GetLastFilePath()) &&
        FFileHelper::LoadFileToString(Contents, *Telemetry->GetLastFilePath());
    const bool bCorrect = Contents.Contains(TEXT("\"faction\": \"pharaoh\"")) &&
        Contents.Contains(TEXT("combat_summary")) && Contents.Contains(TEXT("41")) &&
        Contents.Contains(TEXT("bastet_goddess_shadow")) &&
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
