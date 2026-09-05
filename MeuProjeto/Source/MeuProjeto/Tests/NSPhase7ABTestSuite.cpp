#include "Tests/NSPhase7ABTestSuite.h"

#include "Cards/NSCardCatalogSubsystem.h"
#include "Cards/NSDeckComponent.h"
#include "Core/NSBoardPlayerState.h"
#include "Core/NSMatchGameState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"
#include "Match/NSMatchEconomyComponent.h"
#include "Match/NSMatchFlowComponent.h"

namespace
{
    const TCHAR* const Phase7ABTestNames[] = {
        TEXT("Phase7ABTest"),
        TEXT("Phase7MatchFlowTest"),
        TEXT("Phase7MilestoneTest"),
        TEXT("Phase7EconomyTest"),
        TEXT("Phase7CardMergeTest"),
        TEXT("Phase7BaseRegressionTest")
    };

    struct FPhase7Checks
    {
        int32 Count = 0;
        TArray<FString> Failures;

        void Expect(const bool bCondition, const TCHAR* Label)
        {
            ++Count;
            if (!bCondition) Failures.Add(Label);
        }

        void Near(const float Actual, const float Expected, const TCHAR* Label,
            const float Tolerance = 0.001f)
        {
            ++Count;
            if (!FMath::IsNearlyEqual(Actual, Expected, Tolerance))
            {
                Failures.Add(FString::Printf(TEXT("%s(actual=%.3f expected=%.3f)"),
                    Label, Actual, Expected));
            }
        }

        bool Finish(const FString& Coverage, FString& OutDetails) const
        {
            if (Failures.IsEmpty())
            {
                OutDetails = FString::Printf(TEXT("Checks=%d %s"), Count, *Coverage);
                return true;
            }
            OutDetails = FString::Printf(TEXT("Checks=%d Failures=%d [%s] %s"),
                Count, Failures.Num(), *FString::Join(Failures, TEXT("; ")), *Coverage);
            return false;
        }
    };

    struct FPhase7Fixture
    {
        UWorld* World = nullptr;
        TWeakObjectPtr<AActor> Owner;
        TWeakObjectPtr<ANSMatchGameState> MatchState;
        TWeakObjectPtr<ANSBoardPlayerState> Wallet;
        TObjectPtr<UNSMatchFlowComponent> Flow = nullptr;
        TObjectPtr<UNSMatchEconomyComponent> Economy = nullptr;
        TObjectPtr<UNSDeckComponent> Deck = nullptr;
        TObjectPtr<UNSGameplayV2CoordinatorComponent> GameplayV2 = nullptr;
        const UNSCardCatalogSubsystem* Catalog = nullptr;

        explicit FPhase7Fixture(UWorld* InWorld) : World(InWorld) {}
        ~FPhase7Fixture() { Cleanup(); }

        bool Initialize(FString& OutFailure)
        {
            if (!World || World->GetNetMode() == NM_Client)
            {
                OutFailure = TEXT("authoritative World unavailable");
                return false;
            }
            UGameInstance* GameInstance = World->GetGameInstance();
            Catalog = GameInstance
                ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
            if (!Catalog || !Catalog->IsCatalogValid())
            {
                OutFailure = TEXT("validated card catalog unavailable");
                return false;
            }

            AActor* Harness = World->SpawnActor<AActor>();
            ANSMatchGameState* State = World->SpawnActor<ANSMatchGameState>();
            ANSBoardPlayerState* PlayerWallet = World->SpawnActor<ANSBoardPlayerState>();
            if (!Harness || !State || !PlayerWallet)
            {
                OutFailure = TEXT("Phase 7 isolated actors could not be spawned");
                return false;
            }
            Owner = Harness;
            MatchState = State;
            Wallet = PlayerWallet;

            Flow = NewObject<UNSMatchFlowComponent>(Harness, TEXT("Phase7Flow"));
            Economy = NewObject<UNSMatchEconomyComponent>(Harness, TEXT("Phase7Economy"));
            Deck = NewObject<UNSDeckComponent>(Harness, TEXT("Phase7Deck"));
            GameplayV2 = NewObject<UNSGameplayV2CoordinatorComponent>(Harness,
                TEXT("Phase7GameplayV2"));
            if (!Flow || !Economy || !Deck || !GameplayV2)
            {
                OutFailure = TEXT("Phase 7 isolated components could not be constructed");
                return false;
            }
            Harness->AddInstanceComponent(Flow);
            Harness->AddInstanceComponent(Economy);
            Harness->AddInstanceComponent(Deck);
            Harness->AddInstanceComponent(GameplayV2);
            Flow->RegisterComponent();
            Economy->RegisterComponent();
            Deck->RegisterComponent();
            GameplayV2->RegisterComponent();
            Flow->Configure(Catalog->GetBalance());
            Economy->Configure(Catalog->GetBalance());
            State->ResetMatchRoster();
            return true;
        }

