#include "Tests/NSPowerfulFamilyV2TestSuite.h"

#include "Board/NSBoardGameMode.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSStatusEffectComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"
#include "GameplayV2/NSManaComponent.h"
#include "GameplayV2/NSSpecialAbilityStrategy.h"
#include "GameplayV2/PowerfulFamily/NSPowerfulFamilySpecialStrategies.h"
#include "Units/NSBoardUnit.h"

namespace
{
const FName CapoSpecial(TEXT("family_presas_do_chefe"));
const FName DonSpecial(TEXT("family_ordem_do_chefe"));
const FName EsattoreSpecial(TEXT("family_extorsao"));
const FName ContabileSpecial(TEXT("family_lavagem_estrategica"));
const FName GuardaSpecial(TEXT("family_protecao_particular"));
const FName ExecutorSpecial(TEXT("family_marcado_para_morrer"));
const FName RatteoSpecial(TEXT("family_tiro_ao_alvo"));
const FName ProvenzanoSpecial(TEXT("family_eliminacao_total"));
const FName RatoSpecial(TEXT("family_brutamonte_da_rua"));
const FName ConsigliereSpecial(TEXT("family_jurado_de_morte"));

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
            TEXT("Roster10=true ManaSpecials=true ManaAutoSpecial10=true ")
            TEXT("MarkedProducersConsumers=true MarkedTimedExpiry=true ")
            TEXT("ShieldStrip=true PartialDefenseIgnore=true DonTimedMana=true ")
            TEXT("EsattoreTransfer=true EsattoreFortuneEvent=true ")
            TEXT("ContabileEffectiveFortune=true GuardaShieldTaunt=true ")
            TEXT("ExecutorLowestAbsoluteMove=true RatteoThreeHitsOnce=true ")
            TEXT("ProvenzanoMarked=true RatoPushMark=true ")
            TEXT("ConsigliereDeterministic=true RoundCleanup=true");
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
    Action.ActionId = TEXT("phase6d1_dummy_action");
    Action.DisplayName = TEXT("Phase 6D-1 Dummy Action");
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
            TEXT("PowerfulFamilyV2IsolatedCombat"));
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
        const FGuid Guid(0x6D100000 | StableId, 0, 0, StableId);
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
            Card.UnitVariant, 1, 1, Card.VisualId, Card.Ability, Guid,
            Card.CardId);
        Unit->ConfigureGameplayV2Ownership(OwnerPlayerIndex,
            ENSDeckTheme::PowerfulFamily);
        Unit->SetCombatRandomSeedForTest(static_cast<int32>(StableId + 1));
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
        const FGuid Guid(0x6D1D0000 | StableId, 0, 0, StableId);
        const FName CardId(*FString::Printf(TEXT("phase6d1_dummy_%u"), StableId));
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
            1, 1, 1, NAME_None, ENSCardAbility::None, Guid, CardId);
        Unit->ConfigureGameplayV2Ownership(OwnerPlayerIndex,
            Team == ENSBoardUnitTeam::Player ? ENSDeckTheme::PowerfulFamily
                : ENSDeckTheme::LandsOfPharaoh);
        const FNSWarriorStatsV2 Stats = MakeDummyStats(MaxHealth, Defense);
        if (!Unit->ConfigureCombatV2ForTest(Stats, MakeDummyAction(),
            ENSWarriorRole::Tank))
        {
            Unit->Destroy();
            return nullptr;
        }
        Unit->SetCombatRandomSeedForTest(static_cast<int32>(StableId + 1));
        Combat->RegisterUnit(Unit);
        Units.Add(Unit);
        return Unit;
    }

    void StartCombat()
    {
        if (Combat) Combat->StartCombat();
    }

    void StopAndPrepare()
    {
        if (Combat) Combat->StopCombatAndPrepare();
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

const FNSCardDefinition* FindBySpecial(const UNSCardCatalogSubsystem& Catalog,
    const FName SpecialId)
{
    TArray<const FNSCardDefinition*> Cards;
    Catalog.GetCardsForDeck(ENSDeckTheme::PowerfulFamily, Cards, true);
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
    return NSGameplayV2SpecialAbilityStrategies::MakeStrategyForDefinition(Definition);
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

ANSBoardUnit* SelectDirect(const FNSPrototypeSpecialDefinition& Definition,
    ANSBoardUnit& Caster)
{
    const TSharedRef<INSGameplayV2SpecialAbilityStrategy> Strategy =
        MakeStrategy(Definition);
    FNSGameplayV2SpecialExecutionRequest Request;
    Request.Caster = &Caster;
    Request.Definition = &Definition;
    Request.ScaledValue = Definition.BaseValue;
    Request.PowerContext.Scalar = 1.0f;
    return Strategy->CanExecute(Request) ? Strategy->SelectTarget(Request) : nullptr;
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

bool PrepareFixture(UWorld* World, FFixture& Fixture, FChecks& Checks,
    const FString& Label)
{
    FString Failure;
    const bool bReady = Fixture.Initialize(Failure);
    Checks.Expect(bReady, FString::Printf(TEXT("%s fixture: %s"), *Label,
        *Failure));
    return bReady;
}

void TestRoster(UWorld* World, FChecks& Checks)
{
    UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    Checks.Expect(Catalog && Catalog->IsCatalogValid(), TEXT("catalog valid"));
    if (!Catalog) return;

    TArray<const FNSCardDefinition*> Cards;
    Catalog->GetCardsForDeck(ENSDeckTheme::PowerfulFamily, Cards, true);
    Checks.Expect(Cards.Num() == 10, TEXT("Powerful Family active roster exactly 10"));
    TSet<FName> CardIds;
    TSet<FName> VisualIds;
    TSet<FName> SpecialIds;
    for (const FNSCardDefinition* Card : Cards)
    {
        Checks.Expect(Card != nullptr, TEXT("roster entry exists"));
        if (!Card) continue;
        CardIds.Add(Card->CardId);
        VisualIds.Add(Card->VisualId);
        SpecialIds.Add(Card->SpecialV2.SpecialId);
        Checks.Expect(Card->Deck == ENSDeckTheme::PowerfulFamily &&
            Card->Availability == ENSCardAvailability::Active,
            FString::Printf(TEXT("%s active family ownership"),
                *Card->CardId.ToString()));
        Checks.Expect(Card->CombatDesignVersion ==
            ENSCombatDesignVersion::ModularV2 && Card->bHasGameplayV2Special,
            FString::Printf(TEXT("%s Gameplay V2 enabled"),
                *Card->CardId.ToString()));
        Checks.Expect(Card->ManaV2.IsValid() &&
            FMath::IsNearlyEqual(Card->ManaV2.MaxMana, 100.0f) &&
            FMath::IsNearlyEqual(Card->ManaV2.SpecialCost, 100.0f),
            FString::Printf(TEXT("%s canonical Mana"), *Card->CardId.ToString()));
        Checks.Expect(Card->SpecialV2.IsValid() &&
            NSPowerfulFamilySpecialStrategies::IsRegistered(
                Card->SpecialV2.SpecialId),
            FString::Printf(TEXT("%s registered valid special"),
                *Card->CardId.ToString()));
    }
    Checks.Expect(CardIds.Num() == 10, TEXT("ten unique CardIds"));
    Checks.Expect(VisualIds.Num() == 10, TEXT("ten unique VisualIds"));
    const TSet<FName> ExpectedCardIds = {
        TEXT("powerful_family_caporegime"), TEXT("powerful_family_don"),
        TEXT("powerful_family_loan_shark"), TEXT("powerful_family_accountant"),
        TEXT("powerful_family_bodyguard"), TEXT("powerful_family_executor"),
        TEXT("powerful_family_gunslinger"), TEXT("powerful_family_dock_gunner"),
        TEXT("powerful_family_alley_brawler"),
        TEXT("powerful_family_consigliere")
    };
    bool bExactCardIds = CardIds.Num() == ExpectedCardIds.Num();
    for (const FName Expected : ExpectedCardIds)
        bExactCardIds &= CardIds.Contains(Expected);
    Checks.Expect(bExactCardIds, TEXT("exact ten Phase 6D-1 CardIds"));
    const TSet<FName> ExpectedSpecials = {
        CapoSpecial, DonSpecial, EsattoreSpecial, ContabileSpecial, GuardaSpecial,
        ExecutorSpecial, RatteoSpecial, ProvenzanoSpecial, RatoSpecial,
        ConsigliereSpecial
    };
    bool bExactSpecialIds = SpecialIds.Num() == ExpectedSpecials.Num();
    for (const FName Expected : ExpectedSpecials)
        bExactSpecialIds &= SpecialIds.Contains(Expected);
    Checks.Expect(bExactSpecialIds, TEXT("exact ten Phase 6D-1 special IDs"));
    Checks.Expect(!NSPowerfulFamilySpecialStrategies::IsRegistered(
        TEXT("family_unregistered_fixture")),
        TEXT("unknown Powerful Family special rejected by closed registry"));

    for (const FName Producer : { EsattoreSpecial, RatoSpecial,
        ConsigliereSpecial })
    {
        const FNSCardDefinition* Card = FindBySpecial(*Catalog, Producer);
        Checks.Expect(Card && Card->SpecialV2.StatusEffectIds.Contains(
            TEXT("marked")), FString::Printf(TEXT("%s produces Marked"),
                *Producer.ToString()));
    }
    for (const FName Consumer : { ExecutorSpecial, ProvenzanoSpecial })
    {
        const FNSCardDefinition* Card = FindBySpecial(*Catalog, Consumer);
        Checks.Expect(Card && Card->SpecialV2.GetParameter(
            TEXT("marked_damage_multiplier"), 1.0f) > 1.0f,
            FString::Printf(TEXT("%s consumes Marked"), *Consumer.ToString()));
    }
}

void TestCapoAndDon(UWorld* World, FChecks& Checks)
{
    FFixture Fixture(World);
    if (!PrepareFixture(World, Fixture, Checks, TEXT("Capo/Don"))) return;
    const FNSCardDefinition* Capo = FindBySpecial(*Fixture.Catalog, CapoSpecial);
    const FNSCardDefinition* Don = FindBySpecial(*Fixture.Catalog, DonSpecial);
    Checks.Expect(Capo && Don, TEXT("Capo and Don definitions"));
    if (!Capo || !Don) return;

    ANSBoardUnit* CapoUnit = Fixture.SpawnCard(*Capo, ENSBoardUnitTeam::Player,
        0, 2, 2, 1);
    ANSBoardUnit* Shielded = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
        1, 2, 4, 2, 5000.0f, 0.45f);
    ANSBoardUnit* DonUnit = Fixture.SpawnCard(*Don, ENSBoardUnitTeam::Player,
        0, 5, 2, 3);
    ANSBoardUnit* Ally = Fixture.SpawnDummy(ENSBoardUnitTeam::Player,
        0, 5, 3, 4);
    ANSBoardUnit* DefendedNoIgnore = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
        1, 2, 5, 5, 5000.0f, 0.45f);
    ANSBoardUnit* DefendedFullIgnore = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
        1, 2, 6, 6, 5000.0f, 0.45f);
    Checks.Expect(CapoUnit && Shielded && DonUnit && Ally && DefendedNoIgnore &&
        DefendedFullIgnore,
        TEXT("Capo/Don units spawned"));
    if (!CapoUnit || !Shielded || !DonUnit || !Ally || !DefendedNoIgnore ||
        !DefendedFullIgnore) return;
    Fixture.StartCombat();

    Shielded->ApplyShield(75.0f);
    const float HealthBefore = Shielded->GetHealth();
    FNSPrototypeSpecialDefinition CapoNoCrit = Capo->SpecialV2;
    CapoNoCrit.bCanCritical = false;
    Checks.Expect(ExecuteDirect(CapoNoCrit, *CapoUnit, *Shielded) > 75.0f,
        TEXT("Capo special applies strip plus damage"));
    Checks.Near(Shielded->GetShield(), 0.0f, TEXT("Capo strips current Shield"));
    const float PartialIgnoreDamage = HealthBefore - Shielded->GetHealth();
    Checks.Expect(PartialIgnoreDamage > 0.0f,
        TEXT("Capo damages Health after Shield strip"));
    const float ConfiguredDefenseIgnore = CapoNoCrit.GetParameter(
        TEXT("defense_ignore_fraction"));
    Checks.Expect(ConfiguredDefenseIgnore > 0.0f &&
        ConfiguredDefenseIgnore < 1.0f,
        TEXT("Capo DefenseIgnore tuning is strictly partial"));
    const float NoIgnoreDamage = CapoUnit->DealGameplayV2SpecialDamage(
        DefendedNoIgnore, CapoNoCrit.BaseValue, false, 0.0f);
    const float FullIgnoreDamage = CapoUnit->DealGameplayV2SpecialDamage(
        DefendedFullIgnore, CapoNoCrit.BaseValue, false, 1.0f);
    Checks.Expect(PartialIgnoreDamage > NoIgnoreDamage + KINDA_SMALL_NUMBER &&
        PartialIgnoreDamage < FullIgnoreDamage - KINDA_SMALL_NUMBER,
        TEXT("Capo special ignores some Defense but not all Defense"));

    const float AttackBefore = Ally->GetResolvedGameplayV2Attribute(
        ENSGameplayV2Attribute::Attack);
    const float SpeedBefore = Ally->GetResolvedGameplayV2Attribute(
        ENSGameplayV2Attribute::AttackSpeed);
    const FName DonSource(*FString::Printf(TEXT("%s_%s"),
        *Don->SpecialV2.SpecialId.ToString(),
        *DonUnit->GetSourceCardInstanceId().ToString(EGuidFormats::Digits)));
    Checks.Expect(SelectDirect(Don->SpecialV2, *DonUnit) == Ally,
        TEXT("Don selects nearest ally"));
    Checks.Expect(ExecuteDirect(Don->SpecialV2, *DonUnit, *Ally) > 0.0f,
        TEXT("Don special confirmed effect"));
    Checks.Expect(Ally->GetResolvedGameplayV2Attribute(
        ENSGameplayV2Attribute::Attack) > AttackBefore &&
        Ally->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::AttackSpeed) > SpeedBefore,
        TEXT("Don timed stat modifier active"));
    Checks.Expect(Ally->GetGameplayV2StatModifierSources().Contains(DonSource),
        TEXT("Don named stat source present"));
    UNSManaComponent* AllyMana = Ally->GetManaComponent();
    Checks.Expect(AllyMana && AllyMana->HasManaGenerationModifier(DonSource),
        TEXT("Don named Mana modifier present"));
    if (AllyMana)
    {
        const float BaseGain = AllyMana->GetManaConfig().ManaOnAttack;
        AllyMana->NotifyBasicAttackApplied(1.0f);
        Checks.Near(AllyMana->GetCurrentMana(), BaseGain *
            Don->SpecialV2.GetParameter(TEXT("mana_generation_multiplier"), 1.0f),
            TEXT("Don accelerates real Mana generation"));
    }
    const float Duration = Don->SpecialV2.GetParameter(TEXT("duration"), 4.0f);
    Ally->Tick(Duration + 0.10f);
    Checks.Expect(!Ally->GetGameplayV2StatModifierSources().Contains(DonSource),
        TEXT("Don timed stats expire"));
    Checks.Expect(!AllyMana || !AllyMana->HasManaGenerationModifier(DonSource),
        TEXT("Don timed Mana modifier expires"));
    Checks.Near(Ally->GetResolvedGameplayV2Attribute(
        ENSGameplayV2Attribute::Attack), AttackBefore,
        TEXT("Don expiration restores Attack"));
}

