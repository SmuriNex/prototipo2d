#include "Tests/NSPhase7EFTestSuite.h"

#include "Board/NSBoardGrid.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Cards/NSDeckComponent.h"
#include "Components/ActorComponent.h"
#include "Core/NSMatchTypes.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayV2/NSGameplayV2Types.h"
#include "Match/NSMatchRandomComponent.h"
#include "Strategy/NSCouncilCatalogSubsystem.h"
#include "Strategy/NSDoctrineCatalogSubsystem.h"
#include "Strategy/NSDoctrineComponent.h"
#include "Strategy/NSFractureCatalogSubsystem.h"
#include "Strategy/NSFractureComponent.h"
#include "Strategy/NSWarCouncilV2Component.h"
#include "Units/NSBoardUnit.h"

namespace
{
    struct FPhase7EFChecks
    {
        int32 Count = 0;
        TArray<FString> Failures;

        void Expect(const bool bCondition, const FString& Label)
        {
            ++Count;
            if (!bCondition) Failures.Add(Label);
        }

        void Near(const float Actual, const float Expected, const FString& Label,
            const float Tolerance = 0.001f)
        {
            ++Count;
            if (!FMath::IsNearlyEqual(Actual, Expected, Tolerance))
            {
                Failures.Add(FString::Printf(TEXT("%s(actual=%.4f expected=%.4f)"),
                    *Label, Actual, Expected));
            }
        }

        bool Finish(FString& OutDetails) const
        {
            const FString Coverage = TEXT(
                "Catalogos=14/7+20/5+8 Doutrina=determinismo/escolha/reset "
                "Conselho=pool/ordem/consumo/reset/20-efeitos/oferta/reserva "
                "Fratura=casas/isolamento/reset Modifiers=ordem/prefixo "
                "Raridade=permanente/proxima-oferta GUID=deterministico");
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

    template <typename TComponent>
    TComponent* CreateComponent(AActor* Owner, const FName Name)
    {
        TComponent* Component = Owner ? NewObject<TComponent>(Owner, Name) : nullptr;
        if (Component)
        {
            Owner->AddInstanceComponent(Component);
            Component->RegisterComponent();
        }
        return Component;
    }

    struct FPhase7EFFixture
    {
        UWorld* World = nullptr;
        TWeakObjectPtr<AActor> Owner;
        TArray<TWeakObjectPtr<ANSBoardUnit>> Units;
        UNSDoctrineComponent* Doctrine = nullptr;
        UNSDoctrineComponent* DoctrineRepeat = nullptr;
        UNSWarCouncilV2Component* Council = nullptr;
        UNSWarCouncilV2Component* CouncilRepeat = nullptr;
        UNSFractureComponent* Fracture = nullptr;
        UNSDeckComponent* Deck = nullptr;
        UNSDeckComponent* DeckRepeat = nullptr;
        const UNSCardCatalogSubsystem* CardCatalog = nullptr;
        const UNSDoctrineCatalogSubsystem* DoctrineCatalog = nullptr;
        const UNSCouncilCatalogSubsystem* CouncilCatalog = nullptr;
        const UNSFractureCatalogSubsystem* FractureCatalog = nullptr;

        explicit FPhase7EFFixture(UWorld* InWorld) : World(InWorld) {}
        ~FPhase7EFFixture() { Cleanup(); }

        bool Initialize(FString& OutFailure)
        {
            if (!World || World->GetNetMode() == NM_Client)
            {
                OutFailure = TEXT("authoritative World unavailable");
                return false;
            }
            UGameInstance* GameInstance = World->GetGameInstance();
            CardCatalog = GameInstance
                ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
            DoctrineCatalog = GameInstance
                ? GameInstance->GetSubsystem<UNSDoctrineCatalogSubsystem>() : nullptr;
            CouncilCatalog = GameInstance
                ? GameInstance->GetSubsystem<UNSCouncilCatalogSubsystem>() : nullptr;
            FractureCatalog = GameInstance
                ? GameInstance->GetSubsystem<UNSFractureCatalogSubsystem>() : nullptr;
            if (!CardCatalog || !DoctrineCatalog || !CouncilCatalog || !FractureCatalog)
            {
                OutFailure = TEXT("Phase 7E/7F catalog subsystem unavailable");
                return false;
            }

            AActor* Harness = World->SpawnActor<AActor>();
            if (!Harness)
            {
                OutFailure = TEXT("Phase 7E/7F isolated actor unavailable");
                return false;
            }
            Owner = Harness;
            Doctrine = CreateComponent<UNSDoctrineComponent>(Harness,
                TEXT("Phase7EFDoctrine"));
            DoctrineRepeat = CreateComponent<UNSDoctrineComponent>(Harness,
                TEXT("Phase7EFDoctrineRepeat"));
            Council = CreateComponent<UNSWarCouncilV2Component>(Harness,
                TEXT("Phase7EFCouncil"));
            CouncilRepeat = CreateComponent<UNSWarCouncilV2Component>(Harness,
                TEXT("Phase7EFCouncilRepeat"));
            Fracture = CreateComponent<UNSFractureComponent>(Harness,
                TEXT("Phase7EFFracture"));
            Deck = CreateComponent<UNSDeckComponent>(Harness, TEXT("Phase7EFDeck"));
            DeckRepeat = CreateComponent<UNSDeckComponent>(Harness,
                TEXT("Phase7EFDeckRepeat"));
            if (!Doctrine || !DoctrineRepeat || !Council || !CouncilRepeat ||
                !Fracture || !Deck || !DeckRepeat)
            {
                OutFailure = TEXT("Phase 7E/7F isolated component unavailable");
                return false;
            }
            return true;
        }

        ANSBoardUnit* SpawnWarrior(const FNSCardDefinition& Card, const int32 Column,
            const FGuid& InstanceId)
        {
            ANSBoardUnit* Unit = World ? World->SpawnActor<ANSBoardUnit>() : nullptr;
            if (!Unit) return nullptr;
            Unit->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
                0, Column, Card.UnitVariant, 1, 1, Card.VisualId, Card.Ability,
                InstanceId, Card.CardId);
            Units.Add(Unit);
            return Unit;
        }

        void Cleanup()
        {
            for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
                if (ANSBoardUnit* Unit = Entry.Get(); IsValid(Unit)) Unit->Destroy();
            Units.Reset();
            if (Doctrine) Doctrine->ResetMatch();
            if (DoctrineRepeat) DoctrineRepeat->ResetMatch();
            if (Council) Council->ResetCouncil();
            if (CouncilRepeat) CouncilRepeat->ResetCouncil();
            for (UActorComponent* Component : {static_cast<UActorComponent*>(DeckRepeat),
                static_cast<UActorComponent*>(Deck), static_cast<UActorComponent*>(Fracture),
                static_cast<UActorComponent*>(CouncilRepeat), static_cast<UActorComponent*>(Council),
                static_cast<UActorComponent*>(DoctrineRepeat), static_cast<UActorComponent*>(Doctrine)})
            {
                if (IsValid(Component)) Component->DestroyComponent();
            }
            DeckRepeat = nullptr;
            Deck = nullptr;
            Fracture = nullptr;
            CouncilRepeat = nullptr;
            Council = nullptr;
            DoctrineRepeat = nullptr;
            Doctrine = nullptr;
            if (AActor* Harness = Owner.Get(); IsValid(Harness)) Harness->Destroy();
            Owner.Reset();
        }
    };