        void Cleanup()
        {
            if (GameplayV2) GameplayV2->ResetMatch();
            if (GameplayV2) GameplayV2->DestroyComponent();
            if (Deck) Deck->DestroyComponent();
            if (Economy) Economy->DestroyComponent();
            if (Flow) Flow->DestroyComponent();
            GameplayV2 = nullptr;
            Deck = nullptr;
            Economy = nullptr;
            Flow = nullptr;
            if (ANSBoardPlayerState* PlayerWallet = Wallet.Get(); IsValid(PlayerWallet))
                PlayerWallet->Destroy();
            Wallet.Reset();
            if (ANSMatchGameState* State = MatchState.Get(); IsValid(State)) State->Destroy();
            MatchState.Reset();
            if (AActor* Harness = Owner.Get(); IsValid(Harness)) Harness->Destroy();
            Owner.Reset();
        }
    };

    bool RunMatchFlow(FPhase7Fixture& Fixture, FPhase7Checks& Checks)
    {
        ANSMatchGameState* State = Fixture.MatchState.Get();
        UNSMatchFlowComponent* Flow = Fixture.Flow;
        Checks.Expect(State && Flow, TEXT("flow fixture"));
        if (!State || !Flow) return false;

        State->ResetMatchRoster();
        Flow->ResetMatch();
        Checks.Expect(State->GetMatchPlayers().Num() == 8, TEXT("exactly eight players"));
        Checks.Expect(State->GetRoundNumber() == 1, TEXT("round starts at one"));
        Checks.Expect(Flow->TransitionTo(State, ENSMatchPhase::MatchSetup, 0.0f,
            TEXT("7A test setup")), TEXT("deck to match setup"));
        Checks.Expect(Flow->TransitionTo(State, ENSMatchPhase::Doctrine, 0.0f,
            TEXT("7A test doctrine")), TEXT("setup to doctrine"));
        Checks.Expect(!Flow->TransitionTo(State, ENSMatchPhase::Combat, 0.0f,
            TEXT("7A invalid doctrine skip")) &&
            State->GetMatchPhase() == ENSMatchPhase::Doctrine,
            TEXT("doctrine cannot be skipped"));
        Checks.Expect(Flow->TransitionTo(State, ENSMatchPhase::Preparation, 0.0f,
            TEXT("7A preparation")), TEXT("doctrine to preparation"));
        Checks.Expect(Flow->TransitionTo(State, ENSMatchPhase::PreCombat, 0.0f,
            TEXT("7A precombat")), TEXT("preparation to precombat"));
        Checks.Expect(Flow->TransitionTo(State, ENSMatchPhase::Combat, 0.0f,
            TEXT("7A combat")), TEXT("precombat to combat"));
        Checks.Expect(Flow->TransitionTo(State, ENSMatchPhase::Resolution, 0.0f,
            TEXT("7A result")), TEXT("combat to result"));
        Checks.Expect(Flow->TransitionTo(State, ENSMatchPhase::BaseRankingResolution,
            0.0f, TEXT("7A base/ranking")), TEXT("result to base/ranking"));
        Checks.Expect(Flow->TransitionTo(State, ENSMatchPhase::PostRound, 0.0f,
            TEXT("7A post round")), TEXT("base/ranking to post round"));
        Checks.Expect(Flow->GetTransitionHistory().Num() == 8,
            TEXT("canonical transition history"));
        const bool bFirstAdvance = Flow->TryAdvanceToNextRound(State);
        const bool bDuplicateAdvance = Flow->TryAdvanceToNextRound(State);
        Checks.Expect(bFirstAdvance && !bDuplicateAdvance && State->GetRoundNumber() == 2,
            TEXT("round increments exactly once"));
        Checks.Expect(Flow->TransitionTo(State, ENSMatchPhase::Preparation, 0.0f,
            TEXT("7A next preparation")), TEXT("post round to next preparation"));

        State->ResetMatchRoster();
        Flow->ResetMatch();
        for (int32 PlayerIndex = 1; PlayerIndex < 8; ++PlayerIndex)
            State->ApplyDamage(PlayerIndex, 100);
        State->RefreshProvisionalRanking();
        State->SetPhase(ENSMatchPhase::PostRound, 0.0f);
        Checks.Expect(State->CountAlivePlayers() == 1 &&
            State->FindMatchPlayer(0) && State->FindMatchPlayer(0)->RankingPosition == 1,
            TEXT("ranking and last survivor"));
        Checks.Expect(Flow->TransitionTo(State, ENSMatchPhase::MatchEnded, 0.0f,
            TEXT("7A last survivor")), TEXT("match ends with one alive"));

        State->ResetMatchRoster();
        State->ApplyDamage(0, 100);
        Checks.Expect(State->CountAlivePlayers() == 7 &&
            Flow->CanTransition(ENSMatchPhase::PostRound, ENSMatchPhase::Preparation),
            TEXT("local elimination does not end eight-player match"));
        return true;
    }

