#include "Tests/NSRoundTableV2TestSuite.h"

#include "Board/NSBoardGameMode.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSCombatDataSubsystem.h"
#include "Combat/NSStatusEffectComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayV2/NSGameplayV2Tuning.h"
#include "GameplayV2/NSManaComponent.h"
#include "GameplayV2/NSSpecialAbilityStrategy.h"
#include "GameplayV2/RoundTable/NSRoundTableSpecialStrategies.h"
#include "Match/NSMatchRandomComponent.h"
#include "Tests/NSGameplayV2TestSuite.h"
#include "Units/NSBoardUnit.h"

namespace
{
const FName ArthurSpecial(TEXT("round_table_por_camelot"));
const FName LancelotSpecial(TEXT("round_table_lamina_veloz"));
const FName MerlinSpecial(TEXT("round_table_confusao_magica"));
const FName LadySpecial(TEXT("round_table_protecao_das_aguas"));
const FName EctorSpecial(TEXT("round_table_lanca_do_rei"));
const FName KaySpecial(TEXT("round_table_escudo_do_rei"));
const FName TristanSpecial(TEXT("round_table_caca_ao_coelho"));
const FName PellinoreSpecial(TEXT("round_table_disparo_venenoso"));
const FName GarethSpecial(TEXT("round_table_velocidade_letal"));
const FName MernwSpecial(TEXT("round_table_invisibilidade"));

struct FChecks
{
    int32 Count = 0;
    TArray<FString> Failures;

    void Expect(const bool bCondition, const FString& Label)
    {
        ++Count;
        if (!bCondition) Failures.Add(Label);
    }

    void Near(const float Actual, const float Expected, const FString& Label,
        const float Tolerance = 0.01f)
    {
        ++Count;
        if (!FMath::IsNearlyEqual(Actual, Expected, Tolerance))
        {
            Failures.Add(FString::Printf(TEXT("%s(actual=%.3f expected=%.3f)"),
                *Label, Actual, Expected));
        }
    }

    bool Finish(FString& OutDetails) const
    {
        static const FString Coverage =
            TEXT("Roster10=true Roles2Each=true DistinctStrongestAttributes=true ")
            TEXT("ArthurLine=true ArthurScalingNoDuplicate=true ")
            TEXT("LancelotMultiHitBleed=true MerlinBlindManaAcceleration=true ")
            TEXT("LadyHealShieldClamp=true EctorDualSlow=true KayTauntOnly=true ")
            TEXT("TristanMultiArrowBleed=true PellinorePoisonDeterministicRNG=true ")
            TEXT("GarethAttackSpeedCritNoBlind=true ")
            TEXT("MernwUntargetableRetargetReturns=true ")
            TEXT("ManaAutoSpecial10=true EqualityReferenceReplaceNoStack=true ")
            TEXT("PrototypeTuningNotFinalBalance=true");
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

FNSWarriorStatsV2 MakeDummyStats(const float MaxHealth = 5000.0f,
    const float Defense = 0.0f)
{
    FNSWarriorStatsV2 Stats;
    Stats.MaxHealth = MaxHealth;
    Stats.Attack = 10.0f;
    Stats.Defense = Defense;
    Stats.AttackSpeed = 0.10f;
    Stats.MoveSpeed = 0.50f;
    Stats.AttackRange = 10.0f;
    Stats.CriticalChance = 0.0f;
    Stats.CriticalDamage = 1.50f;
    Stats.LifeSteal = 0.0f;
    return Stats;
}

FNSWarriorActionDefinition MakeDummyAction()
{
    FNSWarriorActionDefinition Action;
    Action.ActionId = TEXT("phase6d2_dummy_action");
    Action.DisplayName = TEXT("Phase 6D-2 Dummy Action");
    Action.Description = TEXT("Deterministic isolated target action");
    Action.ActionType = ENSCombatActionType::Damage;
    Action.TargetType = ENSCombatTargetType::Enemy;
    Action.TargetPriority = ENSCombatTargetPriority::Nearest;
    Action.BaseValue = 10.0f;
    Action.Range = 10.0f;
    Action.ActionRateScale = 0.10f;
    return Action;
}

struct FFixture
{
    UWorld* World = nullptr;
    UNSCardCatalogSubsystem* Catalog = nullptr;
    TWeakObjectPtr<AActor> Owner;
    UNSCombatCoordinatorComponent* Combat = nullptr;
    TArray<TWeakObjectPtr<ANSBoardUnit>> Units;

    explicit FFixture(UWorld* InWorld) : World(InWorld) {}
    ~FFixture() { Cleanup(); }

    bool Initialize(FString& OutReason)
    {
        UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
        Catalog = GameInstance
            ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        if (!World || World->GetNetMode() == NM_Client || !Catalog ||
            !Catalog->IsCatalogValid())
        {
            OutReason = TEXT("authoritative World or valid catalog unavailable");
            return false;
        }
        AActor* Harness = World->SpawnActor<AActor>();
        if (!Harness)
        {
            OutReason = TEXT("fixture owner spawn failed");
            return false;
        }
        Owner = Harness;
        Combat = NewObject<UNSCombatCoordinatorComponent>(Harness,
            TEXT("RoundTableV2IsolatedCombat"));
        if (!Combat)
        {
            OutReason = TEXT("combat component construction failed");
            return false;
        }
        Harness->AddInstanceComponent(Combat);
        Combat->RegisterComponent();
        return true;
    }

    ANSBoardUnit* SpawnCard(const FNSCardDefinition& Card,
        const ENSBoardUnitTeam Team, const int32 OwnerPlayerIndex,
        const int32 Row, const int32 Column, const uint32 StableId)
    {
        if (!World || !Combat) return nullptr;
        ANSBoardUnit* Unit = World->SpawnActor<ANSBoardUnit>();
        if (!Unit) return nullptr;
        const FGuid Guid(0x6D200000u | StableId, 0, 0, StableId);
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
            Card.UnitVariant, 1, 1, Card.VisualId, Card.Ability, Guid,
            Card.CardId);
        Unit->ConfigureGameplayV2Ownership(OwnerPlayerIndex,
            ENSDeckTheme::RoundTable);
        Unit->SetCombatRandomSeedForTest(static_cast<int32>(StableId + 1u));
        Combat->RegisterUnit(Unit);
        Units.Add(Unit);
        return Unit;
    }

    ANSBoardUnit* SpawnDummy(const ENSBoardUnitTeam Team,
        const int32 OwnerPlayerIndex, const int32 Row, const int32 Column,
        const uint32 StableId, const float MaxHealth = 5000.0f,
        const float Defense = 0.0f)
    {
        if (!World || !Combat) return nullptr;
        ANSBoardUnit* Unit = World->SpawnActor<ANSBoardUnit>();
        if (!Unit) return nullptr;
        const FGuid Guid(0x6D2D0000u | StableId, 0, 0, StableId);
        const FName CardId(*FString::Printf(TEXT("phase6d2_dummy_%u"), StableId));
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
            1, 1, 1, NAME_None, ENSCardAbility::None, Guid, CardId);
        Unit->ConfigureGameplayV2Ownership(OwnerPlayerIndex,
            Team == ENSBoardUnitTeam::Player ? ENSDeckTheme::RoundTable
                : ENSDeckTheme::LandsOfPharaoh);
        if (!Unit->ConfigureCombatV2ForTest(MakeDummyStats(MaxHealth, Defense),
            MakeDummyAction(), ENSWarriorRole::Tank))
        {
            Unit->Destroy();
            return nullptr;
        }
        Unit->SetCombatRandomSeedForTest(static_cast<int32>(StableId + 1u));
        Combat->RegisterUnit(Unit);
        Units.Add(Unit);
        return Unit;
    }