    TSet<FName> NameSet(const TArray<FName>& Names)
    {
        TSet<FName> Result;
        for (const FName Name : Names) Result.Add(Name);
        return Result;
    }

    bool HasExactNames(const TSet<FName>& Loaded, const TArray<FName>& Expected)
    {
        if (Loaded.Num() != Expected.Num()) return false;
        for (const FName Name : Expected)
            if (!Loaded.Contains(Name)) return false;
        return true;
    }

    FString DoctrineSelectionKey(const UNSDoctrineComponent* Component,
        const TArray<int32>& Players)
    {
        FString Result;
        for (const int32 PlayerIndex : Players)
        {
            const FNSDoctrinePlayerState& State = Component->GetPlayerState(PlayerIndex);
            Result += FString::Printf(TEXT("%d:%s:"), PlayerIndex,
                *State.CategoryId.ToString());
            for (const FNSDoctrineDefinition& Option : Component->GetPendingOptions(PlayerIndex))
                Result += Option.DoctrineId.ToString() + TEXT(",");
            Result += TEXT(";");
        }
        return Result;
    }

    FString CouncilKey(const FNSCouncilPublicState& State)
    {
        FString Result = FString::JoinBy(State.PickOrder, TEXT(","),
            [](const int32 PlayerIndex) { return FString::FromInt(PlayerIndex); });
        Result += TEXT("|");
        for (const FNSCouncilRewardOption& Option : State.Options)
        {
            Result += FString::Printf(TEXT("%d:%s:%s;"), Option.OptionIndex,
                *Option.RewardId.ToString(), *Option.CategoryId.ToString());
        }
        return Result;
    }

    FString FractureKey(const FNSFracturePlayerState& State)
    {
        FString Result = FString::Printf(TEXT("%d/%d/%d/%d|"), State.bWarningSeen,
            State.bActive, State.WarningRound, State.ActivationRound);
        for (const FNSFractureCellState& Cell : State.Cells)
        {
            Result += FString::Printf(TEXT("%d,%d:%s;"), Cell.Row, Cell.Column,
                *Cell.BonusId.ToString());
        }
        return Result;
    }

    FString HandKey(const TArray<FNSCardInstance>& Hand)
    {
        FString Result;
        for (const FNSCardInstance& Card : Hand)
            Result += Card.CardId.ToString() + TEXT(":") + Card.InstanceId.ToString() + TEXT(";");
        return Result;
    }