    bool RunMilestones(FPhase7Fixture& Fixture, FPhase7Checks& Checks)
    {
        UNSMatchFlowComponent* Flow = Fixture.Flow;
        Checks.Expect(Flow != nullptr, TEXT("milestone fixture"));
        if (!Flow) return false;
        Flow->ResetMatch();
        Checks.Expect(Flow->GetWarCouncilRounds() == TArray<int32>({4, 20}),
            TEXT("council schedule 4 and 20"));
        Checks.Expect(Flow->GetFractureWarningRound() == 10,
            TEXT("fracture warning round 10"));
        Checks.Expect(Flow->GetFractureActivationRound() == 11,
            TEXT("fracture activation round 11"));
        Checks.Expect(Flow->PeekMilestoneAfterRound(4) == ENSRoundMilestone::CouncilI &&
            Flow->PeekMilestoneAfterRound(10) == ENSRoundMilestone::FractureWarning &&
            Flow->PeekMilestoneAfterRound(11) == ENSRoundMilestone::FractureActivation &&
            Flow->PeekMilestoneAfterRound(20) == ENSRoundMilestone::CouncilII,
            TEXT("four canonical milestone hooks"));
        Checks.Expect(Flow->PeekMilestoneAfterRound(3) == ENSRoundMilestone::None &&
            Flow->PeekMilestoneAfterRound(6) == ENSRoundMilestone::None &&
            Flow->PeekMilestoneAfterRound(19) == ENSRoundMilestone::None,
            TEXT("no legacy milestone schedule"));
        const int32 Rounds[] = {4, 10, 11, 20};
        const ENSRoundMilestone Expected[] = {
            ENSRoundMilestone::CouncilI, ENSRoundMilestone::FractureWarning,
            ENSRoundMilestone::FractureActivation, ENSRoundMilestone::CouncilII
        };
        for (int32 Index = 0; Index < UE_ARRAY_COUNT(Rounds); ++Index)
        {
            Checks.Expect(Flow->ConsumeMilestoneAfterRound(Rounds[Index]) == Expected[Index],
                TEXT("milestone first consumption"));
            Checks.Expect(Flow->ConsumeMilestoneAfterRound(Rounds[Index]) ==
                ENSRoundMilestone::None, TEXT("milestone duplicate blocked"));
            Checks.Expect(Flow->IsMilestoneConsumed(Expected[Index]),
                TEXT("milestone consumption recorded"));
        }
        return true;
    }