void TestGuardaAndConsigliere(UWorld* World, FChecks& Checks)
{
    FFixture Fixture(World);
    if (!PrepareFixture(World, Fixture, Checks, TEXT("Guarda/Consigliere"))) return;
    const FNSCardDefinition* Guarda = FindBySpecial(*Fixture.Catalog, GuardaSpecial);
    const FNSCardDefinition* Consigliere = FindBySpecial(*Fixture.Catalog,
        ConsigliereSpecial);
    Checks.Expect(Guarda && Consigliere, TEXT("Guarda and Consigliere definitions"));
    if (!Guarda || !Consigliere) return;

    ANSBoardUnit* Guard = Fixture.SpawnCard(*Guarda, ENSBoardUnitTeam::Player,
        0, 3, 3, 10);
    ANSBoardUnit* Adviser = Fixture.SpawnCard(*Consigliere,
        ENSBoardUnitTeam::Player, 0, 1, 1, 11);
    ANSBoardUnit* NearEnemy = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
        1, 3, 5, 12, 4000.0f);
    ANSBoardUnit* FarEnemy = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
        1, 7, 9, 13, 3000.0f);
    ANSBoardUnit* HighTieFirst = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
        1, 1, 4, 14, 6000.0f);
    ANSBoardUnit* HighTieSecond = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
        1, 2, 4, 15, 6000.0f);
    Checks.Expect(Guard && Adviser && NearEnemy && FarEnemy && HighTieFirst &&
        HighTieSecond, TEXT("Guarda/Consigliere units spawned"));
    if (!Guard || !Adviser || !NearEnemy || !FarEnemy || !HighTieFirst ||
        !HighTieSecond) return;
    Fixture.StartCombat();

    Checks.Expect(SelectDirect(Guarda->SpecialV2, *Guard) == Guard,
        TEXT("Guarda targets self"));
    Checks.Expect(ExecuteDirect(Guarda->SpecialV2, *Guard, *Guard) > 0.0f,
        TEXT("Guarda special applies"));
    Checks.Expect(Guard->GetShield() > 0.0f && Guard->GetStatusEffectComponent()->
        HasStatus(ENSStatusEffectType::Shield), TEXT("Guarda gains Shield"));
    Checks.Expect(NearEnemy->GetStatusEffectComponent()->GetValidTauntSource() == Guard,
        TEXT("eligible nearby enemy Taunted by Guarda"));
    Checks.Expect(FarEnemy->GetStatusEffectComponent()->GetValidTauntSource() == nullptr,
        TEXT("out-of-radius enemy not Taunted"));

    Checks.Expect(Consigliere->SpecialV2.TargetPolicy ==
        ENSGameplayV2SpecialTargetPolicy::HighestHealthEnemy,
        TEXT("Consigliere provisional policy explicit"));
    ANSBoardUnit* SelectedFirst = SelectDirect(Consigliere->SpecialV2, *Adviser);
    ANSBoardUnit* SelectedSecond = SelectDirect(Consigliere->SpecialV2, *Adviser);
    Checks.Expect(SelectedFirst == HighTieFirst && SelectedSecond == HighTieFirst,
        TEXT("Consigliere highest-health tie uses stable GUID deterministically"));
    Checks.Expect(ExecuteDirect(Consigliere->SpecialV2, *Adviser,
        *HighTieFirst) > 0.0f && HighTieFirst->GetStatusEffectComponent()->IsMarked(),
        TEXT("Consigliere produces Marked"));
    Checks.Expect(ExecuteDirect(Consigliere->SpecialV2, *Adviser,
        *HighTieFirst) > 0.0f && CountStatus(*HighTieFirst,
            ENSStatusEffectType::Marked) == 1,
        TEXT("Marked refreshes without stacking"));

    UNSStatusEffectComponent* MarkedStatus =
        HighTieFirst->GetStatusEffectComponent();
    const FNSActiveStatusEffect* ActiveMarked = MarkedStatus
        ? MarkedStatus->GetActiveStatuses().FindByPredicate(
            [](const FNSActiveStatusEffect& Entry)
            {
                return Entry.EffectType == ENSStatusEffectType::Marked;
            })
        : nullptr;
    const float MarkedDuration = ActiveMarked
        ? ActiveMarked->RemainingDuration : 0.0f;
    Checks.Expect(MarkedDuration > 0.0f,
        TEXT("Marked exposes a positive finite duration"));
    if (MarkedStatus && MarkedDuration > 0.0f)
    {
        MarkedStatus->TickComponent(MarkedDuration + 0.10f,
            LEVELTICK_All, nullptr);
    }
    Checks.Expect(MarkedStatus && !MarkedStatus->IsMarked(),
        TEXT("Marked expires through the authoritative status clock"));
    Checks.Expect(ExecuteDirect(Consigliere->SpecialV2, *Adviser,
        *HighTieFirst) > 0.0f && MarkedStatus && MarkedStatus->IsMarked(),
        TEXT("Marked reapplied before round cleanup validation"));

    Fixture.StopAndPrepare();
    Checks.Expect(Guard->GetShield() == 0.0f &&
        !NearEnemy->GetStatusEffectComponent()->GetValidTauntSource() &&
        !HighTieFirst->GetStatusEffectComponent()->IsMarked(),
        TEXT("round cleanup removes Shield Taunt and Marked"));
    Fixture.StartCombat();
    Checks.Expect(!HighTieFirst->GetStatusEffectComponent()->IsMarked() &&
        Guard->GetManaComponent()->GetCurrentMana() == 0.0f,
        TEXT("second round starts clean"));
}