    void RunCatalogContracts(FPhase7EFFixture& Fixture, FPhase7EFChecks& Checks)
    {
        Checks.Expect(Fixture.DoctrineCatalog->IsValid(), TEXT("catalogo de Doutrina valido"));
        Checks.Expect(Fixture.DoctrineCatalog->GetDoctrineCount() == 14,
            TEXT("contrato exato de 14 Doutrinas"));
        TArray<FName> DoctrineCategories;
        Fixture.DoctrineCatalog->GetCategories(DoctrineCategories);
        Checks.Expect(DoctrineCategories.Num() == 7,
            TEXT("contrato exato de sete categorias de Doutrina"));
        TSet<FName> LoadedDoctrineIds;
        for (const FName Category : DoctrineCategories)
        {
            TArray<FNSDoctrineDefinition> Variants;
            Fixture.DoctrineCatalog->GetVariants(Category, Variants);
            Checks.Expect(Variants.Num() == 2,
                FString::Printf(TEXT("duas variantes em %s"), *Category.ToString()));
            for (const FNSDoctrineDefinition& Doctrine : Variants)
            {
                LoadedDoctrineIds.Add(Doctrine.DoctrineId);
                Checks.Expect(!Doctrine.Effects.IsEmpty(),
                    FString::Printf(TEXT("efeito presente em %s"), *Doctrine.DoctrineId.ToString()));
            }
        }
        const TArray<FName> ExpectedDoctrineIds = {
            TEXT("doctrine.vanguard.human_shield"), TEXT("doctrine.vanguard.speedster"),
            TEXT("doctrine.rearguard.elite_shooter"), TEXT("doctrine.rearguard.concentration"),
            TEXT("doctrine.legion.united"), TEXT("doctrine.legion.in_line"),
            TEXT("doctrine.dispersion.divide_conquer"), TEXT("doctrine.dispersion.broken_lines"),
            TEXT("doctrine.elite.convocation"), TEXT("doctrine.elite.common_power"),
            TEXT("doctrine.economy.greedy"), TEXT("doctrine.economy.coupon"),
            TEXT("doctrine.base.more_soldiers"), TEXT("doctrine.base.more_power") };
        Checks.Expect(HasExactNames(LoadedDoctrineIds, ExpectedDoctrineIds),
            TEXT("identidades exatas das 14 Doutrinas"));

        const FNSDoctrineDefinition* Coupon = Fixture.DoctrineCatalog->FindDoctrine(
            TEXT("doctrine.economy.coupon"));
        const FNSDoctrineDefinition* Convocation = Fixture.DoctrineCatalog->FindDoctrine(
            TEXT("doctrine.elite.convocation"));
        const FNSDoctrineDefinition* HumanShield = Fixture.DoctrineCatalog->FindDoctrine(
            TEXT("doctrine.vanguard.human_shield"));
        const FNSDoctrineDefinition* EliteShooter = Fixture.DoctrineCatalog->FindDoctrine(
            TEXT("doctrine.rearguard.elite_shooter"));
        const FNSDoctrineDefinition* DivideConquer = Fixture.DoctrineCatalog->FindDoctrine(
            TEXT("doctrine.dispersion.divide_conquer"));
        const FNSDoctrineDefinition* BrokenLines = Fixture.DoctrineCatalog->FindDoctrine(
            TEXT("doctrine.dispersion.broken_lines"));
        Checks.Expect(Coupon && Coupon->Effects.Num() == 1 &&
            Coupon->Effects[0].EffectType == TEXT("card_cost_discount_rate") &&
            Coupon->Effects[0].Duration == ENSStrategicEffectDuration::PermanentMatch &&
            FMath::IsNearlyEqual(Coupon->Effects[0].Magnitude, 0.15f),
            TEXT("contrato do Cupom de Economia"));
        Checks.Expect(Convocation && Convocation->Effects.Num() == 1 &&
            Convocation->Effects[0].EffectType == TEXT("offer_rarity_bonus") &&
            Convocation->Effects[0].Duration == ENSStrategicEffectDuration::PermanentMatch &&
            FMath::IsNearlyEqual(Convocation->Effects[0].Magnitude, 0.12f),
            TEXT("contrato da Convocacao"));
        Checks.Expect(HumanShield && HumanShield->Effects.Num() == 1 &&
            HumanShield->Effects[0].EffectType == TEXT("combat_derived_shield") &&
            HumanShield->Effects[0].ConditionId == TEXT("single_frontline") &&
            HumanShield->Effects[0].Magnitude > 0.0f &&
            HumanShield->Effects[0].SecondaryMagnitude > 0.0f,
            TEXT("Escudo Humano deriva Shield de Vida e Defesa"));
        Checks.Expect(EliteShooter && EliteShooter->Effects.Num() == 1 &&
            EliteShooter->Effects[0].ConditionId == TEXT("ranged_backline"),
            TEXT("Atirador de Elite usa a linha traseira dedicada"));
        Checks.Expect(DivideConquer && DivideConquer->Effects.Num() == 1 &&
            DivideConquer->Effects[0].ConditionId == TEXT("separation_scaling") &&
            DivideConquer->Effects[0].Magnitude > 0.0f &&
            DivideConquer->Effects[0].SecondaryMagnitude >
                DivideConquer->Effects[0].Magnitude,
            TEXT("Dividir e Conquistar cresce por distancia com teto"));
        Checks.Expect(BrokenLines && BrokenLines->Effects.Num() == 1 &&
            BrokenLines->Effects[0].ConditionId == TEXT("army_no_alignment"),
            TEXT("Linhas Rompidas usa contrato global por dois eixos"));

        Checks.Expect(Fixture.CouncilCatalog->IsValid(), TEXT("catalogo do Conselho valido"));
        Checks.Expect(Fixture.CouncilCatalog->GetRewardCount() == 20,
            TEXT("contrato exato de 20 recompensas do Conselho"));
        TArray<FName> CouncilCategories;
        Fixture.CouncilCatalog->GetCategories(CouncilCategories);
        Checks.Expect(CouncilCategories.Num() == 5,
            TEXT("contrato exato de cinco familias do Conselho"));
        TSet<FName> LoadedRewardIds;
        for (const FName Category : CouncilCategories)
        {
            TArray<FNSCouncilRewardDefinition> Rewards;
            Fixture.CouncilCatalog->GetRewardsForCategory(Category, Rewards);
            Checks.Expect(Rewards.Num() == 4,
                FString::Printf(TEXT("quatro recompensas em %s"), *Category.ToString()));
            for (const FNSCouncilRewardDefinition& Reward : Rewards)
                LoadedRewardIds.Add(Reward.RewardId);
        }
        Checks.Expect(LoadedRewardIds.Num() == 20, TEXT("20 identidades unicas do Conselho"));
        const TMap<FName, FName> ExpectedRewardEffects = {
            {TEXT("council.economy.open_vaults"), TEXT("gold")},
            {TEXT("council.economy.advance_payment"), TEXT("gold")},
            {TEXT("council.economy.military_sale"), TEXT("next_card_discount_warrior")},
            {TEXT("council.economy.favorable_deal"), TEXT("next_card_discount")},
            {TEXT("council.army.war_fury"), TEXT("stat_attack")},
            {TEXT("council.army.steel_reinforcement"), TEXT("stat_defense")},
            {TEXT("council.army.ready_to_fight"), TEXT("initial_mana")},
            {TEXT("council.army.veterans"), TEXT("stat_max_health")},
            {TEXT("council.formation.fortified_line"), TEXT("combat_shield")},
            {TEXT("council.formation.rear_cover"), TEXT("stat_defense")},
            {TEXT("council.formation.coordinated_attack"), TEXT("stat_attack")},
            {TEXT("council.formation.prepared_positions"), TEXT("stat_defense")},
            {TEXT("council.recovery.emergency_repairs"), TEXT("heal_player")},
            {TEXT("council.recovery.reserve_barrier"), TEXT("next_defeat_reduction")},
            {TEXT("council.recovery.base_reinforcements"), TEXT("bonus_base_soldier")},
            {TEXT("council.recovery.last_resort"), TEXT("conditional_heal_player")},
            {TEXT("council.cards.military_requisition"), TEXT("grant_warrior_card")},
            {TEXT("council.cards.arsenal_choice"), TEXT("arsenal_choices")},
            {TEXT("council.cards.stock_refresh"), TEXT("free_offer_refresh")},
            {TEXT("council.cards.priority_order"), TEXT("next_offer_rarity_bonus")}
        };
        bool bAllRewardContractsMatch = ExpectedRewardEffects.Num() == 20;
        for (const TPair<FName, FName>& Expected : ExpectedRewardEffects)
        {
            const FNSCouncilRewardDefinition* Reward =
                Fixture.CouncilCatalog->FindReward(Expected.Key);
            bAllRewardContractsMatch &= Reward &&
                Reward->Effect.EffectType == Expected.Value;
        }
        Checks.Expect(bAllRewardContractsMatch,
            TEXT("20 recompensas ligadas aos tipos de efeito autoritativos"));
        const FNSCouncilRewardDefinition* MilitarySale = Fixture.CouncilCatalog->FindReward(
            TEXT("council.economy.military_sale"));
        const FNSCouncilRewardDefinition* PriorityOrder = Fixture.CouncilCatalog->FindReward(
            TEXT("council.cards.priority_order"));
        const FNSCouncilRewardDefinition* StockRefresh = Fixture.CouncilCatalog->FindReward(
            TEXT("council.cards.stock_refresh"));
        Checks.Expect(MilitarySale && MilitarySale->Effect.EffectType ==
            TEXT("next_card_discount_warrior") && MilitarySale->Effect.Uses == 1 &&
            FMath::IsNearlyEqual(MilitarySale->Effect.Magnitude, 2.0f),
            TEXT("contrato da Liquidacao Militar"));
        Checks.Expect(PriorityOrder && PriorityOrder->Effect.EffectType ==
            TEXT("next_offer_rarity_bonus") && PriorityOrder->Effect.Uses == 1 &&
            FMath::IsNearlyEqual(PriorityOrder->Effect.Magnitude, 0.30f),
            TEXT("contrato do Pedido Prioritario"));
        Checks.Expect(StockRefresh && StockRefresh->Effect.EffectType ==
            TEXT("free_offer_refresh") && FMath::IsNearlyEqual(
                StockRefresh->Effect.Magnitude, 1.0f),
            TEXT("contrato de Renovar Estoque"));

        Checks.Expect(Fixture.FractureCatalog->IsValid(), TEXT("catalogo da Fratura valido"));
        Checks.Expect(Fixture.FractureCatalog->GetBonusCount() == 8,
            TEXT("contrato exato de oito bonus da Fratura"));
        TArray<FNSFractureBonusDefinition> Bonuses;
        Fixture.FractureCatalog->GetAllBonuses(Bonuses);
        TArray<FName> LoadedBonusIds;
        for (const FNSFractureBonusDefinition& Bonus : Bonuses) LoadedBonusIds.Add(Bonus.BonusId);
        const TArray<FName> ExpectedBonusIds = {
            TEXT("fracture.attack"), TEXT("fracture.defense"), TEXT("fracture.max_health"),
            TEXT("fracture.attack_speed"), TEXT("fracture.critical_chance"),
            TEXT("fracture.life_steal"), TEXT("fracture.initial_mana"),
            TEXT("fracture.mana_generation") };
        Checks.Expect(HasExactNames(NameSet(LoadedBonusIds), ExpectedBonusIds),
            TEXT("identidades exatas dos oito bonus da Fratura"));
    }