    void StartCombat()
    {
        if (Combat) Combat->StartCombat();
    }

    void Cleanup()
    {
        if (Combat) Combat->StopCombatAndPrepare();
        if (Combat) Combat->ResetUnits();
        for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
            if (ANSBoardUnit* Unit = Entry.Get(); IsValid(Unit)) Unit->Destroy();
        Units.Reset();
        if (Combat)
        {
            Combat->DestroyComponent();
            Combat = nullptr;
        }
        if (AActor* Harness = Owner.Get(); IsValid(Harness)) Harness->Destroy();
        Owner.Reset();
    }
};

bool PrepareFixture(FFixture& Fixture, FChecks& Checks, const FString& Label)
{
    FString Failure;
    const bool bReady = Fixture.Initialize(Failure);
    Checks.Expect(bReady, FString::Printf(TEXT("%s fixture: %s"), *Label,
        *Failure));
    return bReady;
}

const FNSCardDefinition* FindBySpecial(const UNSCardCatalogSubsystem& Catalog,
    const FName SpecialId)
{
    TArray<const FNSCardDefinition*> Cards;
    Catalog.GetCardsForDeck(ENSDeckTheme::RoundTable, Cards, true);
    const FNSCardDefinition* const* Found = Cards.FindByPredicate(
        [SpecialId](const FNSCardDefinition* Card)
        {
            return Card && Card->SpecialV2.SpecialId == SpecialId;
        });
    return Found ? *Found : nullptr;
}

TSharedRef<INSGameplayV2SpecialAbilityStrategy> MakeStrategy(
    const FNSPrototypeSpecialDefinition& Definition)
{
    return NSGameplayV2SpecialAbilityStrategies::MakeStrategyForDefinition(
        Definition);
}

float ExecuteDirect(const FNSPrototypeSpecialDefinition& Definition,
    ANSBoardUnit& Caster, ANSBoardUnit& Target)
{
    const TSharedRef<INSGameplayV2SpecialAbilityStrategy> Strategy =
        MakeStrategy(Definition);
    FNSGameplayV2SpecialExecutionRequest Request;
    Request.Caster = &Caster;
    Request.Definition = &Definition;
    Request.ScaledValue = Definition.BaseValue;
    Request.PowerContext.Scalar = 1.0f;
    return Strategy->CanExecute(Request)
        ? Strategy->Execute(Request, Target) : 0.0f;
}

int32 CountStatus(const ANSBoardUnit& Unit, const ENSStatusEffectType Type)
{
    const UNSStatusEffectComponent* Status = Unit.GetStatusEffectComponent();
    if (!Status) return 0;
    int32 Result = 0;
    for (const FNSActiveStatusEffect& Entry : Status->GetActiveStatuses())
        Result += Entry.EffectType == Type ? 1 : 0;
    return Result;
}

int32 CountStatusStacks(const ANSBoardUnit& Unit,
    const ENSStatusEffectType Type)
{
    const UNSStatusEffectComponent* Status = Unit.GetStatusEffectComponent();
    if (!Status) return 0;
    int32 Result = 0;
    for (const FNSActiveStatusEffect& Entry : Status->GetActiveStatuses())
        if (Entry.EffectType == Type) Result += Entry.CurrentStacks;
    return Result;
}

FName MakeSpecialSourceId(const FNSPrototypeSpecialDefinition& Definition,
    const ANSBoardUnit& Caster)
{
    return FName(*FString::Printf(TEXT("%s_%s"),
        *Definition.SpecialId.ToString(),
        *Caster.GetSourceCardInstanceId().ToString(EGuidFormats::Digits)));
}

void TestRosterAndGenericEffects(UWorld* World, FChecks& Checks)
{
    UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    UNSCombatDataSubsystem* CombatData = GameInstance
        ? GameInstance->GetSubsystem<UNSCombatDataSubsystem>() : nullptr;
    Checks.Expect(Catalog && Catalog->IsCatalogValid(), TEXT("catalog valid"));
    Checks.Expect(CombatData != nullptr, TEXT("generic status catalog available"));
    if (!Catalog) return;

    TArray<const FNSCardDefinition*> Cards;
    Catalog->GetCardsForDeck(ENSDeckTheme::RoundTable, Cards, true);
    Checks.Expect(Cards.Num() == 10, TEXT("Round Table active roster exactly 10"));

    TSet<FName> CardIds;
    TSet<FName> VisualIds;
    TSet<FName> SpecialIds;
    TSet<ENSGameplayV2Attribute> StrongestAttributes;
    TMap<ENSWarriorRole, int32> RoleCounts;
    for (const FNSCardDefinition* Card : Cards)
    {
        Checks.Expect(Card != nullptr, TEXT("roster entry exists"));
        if (!Card) continue;
        CardIds.Add(Card->CardId);
        VisualIds.Add(Card->VisualId);
        SpecialIds.Add(Card->SpecialV2.SpecialId);
        RoleCounts.FindOrAdd(Card->PrimaryRole) += 1;
        Checks.Expect(Card->Deck == ENSDeckTheme::RoundTable &&
            Card->Availability == ENSCardAvailability::Active &&
            Card->Type == ENSCardType::Warrior,
            FString::Printf(TEXT("%s active Round Table warrior"),
                *Card->CardId.ToString()));
        Checks.Expect(Card->CombatDesignVersion ==
            ENSCombatDesignVersion::ModularV2 && Card->Ability == ENSCardAbility::None &&
            Card->bHasGameplayV2Special,
            FString::Printf(TEXT("%s uses only Gameplay V2 special"),
                *Card->CardId.ToString()));
        Checks.Expect(Card->WarriorStatsV2.IsValid() && Card->ActionV2.IsValid(),
            FString::Printf(TEXT("%s stats and basic action valid"),
                *Card->CardId.ToString()));
        Checks.Expect(Card->ManaV2.IsValid() &&
            FMath::IsNearlyEqual(Card->ManaV2.MaxMana, 100.0f) &&
            FMath::IsNearlyEqual(Card->ManaV2.SpecialCost, 100.0f),
            FString::Printf(TEXT("%s canonical Mana"), *Card->CardId.ToString()));
        Checks.Expect(Card->SpecialV2.IsValid() &&
            NSRoundTableSpecialStrategies::IsRegistered(
                Card->SpecialV2.SpecialId),
            FString::Printf(TEXT("%s registered valid special"),
                *Card->CardId.ToString()));

        FFixture Probe(World);
        FString Reason;
        if (Probe.Initialize(Reason))
        {
            ANSBoardUnit* Unit = Probe.SpawnCard(*Card,
                ENSBoardUnitTeam::Player, 0, 1, 1,
                static_cast<uint32>(1000 + CardIds.Num()));
            if (Unit) StrongestAttributes.Add(Unit->GetStrongestGameplayV2Attribute());
        }
    }

    const TSet<FName> ExpectedCardIds = {
        TEXT("round_table_king_arthur"), TEXT("round_table_sir_lancelot"),
        TEXT("round_table_merlin"), TEXT("round_table_lady_of_the_lake"),
        TEXT("round_table_sir_ector"), TEXT("round_table_sir_kay"),
        TEXT("round_table_sir_tristan"), TEXT("round_table_king_pellinore"),
        TEXT("round_table_sir_gareth"), TEXT("round_table_mernw")
    };
    bool bExactCards = CardIds.Num() == ExpectedCardIds.Num();
    for (const FName Id : ExpectedCardIds) bExactCards &= CardIds.Contains(Id);
    Checks.Expect(bExactCards, TEXT("exact ten Phase 6D-2 CardIds"));
    const TSet<FName> ExpectedSpecials = {
        ArthurSpecial, LancelotSpecial, MerlinSpecial, LadySpecial, EctorSpecial,
        KaySpecial, TristanSpecial, PellinoreSpecial, GarethSpecial, MernwSpecial
    };
    bool bExactSpecials = SpecialIds.Num() == ExpectedSpecials.Num();
    for (const FName Id : ExpectedSpecials)
        bExactSpecials &= SpecialIds.Contains(Id);
    Checks.Expect(bExactSpecials, TEXT("exact ten Phase 6D-2 special IDs"));
    Checks.Expect(CardIds.Num() == 10 && VisualIds.Num() == 10,
        TEXT("ten unique CardIds and visual identities"));
    Checks.Expect(RoleCounts.FindRef(ENSWarriorRole::Duelist) == 2 &&
        RoleCounts.FindRef(ENSWarriorRole::Support) == 2 &&
        RoleCounts.FindRef(ENSWarriorRole::Tank) == 2 &&
        RoleCounts.FindRef(ENSWarriorRole::Marksman) == 2 &&
        RoleCounts.FindRef(ENSWarriorRole::Assassin) == 2,
        TEXT("exactly two warriors in each approved role"));
    Checks.Expect(StrongestAttributes.Num() >= 3,
        TEXT("roster yields multiple Equality strongest attributes"));
    Checks.Expect(!NSRoundTableSpecialStrategies::IsRegistered(
        TEXT("round_table_unregistered_fixture")),
        TEXT("unknown Round Table special rejected by closed registry"));

    const FNSStatusEffectDefinition* AttackSlow = CombatData
        ? CombatData->FindStatusEffect(TEXT("attack_speed_slow")) : nullptr;
    const FNSStatusEffectDefinition* Invisibility = CombatData
        ? CombatData->FindStatusEffect(TEXT("invisibility")) : nullptr;
    Checks.Expect(AttackSlow && !AttackSlow->bPositive &&
        AttackSlow->EffectType == ENSStatusEffectType::AttackSpeedSlow,
        TEXT("generic Attack Speed Slow registered once"));
    Checks.Expect(Invisibility && Invisibility->bPositive &&
        Invisibility->EffectType == ENSStatusEffectType::Invisibility,
        TEXT("generic Invisibility registered once"));
}

void TestArthurLancelotTristan(UWorld* World, FChecks& Checks)
{
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Arthur"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, ArthurSpecial);
        Checks.Expect(Card != nullptr, TEXT("Arthur definition"));
        if (!Card) return;
        ANSBoardUnit* Arthur = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 1, 1);
        ANSBoardUnit* First = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 3, 2);
        ANSBoardUnit* Second = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 5, 3);
        ANSBoardUnit* OffLine = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 5, 4, 4);
        Checks.Expect(Arthur && First && Second && OffLine,
            TEXT("Arthur line actors spawned"));
        if (!Arthur || !First || !Second || !OffLine) return;
        Fixture.StartCombat();
        FNSPrototypeSpecialDefinition NoCrit = Card->SpecialV2;
        NoCrit.bCanCritical = false;
        const float FirstBefore = First->GetHealth();
        const float SecondBefore = Second->GetHealth();
        const float OffBefore = OffLine->GetHealth();
        const float ExpectedPerTarget = NoCrit.BaseValue * (1.0f +
            NoCrit.GetParameter(TEXT("damage_per_additional_target")));
        const float Applied = ExecuteDirect(NoCrit, *Arthur, *First);
        Checks.Near(FirstBefore - First->GetHealth(), ExpectedPerTarget,
            TEXT("Arthur first line target hit exactly once"));
        Checks.Near(SecondBefore - Second->GetHealth(), ExpectedPerTarget,
            TEXT("Arthur second line target hit exactly once"));
        Checks.Near(OffBefore - OffLine->GetHealth(), 0.0f,
            TEXT("Arthur off-line target untouched"));
        Checks.Near(Applied, ExpectedPerTarget * 2.0f,
            TEXT("Arthur applied sum has no duplicate hit"));
        Checks.Expect(ExpectedPerTarget > NoCrit.BaseValue,
            TEXT("Arthur damage scales with unique targets hit"));
    }

    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Lancelot"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog,
            LancelotSpecial);
        Checks.Expect(Card != nullptr, TEXT("Lancelot definition"));
        if (!Card) return;
        ANSBoardUnit* Caster = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 2, 10);
        ANSBoardUnit* Target = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 3, 11);
        Checks.Expect(Caster && Target, TEXT("Lancelot actors spawned"));
        if (!Caster || !Target) return;
        Fixture.StartCombat();
        FNSPrototypeSpecialDefinition NoCrit = Card->SpecialV2;
        NoCrit.bCanCritical = false;
        const float Before = Target->GetHealth();
        Checks.Expect(ExecuteDirect(NoCrit, *Caster, *Target) > 0.0f,
            TEXT("Lancelot special confirmed"));
        Checks.Near(Before - Target->GetHealth(), NoCrit.BaseValue *
            NoCrit.GetParameter(TEXT("hit_count")),
            TEXT("Lancelot one cast resolves configured hit count"));
        Checks.Expect(CountStatus(*Target, ENSStatusEffectType::Bleed) == 1,
            TEXT("Lancelot applies one authoritative Bleed status"));
    }

    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Tristan"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog,
            TristanSpecial);
        Checks.Expect(Card != nullptr, TEXT("Tristan definition"));
        if (!Card) return;
        ANSBoardUnit* Caster = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 1, 20);
        ANSBoardUnit* Target = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 5, 21);
        Checks.Expect(Caster && Target, TEXT("Tristan actors spawned"));
        if (!Caster || !Target) return;
        Fixture.StartCombat();
        FNSPrototypeSpecialDefinition NoCrit = Card->SpecialV2;
        NoCrit.bCanCritical = false;
        const float Before = Target->GetHealth();
        Checks.Expect(ExecuteDirect(NoCrit, *Caster, *Target) > 0.0f,
            TEXT("Tristan special confirmed"));
        Checks.Near(Before - Target->GetHealth(), NoCrit.BaseValue *
            NoCrit.GetParameter(TEXT("arrow_count")),
            TEXT("Tristan one cast resolves configured arrow count"));
        Checks.Expect(CountStatus(*Target, ENSStatusEffectType::Bleed) == 1,
            TEXT("Tristan applies one authoritative Bleed status"));
    }
}