void TestExecutorAndProvenzano(UWorld* World, FChecks& Checks)
{
    FFixture Fixture(World);
    if (!PrepareFixture(World, Fixture, Checks,
        TEXT("Executor/Provenzano"))) return;
    const FNSCardDefinition* Executor = FindBySpecial(*Fixture.Catalog,
        ExecutorSpecial);
    const FNSCardDefinition* Provenzano = FindBySpecial(*Fixture.Catalog,
        ProvenzanoSpecial);
    Checks.Expect(Executor && Provenzano,
        TEXT("Executor and Provenzano definitions"));
    if (!Executor || !Provenzano) return;

    ANSBoardUnit* Killer = Fixture.SpawnCard(*Executor,
        ENSBoardUnitTeam::Player, 0, 3, 2, 20);
    ANSBoardUnit* Gunner = Fixture.SpawnCard(*Provenzano,
        ENSBoardUnitTeam::Player, 0, 5, 2, 21);
    ANSBoardUnit* Low = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
        1, 3, 5, 22, 5000.0f);
    ANSBoardUnit* Healthy = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
        1, 4, 5, 23, 12000.0f);
    ANSBoardUnit* PlainA = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
        1, 5, 5, 24, 5000.0f);
    ANSBoardUnit* MarkedA = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
        1, 6, 5, 25, 5000.0f);
    ANSBoardUnit* PlainB = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
        1, 6, 7, 26, 5000.0f);
    ANSBoardUnit* MarkedB = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
        1, 7, 7, 27, 5000.0f);
    Checks.Expect(Killer && Gunner && Low && Healthy && PlainA && MarkedA &&
        PlainB && MarkedB, TEXT("consumer units spawned"));
    if (!Killer || !Gunner || !Low || !Healthy || !PlainA || !MarkedA ||
        !PlainB || !MarkedB) return;
    Fixture.StartCombat();
    Low->ReceiveV2ActionDamage(2000.0f, Killer, false, 0.80f,
        ENSGameplayV2DamageKind::Other);
    Healthy->ReceiveV2ActionDamage(8000.0f, Killer, false, 0.80f,
        ENSGameplayV2DamageKind::Other);
    Checks.Expect(Low->GetHealth() < Healthy->GetHealth() &&
        Low->GetHealth() / Low->GetMaxHealth() >
            Healthy->GetHealth() / Healthy->GetMaxHealth(),
        TEXT("Executor fixture opposes absolute Health and Health ratio"));
    Checks.Expect(SelectDirect(Executor->SpecialV2, *Killer) == Low,
        TEXT("Executor selects lowest absolute Health, not lowest ratio"));
    const FVector2D ExecutorStart(Killer->GetVisualColumn(), Killer->GetVisualRow());
    FNSPrototypeSpecialDefinition ExecutorNoCrit = Executor->SpecialV2;
    ExecutorNoCrit.bCanCritical = false;
    Checks.Expect(ExecuteDirect(ExecutorNoCrit, *Killer, *Low) > 0.0f,
        TEXT("Executor special applies"));
    Checks.Expect(Killer->IsUnderForcedMovement(),
        TEXT("Executor jump uses forced movement"));
    Killer->Tick(0.20f);
    const FVector2D ExecutorEnd(Killer->GetVisualColumn(), Killer->GetVisualRow());
    Checks.Expect(!ExecutorStart.Equals(ExecutorEnd, 0.01f) &&
        ExecutorEnd.X >= 0.0f && ExecutorEnd.Y >= 0.0f,
        TEXT("Executor moves inside board bounds"));

    MarkedA->GetStatusEffectComponent()->ApplyStatusById(TEXT("marked"),
        Killer, Killer->GetSourceCardInstanceId());
    const float ExecutorPlain = ExecuteDirect(ExecutorNoCrit, *Killer, *PlainA);
    const float ExecutorMarked = ExecuteDirect(ExecutorNoCrit, *Killer, *MarkedA);
    Checks.Expect(ExecutorMarked > ExecutorPlain,
        TEXT("Executor consumes Marked for bonus damage"));

    MarkedB->GetStatusEffectComponent()->ApplyStatusById(TEXT("marked"),
        Gunner, Gunner->GetSourceCardInstanceId());
    FNSPrototypeSpecialDefinition ProvenzanoNoCrit = Provenzano->SpecialV2;
    ProvenzanoNoCrit.bCanCritical = false;
    const float ProvenzanoPlain = ExecuteDirect(ProvenzanoNoCrit, *Gunner, *PlainB);
    const float ProvenzanoMarked = ExecuteDirect(ProvenzanoNoCrit, *Gunner,
        *MarkedB);
    Checks.Expect(ProvenzanoMarked > ProvenzanoPlain,
        TEXT("Provenzano consumes Marked for burst bonus"));
    const FNSCardDefinition* Ratteo = FindBySpecial(*Fixture.Catalog,
        RatteoSpecial);
    Checks.Expect(Ratteo && Provenzano->SpecialV2.GetParameter(
        TEXT("hit_count")) != Ratteo->SpecialV2.GetParameter(TEXT("hit_count")),
        TEXT("Provenzano burst distinct from Ratteo"));
}

