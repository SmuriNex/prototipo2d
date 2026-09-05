#include "Tests/NSSteamV2TestSuite.h"

#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSCombatDataSubsystem.h"
#include "Combat/NSStatusEffectComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"
#include "GameplayV2/NSManaComponent.h"
#include "GameplayV2/NSSpecialAbilityStrategy.h"
#include "GameplayV2/Steam/NSSteamSpecialStrategies.h"
#include "Tests/NSGameplayV2TestSuite.h"
#include "Units/NSBoardUnit.h"

namespace
{
const FName TeslaSpecial(TEXT("steam_descarga_multipla"));
const FName CoalSpecial(TEXT("steam_liberacao_de_vapor"));
const FName GuardSpecial(TEXT("steam_trem_louco"));
const FName SootSpecial(TEXT("steam_tampando_a_visao"));
const FName MedicSpecial(TEXT("steam_cura_industrial"));
const FName RifleSpecial(TEXT("steam_disparo_de_pressao"));
const FName MechanicSpecial(TEXT("steam_mini_robos"));
const FName BlissSpecial(TEXT("steam_torpedo_a_vapor"));
const FName HammerSpecial(TEXT("steam_esmagamento"));
const FName WorkerSpecial(TEXT("steam_regulando_velocidade"));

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
        const float Tolerance = 0.02f)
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
            TEXT("Roster10=true TeslaStrictChainLT2=true NoRepeat=true ")
            TEXT("CoalAoEBurn=true GuardChargePushStunImmunity=true ")
            TEXT("ImmunityBlocksControlNotDamage=true SootDamageBlind=true ")
            TEXT("MedicAlliesHealthScaleNoOverheal=true ")
            TEXT("RifleStunVulnerableCentralDamage=true ")
            TEXT("MechanicExactly2=true NonRosterSummonIsolation=true ")
            TEXT("SummonLevelHPAttackTargetCleanup=true ")
            TEXT("BlissDeterministicClusterAoEBurn=true HammerAoE=true ")
            TEXT("WorkerTimedModifierNoBaseMutation=true ")
            TEXT("PressureDeclarativeMagnitudeOnly=true ManaAutoSpecial10=true ")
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
    Stats.Attack = 20.0f;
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
    Action.ActionId = TEXT("phase6d3_dummy_action");
    Action.DisplayName = TEXT("Phase 6D-3 Dummy Action");
    Action.Description = TEXT("Deterministic isolated target action");
    Action.ActionType = ENSCombatActionType::Damage;
    Action.TargetType = ENSCombatTargetType::Enemy;
    Action.TargetPriority = ENSCombatTargetPriority::Nearest;
    Action.BaseValue = 20.0f;
    Action.Range = 10.0f;
    Action.ActionRateScale = 0.10f;
    Action.bCanCritical = false;
    return Action;
}

struct FFixture
{
    UWorld* World = nullptr;
    UNSCardCatalogSubsystem* Catalog = nullptr;
    TWeakObjectPtr<AActor> Owner;
    UNSCombatCoordinatorComponent* Combat = nullptr;
    UNSGameplayV2CoordinatorComponent* Gameplay = nullptr;
    TArray<TWeakObjectPtr<ANSBoardUnit>> Units;

    explicit FFixture(UWorld* InWorld) : World(InWorld) {}
    ~FFixture() { Cleanup(); }