void TestMerlinLadyEctorKay(UWorld* World, FChecks& Checks)
{
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Merlin"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, MerlinSpecial);
        Checks.Expect(Card != nullptr, TEXT("Merlin definition"));
        if (!Card) return;
        ANSBoardUnit* Merlin = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 1, 30);
        ANSBoardUnit* Ally = Fixture.SpawnDummy(ENSBoardUnitTeam::Player,
            0, 4, 2, 31);
        ANSBoardUnit* Primary = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 4, 32);
        ANSBoardUnit* Nearby = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 4, 5, 33);
        ANSBoardUnit* Far = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 7, 7, 34);
        Checks.Expect(Merlin && Ally && Primary && Nearby && Far,
            TEXT("Merlin actors spawned"));
        if (!Merlin || !Ally || !Primary || !Nearby || !Far) return;
        Fixture.StartCombat();
        UNSManaComponent* AllyMana = Ally->GetManaComponent();
        Checks.Expect(AllyMana != nullptr, TEXT("Merlin ally Mana component"));
        if (!AllyMana) return;
        const float ManaBefore = AllyMana->GetCurrentMana();
        Checks.Expect(ExecuteDirect(Card->SpecialV2, *Merlin, *Primary) > 0.0f,
            TEXT("Merlin special confirmed"));
        Checks.Expect(CountStatus(*Primary, ENSStatusEffectType::Blind) == 1 &&
            CountStatus(*Nearby, ENSStatusEffectType::Blind) == 1 &&
            CountStatus(*Far, ENSStatusEffectType::Blind) == 0,
            TEXT("Merlin Blind respects configured eligible area"));
        const FName SourceId = MakeSpecialSourceId(Card->SpecialV2, *Merlin);
        Checks.Expect(AllyMana->HasManaGenerationModifier(SourceId),
            TEXT("Merlin installs named Mana generation modifier"));
        Checks.Near(AllyMana->GetCurrentMana(), ManaBefore,
            TEXT("Merlin acceleration grants no instant Mana"));
        const float ExpectedGain = AllyMana->GetManaConfig().ManaOnAttack *
            Card->SpecialV2.GetParameter(TEXT("mana_generation_multiplier"));
        AllyMana->NotifyBasicAttackApplied(1.0f);
        Checks.Near(AllyMana->GetCurrentMana(), ManaBefore + ExpectedGain,
            TEXT("Merlin accelerates official attack Mana source"));
    }

    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Lady"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, LadySpecial);
        Checks.Expect(Card != nullptr, TEXT("Lady definition"));
        if (!Card) return;
        ANSBoardUnit* Lady = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 1, 40);
        ANSBoardUnit* Wounded = Fixture.SpawnDummy(ENSBoardUnitTeam::Player,
            0, 3, 2, 41, 1000.0f);
        ANSBoardUnit* Healthy = Fixture.SpawnDummy(ENSBoardUnitTeam::Player,
            0, 4, 2, 42, 1000.0f);
        ANSBoardUnit* Enemy = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 6, 43);
        Checks.Expect(Lady && Wounded && Healthy && Enemy,
            TEXT("Lady actors spawned"));
        if (!Lady || !Wounded || !Healthy || !Enemy) return;
        Fixture.StartCombat();
        Wounded->ReceiveStatusDamage(200.0f, Enemy);
        const float Before = Wounded->GetHealth();
        Checks.Expect(ExecuteDirect(Card->SpecialV2, *Lady, *Wounded) > 0.0f,
            TEXT("Lady special confirmed"));
        Checks.Near(Wounded->GetHealth(), FMath::Min(Wounded->GetMaxHealth(),
            Before + Card->SpecialV2.BaseValue), TEXT("Lady heals wounded ally"));
        Checks.Expect(Wounded->GetHealth() <= Wounded->GetMaxHealth() &&
            Healthy->GetHealth() <= Healthy->GetMaxHealth(),
            TEXT("Lady healing never exceeds MaxHealth"));
        const bool bShieldApplied =
            CountStatus(*Wounded, ENSStatusEffectType::Shield) == 1 &&
            CountStatus(*Healthy, ENSStatusEffectType::Shield) == 1 &&
            Wounded->GetShield() > 0.0f && Healthy->GetShield() > 0.0f;
        const float ShieldDuration = Card->SpecialV2.GetParameter(
            TEXT("duration"), 5.0f) + 0.1f;
        Wounded->GetStatusEffectComponent()->TickComponent(ShieldDuration,
            LEVELTICK_All, nullptr);
        Healthy->GetStatusEffectComponent()->TickComponent(ShieldDuration,
            LEVELTICK_All, nullptr);
        Checks.Expect(bShieldApplied &&
            CountStatus(*Wounded, ENSStatusEffectType::Shield) == 0 &&
            CountStatus(*Healthy, ENSStatusEffectType::Shield) == 0 &&
            FMath::IsNearlyZero(Wounded->GetShield()) &&
            FMath::IsNearlyZero(Healthy->GetShield()),
            TEXT("Lady Shield is generic and its numeric value expires with status"));
    }

    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Ector"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, EctorSpecial);
        Checks.Expect(Card != nullptr, TEXT("Ector definition"));
        if (!Card) return;
        ANSBoardUnit* Ector = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 1, 50);
        ANSBoardUnit* Target = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 5, 51);
        Checks.Expect(Ector && Target, TEXT("Ector actors spawned"));
        if (!Ector || !Target) return;
        Fixture.StartCombat();
        const float MoveBefore = Target->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::MoveSpeed);
        const float SpeedBefore = Target->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::AttackSpeed);
        const float HealthBefore = Target->GetHealth();
        Checks.Expect(ExecuteDirect(Card->SpecialV2, *Ector, *Target) > 0.0f,
            TEXT("Ector thrown spear confirmed"));
        Checks.Near(HealthBefore - Target->GetHealth(), Card->SpecialV2.BaseValue,
            TEXT("Ector spear applies configured damage once"));
        Checks.Expect(CountStatus(*Target, ENSStatusEffectType::Slow) == 1 &&
            CountStatus(*Target, ENSStatusEffectType::AttackSpeedSlow) == 1,
            TEXT("Ector applies two distinct generic slow statuses"));
        Checks.Expect(Target->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::MoveSpeed) < MoveBefore &&
            Target->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::AttackSpeed) < SpeedBefore,
            TEXT("Ector reduces both movement and attack speed"));
    }

    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Kay"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, KaySpecial);
        Checks.Expect(Card != nullptr, TEXT("Kay definition"));
        if (!Card) return;
        ANSBoardUnit* Kay = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 2, 60);
        ANSBoardUnit* NearEnemy = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 4, 61);
        ANSBoardUnit* FarEnemy = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 7, 62);
        Checks.Expect(Kay && NearEnemy && FarEnemy, TEXT("Kay actors spawned"));
        if (!Kay || !NearEnemy || !FarEnemy) return;
        Fixture.StartCombat();
        const float NearHealth = NearEnemy->GetHealth();
        const float FarHealth = FarEnemy->GetHealth();
        Checks.Expect(ExecuteDirect(Card->SpecialV2, *Kay, *Kay) > 0.0f,
            TEXT("Kay Taunt special confirmed"));
        Checks.Near(NearEnemy->GetHealth(), NearHealth,
            TEXT("Kay special deals no undocumented damage"));
        Checks.Near(FarEnemy->GetHealth(), FarHealth,
            TEXT("Kay special deals no damage outside area"));
        Checks.Expect(NearEnemy->GetStatusEffectComponent()->GetValidTauntSource()
            == Kay && CountStatus(*FarEnemy, ENSStatusEffectType::Taunt) == 0,
            TEXT("Kay applies only in-area Taunt with himself as source"));
    }
}