void TestRatteoAndRato(UWorld* World, FChecks& Checks)
{
    {
        FFixture Fixture(World);
        if (!PrepareFixture(World, Fixture, Checks, TEXT("Ratteo"))) return;
        const FNSCardDefinition* Ratteo = FindBySpecial(*Fixture.Catalog,
            RatteoSpecial);
        Checks.Expect(Ratteo != nullptr, TEXT("Ratteo definition"));
        if (!Ratteo) return;
        ANSBoardUnit* Shooter = Fixture.SpawnCard(*Ratteo,
            ENSBoardUnitTeam::Player, 0, 3, 2, 30);
        ANSBoardUnit* Target = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 5, 31, 5000.0f, 0.0f);
        Checks.Expect(Shooter && Target, TEXT("Ratteo units spawned"));
        if (!Shooter || !Target) return;
        FNSPrototypeSpecialDefinition NoCrit = Ratteo->SpecialV2;
        NoCrit.bCanCritical = false;
        UNSManaComponent* Mana = Shooter->GetManaComponent();
        Checks.Expect(Mana != nullptr, TEXT("Ratteo Mana component"));
        if (!Mana) return;
        Mana->Configure(Ratteo->ManaV2, NoCrit, MakeStrategy(NoCrit));
        int32 Confirmed = 0;
        float ConfirmedValue = 0.0f;
        Mana->OnSpecialConfirmed().AddLambda([&Confirmed, &ConfirmedValue](
            FName, ANSBoardUnit*, const float Value,
            const FNSGameplayV2SpecialPowerContext&)
        {
            ++Confirmed;
            ConfirmedValue = Value;
        });
        Fixture.StartCombat();
        const float HealthBefore = Target->GetHealth();
        Checks.Expect(Mana->AddManaForTest(100.0f),
            TEXT("Ratteo reaches full Mana"));
        const float Damage = HealthBefore - Target->GetHealth();
        Checks.Expect(Confirmed == 1 && ConfirmedValue > 0.0f,
            TEXT("Ratteo one confirmation per cast"));
        Checks.Near(Mana->GetCurrentMana(), 0.0f,
            TEXT("Ratteo confirmed cast consumes Mana once"));
        Checks.Near(Damage, NoCrit.BaseValue * 3.0f,
            TEXT("Ratteo deals exactly three deterministic hits"), 0.05f);
        Checks.Near(ConfirmedValue, Damage,
            TEXT("Ratteo reports multi-hit total"), 0.05f);
    }

    {
        FFixture Fixture(World);
        if (!PrepareFixture(World, Fixture, Checks, TEXT("Rato do Beco"))) return;
        const FNSCardDefinition* Rato = FindBySpecial(*Fixture.Catalog, RatoSpecial);
        Checks.Expect(Rato != nullptr, TEXT("Rato do Beco definition"));
        if (!Rato) return;
        ANSBoardUnit* Brawler = Fixture.SpawnCard(*Rato,
            ENSBoardUnitTeam::Player, 0, 4, 2, 32);
        ANSBoardUnit* Impact = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 4, 5, 33, 5000.0f);
        ANSBoardUnit* Neighbor = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 5, 5, 34, 5000.0f);
        Checks.Expect(Brawler && Impact && Neighbor,
            TEXT("Rato do Beco units spawned"));
        if (!Brawler || !Impact || !Neighbor) return;
        Fixture.StartCombat();
        const FVector2D Before(Impact->GetVisualColumn(), Impact->GetVisualRow());
        FNSPrototypeSpecialDefinition NoCrit = Rato->SpecialV2;
        NoCrit.bCanCritical = false;
        Checks.Expect(ExecuteDirect(NoCrit, *Brawler, *Impact) > 0.0f,
            TEXT("Rato charge special applies"));
        Checks.Expect(Brawler->IsUnderForcedMovement(),
            TEXT("Rato charge moves caster"));
        Checks.Expect(Impact->IsUnderForcedMovement() &&
            Neighbor->IsUnderForcedMovement(), TEXT("Rato pushes impact group"));
        Checks.Expect(Impact->GetStatusEffectComponent()->IsMarked() &&
            Neighbor->GetStatusEffectComponent()->IsMarked(),
            TEXT("Rato produces Marked on impact group"));
        Impact->Tick(0.21f);
        const FVector2D After(Impact->GetVisualColumn(), Impact->GetVisualRow());
        Checks.Expect(!Before.Equals(After, 0.01f),
            TEXT("Rato push changes board-space position"));
    }
}