    bool RunEconomy(FPhase7Fixture& Fixture, FPhase7Checks& Checks)
    {
        ANSMatchGameState* State = Fixture.MatchState.Get();
        ANSBoardPlayerState* Wallet = Fixture.Wallet.Get();
        UNSMatchEconomyComponent* Economy = Fixture.Economy;
        Checks.Expect(State && Wallet && Economy && Fixture.GameplayV2,
            TEXT("economy fixture"));
        if (!State || !Wallet || !Economy || !Fixture.GameplayV2) return false;
        State->ResetMatchRoster();
        Checks.Expect(Economy->GetVictoryIncome() == 3 &&
            Economy->GetDefeatIncome() == 2 && Economy->GetLossProtectionThreshold() == 3,
            TEXT("economy tuning 3/2/3"));

        const int32 Loss1 = Economy->RegisterRoundResult(State, 0, ENSRoundResult::Defeat);
        const int32 Paid1 = Economy->ConsumePendingIncome(State, 0);
        const int32 Loss2 = Economy->RegisterRoundResult(State, 0, ENSRoundResult::Defeat);
        const int32 Paid2 = Economy->ConsumePendingIncome(State, 0);
        const int32 Loss3 = Economy->RegisterRoundResult(State, 0, ENSRoundResult::Defeat);
        const FNSMatchPlayerData* Protected = State->FindMatchPlayer(0);
        const bool bThirdProtected = Protected && Protected->ConsecutiveLosses == 3 &&
            Protected->bLossProtectionActive;
        const int32 Paid3 = Economy->ConsumePendingIncome(State, 0);
        const int32 Loss4 = Economy->RegisterRoundResult(State, 0, ENSRoundResult::Defeat);
        const int32 Paid4 = Economy->ConsumePendingIncome(State, 0);
        Checks.Expect(Loss1 == 2 && Paid1 == 2 && Loss2 == 2 && Paid2 == 2,
            TEXT("first two defeats pay defeat income"));
        Checks.Expect(Loss3 == 3 && Paid3 == 3 && Loss4 == 3 && Paid4 == 3 &&
            bThirdProtected, TEXT("third loss onward uses victory income"));
        const int32 Victory = Economy->RegisterRoundResult(State, 0,
            ENSRoundResult::Victory);
        const FNSMatchPlayerData* Reset = State->FindMatchPlayer(0);
        Checks.Expect(Victory == 3 && Reset && Reset->ConsecutiveLosses == 0 &&
            !Reset->bLossProtectionActive, TEXT("victory resets protection streak"));
        Checks.Expect(Economy->ConsumePendingIncome(State, 0) == 3 &&
            Economy->ConsumePendingIncome(State, 0) == 0,
            TEXT("income ledger consumes exactly once"));

        Wallet->ResetEconomy();
        Wallet->AddGold(50000);
        Fixture.GameplayV2->RegisterPlayer(0, ENSDeckTheme::PowerfulFamily,
            Wallet->GetGold());
        Fixture.GameplayV2->NotifyGoldChanged(0, Wallet->GetGold());
        const FNSGameplayV2FactionDebugSnapshot Snapshot =
            Fixture.GameplayV2->GetDebugSnapshot(0);
        Checks.Expect(Wallet->GetGold() > 999 && Snapshot.RealGold == Wallet->GetGold() &&
            Snapshot.EffectiveGoldForFortune == Wallet->GetGold(),
            TEXT("uncapped wallet stays synchronized with Fortune"));
        return true;
    }

    bool MergeAllAtLevel(UNSDeckComponent* Deck, const int32 Level)
    {
        while (true)
        {
            int32 First = INDEX_NONE;
            int32 Second = INDEX_NONE;
            const TArray<FNSCardInstance>& Hand = Deck->GetHand();
            for (int32 Index = 0; Index < Hand.Num(); ++Index)
            {
                if (Hand[Index].Level != Level) continue;
                if (First == INDEX_NONE) First = Index;
                else { Second = Index; break; }
            }
            if (Second == INDEX_NONE) return true;
            FNSCardInstance Result;
            if (!Deck->MergeHandCards(First, Second, Result)) return false;
        }
    }

    bool StageLevelFour(UNSDeckComponent* Deck, const FName CardId)
    {
        for (int32 Copy = 0; Copy < 8; ++Copy)
            if (!Deck->AddCardToHandForTest(CardId)) return false;
        return MergeAllAtLevel(Deck, 1) && MergeAllAtLevel(Deck, 2) &&
            MergeAllAtLevel(Deck, 3);
    }