    void RunDoctrineContract(FPhase7EFFixture& Fixture, FPhase7EFChecks& Checks)
    {
        const TArray<int32> Players = {0, 1, 2, 3, 4, 5, 6, 7};
        constexpr int32 MatchSeed = 71137;
        Checks.Expect(Fixture.Doctrine->BeginSelection(Players, MatchSeed),
            TEXT("inicio da escolha de Doutrina"));
        Checks.Expect(Fixture.DoctrineRepeat->BeginSelection(Players, MatchSeed),
            TEXT("repeticao da escolha de Doutrina"));
        Checks.Expect(DoctrineSelectionKey(Fixture.Doctrine, Players) ==
            DoctrineSelectionKey(Fixture.DoctrineRepeat, Players),
            TEXT("Doutrina deterministica por participante"));
        for (const int32 PlayerIndex : Players)
        {
            const TArray<FNSDoctrineDefinition>& Options =
                Fixture.Doctrine->GetPendingOptions(PlayerIndex);
            Checks.Expect(Options.Num() == 2 && Options[0].CategoryId == Options[1].CategoryId &&
                Options[0].DoctrineId != Options[1].DoctrineId,
                FString::Printf(TEXT("duas opcoes da mesma categoria para jogador %d"), PlayerIndex));
        }

        const TArray<FNSDoctrineDefinition> InitialOptions =
            Fixture.Doctrine->GetPendingOptions(0);
        FString Message;
        Checks.Expect(InitialOptions.Num() == 2 && Fixture.Doctrine->ChooseDoctrine(
            0, InitialOptions[0].DoctrineId, false, Message),
            TEXT("primeira escolha de Doutrina aceita"));
        Checks.Expect(Fixture.Doctrine->GetPlayerState(0).bSelected &&
            Fixture.Doctrine->GetSelectedDoctrineId(0) == InitialOptions[0].DoctrineId &&
            !Fixture.Doctrine->HasPendingChoice(0),
            TEXT("escolha de Doutrina persistida uma vez"));
        Checks.Expect(!Fixture.Doctrine->ChooseDoctrine(0, InitialOptions[1].DoctrineId,
            false, Message) && Fixture.Doctrine->GetSelectedDoctrineId(0) ==
            InitialOptions[0].DoctrineId, TEXT("segunda escolha de Doutrina rejeitada"));

        Fixture.Doctrine->ResetMatch();
        Checks.Expect(!Fixture.Doctrine->HasAnyPendingChoice() &&
            !Fixture.Doctrine->GetPlayerState(0).bSelected &&
            Fixture.Doctrine->GetSelectedDoctrineId(0).IsNone(),
            TEXT("reset completo de Doutrina"));
    }

    int32 CouncilTieSeed(const int32 MatchSeed, const int32 CouncilIndex,
        const int32 Round, const int32 PlayerIndex)
    {
        const int32 CouncilSeed = UNSMatchRandomComponent::DeriveSeed(MatchSeed,
            TEXT("council_pick_order"), CouncilIndex, Round);
        return UNSMatchRandomComponent::DeriveSeed(CouncilSeed,
            TEXT("health_tie"), PlayerIndex);
    }

    TArray<int32> ExpectedCouncilOrder(TArray<FNSMatchPlayerData> Players,
        const int32 CouncilIndex, const int32 Round, const int32 MatchSeed)
    {
        Players.RemoveAll([](const FNSMatchPlayerData& Player)
        {
            return Player.PlayerIndex < 0 || Player.bEliminated;
        });
        Players.Sort([=](const FNSMatchPlayerData& A, const FNSMatchPlayerData& B)
        {
            if (A.Health != B.Health) return A.Health < B.Health;
            if (A.RankingPosition != B.RankingPosition)
                return A.RankingPosition < B.RankingPosition;
            const int32 TieA = CouncilTieSeed(MatchSeed, CouncilIndex, Round,
                A.PlayerIndex);
            const int32 TieB = CouncilTieSeed(MatchSeed, CouncilIndex, Round,
                B.PlayerIndex);
            return TieA != TieB ? TieA < TieB : A.PlayerIndex < B.PlayerIndex;
        });
        TArray<int32> Result;
        for (const FNSMatchPlayerData& Player : Players) Result.Add(Player.PlayerIndex);
        return Result;
    }