    bool Initialize(FString& OutReason, const bool bWithGameplay = false)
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
            TEXT("SteamV2IsolatedCombat"));
        if (!Combat)
        {
            OutReason = TEXT("combat component construction failed");
            return false;
        }
        Harness->AddInstanceComponent(Combat);
        Combat->RegisterComponent();
        if (bWithGameplay)
        {
            Gameplay = NewObject<UNSGameplayV2CoordinatorComponent>(Harness,
                TEXT("SteamV2IsolatedGameplay"));
            if (!Gameplay)
            {
                OutReason = TEXT("gameplay component construction failed");
                return false;
            }
            Harness->AddInstanceComponent(Gameplay);
            Gameplay->RegisterComponent();
            Gameplay->BindCombatCoordinator(Combat);
        }
        return true;
    }

    ANSBoardUnit* SpawnCard(const FNSCardDefinition& Card,
        const ENSBoardUnitTeam Team, const int32 OwnerPlayerIndex,
        const int32 Row, const int32 Column, const uint32 StableId,
        const int32 Level = 1)
    {
        if (!World || !Combat) return nullptr;
        ANSBoardUnit* Unit = World->SpawnActor<ANSBoardUnit>();
        if (!Unit) return nullptr;
        const FGuid Guid(0x6D300000u | StableId, 0, 0, StableId);
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
            Card.UnitVariant, Level, 1, Card.VisualId, Card.Ability, Guid,
            Card.CardId);
        Unit->ConfigureGameplayV2Ownership(OwnerPlayerIndex,
            ENSDeckTheme::SteamAge);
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
        const FGuid Guid(0x6D3D0000u | StableId, 0, 0, StableId);
        const FName CardId(*FString::Printf(TEXT("phase6d3_dummy_%u"), StableId));
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
            1, 1, 1, NAME_None, ENSCardAbility::None, Guid, CardId);
        Unit->ConfigureGameplayV2Ownership(OwnerPlayerIndex,
            Team == ENSBoardUnitTeam::Player ? ENSDeckTheme::SteamAge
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
        if (Gameplay)
        {
            Gameplay->EndCombat();
            Gameplay->ResetMatch();
            Gameplay->DestroyComponent();
            Gameplay = nullptr;
        }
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

bool PrepareFixture(FFixture& Fixture, FChecks& Checks, const FString& Label,
    const bool bWithGameplay = false)
{
    FString Failure;
    const bool bReady = Fixture.Initialize(Failure, bWithGameplay);
    Checks.Expect(bReady, FString::Printf(TEXT("%s fixture: %s"), *Label,
        *Failure));
    return bReady;
}

const FNSCardDefinition* FindBySpecial(const UNSCardCatalogSubsystem& Catalog,
    const FName SpecialId)
{
    TArray<const FNSCardDefinition*> Cards;
    Catalog.GetCardsForDeck(ENSDeckTheme::SteamAge, Cards, true);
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

ANSBoardUnit* SelectDirect(const FNSPrototypeSpecialDefinition& Definition,
    ANSBoardUnit& Caster, const float PressureScalar = 1.0f)
{
    const TSharedRef<INSGameplayV2SpecialAbilityStrategy> Strategy =
        MakeStrategy(Definition);
    FNSGameplayV2SpecialExecutionRequest Request;
    Request.Caster = &Caster;
    Request.Definition = &Definition;
    Request.PowerContext.Scalar = PressureScalar;
    Request.ScaledValue = Definition.ScalePrimaryValue(PressureScalar);
    return Strategy->CanExecute(Request) ? Strategy->SelectTarget(Request) : nullptr;
}

float ExecuteDirect(const FNSPrototypeSpecialDefinition& Definition,
    ANSBoardUnit& Caster, ANSBoardUnit& Target,
    const float PressureScalar = 1.0f)
{
    const TSharedRef<INSGameplayV2SpecialAbilityStrategy> Strategy =
        MakeStrategy(Definition);
    FNSGameplayV2SpecialExecutionRequest Request;
    Request.Caster = &Caster;
    Request.Definition = &Definition;
    Request.PowerContext.SourceId = TEXT("steam_v2_pressure_test");
    Request.PowerContext.Scalar = PressureScalar;
    Request.ScaledValue = Definition.ScalePrimaryValue(PressureScalar);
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

float GetStatusRemaining(const ANSBoardUnit& Unit,
    const ENSStatusEffectType Type)
{
    const UNSStatusEffectComponent* Status = Unit.GetStatusEffectComponent();
    if (!Status) return 0.0f;
    const FNSActiveStatusEffect* Found = Status->GetActiveStatuses().FindByPredicate(
        [Type](const FNSActiveStatusEffect& Entry)
        {
            return Entry.EffectType == Type;
        });
    return Found ? Found->RemainingDuration : 0.0f;
}

void TestRoster(UWorld* World, FChecks& Checks)
{
    UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    UNSCombatDataSubsystem* CombatData = GameInstance
        ? GameInstance->GetSubsystem<UNSCombatDataSubsystem>() : nullptr;
    Checks.Expect(Catalog && Catalog->IsCatalogValid(), TEXT("Steam catalog valid"));
    if (!Catalog) return;

    TArray<const FNSCardDefinition*> Cards;
    Catalog->GetCardsForDeck(ENSDeckTheme::SteamAge, Cards, true);
    Checks.Expect(Cards.Num() == 10, TEXT("Steam active roster exactly 10"));
    TSet<FName> CardIds;
    TSet<FName> VisualIds;
    TSet<FName> SpecialIds;
    TMap<ENSWarriorRole, int32> PrimaryRoles;
    TMap<FName, ENSGameplayV2PowerScalingCategory> Scaling;
    for (const FNSCardDefinition* Card : Cards)
    {
        Checks.Expect(Card != nullptr, TEXT("Steam roster entry exists"));
        if (!Card) continue;
        CardIds.Add(Card->CardId);
        VisualIds.Add(Card->VisualId);
        SpecialIds.Add(Card->SpecialV2.SpecialId);
        PrimaryRoles.FindOrAdd(Card->PrimaryRole) += 1;
        Scaling.Add(Card->SpecialV2.SpecialId,
            Card->SpecialV2.PowerScalingCategory);
        Checks.Expect(Card->Deck == ENSDeckTheme::SteamAge &&
            Card->Availability == ENSCardAvailability::Active &&
            Card->Type == ENSCardType::Warrior &&
            Card->CombatDesignVersion == ENSCombatDesignVersion::ModularV2 &&
            Card->Ability == ENSCardAbility::None,
            FString::Printf(TEXT("%s is active Steam Gameplay V2 warrior"),
                *Card->CardId.ToString()));
        Checks.Expect(Card->WarriorStatsV2.IsValid() && Card->ActionV2.IsValid() &&
            Card->ManaV2.IsValid() && Card->SpecialV2.IsValid(),
            FString::Printf(TEXT("%s has valid stats/action/mana/special"),
                *Card->CardId.ToString()));
        Checks.Expect(Card->bHasGameplayV2Special &&
            NSSteamSpecialStrategies::IsRegistered(Card->SpecialV2.SpecialId) &&
            Card->SpecialV2.PowerScalingCategory !=
                ENSGameplayV2PowerScalingCategory::None,
            FString::Printf(TEXT("%s has closed strategy and Pressure category"),
                *Card->CardId.ToString()));
    }

    const TSet<FName> ExpectedCards = {
        TEXT("steam_tesla_conductor"), TEXT("steam_coal_colossus"),
        TEXT("steam_armored_guard"), TEXT("steam_soot_saboteur"),
        TEXT("steam_field_medic"), TEXT("steam_pressure_rifleman"),
        TEXT("steam_field_mechanic"), TEXT("steam_bliss"),
        TEXT("steam_pneumatic_hammer"), TEXT("steam_boiler_worker")
    };
    const TSet<FName> ExpectedSpecials = {
        TeslaSpecial, CoalSpecial, GuardSpecial, SootSpecial, MedicSpecial,
        RifleSpecial, MechanicSpecial, BlissSpecial, HammerSpecial, WorkerSpecial
    };
    bool bExactCards = CardIds.Num() == ExpectedCards.Num();
    for (const FName Id : ExpectedCards) bExactCards &= CardIds.Contains(Id);
    bool bExactSpecials = SpecialIds.Num() == ExpectedSpecials.Num();
    for (const FName Id : ExpectedSpecials) bExactSpecials &= SpecialIds.Contains(Id);
    Checks.Expect(bExactCards && bExactSpecials,
        TEXT("exact ten selected Steam CardIds and SpecialIds"));
    Checks.Expect(CardIds.Num() == 10 && VisualIds.Num() == 10,
        TEXT("ten unique Steam card and visual identities"));
    Checks.Expect(PrimaryRoles.FindRef(ENSWarriorRole::Assassin) == 2 &&
        PrimaryRoles.FindRef(ENSWarriorRole::Tank) == 3 &&
        PrimaryRoles.FindRef(ENSWarriorRole::Support) == 2 &&
        PrimaryRoles.FindRef(ENSWarriorRole::Marksman) == 2 &&
        PrimaryRoles.FindRef(ENSWarriorRole::Duelist) == 1,
        TEXT("Steam roles match approved roster including Hammer hybrid"));
    Checks.Expect(Scaling.FindRef(TeslaSpecial) ==
            ENSGameplayV2PowerScalingCategory::Damage &&
        Scaling.FindRef(GuardSpecial) ==
            ENSGameplayV2PowerScalingCategory::Duration &&
        Scaling.FindRef(MedicSpecial) ==
            ENSGameplayV2PowerScalingCategory::Heal &&
        Scaling.FindRef(MechanicSpecial) ==
            ENSGameplayV2PowerScalingCategory::SummonMagnitude &&
        Scaling.FindRef(WorkerSpecial) ==
            ENSGameplayV2PowerScalingCategory::BuffMagnitude,
        TEXT("Pressure categories are declarative and heterogeneous"));
    Checks.Expect(!NSSteamSpecialStrategies::IsRegistered(
        TEXT("steam_unregistered_fixture")),
        TEXT("unknown Steam special rejected by closed registry"));

    const FNSStatusEffectDefinition* Vulnerable = CombatData
        ? CombatData->FindStatusEffect(TEXT("vulnerable")) : nullptr;
    const FNSStatusEffectDefinition* Immunity = CombatData
        ? CombatData->FindStatusEffect(TEXT("immunity")) : nullptr;
    Checks.Expect(Vulnerable && !Vulnerable->bPositive &&
        Vulnerable->EffectType == ENSStatusEffectType::Vulnerable,
        TEXT("generic Vulnerable registered as negative status"));
    Checks.Expect(Immunity && Immunity->bPositive &&
        Immunity->EffectType == ENSStatusEffectType::Immunity,
        TEXT("generic Immunity registered as positive status"));
}

void TestTeslaAndCoal(UWorld* World, FChecks& Checks)
{
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Tesla"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, TeslaSpecial);
        Checks.Expect(Card != nullptr, TEXT("Tesla definition"));
        if (!Card) return;
        ANSBoardUnit* Tesla = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 0, 1);
        ANSBoardUnit* First = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 1, 2);
        ANSBoardUnit* Second = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 2, 3);
        ANSBoardUnit* Boundary = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 4, 4);
        Checks.Expect(Tesla && First && Second && Boundary,
            TEXT("Tesla chain actors spawned"));
        if (!Tesla || !First || !Second || !Boundary) return;
        Fixture.StartCombat();
        FNSPrototypeSpecialDefinition NoCrit = Card->SpecialV2;
        NoCrit.bCanCritical = false;
        Checks.Expect(SelectDirect(NoCrit, *Tesla, 1.5f) == First,
            TEXT("Tesla chain begins at nearest valid enemy"));
        const float FirstBefore = First->GetHealth();
        const float SecondBefore = Second->GetHealth();
        const float BoundaryBefore = Boundary->GetHealth();
        const float Applied = ExecuteDirect(NoCrit, *Tesla, *First, 1.5f);
        const float ExpectedHit = NoCrit.BaseValue * 1.5f;
        Checks.Near(FirstBefore - First->GetHealth(), ExpectedHit,
            TEXT("Tesla first target hit once with Pressure damage"));
        Checks.Near(SecondBefore - Second->GetHealth(), ExpectedHit,
            TEXT("Tesla chains when next distance is below two"));
        Checks.Near(BoundaryBefore - Boundary->GetHealth(), 0.0f,
            TEXT("Tesla never chains across distance equal to two"));
        Checks.Near(Applied, ExpectedHit * 2.0f,
            TEXT("Tesla result has no repeated target"));
    }

    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Tesla range"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, TeslaSpecial);
        if (!Card) return;
        ANSBoardUnit* Tesla = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 0, 5);
        ANSBoardUnit* OutOfRange = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 6, 6);
        Checks.Expect(Tesla && OutOfRange, TEXT("Tesla range actors spawned"));
        if (!Tesla || !OutOfRange) return;
        Fixture.StartCombat();
        Checks.Expect(SelectDirect(Card->SpecialV2, *Tesla) == nullptr,
            TEXT("Steam initial targeting rejects enemy beyond configured range"));
    }

    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Coal"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, CoalSpecial);
        Checks.Expect(Card != nullptr, TEXT("Coal definition"));
        if (!Card) return;
        ANSBoardUnit* Coal = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 3, 10);
        ANSBoardUnit* NearA = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 4, 11);
        ANSBoardUnit* NearB = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 5, 3, 12);
        ANSBoardUnit* Far = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 7, 13);
        Checks.Expect(Coal && NearA && NearB && Far, TEXT("Coal AoE actors spawned"));
        if (!Coal || !NearA || !NearB || !Far) return;
        Fixture.StartCombat();
        const float NearABefore = NearA->GetHealth();
        const float NearBBefore = NearB->GetHealth();
        const float FarBefore = Far->GetHealth();
        Checks.Expect(ExecuteDirect(Card->SpecialV2, *Coal, *Coal) > 0.0f,
            TEXT("Coal Steam release confirmed"));
        Checks.Expect(NearA->GetHealth() < NearABefore &&
            NearB->GetHealth() < NearBBefore &&
            FMath::IsNearlyEqual(Far->GetHealth(), FarBefore, 0.02f),
            TEXT("Coal damages only enemies inside configured area"));
        Checks.Expect(CountStatus(*NearA, ENSStatusEffectType::Burn) == 1 &&
            CountStatus(*NearB, ENSStatusEffectType::Burn) == 1 &&
            CountStatus(*Far, ENSStatusEffectType::Burn) == 0,
            TEXT("Coal applies generic Burn only inside area"));
    }
}