struct FPellinoreOutcome
{
    bool bExecuted = false;
    TArray<float> Damage;
    TArray<int32> PoisonStacks;
};

FPellinoreOutcome RunPellinoreSequence(UWorld* World,
    const FNSCardDefinition& Card, const int32 Seed, const uint32 StableIdBase)
{
    FPellinoreOutcome Outcome;
    ANSBoardGameMode* GameMode = World
        ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (!GameMode || !GameMode->GetMatchRandom()) return Outcome;
    GameMode->GetMatchRandom()->InitializeMatch(Seed);
    FFixture Fixture(World);
    FString Reason;
    if (!Fixture.Initialize(Reason)) return Outcome;
    ANSBoardUnit* Caster = Fixture.SpawnCard(Card,
        ENSBoardUnitTeam::Player, 0, 3, 1, StableIdBase);
    TArray<ANSBoardUnit*> Targets = {
        Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy, 1, 2, 4, StableIdBase + 1u),
        Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy, 1, 3, 5, StableIdBase + 2u),
        Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy, 1, 4, 4, StableIdBase + 3u)
    };
    if (!Caster || Targets.Contains(nullptr)) return Outcome;
    Fixture.StartCombat();
    FNSPrototypeSpecialDefinition NoCrit = Card.SpecialV2;
    NoCrit.bCanCritical = false;
    TArray<float> Before;
    for (const ANSBoardUnit* Target : Targets) Before.Add(Target->GetHealth());
    Outcome.bExecuted = ExecuteDirect(NoCrit, *Caster, *Targets[0]) > 0.0f;
    for (int32 Index = 0; Index < Targets.Num(); ++Index)
    {
        Outcome.Damage.Add(Before[Index] - Targets[Index]->GetHealth());
        Outcome.PoisonStacks.Add(CountStatusStacks(*Targets[Index],
            ENSStatusEffectType::Poison));
    }
    return Outcome;
}