void TestContabile(UWorld* World, FChecks& Checks)
{
    FFixture Fixture(World);
    if (!PrepareFixture(World, Fixture, Checks, TEXT("Contabile"))) return;
    const FNSCardDefinition* Contabile = FindBySpecial(*Fixture.Catalog,
        ContabileSpecial);
    ANSBoardGameMode* GameMode = World
        ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSGameplayV2CoordinatorComponent* Coordinator = GameMode
        ? GameMode->GetGameplayV2Coordinator() : nullptr;
    Checks.Expect(Contabile && GameMode && Coordinator,
        TEXT("Contabile runtime economy prerequisites"));
    if (!Contabile || !GameMode || !Coordinator) return;

    const int32 PlayerIndex = 0;
    const int32 RealGold = GameMode->GetGameplayGold(PlayerIndex);
    Coordinator->RegisterPlayer(PlayerIndex, ENSDeckTheme::PowerfulFamily,
        RealGold);
    Coordinator->BeginPreparation(1);
    Coordinator->BeginCombat(1);
    ANSBoardUnit* Accountant = Fixture.SpawnCard(*Contabile,
        ENSBoardUnitTeam::Player, PlayerIndex, 3, 3, 40);
    Checks.Expect(Accountant != nullptr, TEXT("Contabile spawned"));
    if (!Accountant) return;
    Fixture.StartCombat();

    const FNSGameplayV2FactionDebugSnapshot Before =
        Coordinator->GetDebugSnapshot(PlayerIndex);
    Checks.Expect(ExecuteDirect(Contabile->SpecialV2, *Accountant,
        *Accountant) > 0.0f, TEXT("Contabile temporary Fortune effect applies"));
    const FNSGameplayV2FactionDebugSnapshot Active =
        Coordinator->GetDebugSnapshot(PlayerIndex);
    const int32 ExpectedTemporary = FMath::RoundToInt(
        Contabile->SpecialV2.GetParameter(TEXT("temporary_fortune_gold_bonus")));
    Checks.Expect(Active.RealGold == RealGold && Active.Gold == RealGold,
        TEXT("Contabile never mutates spendable Gold"));
    Checks.Expect(Active.TemporaryFortuneGoldBonus == ExpectedTemporary &&
        Active.EffectiveGoldForFortune == RealGold + ExpectedTemporary,
        TEXT("Contabile exposes real temporary effective Gold"));
    Checks.Near(Active.FortuneScalar, Coordinator->EvaluateFortuneScalarForTest(
        RealGold + ExpectedTemporary), TEXT("Fortune reads effective Gold"));
    Checks.Expect(Active.FortuneScalar >= Before.FortuneScalar,
        TEXT("temporary Gold affects only Fortune scalar"));
    Coordinator->AdvanceTemporaryFortuneBonusesForTest(
        Contabile->SpecialV2.GetParameter(TEXT("duration"), 5.0f) + 0.10f);
    const FNSGameplayV2FactionDebugSnapshot Expired =
        Coordinator->GetDebugSnapshot(PlayerIndex);
    Checks.Expect(Expired.RealGold == RealGold &&
        Expired.TemporaryFortuneGoldBonus == 0 &&
        Expired.EffectiveGoldForFortune == RealGold,
        TEXT("Contabile temporary Gold expires cleanly"));
    Coordinator->EndCombat();
}