    bool RunCardsAndMerge(FPhase7Fixture& Fixture, FPhase7Checks& Checks)
    {
        UNSDeckComponent* Deck = Fixture.Deck;
        const UNSCardCatalogSubsystem* Catalog = Fixture.Catalog;
        Checks.Expect(Deck && Catalog, TEXT("card fixture"));
        if (!Deck || !Catalog) return false;

        TArray<ENSDeckTheme> Themes;
        Catalog->GetAvailableDeckThemes(Themes);
        int32 ActiveWarriors = 0;
        bool bOfficialCards = Themes.Num() == 4;
        for (const ENSDeckTheme Theme : Themes)
        {
            TArray<const FNSCardDefinition*> Cards;
            Catalog->GetCardsForDeck(Theme, Cards, true);
            bOfficialCards &= Cards.Num() == 10;
            for (const FNSCardDefinition* Card : Cards)
            {
                if (!Card) { bOfficialCards = false; continue; }
                ++ActiveWarriors;
                const int32 ExpectedCost = Card->Rarity == ENSCardRarity::Common ? 3 :
                    Card->Rarity == ENSCardRarity::Uncommon ? 5 :
                    Card->Rarity == ENSCardRarity::Rare ? 7 : INDEX_NONE;
                bOfficialCards &= Card->Type == ENSCardType::Warrior &&
                    NSIsOfficialV2Rarity(Card->Rarity) && Card->GoldCost == ExpectedCost &&
                    Card->MaxLevel == 4;
            }
        }
        Checks.Expect(bOfficialCards && ActiveWarriors == 40,
            TEXT("40 warriors use three rarities costs 3/5/7 max NV4"));

        Deck->InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
        bool bInfinitePool = Deck->GetSelectedDeckTheme() == ENSDeckTheme::LandsOfPharaoh;
        for (int32 Draw = 0; Draw < 100 && bInfinitePool; ++Draw)
        {
            FNSCardInstance Card;
            bInfinitePool &= Deck->DrawFactionCardForTest(Card) && Card.InstanceId.IsValid();
        }
        Checks.Expect(bInfinitePool, TEXT("infinite faction pool supports repeated draws"));

        const FName CardId(TEXT("pharaoh_bastet_assassin"));
        const FNSCardDefinition* Definition = Catalog->FindCard(CardId);
        Deck->InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
        Deck->ClearHandForTest();
        const bool bFirstNV4 = StageLevelFour(Deck, CardId);
        const bool bSecondNV4 = StageLevelFour(Deck, CardId);
        const bool bMaxLevel = bFirstNV4 && bSecondNV4 && Deck->GetHand().Num() == 2 &&
            Deck->GetHand()[0].Level == 4 && Deck->GetHand()[1].Level == 4 &&
            Deck->GetHand()[0].CopiesRepresented == 8 &&
            Deck->GetHand()[1].CopiesRepresented == 8 &&
            Deck->GetHand()[0].CardId == CardId && !Deck->CanMergeHandCards(0, 1);
        Checks.Expect(bMaxLevel, TEXT("fusion 1/2/4/8 preserves identity and stops at NV4"));

        Checks.Expect(Definition &&
            NSCardDeploymentValue::Required(Definition->GoldCost, 1) == Definition->GoldCost &&
            NSCardDeploymentValue::Required(Definition->GoldCost, 2) == Definition->GoldCost * 2 &&
            NSCardDeploymentValue::Required(Definition->GoldCost, 4) == Definition->GoldCost * 4 &&
            NSCardDeploymentValue::Required(Definition->GoldCost, 8) == Definition->GoldCost * 8,
            TEXT("deployment value follows equivalent copies"));

        Deck->InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
        Deck->ClearHandForTest();
        bool bMixedLedger = Definition && Deck->AddCardToHandForTest(CardId) &&
            Deck->AddCardToHandForTest(CardId);
        FNSCardInstance Deployed;
        bMixedLedger &= Deck->MoveWarriorFromHandToBoard(0, Definition
            ? Definition->GoldCost : 0, Deployed);
        const FNSCardInstance Source = Deck->GetHand().IsValidIndex(0)
            ? Deck->GetHand()[0] : FNSCardInstance();
        FNSCardInstance Combined = Deployed;
        Combined.CopiesRepresented += Source.CopiesRepresented;
        Combined.PaidDeploymentValue += Source.PaidDeploymentValue;
        const int32 MixedOutstanding = Definition
            ? NSCardDeploymentValue::Outstanding(Definition->GoldCost, Combined) : INDEX_NONE;
        FNSCardInstance MixedResult;
        bMixedLedger &= Definition && MixedOutstanding == Definition->GoldCost &&
            Deck->MergeHandCardIntoDeployed(0, Deployed.InstanceId,
                Definition->GoldCost * 2, MixedResult) &&
            MixedResult.Level == 2 && MixedResult.CopiesRepresented == 2 &&
            MixedResult.PaidDeploymentValue == Definition->GoldCost * 2;
        Checks.Expect(bMixedLedger,
            TEXT("hand-field merge charges only outstanding deployment value"));

        bool bFieldLedger = Definition && Deck->AddCardToHandForTest(CardId) &&
            Deck->AddCardToHandForTest(CardId);
        FNSCardInstance HandNV2;
        bFieldLedger &= Deck->MergeHandCards(0, 1, HandNV2);
        FNSCardInstance FieldNV2;
        bFieldLedger &= Deck->MoveWarriorFromHandToBoard(0,
            Definition ? Definition->GoldCost * 2 : 0, FieldNV2);
        FNSCardInstance FieldCombined = MixedResult;
        FieldCombined.CopiesRepresented += FieldNV2.CopiesRepresented;
        FieldCombined.PaidDeploymentValue += FieldNV2.PaidDeploymentValue;
        const int32 FieldOutstanding = Definition
            ? NSCardDeploymentValue::Outstanding(Definition->GoldCost, FieldCombined) : INDEX_NONE;
        FNSCardInstance FieldResult;
        bFieldLedger &= FieldOutstanding == 0 && Deck->MergeDeployedCards(
            FieldNV2.InstanceId, MixedResult.InstanceId,
            Definition ? Definition->GoldCost * 4 : 0, FieldResult) &&
            FieldResult.Level == 3 && FieldResult.CopiesRepresented == 4 &&
            FieldResult.PaidDeploymentValue == (Definition ? Definition->GoldCost * 4 : 0);
        Checks.Expect(bFieldLedger,
            TEXT("field-field merge neither double-charges nor creates discount"));

        FNSCardInstance Overpaid = FieldResult;
        Overpaid.PaidDeploymentValue = MAX_int32;
        Checks.Expect(Definition && NSCardDeploymentValue::Outstanding(
            Definition->GoldCost, Overpaid) == 0,
            TEXT("deployment outstanding never becomes negative"));
        return true;
    }