void TestGuardAndSoot(UWorld* World, FChecks& Checks)
{
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Guard"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, GuardSpecial);
        Checks.Expect(Card != nullptr, TEXT("Guard definition"));
        if (!Card) return;
        ANSBoardUnit* Guard = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 1, 20);
        ANSBoardUnit* Target = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 4, 21);
        ANSBoardUnit* Adjacent = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 4, 4, 22);
        Checks.Expect(Guard && Target && Adjacent, TEXT("Guard actors spawned"));
        if (!Guard || !Target || !Adjacent) return;
        Fixture.StartCombat();
        const float GuardHealthBefore = Guard->GetHealth();
        Checks.Expect(ExecuteDirect(Card->SpecialV2, *Guard, *Target, 1.5f) > 0.0f,
            TEXT("Guard Trem Louco confirmed"));
        Checks.Expect(Guard->IsUnderForcedMovement(),
            TEXT("Guard performs self-propelled charge"));
        Checks.Expect(Target->IsUnderForcedMovement() &&
            Adjacent->IsUnderForcedMovement(),
            TEXT("Guard pushes enemies in impact area"));
        Checks.Expect(CountStatus(*Target, ENSStatusEffectType::Stun) == 1 &&
            CountStatus(*Adjacent, ENSStatusEffectType::Stun) == 1,
            TEXT("Guard applies Stun in impact area"));
        Checks.Expect(CountStatus(*Guard, ENSStatusEffectType::Immunity) == 1,
            TEXT("Guard receives Immunity during charge"));
        Checks.Near(GetStatusRemaining(*Guard, ENSStatusEffectType::Immunity),
            Card->SpecialV2.GetParameter(TEXT("movement_duration")) +
                Card->SpecialV2.GetParameter(TEXT("immunity_duration")) * 1.5f,
            TEXT("Guard immunity covers charge plus Pressure-scaled post period"),
            0.05f);
        UNSStatusEffectComponent* GuardStatus = Guard->GetStatusEffectComponent();
        Checks.Expect(GuardStatus && !GuardStatus->ApplyStatusById(TEXT("blind"),
            Target, Target->GetSourceCardInstanceId()),
            TEXT("Immunity rejects hostile negative status"));
        Checks.Expect(!Guard->TryApplyHostileDisplacement(Target,
            FVector2D(-1.0f, 0.0f), 1.0f, 0.2f),
            TEXT("Immunity rejects hostile displacement"));
        const float Received = Guard->ReceiveV2ActionDamage(50.0f, Target,
            false, 0.80f, ENSGameplayV2DamageKind::Special);
        Checks.Expect(Received > 0.0f && Guard->GetHealth() < GuardHealthBefore,
            TEXT("Immunity does not make Guard invulnerable to damage"));

        Guard->EndAutoCombat();
        Guard->Tick(Card->SpecialV2.GetParameter(TEXT("movement_duration")) + 0.1f);
        if (GuardStatus)
            GuardStatus->TickComponent(
                Card->SpecialV2.GetParameter(TEXT("movement_duration")) +
                    Card->SpecialV2.GetParameter(TEXT("immunity_duration")) *
                        1.5f + 0.1f, LEVELTICK_All, nullptr);
        Checks.Expect(CountStatus(*Guard, ENSStatusEffectType::Immunity) == 0,
            TEXT("Guard post-charge Immunity expires"));
        Checks.Expect(GuardStatus && GuardStatus->ApplyStatusById(TEXT("blind"),
            Target, Target->GetSourceCardInstanceId()),
            TEXT("negative status works again after Immunity expires"));
        Checks.Expect(Guard->TryApplyHostileDisplacement(Target,
            FVector2D(-1.0f, 0.0f), 1.0f, 0.2f),
            TEXT("hostile displacement works again after Immunity expires"));
    }

    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Soot"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, SootSpecial);
        Checks.Expect(Card != nullptr, TEXT("Soot definition"));
        if (!Card) return;
        ANSBoardUnit* Soot = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 2, 30);
        ANSBoardUnit* Target = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 3, 31);
        Checks.Expect(Soot && Target, TEXT("Soot actors spawned"));
        if (!Soot || !Target) return;
        Fixture.StartCombat();
        const float Before = Target->GetHealth();
        Checks.Expect(ExecuteDirect(Card->SpecialV2, *Soot, *Target) > 0.0f,
            TEXT("Soot special confirmed"));
        Checks.Near(Before - Target->GetHealth(), Card->SpecialV2.BaseValue,
            TEXT("Soot applies configured small damage"));
        Checks.Expect(CountStatus(*Target, ENSStatusEffectType::Blind) == 1,
            TEXT("Soot applies generic Blind"));
    }
}