    void RunCouncilContract(FPhase7EFFixture& Fixture, FPhase7EFChecks& Checks)
    {
        const auto MakePlayer = [](const int32 Index, const int32 Health,
            const int32 Ranking, const bool bEliminated = false)
        {
            FNSMatchPlayerData Player;
            Player.PlayerIndex = Index;
            Player.Health = Health;
            Player.RankingPosition = Ranking;
            Player.bEliminated = bEliminated;
            return Player;
        };
        const TArray<FNSMatchPlayerData> Players = {
            MakePlayer(3, 20, 2), MakePlayer(0, 90, 1), MakePlayer(5, 1, 1, true),
            MakePlayer(7, 45, 5), MakePlayer(2, 20, 2), MakePlayer(4, 5, 6),
            MakePlayer(1, 20, 4), MakePlayer(6, 70, 3) };
        constexpr int32 CouncilIndex = 1;
        constexpr int32 Round = 4;
        constexpr int32 MatchSeed = 72591;
        FString Message;
        Checks.Expect(Fixture.Council->BeginCouncil(Players, CouncilIndex, Round,
            MatchSeed, Message), TEXT("inicio do Conselho"));
        Checks.Expect(Fixture.CouncilRepeat->BeginCouncil(Players, CouncilIndex, Round,
            MatchSeed, Message), TEXT("repeticao do Conselho"));
        const FNSCouncilPublicState& Initial = Fixture.Council->GetPublicState();
        Checks.Expect(Initial.Options.Num() == 10 && Initial.PickOrder.Num() == 7,
            TEXT("pool de dez e somente sete participantes vivos"));
        TSet<FName> UniqueRewards;
        TMap<FName, int32> PoolPerCategory;
        for (const FNSCouncilRewardOption& Option : Initial.Options)
        {
            UniqueRewards.Add(Option.RewardId);
            ++PoolPerCategory.FindOrAdd(Option.CategoryId);
        }
        bool bTwoPerFamily = PoolPerCategory.Num() == 5;
        for (const TPair<FName, int32>& Pair : PoolPerCategory)
            bTwoPerFamily &= Pair.Value == 2;
        Checks.Expect(UniqueRewards.Num() == 10 && bTwoPerFamily,
            TEXT("dez recompensas unicas e duas por familia"));
        Checks.Expect(!Initial.PickOrder.Contains(5),
            TEXT("participante eliminado excluido do Conselho"));
        Checks.Expect(Initial.PickOrder == ExpectedCouncilOrder(Players, CouncilIndex,
            Round, MatchSeed), TEXT("ordem Vida depois ranking depois Seed"));
        Checks.Expect(CouncilKey(Initial) == CouncilKey(
            Fixture.CouncilRepeat->GetPublicState()),
            TEXT("pool e ordem deterministas"));

        Checks.Expect(Fixture.Council->BeginPicking(Message),
            TEXT("fim da analise e inicio das escolhas"));
        const int32 FirstPlayer = Fixture.Council->GetCurrentPlayerIndex();
        const int32 FirstOption = Initial.Options[0].OptionIndex;
        FNSCouncilRewardDefinition Picked;
        Checks.Expect(Fixture.Council->TryChooseReward(FirstPlayer, FirstOption,
            Picked, Message), TEXT("primeira recompensa consumida"));
        const int32 SecondPlayer = Fixture.Council->GetCurrentPlayerIndex();
        Checks.Expect(!Fixture.Council->TryChooseReward(SecondPlayer, FirstOption,
            Picked, Message), TEXT("recompensa consumida nao pode repetir"));

        for (int32 Guard = 0; Fixture.Council->IsPicking() && Guard < 8; ++Guard)
        {
            TArray<FNSCouncilRewardOption> Available;
            Fixture.Council->GetAvailableOptions(Available);
            Checks.Expect(!Available.IsEmpty(), TEXT("recompensa disponivel para cada vivo"));
            if (Available.IsEmpty()) break;
            const int32 CurrentPlayer = Fixture.Council->GetCurrentPlayerIndex();
            const bool bChosen = Fixture.Council->TryChooseReward(CurrentPlayer,
                Available[0].OptionIndex, Picked, Message);
            Checks.Expect(bChosen, TEXT("consumo sequencial do Conselho"));
            if (!bChosen) break;
        }
        const FNSCouncilPublicState& Complete = Fixture.Council->GetPublicState();
        int32 Consumed = 0;
        TSet<FName> PickedIds;
        bool bOwnersFollowOrder = true;
        for (const FNSCouncilRewardOption& Option : Complete.Options)
        {
            if (!Option.bConsumed) continue;
            ++Consumed;
            PickedIds.Add(Option.RewardId);
            const FNSCouncilPickRecord* Record = Complete.Picks.FindByPredicate(
                [&Option](const FNSCouncilPickRecord& Entry)
                { return Entry.RewardId == Option.RewardId; });
            bOwnersFollowOrder &= Record && Complete.PickOrder.IsValidIndex(Record->PickOrder) &&
                Option.ChosenByPlayerIndex == Complete.PickOrder[Record->PickOrder];
        }
        Checks.Expect(Fixture.Council->IsComplete() && Complete.Picks.Num() == 7 &&
            Consumed == 7 && PickedIds.Num() == 7 && bOwnersFollowOrder,
            TEXT("uma recompensa unica consumida por participante vivo"));
        TArray<FNSCouncilRewardOption> Remaining;
        Fixture.Council->GetAvailableOptions(Remaining);
        Checks.Expect(Remaining.Num() == 3, TEXT("tres recompensas restam apos sete escolhas"));

        Fixture.Council->ResetCouncil();
        const FNSCouncilPublicState& Reset = Fixture.Council->GetPublicState();
        Checks.Expect(Reset.PickPhase == ENSCouncilPickPhase::None &&
            Reset.Options.IsEmpty() && Reset.PickOrder.IsEmpty() && Reset.Picks.IsEmpty() &&
            Fixture.Council->GetCurrentPlayerIndex() == INDEX_NONE,
            TEXT("reset completo do Conselho"));
    }