void TestEsattore(UWorld* World, FChecks& Checks)
{
    FFixture Fixture(World);
    if (!PrepareFixture(World, Fixture, Checks, TEXT("Esattore"))) return;
    const FNSCardDefinition* Esattore = FindBySpecial(*Fixture.Catalog,
        EsattoreSpecial);
    ANSBoardGameMode* GameMode = World
        ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSGameplayV2CoordinatorComponent* Coordinator = GameMode
        ? GameMode->GetGameplayV2Coordinator() : nullptr;
    Checks.Expect(Esattore && GameMode && Coordinator,
        TEXT("Esattore runtime economy prerequisites"));
    if (!Esattore || !GameMode || !Coordinator) return;

    // Headless automation normally starts at DeckSelection. Enter the same public
    // match flow used by the player so bot wallets exist; never seed fake Gold.
    if (!GameMode->GetBotBoardState(1))
    {
        Checks.Expect(GameMode->StartMatchWithSelectedDeck(
            ENSDeckTheme::PowerfulFamily),
            TEXT("Esattore initializes real match wallets through public flow"));
    }

    // The real match owns the wallets. Probe a live opponent with a reversible
    // one-Gold transaction, then restore it before exercising the special.
    int32 OtherPlayer = INDEX_NONE;
    const int32 LocalBeforeProbe = GameMode->GetGameplayGold(0);
    for (int32 Candidate = 1; Candidate <= 7 && OtherPlayer == INDEX_NONE;
        ++Candidate)
    {
        FString Reason;
        if (LocalBeforeProbe > 0 && GameMode->TryTransferGameplayGold(0,
            Candidate, 1, Reason))
        {
            FString RestoreReason;
            if (GameMode->TryTransferGameplayGold(Candidate, 0, 1,
                RestoreReason)) OtherPlayer = Candidate;
        }
    }
    Checks.Expect(OtherPlayer != INDEX_NONE,
        TEXT("Esattore found reversible authoritative wallets"));
    if (OtherPlayer == INDEX_NONE) return;

    ANSBoardUnit* Collector = Fixture.SpawnCard(*Esattore,
        ENSBoardUnitTeam::Enemy, OtherPlayer, 3, 5, 50);
    ANSBoardUnit* Debtor = Fixture.SpawnDummy(ENSBoardUnitTeam::Player,
        0, 3, 3, 51, 5000.0f);
    Checks.Expect(Collector && Debtor, TEXT("Esattore units spawned"));
    if (!Collector || !Debtor) return;
    Fixture.StartCombat();

    const int32 DebtorBefore = GameMode->GetGameplayGold(0);
    const int32 CollectorBefore = GameMode->GetGameplayGold(OtherPlayer);
    Coordinator->RegisterPlayer(0, ENSDeckTheme::PowerfulFamily, DebtorBefore);
    const FNSGameplayV2FactionDebugSnapshot FortuneBefore =
        Coordinator->GetDebugSnapshot(0);
    int32 DebtorFortuneEvents = 0;
    const FDelegateHandle FortuneEventHandle =
        Coordinator->OnFactionEvent().AddLambda(
            [&DebtorFortuneEvents](const FNSGameplayV2FactionEvent& Event)
            {
                if (Event.Type == ENSGameplayV2FactionEventType::FortuneChanged &&
                    Event.PlayerIndex == 0)
                {
                    ++DebtorFortuneEvents;
                }
            });
    FNSPrototypeSpecialDefinition NoCrit = Esattore->SpecialV2;
    NoCrit.bCanCritical = false;
    const bool bExtortionApplied =
        ExecuteDirect(NoCrit, *Collector, *Debtor) > 0.0f;
    const FNSGameplayV2FactionDebugSnapshot FortuneAfter =
        Coordinator->GetDebugSnapshot(0);
    Coordinator->OnFactionEvent().Remove(FortuneEventHandle);
    Checks.Expect(bExtortionApplied,
        TEXT("Esattore damage/mark/transfer effect applies"));
    Checks.Expect(Debtor->GetStatusEffectComponent()->IsMarked(),
        TEXT("Esattore produces Marked"));
    Checks.Expect(GameMode->GetGameplayGold(0) == DebtorBefore - 1 &&
        GameMode->GetGameplayGold(OtherPlayer) == CollectorBefore + 1,
        TEXT("Esattore transfers exactly one real Gold"));
    Checks.Expect(DebtorFortuneEvents == 1 &&
        FortuneAfter.Revision > FortuneBefore.Revision,
        TEXT("Esattore transfer emits one official debtor Fortune event"));
    Checks.Expect(FortuneAfter.RealGold == DebtorBefore - 1 &&
        FortuneAfter.EffectiveGoldForFortune ==
            FortuneAfter.RealGold + FortuneAfter.TemporaryFortuneGoldBonus,
        TEXT("Esattore official Gold event refreshes Fortune snapshot"));
    Checks.Near(FortuneAfter.FortuneScalar,
        Coordinator->EvaluateFortuneScalarForTest(
            FortuneAfter.EffectiveGoldForFortune),
        TEXT("Esattore Fortune scalar recalculated from effective Gold"));
    FString RestoreReason;
    Checks.Expect(GameMode->TryTransferGameplayGold(OtherPlayer, 0, 1,
        RestoreReason), TEXT("Esattore successful transfer restored"));

    const int32 DrainAmount = GameMode->GetGameplayGold(0);
    FString DrainReason;
    Checks.Expect(DrainAmount > 0 && GameMode->TryTransferGameplayGold(0,
        OtherPlayer, DrainAmount, DrainReason),
        TEXT("Esattore zero-wallet setup uses official transfer"));
    const int32 RecipientBeforeEmpty = GameMode->GetGameplayGold(OtherPlayer);
    Checks.Expect(ExecuteDirect(NoCrit, *Collector, *Debtor) > 0.0f,
        TEXT("Esattore combat effect remains valid with empty wallet"));
    Checks.Expect(GameMode->GetGameplayGold(0) == 0 &&
        GameMode->GetGameplayGold(OtherPlayer) == RecipientBeforeEmpty,
        TEXT("Esattore never makes Gold negative"));
    FString FinalRestoreReason;
    Checks.Expect(GameMode->TryTransferGameplayGold(OtherPlayer, 0,
        DrainAmount, FinalRestoreReason),
        TEXT("Esattore empty-wallet setup restored"));
    Checks.Expect(GameMode->GetGameplayGold(0) == DebtorBefore &&
        GameMode->GetGameplayGold(OtherPlayer) == CollectorBefore,
        TEXT("Esattore test leaves wallets unchanged"));
}

