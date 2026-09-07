#include "Tests/NSPhase7CDTestSuite.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Core/NSMatchGameState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"
#include "GameplayV2/NSManaComponent.h"
#include "Match/NSMatchFlowComponent.h"
#include "Match/NSMatchPairingComponent.h"
#include "Match/NSMatchResolutionComponent.h"
#include "Units/NSBoardUnit.h"

namespace
{
    FString PairingKey(const FNSMatchPairingRound& Round)
    {
        FString Key;
        for (const FNSAuthoritativeMatchPairing& Pair : Round.Pairings)
            Key += FString::Printf(TEXT("%d/%d/%d/%d;"), Pair.PlayerA, Pair.PlayerB,
                Pair.bUsesGhost, Pair.GhostSourcePlayerIndex);
        return Key;
    }
}

bool FNSPhase7CDTestSuite::Run(UWorld* World, FString& OutDetails)
{
    if (!World) { OutDetails = TEXT("World unavailable"); return false; }
    ANSMatchGameState* State = World->SpawnActor<ANSMatchGameState>();
    if (!State) { OutDetails = TEXT("Isolated GameState unavailable"); return false; }
    UNSMatchPairingComponent* Pairing = NewObject<UNSMatchPairingComponent>(State);
    UNSMatchResolutionComponent* Resolution = NewObject<UNSMatchResolutionComponent>(State);
    UNSMatchFlowComponent* Flow = NewObject<UNSMatchFlowComponent>(State);
    UNSGameplayV2CoordinatorComponent* Powers = NewObject<UNSGameplayV2CoordinatorComponent>(State);
    State->AddInstanceComponent(Pairing); Pairing->RegisterComponent();
    State->AddInstanceComponent(Resolution); Resolution->RegisterComponent();
    State->AddInstanceComponent(Flow); Flow->RegisterComponent();
    State->AddInstanceComponent(Powers); Powers->RegisterComponent();
    TArray<FString> Failures;
    int32 Checks = 0;
    const auto Check = [&](const bool Passed, const FString& Label)
    { ++Checks; if (!Passed) Failures.Add(Label); };

    for (int32 Count = 2; Count <= 8; ++Count)
    {
        TArray<int32> Alive;
        for (int32 Index = 0; Index < Count; ++Index) Alive.Add(Index);
        for (int32 Seed = 1; Seed <= 20; ++Seed)
        {
            Pairing->ResetMatch();
            FNSMatchPairingRound First, Same, Second;
            const FString Label = FString::Printf(TEXT("count=%d seed=%d"), Count, Seed);
            Check(Pairing->PreviewRound(Alive, Seed, 1, FNSMatchPairingHistory(), First), Label + TEXT(" preview"));
            Check(Pairing->PreviewRound(Alive, Seed, 1, FNSMatchPairingHistory(), Same) &&
                PairingKey(First) == PairingKey(Same), Label + TEXT(" deterministic"));
            int32 Ghosts = 0;
            TSet<int32> Seen;
            bool Unique = true;
            for (const FNSAuthoritativeMatchPairing& Pair : First.Pairings)
            {
                Unique &= !Seen.Contains(Pair.PlayerA) && Alive.Contains(Pair.PlayerA);
                Seen.Add(Pair.PlayerA);
                if (Pair.bUsesGhost)
                {
                    ++Ghosts;
                    Unique &= Pair.PlayerB == INDEX_NONE && Pair.GhostSourcePlayerIndex != Pair.PlayerA &&
                        Alive.Contains(Pair.GhostSourcePlayerIndex);
                }
                else
                {
                    Unique &= !Seen.Contains(Pair.PlayerB) && Alive.Contains(Pair.PlayerB);
                    Seen.Add(Pair.PlayerB);
                }
            }
            Check(Unique && Seen.Num() == Count && Ghosts == Count % 2 &&
                First.Pairings.Num() == (Count + 1) / 2, Label + TEXT(" exact coverage"));
            FString Error;
            Check(Pairing->CommitRound(First, Error), Label + TEXT(" commit empty history"));
            Check(!Pairing->CommitRound(First, Error), Label + TEXT(" reject duplicate commit"));
            Check(Pairing->BuildAndCommitRound(Alive, Seed, 2, Second), Label + TEXT(" second round"));
            Check(Count == 2 ? Second.ImmediateRematchCount == 1 && Second.bImmediateRematchProtectionRelaxed
                : Second.ImmediateRematchCount == 0, Label + TEXT(" anti rematch"));
            if (Count % 2)
            {
                const auto* Ghost = First.Pairings.FindByPredicate([](const auto& P) { return P.bUsesGhost; });
                const auto* Next = Second.Pairings.FindByPredicate([](const auto& P) { return P.bUsesGhost; });
                Check(Ghost && Next && Ghost->PlayerA != Next->PlayerA, Label + TEXT(" ghost recipient rotation"));
            }
        }
    }
    FNSMatchPairingRound Invalid;
    Check(!Pairing->PreviewRound({0, 0}, 1, 1, {}, Invalid), TEXT("duplicate participants rejected"));
    Check(!Pairing->PreviewRound({0}, 1, 1, {}, Invalid), TEXT("one survivor no combat"));
    Check(!Pairing->PreviewRound({0, 1}, 1, 0, {}, Invalid), TEXT("invalid round rejected"));

    for (int32 Difference = 1; Difference <= 16; ++Difference)
    {
        FNSMatchResolutionInput Input;
        Input.PlayerA = 0; Input.PlayerB = 1;
        Input.SurvivorsA = Difference; Input.SurvivorsB = 0;
        Input.RemainingTotalHealthA = 100.0f;
        const FNSMatchResolutionResult Result = Resolution->Resolve(Input);
        Check(Result.WinnerIndex == 0 && Result.LoserIndex == 1 &&
            Result.BaseDamage == 4 + Difference * 3 && !Result.bDraw,
            FString::Printf(TEXT("survivor damage difference %d"), Difference));
        Swap(Input.PlayerA, Input.PlayerB);
        Check(Resolution->Resolve(Input).BaseDamage == Result.BaseDamage,
            TEXT("no attacker defender multiplier"));
    }
    FNSMatchResolutionInput Tie;
    Tie.PlayerA = 0; Tie.PlayerB = 1; Tie.SurvivorsA = 1; Tie.SurvivorsB = 1;
    Tie.RemainingTotalHealthA = 80; Tie.RemainingTotalHealthB = 70;
    const FNSMatchResolutionResult HPWin = Resolution->Resolve(Tie);
    Check(HPWin.WinnerIndex == 0 && HPWin.SurvivingUnitDifference == 0 && HPWin.BaseDamage == 4,
        TEXT("HP tie break never fabricates a survivor"));
    Tie.RemainingTotalHealthB = 80;
    Check(Resolution->Resolve(Tie).bDraw && Resolution->Resolve(Tie).BaseDamage == 0,
        TEXT("full tie zero damage"));

    State->ResetMatchRoster();
    Check(State->CountAlivePlayers() == 8 && State->GetInitialBaseHealth() == 100,
        TEXT("initial base 100 roster 8"));
    for (const FNSMatchPlayerData& Player : State->GetMatchPlayers())
        Check(Player.Health == 100 && Player.RankingPosition == 1, TEXT("equal live ranks shared"));
    State->SetPhase(ENSMatchPhase::Preparation, 30);
    State->HideCurrentOpponent();
    Check(!State->IsCurrentOpponentRevealed() && State->GetCurrentOpponentIndex() == INDEX_NONE,
        TEXT("public opponent hidden"));
    Check(State->RevealCurrentOpponent(1, false) && !State->RevealCurrentOpponent(1, false),
        TEXT("single reveal event"));
    State->HideCurrentOpponent();
    Check(!State->RevealCurrentOpponent(0, true), TEXT("no self ghost reveal"));
    State->ApplyDamage(7, 100);
    FNSEliminationRecord FirstElimination;
    FirstElimination.VictimPlayerIndex = 7; FirstElimination.EliminatorPlayerIndex = 0;
    State->RegisterEliminationBatch({FirstElimination});
    Check(State->FindMatchPlayer(7)->Health == 0 && State->FindMatchPlayer(7)->RankingPosition == 8,
        TEXT("exact zero eliminated eighth"));
    State->ApplyDamage(6, MAX_int32);
    State->RefreshProvisionalRanking();
    Check(State->FindMatchPlayer(6)->Health == 0 && State->FindMatchPlayer(6)->RankingPosition == 7,
        TEXT("overkill clamped seventh"));
    Check(State->HealPlayer(6, 100) == 0 && !State->RevealCurrentOpponent(6, false),
        TEXT("eliminated cannot revive or reveal"));
    State->ApplyDamage(4, 100); State->ApplyDamage(5, 100);
    FNSEliminationRecord A, B; A.VictimPlayerIndex = 4; B.VictimPlayerIndex = 5;
    State->RegisterEliminationBatch({B, A});
    Check(State->FindMatchPlayer(4)->RankingPosition == 6 && State->FindMatchPlayer(5)->RankingPosition == 5 &&
        State->GetEliminationHistory()[2].bProvisionalSimultaneousOrder,
        TEXT("provisional deterministic simultaneous batch"));
    for (int32 Index = 1; Index <= 3; ++Index) State->ApplyDamage(Index, 100);
    State->RefreshProvisionalRanking();
    State->SetRoundNumber(4); State->SetPhase(ENSMatchPhase::PostRound, 0);
    Check(State->FinalizeChampion() && State->GetChampionPlayerIndex() == 0 &&
        Flow->TransitionTo(State, ENSMatchPhase::MatchEnded, 0, TEXT("isolated test")) &&
        !Flow->TryAdvanceToNextRound(State), TEXT("last alive champion no next round"));
    Check(State->GetEliminationHistory().Num() == 7, TEXT("preserved seven elimination records"));

    for (const ENSDeckTheme Theme : {ENSDeckTheme::PowerfulFamily, ENSDeckTheme::RoundTable,
        ENSDeckTheme::SteamAge, ENSDeckTheme::LandsOfPharaoh})
    {
        Powers->ResetMatch(); Powers->RegisterPlayer(2, Theme, 37); Powers->BeginPreparation(1);
        const FNSGameplayV2FactionDebugSnapshot Before = Powers->GetDebugSnapshot(2);
        Check(Powers->RegisterGhostPlayer(2, 1000, {}), TEXT("ghost state value copy"));
        Check(!Powers->RegisterGhostPlayer(2, 2, {}) && !Powers->RegisterGhostPlayer(2, 1000, {}),
            TEXT("ghost identity protected"));
        Powers->NotifyGoldChanged(1000, 3);
        Powers->ApplyTemporaryFortuneGoldBonus(1000, TEXT("clone_only"), 11, 5);
        const FNSGameplayV2FactionDebugSnapshot Clone = Powers->GetDebugSnapshot(1000);
        const FNSGameplayV2FactionDebugSnapshot After = Powers->GetDebugSnapshot(2);
        Check(Clone.bGhostCombat && !After.bGhostCombat && Before.RealGold == After.RealGold &&
            Before.Pressure == After.Pressure && Before.EternitySouls == After.EternitySouls &&
            Before.FortuneScalar == After.FortuneScalar && Before.Revision == After.Revision &&
            Before.SelectedEqualityReference == After.SelectedEqualityReference,
            TEXT("ghost wallet and powers do not mutate source"));
        Powers->BeginCombat(1);
        Powers->EndPlayerCombat(1000);
        Check(!Powers->GetDebugSnapshot(1000).bCombatActive && Powers->GetDebugSnapshot(2).bCombatActive,
            TEXT("clone completion does not stop source combat"));
        Check(Powers->UnregisterPlayer(1000) && !Powers->GetDebugSnapshot(1000).bRegistered &&
            Powers->GetDebugSnapshot(2).bRegistered, TEXT("clone cleanup preserves source"));
    }
    const UNSCardCatalogSubsystem* Catalog = World->GetGameInstance()
        ? World->GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    Check(Catalog != nullptr, TEXT("catalog for isolated actor tests"));
    if (Catalog)
    for (const ENSDeckTheme Theme : {ENSDeckTheme::PowerfulFamily, ENSDeckTheme::RoundTable,
        ENSDeckTheme::SteamAge, ENSDeckTheme::LandsOfPharaoh})
    {
        TArray<const FNSCardDefinition*> Cards;
        Catalog->GetCardsForDeck(Theme, Cards, true);
        const FNSCardDefinition* const* Entry = Cards.FindByPredicate([](const FNSCardDefinition* Card)
            { return Card && Card->Type == ENSCardType::Warrior; });
        Check(Entry != nullptr, TEXT("active faction warrior available"));
        if (!Entry) continue;
        const FNSCardDefinition& Card = **Entry;
        Powers->ResetMatch();
        UNSCombatCoordinatorComponent* CloneCombat = NewObject<UNSCombatCoordinatorComponent>(State);
        State->AddInstanceComponent(CloneCombat); CloneCombat->RegisterComponent();
        Powers->BindCombatCoordinator(CloneCombat);
        Powers->SetExternallyManagedCombatLifecycle(true);
        Powers->RegisterPlayer(2, Theme, 37);
        const FGuid OriginalId(0x7CD00001, 2, static_cast<int32>(Theme), 1);
        const FGuid CloneId(0x7CD00002, 1000, static_cast<int32>(Theme), 1);
        ANSBoardUnit* Original = World->SpawnActor<ANSBoardUnit>();
        ANSBoardUnit* Clone = World->SpawnActor<ANSBoardUnit>();
        Check(Original && Clone, TEXT("source and clone actors spawned"));
        if (!Original || !Clone) { if (Original) Original->Destroy(); if (Clone) Clone->Destroy(); continue; }
        Original->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player, 0, 0,
            Card.UnitVariant, 4, 1, Card.VisualId, Card.Ability, OriginalId, Card.CardId);
        Clone->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Enemy, 0, 7,
            Card.UnitVariant, 4, 1, Card.VisualId, Card.Ability, CloneId, Card.CardId);
        Check(Powers->RegisterUnit(Original, 2, Theme), TEXT("source actor registration"));
        Powers->BeginPreparation(1);
        FString SelectionMessage;
        if (Theme == ENSDeckTheme::SteamAge) Powers->TrySetPressureReceiver(2, OriginalId, SelectionMessage);
        if (Theme == ENSDeckTheme::RoundTable) Powers->TrySetEqualityReference(2, OriginalId, SelectionMessage);
        Check(Powers->RegisterGhostPlayer(2, 1000, {{OriginalId, CloneId}}), TEXT("copy selected identities"));
        CloneCombat->RegisterUnit(Clone);
        Check(Powers->RegisterUnit(Clone, 1000, Theme), TEXT("clone actor registration"));
        Powers->BeginCombat(1);
        const FNSGameplayV2FactionDebugSnapshot Before = Powers->GetDebugSnapshot(2);
        const float OriginalHealth = Original->GetHealth();
        const float OriginalMana = Original->GetManaComponent()->GetCurrentMana();
        Clone->GetManaComponent()->RestoreMana(10.0f, true);
        CloneCombat->NotifyDamage(nullptr, Clone, 100.0f);
        CloneCombat->NotifyUnitDied(Clone);
        Powers->NotifyGoldChanged(1000, 3);
        const FNSGameplayV2FactionDebugSnapshot After = Powers->GetDebugSnapshot(2);
        const FNSGameplayV2FactionDebugSnapshot ChangedClone = Powers->GetDebugSnapshot(1000);
        Check(Original->GetHealth() == OriginalHealth && Original->GetManaComponent()->GetCurrentMana() == OriginalMana &&
            Clone->GetManaComponent()->GetCurrentMana() == 10.0f, TEXT("clone Mana changes source untouched"));
        Check(After.Revision == Before.Revision && After.Pressure == Before.Pressure &&
            After.EternitySouls == Before.EternitySouls && After.RealGold == Before.RealGold &&
            After.FortuneScalar == Before.FortuneScalar &&
            After.ActiveEqualityReference == Before.ActiveEqualityReference,
            TEXT("damage death wallet and selected powers isolated by owner"));
        if (Theme == ENSDeckTheme::SteamAge)
            Check(ChangedClone.Pressure > Before.Pressure && ChangedClone.ActivePressureReceiver == CloneId,
                TEXT("ghost pressure mutates remapped receiver only"));
        if (Theme == ENSDeckTheme::LandsOfPharaoh)
            Check(ChangedClone.EternitySouls > Before.EternitySouls, TEXT("ghost death generates isolated eternity"));
        if (Theme == ENSDeckTheme::RoundTable)
            Check(ChangedClone.ActiveEqualityReference == CloneId, TEXT("equality identity remapped"));
        Check(Original->GetCombatUnitCount() == 1 && Clone->GetCombatUnitCount() == 1,
            TEXT("actual NV4 actors count one survivor regardless rarity"));
        Powers->ResetMatch(); Powers->BindCombatCoordinator(nullptr);
        CloneCombat->ResetUnits(); CloneCombat->DestroyComponent();
        Original->Destroy(); Clone->Destroy();
    }
    Powers->ResetMatch();
    State->Destroy();
    OutDetails = FString::Printf(TEXT("Checks=%d Failures=%d [%s] RuntimeScoutingAndFullFactionIsolationRequireSeparateEvidence=true"),
        Checks, Failures.Num(), *FString::Join(Failures, TEXT("; ")));
    return Failures.IsEmpty();
}