void TestMedicAndRifle(UWorld* World, FChecks& Checks)
{
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Medic"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, MedicSpecial);
        Checks.Expect(Card != nullptr, TEXT("Medic definition"));
        if (!Card) return;
        ANSBoardUnit* Medic = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 2, 40);
        ANSBoardUnit* Wounded = Fixture.SpawnDummy(ENSBoardUnitTeam::Player,
            0, 3, 3, 41);
        ANSBoardUnit* Healthy = Fixture.SpawnDummy(ENSBoardUnitTeam::Player,
            0, 4, 3, 42);
        ANSBoardUnit* Enemy = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 5, 43);
        Checks.Expect(Medic && Wounded && Healthy && Enemy,
            TEXT("Medic actors spawned"));
        if (!Medic || !Wounded || !Healthy || !Enemy) return;
        Fixture.StartCombat();
        Medic->ReceiveStatusDamage(200.0f, Enemy);
        Wounded->ReceiveStatusDamage(200.0f, Enemy);
        const float MedicBefore = Medic->GetHealth();
        const float WoundedBefore = Wounded->GetHealth();
        const float HealthyBefore = Healthy->GetHealth();
        const float ExpectedHeal = Medic->GetMaxHealth() *
            Card->SpecialV2.GetParameter(TEXT("self_max_health_ratio")) * 1.5f;
        Checks.Expect(ExecuteDirect(Card->SpecialV2, *Medic, *Medic, 1.5f) > 0.0f,
            TEXT("Medic Industrial Heal confirmed"));
        Checks.Near(Medic->GetHealth() - MedicBefore, ExpectedHeal,
            TEXT("Medic heals self from own MaxHealth with Pressure"));
        Checks.Near(Wounded->GetHealth() - WoundedBefore, ExpectedHeal,
            TEXT("Medic heals every living ally by same own-health scale"));
        Checks.Near(Healthy->GetHealth(), HealthyBefore,
            TEXT("Medic never overheals healthy ally"));
        Checks.Expect(Medic->GetHealth() <= Medic->GetMaxHealth() &&
            Wounded->GetHealth() <= Wounded->GetMaxHealth() &&
            Healthy->GetHealth() <= Healthy->GetMaxHealth(),
            TEXT("Medic healing respects central max-health clamp"));
    }

    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Rifle"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, RifleSpecial);
        Checks.Expect(Card != nullptr, TEXT("Rifle definition"));
        if (!Card) return;
        ANSBoardUnit* Rifle = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 2, 50);
        ANSBoardUnit* Target = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 4, 51);
        ANSBoardUnit* Baseline = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 4, 4, 52);
        Checks.Expect(Rifle && Target && Baseline, TEXT("Rifle actors spawned"));
        if (!Rifle || !Target || !Baseline) return;
        Fixture.StartCombat();
        FNSPrototypeSpecialDefinition NoCrit = Card->SpecialV2;
        NoCrit.bCanCritical = false;
        Checks.Expect(ExecuteDirect(NoCrit, *Rifle, *Target) > 0.0f,
            TEXT("Pressure Rifle shot confirmed"));
        Checks.Expect(CountStatus(*Target, ENSStatusEffectType::Stun) == 1 &&
            CountStatus(*Target, ENSStatusEffectType::Vulnerable) == 1,
            TEXT("Rifle applies Stun and generic Vulnerable"));
        const float TargetBefore = Target->GetHealth();
        const float BaselineBefore = Baseline->GetHealth();
        const float VulnerableDamage = Target->ReceiveV2ActionDamage(50.0f,
            Rifle, false, 0.80f, ENSGameplayV2DamageKind::Special);
        const float BaselineDamage = Baseline->ReceiveV2ActionDamage(50.0f,
            Rifle, false, 0.80f, ENSGameplayV2DamageKind::Special);
        Checks.Near(TargetBefore - Target->GetHealth(), VulnerableDamage,
            TEXT("Vulnerable damage is resolved in central incoming pipeline"));
        Checks.Near(BaselineBefore - Baseline->GetHealth(), BaselineDamage,
            TEXT("baseline target uses same central incoming pipeline"));
        Checks.Near(VulnerableDamage, BaselineDamage * 1.20f,
            TEXT("Vulnerable applies configured central damage multiplier"));
    }
}