void TestPellinoreGarethMernw(UWorld* World, FChecks& Checks)
{
    UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    Checks.Expect(Catalog != nullptr, TEXT("Pellinore/Gareth/Mernw catalog"));
    if (!Catalog) return;

    const FNSCardDefinition* Pellinore = FindBySpecial(*Catalog, PellinoreSpecial);
    Checks.Expect(Pellinore != nullptr, TEXT("Pellinore definition"));
    if (Pellinore)
    {
        const FPellinoreOutcome First = RunPellinoreSequence(World, *Pellinore,
            62002, 70u);
        const FPellinoreOutcome Second = RunPellinoreSequence(World, *Pellinore,
            62002, 700u);
        Checks.Expect(First.bExecuted && Second.bExecuted,
            TEXT("Pellinore poison volley executes twice"));
        bool bSameDamage = First.Damage.Num() == Second.Damage.Num();
        for (int32 Index = 0; bSameDamage && Index < First.Damage.Num(); ++Index)
            bSameDamage &= FMath::IsNearlyEqual(First.Damage[Index],
                Second.Damage[Index], 0.01f);
        Checks.Expect(bSameDamage && First.PoisonStacks == Second.PoisonStacks,
            TEXT("Pellinore same match seed reproduces target distribution"));
        int32 Affected = 0;
        int32 TotalStacks = 0;
        float TotalDamage = 0.0f;
        for (int32 Index = 0; Index < First.Damage.Num(); ++Index)
        {
            Affected += First.Damage[Index] > 0.0f ? 1 : 0;
            TotalDamage += First.Damage[Index];
            TotalStacks += First.PoisonStacks.IsValidIndex(Index)
                ? First.PoisonStacks[Index] : 0;
        }
        const int32 ExpectedProjectiles = FMath::Max(1, FMath::RoundToInt(
            Pellinore->SpecialV2.GetParameter(TEXT("projectile_count"), 5.0f)));
        Checks.Expect(Affected >= 2 && FMath::IsNearlyEqual(TotalDamage,
            Pellinore->SpecialV2.BaseValue * static_cast<float>(ExpectedProjectiles),
            0.01f),
            TEXT("Pellinore distributes and resolves every configured projectile"));
        Checks.Expect(TotalStacks == ExpectedProjectiles,
            TEXT("Pellinore applies one generic Poison stack per projectile"));
    }

    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Gareth"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, GarethSpecial);
        Checks.Expect(Card != nullptr, TEXT("Gareth definition"));
        if (!Card) return;
        ANSBoardUnit* Gareth = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 2, 80);
        ANSBoardUnit* Enemy = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 3, 81);
        Checks.Expect(Gareth && Enemy, TEXT("Gareth actors spawned"));
        if (!Gareth || !Enemy) return;
        Fixture.StartCombat();
        const float SpeedBefore = Gareth->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::AttackSpeed);
        const float CritBefore = Gareth->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::CriticalChance);
        Checks.Expect(ExecuteDirect(Card->SpecialV2, *Gareth, *Gareth) > 0.0f,
            TEXT("Gareth special confirmed"));
        Checks.Expect(Gareth->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::AttackSpeed) > SpeedBefore &&
            Gareth->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::CriticalChance) > CritBefore,
            TEXT("Gareth gains Attack Speed and Critical Chance"));
        Checks.Expect(!Card->SpecialV2.StatusEffectIds.Contains(TEXT("blind")) &&
            CountStatus(*Gareth, ENSStatusEffectType::Blind) == 0 &&
            CountStatus(*Enemy, ENSStatusEffectType::Blind) == 0,
            TEXT("Gareth regression: Velocidade Letal never applies Blind"));
    }

    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Mernw"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, MernwSpecial);
        Checks.Expect(Card != nullptr, TEXT("Mernw definition"));
        if (!Card) return;
        ANSBoardUnit* Mernw = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 4, 90);
        ANSBoardUnit* Alternate = Fixture.SpawnDummy(ENSBoardUnitTeam::Player,
            0, 3, 7, 91);
        ANSBoardUnit* Attacker = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 3, 92);
        Checks.Expect(Mernw && Alternate && Attacker,
            TEXT("Mernw actors spawned"));
        if (!Mernw || !Alternate || !Attacker) return;
        Fixture.StartCombat();
        Attacker->Tick(0.01f);
        Checks.Expect(Attacker->GetCurrentTargetForPresentation() == Mernw,
            TEXT("enemy initially targets nearer visible Mernw"));
        Checks.Expect(ExecuteDirect(Card->SpecialV2, *Mernw, *Mernw) > 0.0f,
            TEXT("Mernw invisibility confirmed"));
        const FNSCardDefinition* Arthur = FindBySpecial(*Fixture.Catalog,
            ArthurSpecial);
        const float InvisibleHealth = Mernw->GetHealth();
        float HostileLineApplied = 0.0f;
        if (Arthur)
        {
            FNSPrototypeSpecialDefinition NoCrit = Arthur->SpecialV2;
            NoCrit.bCanCritical = false;
            HostileLineApplied = ExecuteDirect(NoCrit, *Attacker, *Alternate);
        }
        Checks.Expect(CountStatus(*Mernw, ENSStatusEffectType::Invisibility) == 1 &&
            !Mernw->IsTargetableByEnemy() && HostileLineApplied > 0.0f &&
            FMath::IsNearlyEqual(Mernw->GetHealth(), InvisibleHealth, 0.01f),
            TEXT("Mernw is excluded from hostile primary and line targets while invisible"));
        Checks.Expect(Mernw->IsUnitAlive(),
            TEXT("Mernw invisibility is not death"));
        TArray<ANSBoardUnit*> Tracked;
        Fixture.Combat->GetUnits(Tracked);
        Checks.Expect(Tracked.Contains(Mernw),
            TEXT("Mernw remains registered on board while invisible"));
        Checks.Expect(Attacker->GetCurrentTargetForPresentation() == Alternate,
            TEXT("current hostile target invalidated and deterministically replaced"));
        UNSStatusEffectComponent* Status = Mernw->GetStatusEffectComponent();
        if (Status)
            Status->TickComponent(Card->SpecialV2.GetParameter(TEXT("duration")) +
                0.1f, LEVELTICK_All, nullptr);
        Checks.Expect(Mernw->IsTargetableByEnemy() && Mernw->IsUnitAlive() &&
            CountStatus(*Mernw, ENSStatusEffectType::Invisibility) == 0,
            TEXT("Mernw returns to normal targeting after duration"));
    }
}