    void RunFractureContract(FPhase7EFFixture& Fixture, FPhase7EFChecks& Checks)
    {
        constexpr int32 WarningRound = 8;
        constexpr int32 ActivationRound = 9;
        constexpr int32 MatchSeed = 73613;
        FNSFracturePlayerState First;
        FNSFracturePlayerState Same;
        FString Message;
        Checks.Expect(Fixture.Fracture->MarkWarning(First, WarningRound) &&
            First.bWarningSeen && !First.bActive && First.WarningRound == WarningRound,
            TEXT("aviso da Fratura antes da ativacao"));
        Checks.Expect(Fixture.Fracture->MarkWarning(Same, WarningRound),
            TEXT("aviso repetivel em snapshot equivalente"));
        Checks.Expect(Fixture.Fracture->ActivateForPlayer(0, MatchSeed,
            ActivationRound, First, Message), TEXT("ativacao da Fratura"));
        Checks.Expect(Fixture.Fracture->ActivateForPlayer(0, MatchSeed,
            ActivationRound, Same, Message), TEXT("ativacao repetida para determinismo"));
        Checks.Expect(FractureKey(First) == FractureKey(Same),
            TEXT("Fratura deterministica por participante"));
        Checks.Expect(First.bWarningSeen && First.bActive &&
            First.WarningRound == WarningRound && First.ActivationRound == ActivationRound,
            TEXT("marcos de aviso e ativacao preservados"));

        TSet<FIntPoint> UniqueCells;
        bool bAllEligible = First.Cells.Num() == 3;
        bool bAllBonusesKnown = true;
        for (const FNSFractureCellState& Cell : First.Cells)
        {
            bAllEligible &= UNSFractureComponent::IsEligibleWarriorCell(Cell.Row, Cell.Column);
            bAllEligible &= !(Cell.Row == NSBoardGrid::CenterRow &&
                Cell.Column == NSBoardGrid::PlayerFrontColumn);
            UniqueCells.Add(Cell.ToCell());
            bAllBonusesKnown &= Fixture.FractureCatalog->FindBonus(Cell.BonusId) != nullptr;
            Checks.Expect(UNSFractureComponent::FindCell(First, Cell.Row, Cell.Column) != nullptr,
                TEXT("consulta de casa ativa da Fratura"));
        }
        Checks.Expect(bAllEligible && bAllBonusesKnown && UniqueCells.Num() == 3 &&
            Fixture.Fracture->ValidateState(First),
            TEXT("tres casas validas distintas com bonus conhecidos"));
        Checks.Expect(!UNSFractureComponent::IsEligibleWarriorCell(
            NSBoardGrid::CenterRow, NSBoardGrid::PlayerFrontColumn),
            TEXT("casa dos Soldados normais excluida"));

        const FString BeforeReroll = FractureKey(First);
        Checks.Expect(Fixture.Fracture->ActivateForPlayer(0, MatchSeed + 1,
            ActivationRound + 1, First, Message) && FractureKey(First) == BeforeReroll,
            TEXT("Fratura ativa nao realiza novo sorteio"));
        Checks.Expect(!Fixture.Fracture->MarkWarning(First, ActivationRound + 1),
            TEXT("Fratura ativa nao retorna ao aviso"));

        FNSFracturePlayerState OtherPlayer;
        Checks.Expect(Fixture.Fracture->MarkWarning(OtherPlayer, WarningRound) &&
            Fixture.Fracture->ActivateForPlayer(1, MatchSeed, ActivationRound,
                OtherPlayer, Message) && Fixture.Fracture->ValidateState(OtherPlayer),
            TEXT("snapshot independente de outro participante"));
        const FString FirstBeforeOtherReset = FractureKey(First);
        OtherPlayer.Reset();
        Checks.Expect(FractureKey(First) == FirstBeforeOtherReset &&
            !OtherPlayer.bWarningSeen && !OtherPlayer.bActive && OtherPlayer.Cells.IsEmpty(),
            TEXT("reset de um participante nao altera outro"));

        First.Reset();
        Checks.Expect(!First.bWarningSeen && !First.bActive &&
            First.WarningRound == INDEX_NONE && First.ActivationRound == INDEX_NONE &&
            First.Cells.IsEmpty(), TEXT("reset completo da Fratura"));
    }

    void RunModifierComposition(FPhase7EFFixture& Fixture, FPhase7EFChecks& Checks)
    {
        TArray<const FNSCardDefinition*> Cards;
        Fixture.CardCatalog->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh, Cards, true);
        const FNSCardDefinition* const* Found = Cards.FindByPredicate(
            [](const FNSCardDefinition* Card)
            { return Card && Card->Type == ENSCardType::Warrior; });
        Checks.Expect(Found != nullptr, TEXT("Guerreiro ativo para composicao de fontes"));
        if (!Found) return;

        ANSBoardUnit* First = Fixture.SpawnWarrior(**Found, 0,
            FGuid(0x7EF00001, 1, 1, 1));
        ANSBoardUnit* Reverse = Fixture.SpawnWarrior(**Found, 1,
            FGuid(0x7EF00002, 1, 1, 2));
        Checks.Expect(First && Reverse, TEXT("unidades isoladas para composicao"));
        if (!First || !Reverse) return;
        const float BaseAttack = First->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack);

        FNSGameplayV2StatModifier Doctrine;
        Doctrine.AttackMultiplier = 1.20f;
        FNSGameplayV2StatModifier Council;
        Council.AttackMultiplier = 1.10f;
        FNSGameplayV2StatModifier NearPrefix;
        NearPrefix.AttackMultiplier = 1.05f;
        FNSGameplayV2StatModifier Fracture;
        Fracture.AttackMultiplier = 1.30f;