void TestMechanic(UWorld* World, FChecks& Checks)
{
    FFixture Fixture(World);
    if (!PrepareFixture(Fixture, Checks, TEXT("Mechanic"), true)) return;
    const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog,
        MechanicSpecial);
    Checks.Expect(Card != nullptr, TEXT("Mechanic definition"));
    if (!Card) return;
    ANSBoardUnit* Mechanic = Fixture.SpawnCard(*Card,
        ENSBoardUnitTeam::Player, 0, 3, 3, 60, 3);
    ANSBoardUnit* Enemy = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
        1, 3, 4, 61);
    Checks.Expect(Mechanic && Enemy && Fixture.Gameplay,
        TEXT("Mechanic actors and Gameplay coordinator spawned"));
    if (!Mechanic || !Enemy || !Fixture.Gameplay) return;

    UNSManaComponent* MechanicMana = Mechanic->GetManaComponent();
    if (MechanicMana)
        MechanicMana->Configure(Card->ManaV2, Card->SpecialV2,
            MakeStrategy(Card->SpecialV2));
    Fixture.Gameplay->RegisterPlayer(0, ENSDeckTheme::SteamAge, 10);
    Checks.Expect(Fixture.Gameplay->RegisterUnit(Mechanic, 0,
        ENSDeckTheme::SteamAge), TEXT("real Mechanic registers in Gameplay V2"));
    Fixture.Gameplay->BeginPreparation(1);
    FString SelectionMessage;
    Checks.Expect(Fixture.Gameplay->TrySetPressureReceiver(0,
        Mechanic->GetSourceCardInstanceId(), SelectionMessage),
        TEXT("Mechanic can be real Pressure receiver"));
    Fixture.Gameplay->BeginCombat(1);
    Fixture.StartCombat();

    Checks.Expect(ExecuteDirect(Card->SpecialV2, *Mechanic, *Mechanic, 1.5f) == 2.0f,
        TEXT("Mechanic creates exactly two robots independent of Pressure"));
    TArray<ANSBoardUnit*> Registered;
    Fixture.Combat->GetUnits(Registered);
    TArray<ANSBoardUnit*> Robots = Registered.FilterByPredicate(
        [](const ANSBoardUnit* Unit)
        {
            return Unit && Unit->GetCardId() == TEXT("steam_mini_robot");
        });
    Checks.Expect(Robots.Num() == 2, TEXT("exactly two robot combat actors exist"));
    if (Robots.Num() == 2 && Robots[0] && Robots[1])
    {
        const FVector2D MechanicPosition(Mechanic->GetVisualColumn(),
            Mechanic->GetVisualRow());
        const FVector2D Robot0Position(Robots[0]->GetVisualColumn(),
            Robots[0]->GetVisualRow());
        const FVector2D Robot1Position(Robots[1]->GetVisualColumn(),
            Robots[1]->GetVisualRow());
        Checks.Expect(FVector2D::Distance(Robot0Position, MechanicPosition) >=
            0.70f && FVector2D::Distance(Robot1Position, MechanicPosition) >=
            0.70f, TEXT("robots spawn clear of the Mechanic silhouette"));
        Checks.Expect(FVector2D::Distance(Robot0Position, Robot1Position) >=
            0.90f, TEXT("two robot summons have distinct readable positions"));
    }
    const float ExpectedLevelHealth =
        (Card->SpecialV2.GetParameter(TEXT("robot_base_health")) +
            Card->SpecialV2.GetParameter(TEXT("robot_health_per_level")) * 2.0f) *
        1.5f;
    for (int32 Index = 0; Index < Robots.Num(); ++Index)
    {
        ANSBoardUnit* Robot = Robots[Index];
        Checks.Expect(Robot && Robot->GetCombatEntityCategory() ==
            ENSCombatEntityCategory::NonRosterSummon &&
            Robot->IsTransientCombatEntity() && !Robot->IsRosterSystemParticipant(),
            FString::Printf(TEXT("robot %d has canonical NonRosterSummon category"),
                Index));
        if (!Robot) continue;
        Checks.Near(Robot->GetMaxHealth(), ExpectedLevelHealth,
            FString::Printf(TEXT("robot %d HP scales with Mechanic level and Pressure"),
                Index));
        Checks.Expect(Robot->IsInCombat() && Robot->IsUnitAlive() &&
            Robot->IsTargetableByEnemy(),
            FString::Printf(TEXT("robot %d immediately fights and is targetable"),
                Index));
        Checks.Expect(!Robot->GetManaComponent() ||
            !Robot->GetManaComponent()->IsGameplayV2Enabled(),
            FString::Printf(TEXT("robot %d has no active Mana system"), Index));
        Checks.Expect(!Fixture.Gameplay->RegisterUnit(Robot, 0,
            ENSDeckTheme::SteamAge),
            FString::Printf(TEXT("robot %d rejected by Gameplay roster registry"),
                Index));
    }
    Checks.Expect(Fixture.Combat->CountAlive(ENSBoardUnitTeam::Player) == 1 &&
        Fixture.Combat->CountAliveCombatants(ENSBoardUnitTeam::Player) == 3,
        TEXT("robots defend physically but never increase roster army size"));

    const float EnemyBefore = Enemy->GetHealth();
    // Advance only the summons in short deterministic steps: they may need to
    // close the small formation offset before their first melee action.
    // The readable summon spacing can require a short diagonal approach. The
    // 16 s deterministic budget remains well below the 60 s combat phase.
    for (int32 Step = 0; Step < 64 &&
        FMath::IsNearlyEqual(Enemy->GetHealth(), EnemyBefore, 0.02f); ++Step)
    {
        for (ANSBoardUnit* Robot : Robots)
            if (Robot && Robot->IsUnitAlive()) Robot->Tick(0.25f);
    }
    Checks.Expect(Enemy->GetHealth() < EnemyBefore,
        TEXT("mini robots execute autonomous attacks"));

    const float PressureBeforeRobotDamage =
        Fixture.Gameplay->GetDebugSnapshot(0).Pressure;
    if (!Robots.IsEmpty() && Robots[0])
        Robots[0]->ReceiveV2ActionDamage(50.0f, Enemy, false, 0.80f,
            ENSGameplayV2DamageKind::BasicAttack);
    Checks.Near(Fixture.Gameplay->GetDebugSnapshot(0).Pressure,
        PressureBeforeRobotDamage,
        TEXT("damage received by NonRoster summon generates no Pressure"));

    if (!Robots.IsEmpty() && Robots[0])
        Robots[0]->ReceiveStatusDamage(Robots[0]->GetMaxHealth() * 2.0f, Enemy);
    Checks.Expect(Robots.Num() == 2 && !Robots[0]->IsUnitAlive() &&
        Robots[1]->IsUnitAlive(),
        TEXT("robots persist independently until their own death"));
    Checks.Expect(Fixture.Combat->CountAlive(ENSBoardUnitTeam::Player) == 1 &&
        Fixture.Combat->CountAliveCombatants(ENSBoardUnitTeam::Player) == 2,
        TEXT("dead summon affects combat presence only, never roster count"));

    Fixture.Gameplay->EndCombat();
    Fixture.Combat->StopCombatAndPrepare();
    Registered.Reset();
    Fixture.Combat->GetUnits(Registered);
    Checks.Expect(!Registered.ContainsByPredicate([](const ANSBoardUnit* Unit)
        {
            return Unit && Unit->IsTransientCombatEntity();
        }), TEXT("combat cleanup removes every transient robot"));
    Checks.Expect(Registered.Contains(Mechanic) && Mechanic->IsUnitAlive(),
        TEXT("combat cleanup preserves real Mechanic roster unit"));
}

