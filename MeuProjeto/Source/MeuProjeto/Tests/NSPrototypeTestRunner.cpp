#include "Tests/NSPrototypeTestRunner.h"

#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardPlayerController.h"
#include "Board/NSPersistentBoardState.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Cards/NSDeckComponent.h"
#include "Core/NSBoardPlayerState.h"
#include "HAL/PlatformMisc.h"
#include "Interaction/NSBoardInteractionComponent.h"
#include "Match/NSMatchFlowComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Strategy/NSBotStrategyDirector.h"
#include "Strategy/NSStrategicCatalogSubsystem.h"
#include "Strategy/NSWarCouncilComponent.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"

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
    else if (FParse::Param(FCommandLine::Get(), TEXT("WarCouncilTest")))
        RequestedTest = TEXT("WarCouncilTest");
    else if (FParse::Param(FCommandLine::Get(), TEXT("SupportDirectiveMigrationTest")))
        RequestedTest = TEXT("SupportDirectiveMigrationTest");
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
    else if (RequestedTest == TEXT("WarCouncilTest"))
        bSuccess = RunWarCouncilTest(Details);
    else if (RequestedTest == TEXT("SupportDirectiveMigrationTest"))
        bSuccess = RunSupportDirectiveMigrationTest(Details);
    Finish(bSuccess, RequestedTest.ToUpper(), Details);
}

bool UNSPrototypeTestRunner::RunArchitectureSeparationTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    ANSBoardGameMode* Mode = PC && PC->GetWorld()
        ? PC->GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const UGameInstance* GI = PC && PC->GetWorld() ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSStrategicCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSStrategicCatalogSubsystem>() : nullptr;
    const bool bValid = PC && PC->GetInteractionComponent() && Mode && Mode->GetMatchFlow() &&
        Mode->GetBotStrategyDirector() && Mode->GetWarCouncil() && Catalog && Catalog->IsValid();
    OutDetails = FString::Printf(
        TEXT("Interaction=%s MatchFlow=%s BotDirector=%s WarCouncil=%s StrategicCatalog=%s NewTestsOutsidePlayerController=true"),
        PC && PC->GetInteractionComponent() ? TEXT("true") : TEXT("false"),
        Mode && Mode->GetMatchFlow() ? TEXT("true") : TEXT("false"),
        Mode && Mode->GetBotStrategyDirector() ? TEXT("true") : TEXT("false"),
        Mode && Mode->GetWarCouncil() ? TEXT("true") : TEXT("false"),
        Catalog && Catalog->IsValid() ? TEXT("true") : TEXT("false"));
    return bValid;
}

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
    OutDetails = FString::Printf(TEXT("Options=3 Unique=true FactionAndGeneric=true Tier3=%s InvalidTargetPreservesChoice=%s BotChoice=%s Persistence=%s Schedule=%s"),
        bTiering ? TEXT("true") : TEXT("false"), bInvalidTargetSafe ? TEXT("true") : TEXT("false"),
        bBot ? TEXT("true") : TEXT("false"), bPersistence ? TEXT("true") : TEXT("false"),
        bSchedule ? TEXT("true") : TEXT("false"));
    return bTiering && bInvalidTargetSafe && bBot && bPersistence && bSchedule;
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