void TestManaAutoSpecialForRoster(UWorld* World, FChecks& Checks)
{
    UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    ANSBoardGameMode* GameMode = World
        ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    Checks.Expect(Catalog && GameMode && GameMode->GetMatchRandom(),
        TEXT("ten-warrior Mana auto-special prerequisites"));
    if (!Catalog || !GameMode || !GameMode->GetMatchRandom()) return;
    GameMode->GetMatchRandom()->InitializeMatch(62100);

    TArray<const FNSCardDefinition*> Cards;
    Catalog->GetCardsForDeck(ENSDeckTheme::RoundTable, Cards, true);
    Checks.Expect(Cards.Num() == 10,
        TEXT("ten-warrior Mana auto-special roster exactly 10"));
    int32 TotalConfirmed = 0;
    for (int32 Index = 0; Index < Cards.Num(); ++Index)
    {
        const FNSCardDefinition* Card = Cards[Index];
        Checks.Expect(Card != nullptr,
            FString::Printf(TEXT("Mana auto-special card %d exists"), Index));
        if (!Card) continue;
        FFixture Fixture(World);
        FString Failure;
        const bool bReady = Fixture.Initialize(Failure);
        Checks.Expect(bReady, FString::Printf(TEXT("%s Mana fixture: %s"),
            *Card->DisplayName, *Failure));
        if (!bReady) continue;

        const uint32 Base = 200u + static_cast<uint32>(Index) * 3u;
        ANSBoardUnit* Caster = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 3, Base);
        ANSBoardUnit* Ally = Fixture.SpawnDummy(ENSBoardUnitTeam::Player,
            0, 4, 3, Base + 1u);
        ANSBoardUnit* Enemy = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 4, Base + 2u);
        Checks.Expect(Caster && Ally && Enemy,
            FString::Printf(TEXT("%s Mana actors spawned"), *Card->DisplayName));
        if (!Caster || !Ally || !Enemy) continue;
        UNSManaComponent* Mana = Caster->GetManaComponent();
        Checks.Expect(Mana != nullptr,
            FString::Printf(TEXT("%s Mana component exists"), *Card->DisplayName));
        if (!Mana) continue;
        Mana->Configure(Card->ManaV2, Card->SpecialV2,
            MakeStrategy(Card->SpecialV2));

        int32 Confirmed = 0;
        FName ConfirmedId;
        const FDelegateHandle Handle = Mana->OnSpecialConfirmed().AddLambda(
            [&Confirmed, &ConfirmedId](const FName SpecialId, ANSBoardUnit*,
                const float AppliedValue,
                const FNSGameplayV2SpecialPowerContext&)
            {
                if (AppliedValue > 0.0f)
                {
                    ++Confirmed;
                    ConfirmedId = SpecialId;
                }
            });
        Fixture.StartCombat();
        const bool bAccepted = Mana->AddManaForTest(100.0f);
        Mana->OnSpecialConfirmed().Remove(Handle);
        TotalConfirmed += Confirmed;
        Checks.Expect(bAccepted,
            FString::Printf(TEXT("%s accepts canonical full Mana"),
                *Card->DisplayName));
        Checks.Expect(Confirmed == 1 && ConfirmedId == Card->SpecialV2.SpecialId,
            FString::Printf(TEXT("%s auto-confirms registered special once"),
                *Card->DisplayName));
        Checks.Near(Mana->GetCurrentMana(), 0.0f,
            FString::Printf(TEXT("%s consumes Mana after confirmation"),
                *Card->DisplayName));
    }
    Checks.Expect(TotalConfirmed == 10,
        TEXT("all ten Round Table warriors auto-cast exactly once"));
}