void TestBlissHammerWorker(UWorld* World, FChecks& Checks)
{
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Bliss"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, BlissSpecial);
        Checks.Expect(Card != nullptr, TEXT("Bliss definition"));
        if (!Card) return;
        ANSBoardUnit* Bliss = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 1, 70);
        ANSBoardUnit* ClusterA = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 4, 71);
        ANSBoardUnit* ClusterB = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 5, 72);
        ANSBoardUnit* ClusterC = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 4, 4, 73);
        ANSBoardUnit* Isolated = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 0, 8, 74);
        Checks.Expect(Bliss && ClusterA && ClusterB && ClusterC && Isolated,
            TEXT("Bliss cluster actors spawned"));
        if (!Bliss || !ClusterA || !ClusterB || !ClusterC || !Isolated) return;
        Fixture.StartCombat();
        Checks.Expect(SelectDirect(Card->SpecialV2, *Bliss) == ClusterA,
            TEXT("Bliss deterministically selects most compact largest cluster"));
        const float ABefore = ClusterA->GetHealth();
        const float BBefore = ClusterB->GetHealth();
        const float CBefore = ClusterC->GetHealth();
        const float IsolatedBefore = Isolated->GetHealth();
        Checks.Expect(ExecuteDirect(Card->SpecialV2, *Bliss, *ClusterA) > 0.0f,
            TEXT("Bliss Steam Torpedo confirmed"));
        Checks.Expect(ClusterA->GetHealth() < ABefore &&
            ClusterB->GetHealth() < BBefore && ClusterC->GetHealth() < CBefore &&
            FMath::IsNearlyEqual(Isolated->GetHealth(), IsolatedBefore, 0.02f),
            TEXT("Bliss damages clustered enemies and not isolated enemy"));
        Checks.Expect(CountStatus(*ClusterA, ENSStatusEffectType::Burn) == 1 &&
            CountStatus(*ClusterB, ENSStatusEffectType::Burn) == 1 &&
            CountStatus(*ClusterC, ENSStatusEffectType::Burn) == 1 &&
            CountStatus(*Isolated, ENSStatusEffectType::Burn) == 0,
            TEXT("Bliss applies Burn to deterministic cluster only"));
    }

    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Hammer"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, HammerSpecial);
        Checks.Expect(Card != nullptr, TEXT("Hammer definition"));
        if (!Card) return;
        ANSBoardUnit* Hammer = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 2, 80);
        ANSBoardUnit* Center = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 3, 81);
        ANSBoardUnit* Area = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 4, 4, 82);
        ANSBoardUnit* Far = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 7, 83);
        Checks.Expect(Hammer && Center && Area && Far, TEXT("Hammer AoE actors spawned"));
        if (!Hammer || !Center || !Area || !Far) return;
        Fixture.StartCombat();
        const float CenterBefore = Center->GetHealth();
        const float AreaBefore = Area->GetHealth();
        const float FarBefore = Far->GetHealth();
        FNSPrototypeSpecialDefinition NoCrit = Card->SpecialV2;
        NoCrit.bCanCritical = false;
        Checks.Expect(ExecuteDirect(NoCrit, *Hammer, *Center) > 0.0f,
            TEXT("Pneumatic Hammer smash confirmed"));
        Checks.Expect(Center->GetHealth() < CenterBefore &&
            Area->GetHealth() < AreaBefore &&
            FMath::IsNearlyEqual(Far->GetHealth(), FarBefore, 0.02f),
            TEXT("Hammer applies large damage only inside configured area"));
    }

    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Worker"))) return;
        const FNSCardDefinition* Card = FindBySpecial(*Fixture.Catalog, WorkerSpecial);
        Checks.Expect(Card != nullptr, TEXT("Worker definition"));
        if (!Card) return;
        ANSBoardUnit* Worker = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 2, 90);
        ANSBoardUnit* Enemy = Fixture.SpawnDummy(ENSBoardUnitTeam::Enemy,
            1, 3, 3, 91);
        Checks.Expect(Worker && Enemy, TEXT("Worker actors spawned"));
        if (!Worker || !Enemy) return;
        Fixture.StartCombat();
        const float SpeedBefore = Worker->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::AttackSpeed);
        const float CritBefore = Worker->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::CriticalChance);
        const FNSWarriorActionDefinition ActionBefore =
            Worker->GetActionDefinitionV2();
        Checks.Expect(ExecuteDirect(Card->SpecialV2, *Worker, *Worker, 1.5f) > 0.0f,
            TEXT("Boiler Worker speed regulation confirmed"));
        const float ExpectedSpeed = SpeedBefore * (1.0f +
            (Card->SpecialV2.GetParameter(TEXT("attack_speed_multiplier")) - 1.0f) *
                1.5f);
        const float ExpectedCrit = CritBefore +
            Card->SpecialV2.GetParameter(TEXT("critical_chance_bonus")) * 1.5f;
        Checks.Near(Worker->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::AttackSpeed), ExpectedSpeed,
            TEXT("Pressure scales Worker AttackSpeed modifier magnitude"));
        Checks.Near(Worker->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::CriticalChance), ExpectedCrit,
            TEXT("Pressure scales Worker CriticalChance modifier magnitude"));
        Checks.Expect(!Worker->GetGameplayV2StatModifierSources().IsEmpty(),
            TEXT("Worker uses named modifier layer"));
        Worker->EndAutoCombat();
        Worker->Tick(Card->SpecialV2.GetParameter(TEXT("duration")) + 0.1f);
        Checks.Expect(Worker->GetGameplayV2StatModifierSources().IsEmpty(),
            TEXT("Worker timed modifier expires"));
        Checks.Near(Worker->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::AttackSpeed), SpeedBefore,
            TEXT("Worker expiration restores base AttackSpeed"));
        Checks.Near(Worker->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::CriticalChance), CritBefore,
            TEXT("Worker expiration restores base CriticalChance"));
        Checks.Expect(Worker->GetActionDefinitionV2().ActionRateScale ==
            ActionBefore.ActionRateScale,
            TEXT("Worker special never mutates base action stats"));
    }
}