void TestManaAutoSpecialForRoster(UWorld* World, FChecks& Checks)
{
    UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    ANSBoardGameMode* GameMode = World
        ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSGameplayV2CoordinatorComponent* Coordinator = GameMode
        ? GameMode->GetGameplayV2Coordinator() : nullptr;
    Checks.Expect(Catalog && GameMode && Coordinator,
        TEXT("ten-warrior Mana auto-special prerequisites"));
    if (!Catalog || !GameMode || !Coordinator) return;

    TArray<const FNSCardDefinition*> Cards;
    Catalog->GetCardsForDeck(ENSDeckTheme::PowerfulFamily, Cards, true);
    Checks.Expect(Cards.Num() == 10,
        TEXT("ten-warrior Mana auto-special roster exactly 10"));
    Coordinator->RegisterPlayer(0, ENSDeckTheme::PowerfulFamily,
        GameMode->GetGameplayGold(0));
    Coordinator->BeginPreparation(91);
    Coordinator->BeginCombat(91);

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

        const uint32 StableBase = 100u + static_cast<uint32>(Index) * 3u;
        ANSBoardUnit* Caster = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 3, StableBase);
        ANSBoardUnit* Ally = Fixture.SpawnDummy(ENSBoardUnitTeam::Player,
            0, 4, 3, StableBase + 1u, 5000.0f);
        // The shared owner index deliberately makes Esattore's economy branch a
        // no-op here; its authoritative wallet transfer has a dedicated test.
        ANSBoardUnit* Enemy = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            0, 3, 4, StableBase + 2u, 5000.0f);
        Checks.Expect(Caster && Ally && Enemy,
            FString::Printf(TEXT("%s Mana actors spawned"), *Card->DisplayName));
        if (!Caster || !Ally || !Enemy) continue;

        UNSManaComponent* Mana = Caster->GetManaComponent();
        Checks.Expect(Mana != nullptr,
            FString::Printf(TEXT("%s Mana component exists"), *Card->DisplayName));
        if (!Mana) continue;
        Mana->Configure(Card->ManaV2, Card->SpecialV2,
            MakeStrategy(Card->SpecialV2));

        int32 ConfirmedCasts = 0;
        FName ConfirmedSpecialId;
        const FDelegateHandle ConfirmedHandle =
            Mana->OnSpecialConfirmed().AddLambda(
                [&ConfirmedCasts, &ConfirmedSpecialId](const FName SpecialId,
                    ANSBoardUnit*, const float AppliedValue,
                    const FNSGameplayV2SpecialPowerContext&)
                {
                    if (AppliedValue > 0.0f)
                    {
                        ++ConfirmedCasts;
                        ConfirmedSpecialId = SpecialId;
                    }
                });
        Fixture.StartCombat();
        const bool bManaAccepted = Mana->AddManaForTest(100.0f);
        Mana->OnSpecialConfirmed().Remove(ConfirmedHandle);

        Checks.Expect(bManaAccepted,
            FString::Printf(TEXT("%s accepts canonical full Mana"),
                *Card->DisplayName));
        Checks.Expect(ConfirmedCasts == 1 &&
            ConfirmedSpecialId == Card->SpecialV2.SpecialId,
            FString::Printf(TEXT("%s auto-confirms its registered special once"),
                *Card->DisplayName));
        Checks.Near(Mana->GetCurrentMana(), 0.0f,
            FString::Printf(TEXT("%s consumes Mana only after confirmation"),
                *Card->DisplayName));
    }

    Coordinator->EndCombat();
}
}

bool FNSPowerfulFamilyV2TestSuite::Run(UWorld* World, FString& OutDetails)
{
    FChecks Checks;
    if (!World || World->GetNetMode() == NM_Client)
    {
        Checks.Expect(false, TEXT("authoritative World unavailable"));
        return Checks.Finish(OutDetails);
    }

    TestRoster(World, Checks);
    TestCapoAndDon(World, Checks);
    TestGuardaAndConsigliere(World, Checks);
    TestExecutorAndProvenzano(World, Checks);
    TestRatteoAndRato(World, Checks);
    TestContabile(World, Checks);
    TestEsattore(World, Checks);
    TestManaAutoSpecialForRoster(World, Checks);
    return Checks.Finish(OutDetails);
}