    bool RunBaseRegression(FPhase7Fixture& Fixture, FPhase7Checks& Checks)
    {
        const FNSGameplayBalance& Balance = Fixture.Catalog->GetBalance();
        const int32 Costs[] = {0, 6, 10, 16, 24};
        const int32 Soldiers[] = {5, 6, 7, 8, 9};
        const float Multipliers[] = {1.0f, 1.12f, 1.25f, 1.40f, 1.55f};
        const float Common[] = {55.0f, 50.0f, 44.0f, 37.0f, 30.0f};
        const float Uncommon[] = {28.0f, 28.0f, 29.0f, 30.0f, 30.0f};
        const float Rare[] = {17.0f, 22.0f, 27.0f, 33.0f, 40.0f};
        Checks.Expect(Balance.BaseLevels.Num() == 5, TEXT("five base levels preserved"));
        for (int32 Index = 0; Index < Balance.BaseLevels.Num() && Index < 5; ++Index)
        {
            const FNSBaseLevelDefinition& Base = Balance.BaseLevels[Index];
            Checks.Expect(Base.Level == Index + 1 && Base.UpgradeCost == Costs[Index] &&
                Base.SoldierCount == Soldiers[Index], TEXT("base costs and soldiers unchanged"));
            Checks.Near(Base.SoldierStatMultiplier, Multipliers[Index],
                TEXT("base multiplier unchanged"));
            Checks.Expect(FMath::IsNearlyEqual(Base.CommonRarityWeight, Common[Index]) &&
                FMath::IsNearlyEqual(Base.UncommonRarityWeight, Uncommon[Index]) &&
                FMath::IsNearlyEqual(Base.RareRarityWeight, Rare[Index]) &&
                FMath::IsNearlyZero(Base.EpicRarityWeight),
                TEXT("base three-rarity distribution preserved"));
        }
        Checks.Expect(Balance.CardLevelMultipliers.Num() == 4,
            TEXT("four warrior level multipliers"));
        if (Balance.CardLevelMultipliers.Num() == 4)
        {
            Checks.Near(Balance.CardLevelMultipliers[0], 1.0f, TEXT("NV1 multiplier"));
            Checks.Near(Balance.CardLevelMultipliers[1], 1.7f, TEXT("NV2 multiplier"));
            Checks.Near(Balance.CardLevelMultipliers[2], 2.8f, TEXT("NV3 multiplier"));
            Checks.Near(Balance.CardLevelMultipliers[3], 4.6f, TEXT("NV4 multiplier"));
        }
        Checks.Expect(Balance.MaxActiveWarriors == 4,
            TEXT("active warrior board limit preserved"));
        return true;
    }
}