void TestManaAutoSpecialForRoster(UWorld* World, FChecks& Checks)
{
    UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    Checks.Expect(Catalog && Catalog->IsCatalogValid(),
        TEXT("Steam Mana roster prerequisites"));
    if (!Catalog) return;
    TArray<const FNSCardDefinition*> Cards;
    Catalog->GetCardsForDeck(ENSDeckTheme::SteamAge, Cards, true);
    Checks.Expect(Cards.Num() == 10, TEXT("Steam Mana roster exactly 10"));
    int32 TotalConfirmed = 0;
    for (int32 Index = 0; Index < Cards.Num(); ++Index)
    {
        const FNSCardDefinition* Card = Cards[Index];
        if (!Card) continue;
        FFixture Fixture(World);
        FString Failure;
        const bool bReady = Fixture.Initialize(Failure);
        Checks.Expect(bReady, FString::Printf(TEXT("%s Mana fixture: %s"),
            *Card->DisplayName, *Failure));
        if (!bReady) continue;
        const uint32 Base = 300u + static_cast<uint32>(Index) * 3u;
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
        if (Card->SpecialV2.SpecialId == MedicSpecial)
            Caster->ReceiveStatusDamage(100.0f, Enemy);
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
        Checks.Expect(bAccepted && Confirmed == 1 &&
            ConfirmedId == Card->SpecialV2.SpecialId,
            FString::Printf(TEXT("%s auto-confirms registered special once"),
                *Card->DisplayName));
        Checks.Near(Mana->GetCurrentMana(), 0.0f,
            FString::Printf(TEXT("%s consumes Mana after confirmation"),
                *Card->DisplayName));
    }
    Checks.Expect(TotalConfirmed == 10,
        TEXT("all ten Steam warriors auto-cast exactly once"));
}