        bool bApplied = First->SetGameplayV2StatModifier(TEXT("Strategic.Doctrine.Test"), Doctrine);
        bApplied &= First->SetGameplayV2StatModifier(TEXT("Strategic.Council.Test"), Council);
        bApplied &= First->SetGameplayV2StatModifier(TEXT("Strategic.Fractures.NotExact"), NearPrefix);
        bApplied &= First->SetGameplayV2StatModifier(TEXT("Strategic.Fracture.Test"), Fracture);
        bApplied &= Reverse->SetGameplayV2StatModifier(TEXT("Strategic.Fracture.Test"), Fracture);
        bApplied &= Reverse->SetGameplayV2StatModifier(TEXT("Strategic.Fractures.NotExact"), NearPrefix);
        bApplied &= Reverse->SetGameplayV2StatModifier(TEXT("Strategic.Council.Test"), Council);
        bApplied &= Reverse->SetGameplayV2StatModifier(TEXT("Strategic.Doctrine.Test"), Doctrine);
        Checks.Expect(bApplied, TEXT("fontes estrategicas aceitas"));
        Checks.Expect(First->GetGameplayV2StatModifierSources().Num() == 4 &&
            Reverse->GetGameplayV2StatModifierSources().Num() == 4,
            TEXT("quatro fontes nomeadas independentes"));