bool FNSPhase7ABTestSuite::IsSupported(const FString& TestName)
{
    for (const TCHAR* Name : Phase7ABTestNames)
        if (TestName == Name) return true;
    return false;
}

FString FNSPhase7ABTestSuite::GetMarker(const FString& TestName)
{
    if (TestName == TEXT("Phase7ABTest")) return TEXT("PHASE7_AB_TEST");
    if (TestName == TEXT("Phase7MatchFlowTest")) return TEXT("PHASE7_MATCH_FLOW_TEST");
    if (TestName == TEXT("Phase7MilestoneTest")) return TEXT("PHASE7_MILESTONE_TEST");
    if (TestName == TEXT("Phase7EconomyTest")) return TEXT("PHASE7_ECONOMY_TEST");
    if (TestName == TEXT("Phase7CardMergeTest")) return TEXT("PHASE7_CARD_MERGE_TEST");
    if (TestName == TEXT("Phase7BaseRegressionTest"))
        return TEXT("PHASE7_BASE_REGRESSION_TEST");
    return TestName.ToUpper();
}

bool FNSPhase7ABTestSuite::Run(UWorld* World, const FString& TestName,
    FString& OutDetails)
{
    FPhase7Fixture Fixture(World);
    FString Failure;
    if (!Fixture.Initialize(Failure))
    {
        OutDetails = Failure;
        return false;
    }

    FPhase7Checks Checks;
    const bool bAggregate = TestName == TEXT("Phase7ABTest");
    bool bRan = false;
    if (bAggregate || TestName == TEXT("Phase7MatchFlowTest"))
    {
        bRan = true;
        RunMatchFlow(Fixture, Checks);
    }
    if (bAggregate || TestName == TEXT("Phase7MilestoneTest"))
    {
        bRan = true;
        RunMilestones(Fixture, Checks);
    }
    if (bAggregate || TestName == TEXT("Phase7EconomyTest"))
    {
        bRan = true;
        RunEconomy(Fixture, Checks);
    }
    if (bAggregate || TestName == TEXT("Phase7CardMergeTest"))
    {
        bRan = true;
        RunCardsAndMerge(Fixture, Checks);
    }
    if (bAggregate || TestName == TEXT("Phase7BaseRegressionTest"))
    {
        bRan = true;
        RunBaseRegression(Fixture, Checks);
    }
    Checks.Expect(bRan, TEXT("supported Phase 7A/7B test selected"));
    return Checks.Finish(
        TEXT("Flow=canonical8 DoctrineBeforePrep=true RoundIncrementOnce=true "
            "Milestones=4/10/11/20 Economy=3/2/3 FortuneSynced=true "
            "Rarities=Common/Uncommon/Rare Costs=3/5/7 Pool=Infinite "
            "Fusion=NV1-NV4 Copies=1/2/4/8 DeploymentLedger=true Base=NV1-NV5"),
        OutDetails);
}