void TestPressureRegression(UWorld* World, FChecks& Checks)
{
    FString Details;
    const bool bPressurePassed = FNSGameplayV2TestSuite::Run(World,
        TEXT("Phase6CPressureTest"), Details);
    Checks.Expect(bPressurePassed,
        FString::Printf(TEXT("6C Pressure infrastructure regression: %s"),
            *Details));
    Checks.Expect(bPressurePassed &&
        Details.Contains(TEXT("ProviderContext=true")) &&
        Details.Contains(TEXT("DelegateConsumption=true")),
        TEXT("Pressure still reaches generic special context and consumes on confirm"));
}
}

bool FNSSteamV2TestSuite::Run(UWorld* World, FString& OutDetails)
{
    FChecks Checks;
    if (!World || World->GetNetMode() == NM_Client)
    {
        Checks.Expect(false, TEXT("authoritative World unavailable"));
        return Checks.Finish(OutDetails);
    }

    TestRoster(World, Checks);
    TestTeslaAndCoal(World, Checks);
    TestGuardAndSoot(World, Checks);
    TestMedicAndRifle(World, Checks);
    TestMechanic(World, Checks);
    TestBlissHammerWorker(World, Checks);
    TestManaAutoSpecialForRoster(World, Checks);
    TestPressureRegression(World, Checks);
    return Checks.Finish(OutDetails);
}