        const float ExpectedFull = BaseAttack * 1.20f * 1.10f * 1.05f * 1.30f;
        const float ExpectedWithoutFracture = BaseAttack * 1.20f * 1.10f * 1.05f;
        Checks.Near(First->GetResolvedGameplayV2Attribute(ENSGameplayV2Attribute::Attack),
            ExpectedFull, TEXT("composicao multiplicativa por fontes"));
        Checks.Near(Reverse->GetResolvedGameplayV2Attribute(ENSGameplayV2Attribute::Attack),
            ExpectedFull, TEXT("composicao independente da ordem de insercao"));
        Checks.Near(First->GetResolvedGameplayV2AttributeExcludingSourcePrefix(
            ENSGameplayV2Attribute::Attack, TEXT("Strategic.Fracture.")),
            ExpectedWithoutFracture, TEXT("exclusao exata do prefixo da Fratura"));
        Checks.Expect(First->ClearGameplayV2StatModifiersBySourcePrefix(
            TEXT("Strategic.Fracture.")) == 1,
            TEXT("somente a fonte da Fratura removida pelo prefixo"));
        Checks.Near(First->GetResolvedGameplayV2Attribute(ENSGameplayV2Attribute::Attack),
            ExpectedWithoutFracture, TEXT("resultado apos remover a Fratura"));
        Checks.Expect(First->GetGameplayV2StatModifierSources().Contains(
            TEXT("Strategic.Fractures.NotExact")),
            TEXT("prefixo semelhante nao e removido"));
    }

    void RunDeckStrategicContract(FPhase7EFFixture& Fixture, FPhase7EFChecks& Checks)
    {
        constexpr int32 Seed = 74717;
        Fixture.Deck->SetPoolRandomSeedForTest(Seed);
        Fixture.DeckRepeat->SetPoolRandomSeedForTest(Seed);
        Fixture.Deck->InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
        Fixture.DeckRepeat->InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
        Checks.Expect(Fixture.Deck->IsSelectedDeckValid() &&
            Fixture.DeckRepeat->IsSelectedDeckValid(), TEXT("baralhos isolados validos"));
        Checks.Expect(HandKey(Fixture.Deck->GetHand()) ==
            HandKey(Fixture.DeckRepeat->GetHand()),
            TEXT("cartas e GUIDs deterministas com mesma Seed"));
        TSet<FGuid> UniqueIds;
        bool bAllIdsValid = true;
        for (const FNSCardInstance& Card : Fixture.Deck->GetHand())
        {
            bAllIdsValid &= Card.InstanceId.IsValid();
            UniqueIds.Add(Card.InstanceId);
        }
        Checks.Expect(bAllIdsValid && UniqueIds.Num() == Fixture.Deck->GetHand().Num(),
            TEXT("GUID valido e unico por instancia de carta"));

        Fixture.Deck->ClearHandForTest();
        Fixture.DeckRepeat->ClearHandForTest();
        Fixture.Deck->SetPoolRandomSeedForTest(Seed);
        Fixture.DeckRepeat->SetPoolRandomSeedForTest(Seed);
        TArray<const FNSCardDefinition*> Cards;
        Fixture.CardCatalog->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh, Cards, true);
        const FNSCardDefinition* const* Found = Cards.FindByPredicate(
            [](const FNSCardDefinition* Card)
            { return Card && Card->Type == ENSCardType::Warrior; });
        Checks.Expect(Found && Fixture.Deck->AddCardToHandForTest((*Found)->CardId) &&
            Fixture.Deck->AddCardToHandForTest((*Found)->CardId) &&
            Fixture.DeckRepeat->AddCardToHandForTest((*Found)->CardId) &&
            Fixture.DeckRepeat->AddCardToHandForTest((*Found)->CardId),
            TEXT("fixture deterministica de cartas adicionadas"));
        if (Found && Fixture.Deck->GetHand().Num() == 2 &&
            Fixture.DeckRepeat->GetHand().Num() == 2)
        {
            Checks.Expect(Fixture.Deck->GetHand()[0].InstanceId ==
                Fixture.DeckRepeat->GetHand()[0].InstanceId &&
                Fixture.Deck->GetHand()[1].InstanceId ==
                Fixture.DeckRepeat->GetHand()[1].InstanceId &&
                Fixture.Deck->GetHand()[0].InstanceId != Fixture.Deck->GetHand()[1].InstanceId,
                TEXT("sequencia de GUIDs deterministica e sem colisao"));
        }

        Fixture.Deck->InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
        const float BaseCommon = Fixture.Deck->GetV2RarityWeightForTest(
            ENSCardRarity::Common);
        const float BaseUncommon = Fixture.Deck->GetV2RarityWeightForTest(
            ENSCardRarity::Uncommon);
        const float BaseRare = Fixture.Deck->GetV2RarityWeightForTest(ENSCardRarity::Rare);
        const float BaseLegacyCommon = Fixture.Deck->GetRarityWeightForTest(
            ENSCardRarity::Common);
        const float BaseLegacyRare = Fixture.Deck->GetRarityWeightForTest(
            ENSCardRarity::Rare);
        Fixture.Deck->ConfigureStrategicRarityBonuses(0.12f, 0.30f);
        Checks.Near(Fixture.Deck->GetV2RarityWeightForTest(ENSCardRarity::Common),
            BaseCommon * (1.0f - 0.75f * 0.42f),
            TEXT("raridade estrategica reduz peso Comum"));
        Checks.Near(Fixture.Deck->GetV2RarityWeightForTest(ENSCardRarity::Uncommon),
            BaseUncommon * (1.0f + 0.50f * 0.42f),
            TEXT("raridade estrategica aumenta peso Incomum"));
        Checks.Near(Fixture.Deck->GetV2RarityWeightForTest(ENSCardRarity::Rare),
            BaseRare * (1.0f + 0.42f),
            TEXT("raridade estrategica aumenta peso Raro"));
        Checks.Expect(Fixture.Deck->GetRarityWeightForTest(ENSCardRarity::Common) <
            BaseLegacyCommon && Fixture.Deck->GetRarityWeightForTest(ENSCardRarity::Rare) >
            BaseLegacyRare,
            TEXT("bonus estrategico tambem aplicado ao sorteio legado"));

        Fixture.Deck->ClearHandForTest();
        Fixture.Deck->DrawToHand(5);
        Checks.Expect(Fixture.Deck->GetPendingNextOfferRarityBonusForTest() == 0.0f &&
            Fixture.Deck->ConsumeAppliedNextOfferRarityBonus() &&
            !Fixture.Deck->ConsumeAppliedNextOfferRarityBonus() &&
            FMath::IsNearlyEqual(Fixture.Deck->GetPermanentStrategicRarityBonusForTest(), 0.12f),
            TEXT("Pedido Prioritario consumido uma vez e Convocacao preservada"));
        Fixture.Deck->InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
        Checks.Expect(Fixture.Deck->GetPermanentStrategicRarityBonusForTest() == 0.0f &&
            Fixture.Deck->GetPendingNextOfferRarityBonusForTest() == 0.0f &&
            !Fixture.Deck->ConsumeAppliedNextOfferRarityBonus(),
            TEXT("reset de partida limpa bonus estrategicos de raridade"));

        TArray<const FNSCardDefinition*> AllPharaohCards;
        Fixture.CardCatalog->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh,
            AllPharaohCards, false);
        const FNSCardDefinition* const* Support = AllPharaohCards.FindByPredicate(
            [](const FNSCardDefinition* Card)
            { return Card && Card->Type == ENSCardType::Support; });
        Fixture.Deck->ClearHandForTest();
        bool bGrantedFive = Found != nullptr;
        for (int32 Index = 0; bGrantedFive && Index < 5; ++Index)
            bGrantedFive &= Fixture.Deck->AddGrantedWarriorToHand((*Found)->CardId);
        Checks.Expect(bGrantedFive && Fixture.Deck->GetHand().Num() == 5 &&
            !Fixture.Deck->AddGrantedWarriorToHand((*Found)->CardId),
            TEXT("recompensa respeita limite exato de cinco cartas"));
        Fixture.Deck->ClearHandForTest();
        Checks.Expect(!Fixture.Deck->AddGrantedWarriorToHand(
            TEXT("council.invalid_warrior")) &&
            (!Support || !Fixture.Deck->AddGrantedWarriorToHand((*Support)->CardId)),
            TEXT("recompensa rejeita ID invalido e carta que nao e Guerreiro ativo"));
        bGrantedFive = Found != nullptr;
        for (int32 Index = 0; bGrantedFive && Index < 5; ++Index)
            bGrantedFive &= Fixture.Deck->AddGrantedWarriorToHand((*Found)->CardId);
        Checks.Expect(bGrantedFive,
            TEXT("oferta cheia reconstruida para validar renovacao"));

        const FString OfferBefore = HandKey(Fixture.Deck->GetHand());
        const int32 DiscardBefore = Fixture.Deck->GetDiscardPileCount();
        Checks.Expect(Fixture.Deck->DiscardHandForOfferRefresh() &&
            Fixture.Deck->GetHand().IsEmpty() &&
            Fixture.Deck->GetDiscardPileCount() == DiscardBefore + 5,
            TEXT("Renovar Estoque move oferta inteira ao descarte"));
        Fixture.Deck->DrawToHand(5);
        Checks.Expect(Fixture.Deck->GetHand().Num() == 5 &&
            HandKey(Fixture.Deck->GetHand()) != OfferBefore &&
            Fixture.Deck->IsSelectedDeckValid(),
            TEXT("Renovar Estoque gera nova oferta valida com novas identidades"));

        FNSPlayerStrategicState RewardState;
        RewardState.PendingArsenalChoices = {
            TEXT("arsenal.first"), TEXT("arsenal.second"), TEXT("arsenal.third")};
        RewardState.PendingCouncilWarriorCards = {
            TEXT("reward.first"), TEXT("reward.second")};
        RewardState.FreeOfferRefreshes = 1;
        FNSPlayerStrategicState Snapshot = RewardState;
        Snapshot.PendingArsenalChoices.RemoveAt(0);
        Snapshot.PendingCouncilWarriorCards.RemoveAt(0);
        Checks.Expect(RewardState.PendingArsenalChoices.Num() == 3 &&
            RewardState.PendingCouncilWarriorCards.Num() == 2 &&
            Snapshot.PendingArsenalChoices.Num() == 2 &&
            Snapshot.PendingCouncilWarriorCards.Num() == 1,
            TEXT("opcoes e recompensas reservadas isoladas por snapshot"));
        const FNSPlayerStrategicState ResetRewardState;
        Checks.Expect(ResetRewardState.PendingArsenalChoices.IsEmpty() &&
            ResetRewardState.PendingCouncilWarriorCards.IsEmpty() &&
            ResetRewardState.FreeOfferRefreshes == 0,
            TEXT("nova partida limpa Arsenal, reservas e renovacoes"));
    }
}

bool FNSPhase7EFTestSuite::Run(UWorld* World, FString& OutDetails)
{
    FPhase7EFFixture Fixture(World);
    FString Failure;
    if (!Fixture.Initialize(Failure))
    {
        OutDetails = Failure;
        return false;
    }

    FPhase7EFChecks Checks;
    RunCatalogContracts(Fixture, Checks);
    RunDoctrineContract(Fixture, Checks);
    RunCouncilContract(Fixture, Checks);
    RunFractureContract(Fixture, Checks);
    RunModifierComposition(Fixture, Checks);
    RunDeckStrategicContract(Fixture, Checks);
    return Checks.Finish(OutDetails);
}