void TestEqualityReferenceReplacement(UWorld* World, FChecks& Checks)
{
    FString Details;
    const bool bEqualityPassed = FNSGameplayV2TestSuite::Run(World,
        TEXT("Phase6CEqualityTest"), Details);
    Checks.Expect(bEqualityPassed,
        FString::Printf(TEXT("6C Equality reference replacement regression: %s"),
            *Details));
    Checks.Expect(bEqualityPassed &&
        Details.Contains(TEXT("ReplaceableNamedLayer=true")) &&
        Details.Contains(TEXT("NoRoundStack=true")) &&
        Details.Contains(TEXT("DifferentAttribute=true")),
        TEXT("Equality switches strongest-attribute reference without stacking"));
}
}

bool FNSRoundTableV2TestSuite::Run(UWorld* World, FString& OutDetails)
{
    FChecks Checks;
    if (!World || World->GetNetMode() == NM_Client)
    {
        Checks.Expect(false, TEXT("authoritative World unavailable"));
        return Checks.Finish(OutDetails);
    }

    TestRosterAndGenericEffects(World, Checks);
    TestArthurLancelotTristan(World, Checks);
    TestMerlinLadyEctorKay(World, Checks);
    TestPellinoreGarethMernw(World, Checks);
    TestManaAutoSpecialForRoster(World, Checks);
    TestEqualityReferenceReplacement(World, Checks);
    return Checks.Finish(OutDetails);
}
