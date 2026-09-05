#include "Tests/NSPharaohV2TestSuite.h"

#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSStatusEffectComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"
#include "GameplayV2/NSManaComponent.h"
#include "GameplayV2/NSSpecialAbilityStrategy.h"
#include "GameplayV2/Pharaoh/NSPharaohSpecialStrategies.h"
#include "GameplayV2/PowerfulFamily/NSPowerfulFamilySpecialStrategies.h"
#include "GameplayV2/RoundTable/NSRoundTableSpecialStrategies.h"
#include "GameplayV2/Steam/NSSteamSpecialStrategies.h"
#include "Units/NSBoardUnit.h"

namespace
{
const FName SobekSpecial(TEXT("pharaoh_escamas_serrote"));
const FName TahtibSpecial(TEXT("pharaoh_figura_em_oito"));
const FName BastetSpecial(TEXT("pharaoh_garras_de_bastet"));
const FName AnubisSpecial(TEXT("pharaoh_executor"));
const FName HekaSpecial(TEXT("pharaoh_maldicao_de_heka"));
const FName EmbalmerSpecial(TEXT("pharaoh_rito_do_embalsamamento"));
const FName RaSpecial(TEXT("pharaoh_flecha_solar"));
const FName HorusSpecial(TEXT("pharaoh_lanca_do_julgamento"));
const FName SentinelSpecial(TEXT("pharaoh_absorcao"));
const FName NakhtuSpecial(TEXT("pharaoh_provocacao_do_guardiao"));
const FName EternitySource(TEXT("GameplayV2.Faction.Eternity"));
const FName EqualitySource(TEXT("GameplayV2.Faction.Equality"));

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
        const float Tolerance = 0.03f)
    {
        ++Count;
        if (!FMath::IsNearlyEqual(Actual, Expected, Tolerance))
            Failures.Add(FString::Printf(TEXT("%s(actual=%.3f expected=%.3f)"),
                *Label, Actual, Expected));
    }

    bool Finish(FString& OutDetails) const
    {
        static const FString Coverage =
            TEXT("Roster10=true FortyV2=10/10/10/10 Basics40=true Specials40=true ")
            TEXT("SobekRange2Bleed=true TahtibTimedSpeed=true ")
            TEXT("BastetAbsoluteLowestKillChainVisitedGuard=true ")
            TEXT("BastetNoTargetSafe=true BastetLastEnemyManaSafe=true ")
            TEXT("BastetStopOnSurvivor=true BastetEternityDeaths=true ")
            TEXT("AnubisHealthPercentage20=true HekaHighestAttackSpeed=true ")
            TEXT("EmbalmerIndependent3DoTNoBurst=true RaDamageBurn=true ")
            TEXT("HorusActualRecoveryToLowestRosterAlly=true ")
            TEXT("SentinelSelfRecoveryShield=true NakhtuShieldTaunt=true ")
            TEXT("EternityEligible10Deduplicated=true ManaAutoSpecial10=true ")
            TEXT("FourRealFactionPowers=true ConsecutiveRoundCleanup=true ")
            TEXT("PrototypeTuningNotFinalBalance=true");
        if (Failures.IsEmpty())
        {
            OutDetails = FString::Printf(TEXT("Checks=%d %s"), Count, *Coverage);
            return true;
        }
        OutDetails = FString::Printf(TEXT("Checks=%d Failures=%d [%s] %s"),
            Count, Failures.Num(), *FString::Join(Failures, TEXT("; ")),
            *Coverage);
        return false;
    }
};

FNSWarriorStatsV2 MakeDummyStats(const float MaxHealth = 5000.0f,
    const float Defense = 0.0f, const float AttackSpeed = 0.10f)
{
    FNSWarriorStatsV2 Stats;
    Stats.MaxHealth = MaxHealth;
    Stats.Attack = 20.0f;
    Stats.Defense = Defense;
    Stats.AttackSpeed = AttackSpeed;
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
    Action.ActionId = TEXT("phase6d4_dummy_action");
    Action.DisplayName = TEXT("Phase 6D-4 Dummy Action");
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
            TEXT("PharaohV2IsolatedCombat"));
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
                TEXT("PharaohV2IsolatedGameplay"));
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
        const FGuid Guid(0x6D400000u | StableId,
            static_cast<uint32>(OwnerPlayerIndex + 1), 0, StableId);
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
            Card.UnitVariant, Level, 1, Card.VisualId, Card.Ability, Guid,
            Card.CardId);
        Unit->ConfigureGameplayV2Ownership(OwnerPlayerIndex, Card.Deck);
        Unit->SetCombatRandomSeedForTest(static_cast<int32>(StableId + 1u));
        Combat->RegisterUnit(Unit);
        Units.Add(Unit);
        return Unit;
    }

    ANSBoardUnit* SpawnDummy(const ENSBoardUnitTeam Team,
        const int32 OwnerPlayerIndex, const int32 Row, const int32 Column,
        const uint32 StableId, const float MaxHealth = 5000.0f,
        const float Defense = 0.0f, const float AttackSpeed = 0.10f)
    {
        if (!World || !Combat) return nullptr;
        ANSBoardUnit* Unit = World->SpawnActor<ANSBoardUnit>();
        if (!Unit) return nullptr;
        const FGuid Guid(0x6D4D0000u | StableId,
            static_cast<uint32>(OwnerPlayerIndex + 1), 0, StableId);
        const FName CardId(*FString::Printf(
            TEXT("phase6d4_dummy_%u"), StableId));
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
            1, 1, 1, NAME_None, ENSCardAbility::None, Guid, CardId);
        Unit->ConfigureGameplayV2Ownership(OwnerPlayerIndex,
            Team == ENSBoardUnitTeam::Player
                ? ENSDeckTheme::LandsOfPharaoh
                : ENSDeckTheme::PowerfulFamily);
        if (!Unit->ConfigureCombatV2ForTest(
            MakeDummyStats(MaxHealth, Defense, AttackSpeed),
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
    Checks.Expect(bReady, FString::Printf(TEXT("%s fixture: %s"),
        *Label, *Failure));
    return bReady;
}

const FNSCardDefinition* FindBySpecial(
    const UNSCardCatalogSubsystem& Catalog, const FName SpecialId)
{
    TArray<const FNSCardDefinition*> Cards;
    Catalog.GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh, Cards, true);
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
    ANSBoardUnit& Caster)
{
    const TSharedRef<INSGameplayV2SpecialAbilityStrategy> Strategy =
        MakeStrategy(Definition);
    FNSGameplayV2SpecialExecutionRequest Request;
    Request.Caster = &Caster;
    Request.Definition = &Definition;
    Request.PowerContext.Scalar = 1.0f;
    Request.ScaledValue = Definition.ScalePrimaryValue(1.0f);
    return Strategy->CanExecute(Request)
        ? Strategy->SelectTarget(Request) : nullptr;
}

float ExecuteDirect(const FNSPrototypeSpecialDefinition& Definition,
    ANSBoardUnit& Caster, ANSBoardUnit& Target)
{
    const TSharedRef<INSGameplayV2SpecialAbilityStrategy> Strategy =
        MakeStrategy(Definition);
    FNSGameplayV2SpecialExecutionRequest Request;
    Request.Caster = &Caster;
    Request.Definition = &Definition;
    Request.PowerContext.Scalar = 1.0f;
    Request.ScaledValue = Definition.ScalePrimaryValue(1.0f);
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

const FNSActiveStatusEffect* FindStatus(const ANSBoardUnit& Unit,
    const ENSStatusEffectType Type)
{
    const UNSStatusEffectComponent* Status = Unit.GetStatusEffectComponent();
    return Status ? Status->GetActiveStatuses().FindByPredicate(
        [Type](const FNSActiveStatusEffect& Entry)
        {
            return Entry.EffectType == Type;
        }) : nullptr;
}

void SetHealth(ANSBoardUnit& Unit, const float NewHealth,
    AActor* Source = nullptr)
{
    const float Damage = FMath::Max(0.0f, Unit.GetHealth() - NewHealth);
    if (Damage > 0.0f) Unit.ReceiveStatusDamage(Damage, Source);
}

bool IsRegisteredForTheme(const ENSDeckTheme Theme, const FName SpecialId)
{
    switch (Theme)
    {
    case ENSDeckTheme::LandsOfPharaoh:
        return NSPharaohSpecialStrategies::IsRegistered(SpecialId);
    case ENSDeckTheme::SteamAge:
        return NSSteamSpecialStrategies::IsRegistered(SpecialId);
    case ENSDeckTheme::RoundTable:
        return NSRoundTableSpecialStrategies::IsRegistered(SpecialId);
    case ENSDeckTheme::PowerfulFamily:
        return NSPowerfulFamilySpecialStrategies::IsRegistered(SpecialId);
    default:
        return false;
    }
}

void TestRosterAndForty(UWorld* World, FChecks& Checks)
{
    UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    Checks.Expect(Catalog && Catalog->IsCatalogValid(),
        TEXT("Phase 6D catalog valid"));
    if (!Catalog) return;

    const TSet<FName> ExpectedPharaohCards = {
        TEXT("pharaoh_sobek_scale"), TEXT("pharaoh_tahtib_master"),
        TEXT("pharaoh_bastet_assassin"), TEXT("pharaoh_anubis_blade"),
        TEXT("pharaoh_heka_priest"), TEXT("pharaoh_embalmer"),
        TEXT("pharaoh_ra_archer"), TEXT("pharaoh_horus_eye"),
        TEXT("pharaoh_necropolis_sentinel"), TEXT("pharaoh_nakhtu_aa")
    };
    const TSet<FName> ExpectedPharaohSpecials = {
        SobekSpecial, TahtibSpecial, BastetSpecial, AnubisSpecial,
        HekaSpecial, EmbalmerSpecial, RaSpecial, HorusSpecial,
        SentinelSpecial, NakhtuSpecial
    };
    const TSet<FName> LegacyPharaohCards = {
        TEXT("pharaoh_medjay_warrior"), TEXT("pharaoh_desert_champion"),
        TEXT("pharaoh_anubis_hunter"), TEXT("pharaoh_amon_follower"),
        TEXT("pharaoh_sun_priestess")
    };
    const ENSDeckTheme Themes[] = {
        ENSDeckTheme::LandsOfPharaoh, ENSDeckTheme::SteamAge,
        ENSDeckTheme::RoundTable, ENSDeckTheme::PowerfulFamily
    };
    TSet<FName> GlobalCardIds;
    TSet<FName> GlobalVisualIds;
    TSet<FName> PharaohCardIds;
    TSet<FName> PharaohSpecialIds;
    TMap<ENSWarriorRole, int32> PharaohRoles;
    int32 Total = 0;
    int32 Basics = 0;
    int32 ManaDefinitions = 0;
    int32 Specials = 0;
    int32 DebugSpecials = 0;
    int32 LegacyActive = 0;
    for (const ENSDeckTheme Theme : Themes)
    {
        TArray<const FNSCardDefinition*> Cards;
        Catalog->GetCardsForDeck(Theme, Cards, true);
        Checks.Expect(Cards.Num() == 10,
            FString::Printf(TEXT("%d roster has exactly 10"),
                static_cast<int32>(Theme)));
        Total += Cards.Num();
        for (const FNSCardDefinition* Card : Cards)
        {
            Checks.Expect(Card != nullptr, TEXT("active roster entry exists"));
            if (!Card) continue;
            GlobalCardIds.Add(Card->CardId);
            GlobalVisualIds.Add(Card->VisualId);
            Basics += Card->ActionV2.IsValid() ? 1 : 0;
            ManaDefinitions += Card->ManaV2.IsValid() ? 1 : 0;
            Specials += Card->bHasGameplayV2Special &&
                Card->SpecialV2.IsValid() &&
                IsRegisteredForTheme(Theme, Card->SpecialV2.SpecialId) ? 1 : 0;
            DebugSpecials += (Card->SpecialV2.SpecialId ==
                    TEXT("debug_damage_special") ||
                Card->SpecialV2.SpecialId == TEXT("debug_heal_special")) ? 1 : 0;
            if (Theme == ENSDeckTheme::LandsOfPharaoh)
            {
                PharaohCardIds.Add(Card->CardId);
                PharaohSpecialIds.Add(Card->SpecialV2.SpecialId);
                PharaohRoles.FindOrAdd(Card->PrimaryRole) += 1;
                LegacyActive += LegacyPharaohCards.Contains(Card->CardId) ? 1 : 0;
                Checks.Expect(Card->CombatDesignVersion ==
                        ENSCombatDesignVersion::ModularV2 &&
                    Card->Ability == ENSCardAbility::None &&
                    Card->ManaV2.SpecialCost == 100.0f,
                    FString::Printf(TEXT("%s is closed Pharaoh V2 content"),
                        *Card->CardId.ToString()));
            }
        }
    }
    bool bExactCards = PharaohCardIds.Num() == ExpectedPharaohCards.Num();
    for (const FName Id : ExpectedPharaohCards)
        bExactCards &= PharaohCardIds.Contains(Id);
    bool bExactSpecials =
        PharaohSpecialIds.Num() == ExpectedPharaohSpecials.Num();
    for (const FName Id : ExpectedPharaohSpecials)
        bExactSpecials &= PharaohSpecialIds.Contains(Id);
    Checks.Expect(bExactCards && bExactSpecials,
        TEXT("exact official Pharaoh CardIds and SpecialIds"));
    Checks.Expect(PharaohRoles.FindRef(ENSWarriorRole::Tank) == 2 &&
        PharaohRoles.FindRef(ENSWarriorRole::Duelist) == 2 &&
        PharaohRoles.FindRef(ENSWarriorRole::Assassin) == 2 &&
        PharaohRoles.FindRef(ENSWarriorRole::Support) == 2 &&
        PharaohRoles.FindRef(ENSWarriorRole::Marksman) == 2,
        TEXT("Pharaoh primary roles are exactly 2/2/2/2/2"));
    Checks.Expect(Total == 40 && GlobalCardIds.Num() == 40 &&
        GlobalVisualIds.Num() == 40, TEXT("40 globally unique V2 identities"));
    Checks.Expect(Basics == 40 && ManaDefinitions == 40 && Specials == 40,
        TEXT("40 basics, 40 Mana definitions and 40 registered specials"));
    Checks.Expect(DebugSpecials == 0 && LegacyActive == 0,
        TEXT("no debug special or legacy Pharaoh identity in V2 pool"));
    Checks.Expect(!NSPharaohSpecialStrategies::IsRegistered(
        TEXT("pharaoh_unregistered_fixture")),
        TEXT("unknown Pharaoh special rejected by closed registry"));
}

void TestSobekAndTahtib(UWorld* World, FChecks& Checks)
{
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Sobek"))) return;
        const FNSCardDefinition* Card = FindBySpecial(
            *Fixture.Catalog, SobekSpecial);
        Checks.Expect(Card != nullptr, TEXT("Sobek definition"));
        if (!Card) return;
        ANSBoardUnit* Sobek = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 0, 1);
        ANSBoardUnit* AtTwo = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 2, 2);
        Checks.Expect(Sobek && AtTwo, TEXT("Sobek actors spawned"));
        if (!Sobek || !AtTwo) return;
        Fixture.StartCombat();
        Checks.Expect(SelectDirect(Card->SpecialV2, *Sobek) == AtTwo,
            TEXT("Sobek accepts target at exact range two"));
        const float Before = AtTwo->GetHealth();
        Checks.Expect(ExecuteDirect(Card->SpecialV2, *Sobek, *AtTwo) > 0.0f,
            TEXT("Sobek special confirms"));
        Checks.Expect(AtTwo->GetHealth() < Before &&
            CountStatus(*AtTwo, ENSStatusEffectType::Bleed) == 1,
            TEXT("Sobek deals high damage and applies Bleeding"));
        Checks.Expect(Card->SpecialV2.BaseValue > Card->ActionV2.BaseValue &&
            FMath::IsNearlyEqual(Card->SpecialV2.Range, 2.0f),
            TEXT("Sobek data preserves high damage and closed range two"));
    }
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("SobekOutOfRange"))) return;
        const FNSCardDefinition* Card = FindBySpecial(
            *Fixture.Catalog, SobekSpecial);
        ANSBoardUnit* Sobek = Card ? Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 0, 3) : nullptr;
        ANSBoardUnit* Far = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 3, 4);
        Checks.Expect(Sobek && Far, TEXT("Sobek out-of-range actors"));
        if (!Sobek || !Far || !Card) return;
        Fixture.StartCombat();
        Checks.Expect(SelectDirect(Card->SpecialV2, *Sobek) == nullptr,
            TEXT("Sobek rejects target beyond two"));
    }
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Tahtib"))) return;
        const FNSCardDefinition* Card = FindBySpecial(
            *Fixture.Catalog, TahtibSpecial);
        ANSBoardUnit* Tahtib = Card ? Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 1, 5) : nullptr;
        ANSBoardUnit* Enemy = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 3, 6);
        Checks.Expect(Tahtib && Enemy && Card, TEXT("Tahtib actors"));
        if (!Tahtib || !Enemy || !Card) return;
        Fixture.StartCombat();
        const float AttackSpeedBefore = Tahtib->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::AttackSpeed);
        const float MoveSpeedBefore = Tahtib->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::MoveSpeed);
        const FNSWarriorActionDefinition ActionBefore =
            Tahtib->GetActionDefinitionV2();
        Checks.Expect(ExecuteDirect(Card->SpecialV2, *Tahtib, *Tahtib) > 0.0f,
            TEXT("Tahtib special confirms"));
        Checks.Expect(Tahtib->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::AttackSpeed) > AttackSpeedBefore &&
            Tahtib->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::MoveSpeed) > MoveSpeedBefore &&
            !Tahtib->GetGameplayV2StatModifierSources().IsEmpty(),
            TEXT("Tahtib uses named temporary speed modifier"));
        Tahtib->Tick(Card->SpecialV2.GetParameter(TEXT("duration")) + 0.1f);
        Checks.Expect(Tahtib->GetGameplayV2StatModifierSources().IsEmpty(),
            TEXT("Tahtib modifier expires"));
        Checks.Near(Tahtib->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::AttackSpeed), AttackSpeedBefore,
            TEXT("Tahtib AttackSpeed restores"));
        Checks.Expect(Tahtib->GetActionDefinitionV2().ActionRateScale ==
            ActionBefore.ActionRateScale,
            TEXT("Tahtib never mutates base action data"));
    }
}

void TestBastetAndEternityChain(UWorld* World, FChecks& Checks)
{
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("BastetStop"))) return;
        const FNSCardDefinition* Card = FindBySpecial(
            *Fixture.Catalog, BastetSpecial);
        ANSBoardUnit* Bastet = Card ? Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 0, 20) : nullptr;
        ANSBoardUnit* First = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 3, 21, 1000.0f);
        ANSBoardUnit* Survivor = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 4, 22, 1000.0f);
        ANSBoardUnit* Untouched = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 5, 23, 1000.0f);
        Checks.Expect(Bastet && First && Survivor && Untouched && Card,
            TEXT("Bastet stop actors"));
        if (!Bastet || !First || !Survivor || !Untouched || !Card) return;
        SetHealth(*First, 50.0f);
        SetHealth(*Survivor, 300.0f);
        SetHealth(*Untouched, 400.0f);
        Fixture.StartCombat();
        Checks.Expect(SelectDirect(Card->SpecialV2, *Bastet) == First,
            TEXT("Bastet selects lowest absolute Health"));
        const float UntouchedBefore = Untouched->GetHealth();
        Checks.Expect(ExecuteDirect(Card->SpecialV2, *Bastet, *First) > 0.0f,
            TEXT("Bastet chain confirms"));
        Checks.Expect(!First->IsUnitAlive() && Survivor->IsUnitAlive() &&
            Survivor->GetHealth() < 300.0f,
            TEXT("Bastet continues after kill and hits next lowest"));
        Checks.Near(Untouched->GetHealth(), UntouchedBefore,
            TEXT("Bastet stops immediately when previous hit did not kill"));
        Checks.Expect(FVector2D::Distance(
            FVector2D(Bastet->GetVisualColumn(), Bastet->GetVisualRow()),
            FVector2D(Survivor->GetVisualColumn(), Survivor->GetVisualRow())) <=
                Card->SpecialV2.GetParameter(TEXT("leap_stop_distance")) + 0.05f,
            TEXT("Bastet leap repositions coherently beside final struck target"));
    }
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("BastetNoTarget"))) return;
        const FNSCardDefinition* Card = FindBySpecial(
            *Fixture.Catalog, BastetSpecial);
        ANSBoardUnit* Bastet = Card ? Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 0, 24) : nullptr;
        Checks.Expect(Bastet && Card, TEXT("Bastet no-target actor"));
        if (!Bastet || !Card) return;
        Fixture.StartCombat();
        Checks.Expect(SelectDirect(Card->SpecialV2, *Bastet) == nullptr,
            TEXT("Bastet stops safely when no eligible target exists"));
    }
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("BastetLastEnemy"))) return;
        const FNSCardDefinition* Card = FindBySpecial(
            *Fixture.Catalog, BastetSpecial);
        ANSBoardUnit* Bastet = Card ? Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 0, 25) : nullptr;
        ANSBoardUnit* LastEnemy = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 3, 26, 1000.0f);
        Checks.Expect(Bastet && LastEnemy && Card,
            TEXT("Bastet last-enemy actors"));
        if (!Bastet || !LastEnemy || !Card) return;
        SetHealth(*LastEnemy, 40.0f);
        UNSManaComponent* Mana = Bastet->GetManaComponent();
        Checks.Expect(Mana != nullptr, TEXT("Bastet last-enemy Mana"));
        if (!Mana) return;
        Mana->Configure(Card->ManaV2, Card->SpecialV2,
            MakeStrategy(Card->SpecialV2));
        int32 Confirmed = 0;
        const FDelegateHandle Handle = Mana->OnSpecialConfirmed().AddLambda(
            [&Confirmed](const FName, ANSBoardUnit*, const float Applied,
                const FNSGameplayV2SpecialPowerContext&)
            {
                Confirmed += Applied > 0.0f ? 1 : 0;
            });
        Fixture.StartCombat();
        const bool bAccepted = Mana->AddManaForTest(100.0f);
        Mana->OnSpecialConfirmed().Remove(Handle);
        Checks.Expect(bAccepted && Confirmed == 1 && !LastEnemy->IsUnitAlive(),
            TEXT("Bastet kills last enemy with exactly one confirmation"));
        Checks.Near(Mana->GetCurrentMana(), 0.0f,
            TEXT("Bastet last-enemy cast consumes Mana exactly once"));
    }
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks,
            TEXT("BastetEternity"), true)) return;
        const FNSCardDefinition* BastetCard = FindBySpecial(
            *Fixture.Catalog, BastetSpecial);
        const FNSCardDefinition* VictimCard = Fixture.Catalog
            ? Fixture.Catalog->FindCard(TEXT("pharaoh_sobek_scale")) : nullptr;
        const FNSCardDefinition* ReceiverCard = Fixture.Catalog
            ? Fixture.Catalog->FindCard(TEXT("pharaoh_nakhtu_aa")) : nullptr;
        ANSBoardUnit* Bastet = BastetCard ? Fixture.SpawnCard(*BastetCard,
            ENSBoardUnitTeam::Player, 0, 3, 0, 30) : nullptr;
        ANSBoardUnit* VictimA = VictimCard ? Fixture.SpawnCard(*VictimCard,
            ENSBoardUnitTeam::Enemy, 1, 3, 3, 31) : nullptr;
        ANSBoardUnit* VictimB = VictimCard ? Fixture.SpawnCard(*VictimCard,
            ENSBoardUnitTeam::Enemy, 1, 3, 4, 32) : nullptr;
        ANSBoardUnit* Receiver = ReceiverCard ? Fixture.SpawnCard(*ReceiverCard,
            ENSBoardUnitTeam::Enemy, 1, 3, 6, 33) : nullptr;
        Checks.Expect(Bastet && VictimA && VictimB && Receiver &&
            Fixture.Gameplay, TEXT("Bastet Eternity actors"));
        if (!Bastet || !VictimA || !VictimB || !Receiver ||
            !Fixture.Gameplay || !BastetCard) return;
        SetHealth(*VictimA, 40.0f);
        SetHealth(*VictimB, 50.0f);
        Fixture.Gameplay->RegisterPlayer(
            0, ENSDeckTheme::LandsOfPharaoh, 10);
        Fixture.Gameplay->RegisterPlayer(
            1, ENSDeckTheme::LandsOfPharaoh, 10);
        Checks.Expect(Fixture.Gameplay->RegisterUnit(Bastet, 0,
                ENSDeckTheme::LandsOfPharaoh) &&
            Fixture.Gameplay->RegisterUnit(VictimA, 1,
                ENSDeckTheme::LandsOfPharaoh) &&
            Fixture.Gameplay->RegisterUnit(VictimB, 1,
                ENSDeckTheme::LandsOfPharaoh) &&
            Fixture.Gameplay->RegisterUnit(Receiver, 1,
                ENSDeckTheme::LandsOfPharaoh),
            TEXT("real Bastet/Eternity units register"));
        Fixture.Gameplay->BeginPreparation(1);
        Fixture.Gameplay->BeginCombat(1);
        Fixture.StartCombat();
        Checks.Expect(ExecuteDirect(BastetCard->SpecialV2,
            *Bastet, *VictimA) > 0.0f, TEXT("Bastet multi-kill executes"));
        const FNSGameplayV2FactionDebugSnapshot Snapshot =
            Fixture.Gameplay->GetDebugSnapshot(1);
        Checks.Expect(!VictimA->IsUnitAlive() && !VictimB->IsUnitAlive() &&
            Receiver->IsUnitAlive(), TEXT("Bastet kills two and leaves receiver"));
        Checks.Expect(Snapshot.EternitySouls == 2 &&
            Snapshot.EternityRecipient == Receiver->GetSourceCardInstanceId(),
            TEXT("Bastet deaths generate exactly two Eternity Souls"));
        Checks.Expect(Receiver->GetGameplayV2StatModifierSources().Contains(
            EternitySource), TEXT("Eternity applies one named receptor layer"));
        Fixture.Combat->NotifyUnitDied(VictimA, Bastet);
        Checks.Expect(Fixture.Gameplay->GetDebugSnapshot(1).EternitySouls == 2,
            TEXT("duplicate death notification cannot duplicate Soul"));
    }
}

void TestAnubisAndHeka(UWorld* World, FChecks& Checks)
{
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("AnubisAbove20"))) return;
        const FNSCardDefinition* Card = FindBySpecial(
            *Fixture.Catalog, AnubisSpecial);
        ANSBoardUnit* Anubis = Card ? Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 2, 40) : nullptr;
        ANSBoardUnit* Target = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 3, 41, 1000.0f);
        Checks.Expect(Anubis && Target && Card, TEXT("Anubis >20 actors"));
        if (!Anubis || !Target || !Card) return;
        SetHealth(*Target, 201.0f);
        Fixture.StartCombat();
        ExecuteDirect(Card->SpecialV2, *Anubis, *Target);
        Checks.Expect(Target->IsUnitAlive(),
            TEXT("Anubis does not execute at 20.1 percent"));
        Checks.Expect(CountStatus(*Anubis, ENSStatusEffectType::Shield) == 0,
            TEXT("Anubis gets no Shield without execution death"));
    }
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("AnubisAt20"))) return;
        const FNSCardDefinition* Card = FindBySpecial(
            *Fixture.Catalog, AnubisSpecial);
        ANSBoardUnit* Anubis = Card ? Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 2, 42) : nullptr;
        ANSBoardUnit* Target = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 3, 43, 1000.0f);
        Checks.Expect(Anubis && Target && Card, TEXT("Anubis <=20 actors"));
        if (!Anubis || !Target || !Card) return;
        SetHealth(*Target, 200.0f);
        Fixture.StartCombat();
        ExecuteDirect(Card->SpecialV2, *Anubis, *Target);
        Checks.Expect(!Target->IsUnitAlive(),
            TEXT("Anubis executes at exactly 20 percent"));
        Checks.Expect(Anubis->GetShield() > 0.0f &&
            CountStatus(*Anubis, ENSStatusEffectType::Shield) == 1,
            TEXT("Anubis gets Shield only after execution death"));
    }
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Heka"))) return;
        const FNSCardDefinition* Card = FindBySpecial(
            *Fixture.Catalog, HekaSpecial);
        ANSBoardUnit* Heka = Card ? Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 1, 44) : nullptr;
        ANSBoardUnit* Slow = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 2, 4, 45, 5000, 0, 0.8f);
        ANSBoardUnit* FastA = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 4, 46, 5000, 0, 1.6f);
        ANSBoardUnit* FastB = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 4, 4, 47, 5000, 0, 1.6f);
        Checks.Expect(Heka && Slow && FastA && FastB && Card,
            TEXT("Heka actors"));
        if (!Heka || !Slow || !FastA || !FastB || !Card) return;
        Fixture.StartCombat();
        ANSBoardUnit* SelectedA = SelectDirect(Card->SpecialV2, *Heka);
        ANSBoardUnit* SelectedB = SelectDirect(Card->SpecialV2, *Heka);
        Checks.Expect(SelectedA == FastA && SelectedB == FastA,
            TEXT("Heka picks highest resolved AttackSpeed with stable tie"));
        ExecuteDirect(Card->SpecialV2, *Heka, *FastA);
        Checks.Expect(CountStatus(*FastA, ENSStatusEffectType::Blind) == 1 &&
            CountStatus(*Slow, ENSStatusEffectType::Blind) == 0 &&
            CountStatus(*FastB, ENSStatusEffectType::Blind) == 0,
            TEXT("Heka blinds only deterministic fastest enemy"));
    }
}

void TestDotsAndRa(UWorld* World, FChecks& Checks)
{
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Embalmer"))) return;
        const FNSCardDefinition* Card = FindBySpecial(
            *Fixture.Catalog, EmbalmerSpecial);
        ANSBoardUnit* Embalmer = Card ? Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 1, 50) : nullptr;
        ANSBoardUnit* Target = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 4, 51);
        Checks.Expect(Embalmer && Target && Card, TEXT("Embalmer actors"));
        if (!Embalmer || !Target || !Card) return;
        Fixture.StartCombat();
        const float Before = Target->GetHealth();
        Checks.Near(ExecuteDirect(Card->SpecialV2, *Embalmer, *Target), 3.0f,
            TEXT("Embalmer confirms three independent statuses"));
        Checks.Near(Target->GetHealth(), Before,
            TEXT("Embalmer has no undocumented instant burst"));
        Checks.Expect(CountStatus(*Target, ENSStatusEffectType::Bleed) == 1 &&
            CountStatus(*Target, ENSStatusEffectType::Poison) == 1 &&
            CountStatus(*Target, ENSStatusEffectType::Burn) == 1 &&
            CountStatus(*Target, ENSStatusEffectType::Marked) == 0,
            TEXT("Embalmer applies Bleed Poison Burn, never Marked"));
        UNSStatusEffectComponent* Status = Target->GetStatusEffectComponent();
        if (Status)
        {
            Status->TickComponent(1.1f, LEVELTICK_All, nullptr);
            const float AfterPeriodic = Target->GetHealth();
            Checks.Expect(AfterPeriodic < Before,
                TEXT("Poison and Burn tick independently"));
            Status->OnActionExecuted();
            Checks.Expect(Target->GetHealth() < AfterPeriodic,
                TEXT("Bleed triggers independently on action"));
        }
    }
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Ra"))) return;
        const FNSCardDefinition* Card = FindBySpecial(
            *Fixture.Catalog, RaSpecial);
        ANSBoardUnit* Ra = Card ? Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 1, 52) : nullptr;
        ANSBoardUnit* Target = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 6, 53);
        Checks.Expect(Ra && Target && Card, TEXT("Ra actors"));
        if (!Ra || !Target || !Card) return;
        Fixture.StartCombat();
        const float Before = Target->GetHealth();
        ExecuteDirect(Card->SpecialV2, *Ra, *Target);
        Checks.Expect(Target->GetHealth() < Before &&
            CountStatus(*Target, ENSStatusEffectType::Burn) == 1,
            TEXT("Ra deals high damage and applies Burn"));
        Checks.Expect(Card->SpecialV2.BaseValue > Card->ActionV2.BaseValue,
            TEXT("Ra special is data-defined high damage"));
    }
}

void TestSustainAndTaunt(UWorld* World, FChecks& Checks)
{
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Horus"))) return;
        const FNSCardDefinition* Card = FindBySpecial(
            *Fixture.Catalog, HorusSpecial);
        ANSBoardUnit* Horus = Card ? Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 1, 60) : nullptr;
        ANSBoardUnit* Low = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Player, 0, 2, 1, 61, 1000.0f);
        ANSBoardUnit* High = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Player, 0, 4, 1, 62, 1000.0f);
        ANSBoardUnit* Enemy = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 6, 63);
        Checks.Expect(Horus && Low && High && Enemy && Card,
            TEXT("Horus actors"));
        if (!Horus || !Low || !High || !Enemy || !Card) return;
        SetHealth(*Horus, Horus->GetMaxHealth() - 100.0f);
        SetHealth(*Low, 100.0f);
        SetHealth(*High, 200.0f);
        Fixture.StartCombat();
        const float HorusBefore = Horus->GetHealth();
        ExecuteDirect(Card->SpecialV2, *Horus, *Enemy);
        const float Recovered = Horus->GetHealth() - HorusBefore;
        const FNSActiveStatusEffect* Regen =
            FindStatus(*Low, ENSStatusEffectType::Regeneration);
        Checks.Expect(Recovered > 0.0f && Regen &&
            CountStatus(*High, ENSStatusEffectType::Regeneration) == 0,
            TEXT("Horus heals self then Regenerates lowest-Health ally"));
        if (Regen)
        {
            const float ExpectedTick = Recovered *
                Card->SpecialV2.GetParameter(TEXT("regen_conversion_ratio")) /
                Card->SpecialV2.GetParameter(TEXT("regen_tick_count"));
            Checks.Near(Regen->Magnitude, ExpectedTick,
                TEXT("Horus Regen derives from actual recovered Health"));
        }
    }
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("HorusFull"))) return;
        const FNSCardDefinition* Card = FindBySpecial(
            *Fixture.Catalog, HorusSpecial);
        ANSBoardUnit* Horus = Card ? Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 1, 64) : nullptr;
        ANSBoardUnit* Ally = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Player, 0, 2, 1, 65, 1000.0f);
        ANSBoardUnit* Enemy = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 6, 66);
        Checks.Expect(Horus && Ally && Enemy && Card, TEXT("Horus full actors"));
        if (!Horus || !Ally || !Enemy || !Card) return;
        SetHealth(*Ally, 100.0f);
        Fixture.StartCombat();
        ExecuteDirect(Card->SpecialV2, *Horus, *Enemy);
        Checks.Expect(CountStatus(*Ally,
            ENSStatusEffectType::Regeneration) == 0,
            TEXT("full-health Horus cannot create free Regeneration"));
    }
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Sentinel"))) return;
        const FNSCardDefinition* Card = FindBySpecial(
            *Fixture.Catalog, SentinelSpecial);
        ANSBoardUnit* Sentinel = Card ? Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 2, 67) : nullptr;
        ANSBoardUnit* Ally = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Player, 0, 2, 2, 68);
        ANSBoardUnit* Enemy = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 3, 69);
        Checks.Expect(Sentinel && Ally && Enemy && Card,
            TEXT("Sentinel actors"));
        if (!Sentinel || !Ally || !Enemy || !Card) return;
        SetHealth(*Sentinel, Sentinel->GetMaxHealth() - 100.0f);
        SetHealth(*Ally, 100.0f);
        Fixture.StartCombat();
        const float Before = Sentinel->GetHealth();
        ExecuteDirect(Card->SpecialV2, *Sentinel, *Enemy);
        Checks.Expect(Sentinel->GetHealth() > Before &&
            Sentinel->GetShield() > 0.0f &&
            CountStatus(*Sentinel, ENSStatusEffectType::Shield) == 1,
            TEXT("Sentinel converts own recovered Health into self Shield"));
        Checks.Expect(CountStatus(*Ally,
            ENSStatusEffectType::Regeneration) == 0,
            TEXT("Sentinel sustain never becomes Horus ally Regen"));
    }
    {
        FFixture Fixture(World);
        if (!PrepareFixture(Fixture, Checks, TEXT("Nakhtu"))) return;
        const FNSCardDefinition* Card = FindBySpecial(
            *Fixture.Catalog, NakhtuSpecial);
        ANSBoardUnit* Nakhtu = Card ? Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 2, 70) : nullptr;
        ANSBoardUnit* Near = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 4, 71);
        ANSBoardUnit* Far = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 8, 72);
        Checks.Expect(Nakhtu && Near && Far && Card, TEXT("Nakhtu actors"));
        if (!Nakhtu || !Near || !Far || !Card) return;
        Fixture.StartCombat();
        ExecuteDirect(Card->SpecialV2, *Nakhtu, *Nakhtu);
        Checks.Expect(Nakhtu->GetShield() > 0.0f &&
            CountStatus(*Nakhtu, ENSStatusEffectType::Shield) == 1,
            TEXT("Nakhtu receives Shield"));
        Checks.Expect(CountStatus(*Near, ENSStatusEffectType::Taunt) == 1 &&
            CountStatus(*Far, ENSStatusEffectType::Taunt) == 0 &&
            Near->GetStatusEffectComponent()->GetValidTauntSource() == Nakhtu,
            TEXT("Nakhtu Taunts only eligible nearby enemies with correct source"));
    }
}

void TestManaAutoSpecialForRoster(UWorld* World, FChecks& Checks)
{
    UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    Checks.Expect(Catalog && Catalog->IsCatalogValid(),
        TEXT("Pharaoh Mana roster prerequisites"));
    if (!Catalog) return;
    TArray<const FNSCardDefinition*> Cards;
    Catalog->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh, Cards, true);
    Checks.Expect(Cards.Num() == 10, TEXT("Pharaoh Mana roster exactly 10"));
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
        const uint32 Base = 200u + static_cast<uint32>(Index) * 3u;
        ANSBoardUnit* Caster = Fixture.SpawnCard(*Card,
            ENSBoardUnitTeam::Player, 0, 3, 2, Base);
        ANSBoardUnit* Ally = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Player, 0, 2, 2, Base + 1u);
        ANSBoardUnit* Enemy = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 3, Base + 2u);
        Checks.Expect(Caster && Ally && Enemy,
            FString::Printf(TEXT("%s Mana actors"), *Card->DisplayName));
        if (!Caster || !Ally || !Enemy) continue;
        if (Card->SpecialV2.SpecialId == HorusSpecial ||
            Card->SpecialV2.SpecialId == SentinelSpecial)
            SetHealth(*Caster, Caster->GetMaxHealth() - 100.0f);
        if (Card->SpecialV2.SpecialId == HorusSpecial)
            SetHealth(*Ally, 100.0f);
        UNSManaComponent* Mana = Caster->GetManaComponent();
        Checks.Expect(Mana != nullptr,
            FString::Printf(TEXT("%s Mana component"), *Card->DisplayName));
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
        Checks.Expect(bAccepted && Confirmed == 1 &&
            ConfirmedId == Card->SpecialV2.SpecialId,
            FString::Printf(TEXT("%s auto-confirms real special once"),
                *Card->DisplayName));
        Checks.Near(Mana->GetCurrentMana(), 0.0f,
            FString::Printf(TEXT("%s consumes Mana once"),
                *Card->DisplayName));
    }
    Checks.Expect(TotalConfirmed == 10,
        TEXT("all ten Pharaoh warriors auto-cast exactly once"));
}

void TestEternityEligibility(UWorld* World, FChecks& Checks)
{
    UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog) return;
    TArray<const FNSCardDefinition*> Cards;
    Catalog->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh, Cards, true);
    const FNSCardDefinition* ReceiverCard =
        Catalog->FindCard(TEXT("pharaoh_nakhtu_aa"));
    for (int32 Index = 0; Index < Cards.Num(); ++Index)
    {
        const FNSCardDefinition* VictimCard = Cards[Index];
        if (!VictimCard || !ReceiverCard) continue;
        FFixture Fixture(World);
        FString Failure;
        const bool bReady = Fixture.Initialize(Failure, true);
        Checks.Expect(bReady, FString::Printf(
            TEXT("Eternity %s fixture: %s"), *VictimCard->DisplayName,
            *Failure));
        if (!bReady || !Fixture.Gameplay) continue;
        const uint32 Base = 400u + static_cast<uint32>(Index) * 3u;
        ANSBoardUnit* Victim = Fixture.SpawnCard(*VictimCard,
            ENSBoardUnitTeam::Player, 0, 3, 2, Base);
        ANSBoardUnit* Receiver = Fixture.SpawnCard(*ReceiverCard,
            ENSBoardUnitTeam::Player, 0, 2, 2, Base + 1u);
        ANSBoardUnit* Killer = Fixture.SpawnDummy(
            ENSBoardUnitTeam::Enemy, 1, 3, 3, Base + 2u);
        Checks.Expect(Victim && Receiver && Killer,
            FString::Printf(TEXT("Eternity %s actors"),
                *VictimCard->DisplayName));
        if (!Victim || !Receiver || !Killer) continue;
        Fixture.Gameplay->RegisterPlayer(
            0, ENSDeckTheme::LandsOfPharaoh, 10);
        Fixture.Gameplay->RegisterPlayer(
            1, ENSDeckTheme::PowerfulFamily, 10);
        Checks.Expect(Fixture.Gameplay->RegisterUnit(Victim, 0,
                ENSDeckTheme::LandsOfPharaoh) &&
            Fixture.Gameplay->RegisterUnit(Receiver, 0,
                ENSDeckTheme::LandsOfPharaoh),
            FString::Printf(TEXT("%s and receiver register for Eternity"),
                *VictimCard->DisplayName));
        Fixture.Gameplay->BeginPreparation(1);
        Fixture.Gameplay->BeginCombat(1);
        Fixture.StartCombat();
        Victim->ReceiveStatusDamage(Victim->GetMaxHealth() * 2.0f, Killer);
        const FNSGameplayV2FactionDebugSnapshot Snapshot =
            Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Expect(Snapshot.EternitySouls == 1 &&
            Snapshot.EternityRecipient.IsValid(),
            FString::Printf(TEXT("%s death creates exactly one Soul"),
                *VictimCard->DisplayName));
        Checks.Expect(Receiver->GetGameplayV2StatModifierSources().Contains(
            EternitySource), FString::Printf(
                TEXT("%s death applies current Eternity layer"),
                *VictimCard->DisplayName));
        Fixture.Combat->NotifyUnitDied(Victim, Killer);
        Checks.Expect(Fixture.Gameplay->GetDebugSnapshot(0).EternitySouls == 1,
            FString::Printf(TEXT("%s death deduplicates"),
                *VictimCard->DisplayName));
    }
}

void TestFourRealPowersAndCleanup(UWorld* World, FChecks& Checks)
{
    FFixture Fixture(World);
    if (!PrepareFixture(Fixture, Checks,
        TEXT("FourRealPowers"), true)) return;
    if (!Fixture.Catalog || !Fixture.Gameplay) return;
    const FNSCardDefinition* PharaohA =
        Fixture.Catalog->FindCard(TEXT("pharaoh_nakhtu_aa"));
    const FNSCardDefinition* PharaohB =
        Fixture.Catalog->FindCard(TEXT("pharaoh_sobek_scale"));
    const FNSCardDefinition* Steam =
        Fixture.Catalog->FindCard(TEXT("steam_pressure_rifleman"));
    const FNSCardDefinition* RoundReference =
        Fixture.Catalog->FindCard(TEXT("round_table_king_arthur"));
    const FNSCardDefinition* RoundOther =
        Fixture.Catalog->FindCard(TEXT("round_table_sir_lancelot"));
    const FNSCardDefinition* Family =
        Fixture.Catalog->FindCard(TEXT("powerful_family_caporegime"));
    Checks.Expect(PharaohA && PharaohB && Steam && RoundReference &&
        RoundOther && Family, TEXT("four-power real roster definitions"));
    if (!PharaohA || !PharaohB || !Steam || !RoundReference ||
        !RoundOther || !Family) return;

    ANSBoardUnit* PharaohReceiver = Fixture.SpawnCard(*PharaohA,
        ENSBoardUnitTeam::Enemy, 0, 3, 7, 700);
    ANSBoardUnit* PharaohVictim = Fixture.SpawnCard(*PharaohB,
        ENSBoardUnitTeam::Enemy, 0, 3, 6, 701);
    ANSBoardUnit* SteamReceiver = Fixture.SpawnCard(*Steam,
        ENSBoardUnitTeam::Player, 1, 3, 3, 702);
    ANSBoardUnit* EqualityReference = Fixture.SpawnCard(*RoundReference,
        ENSBoardUnitTeam::Player, 2, 2, 2, 703);
    ANSBoardUnit* EqualityOther = Fixture.SpawnCard(*RoundOther,
        ENSBoardUnitTeam::Player, 2, 2, 1, 704);
    ANSBoardUnit* FortuneUnit = Fixture.SpawnCard(*Family,
        ENSBoardUnitTeam::Player, 3, 4, 1, 705);
    Checks.Expect(PharaohReceiver && PharaohVictim && SteamReceiver &&
        EqualityReference && EqualityOther && FortuneUnit,
        TEXT("four-power real actors"));
    if (!PharaohReceiver || !PharaohVictim || !SteamReceiver ||
        !EqualityReference || !EqualityOther || !FortuneUnit) return;

    Fixture.Gameplay->RegisterPlayer(0, ENSDeckTheme::LandsOfPharaoh, 10);
    Fixture.Gameplay->RegisterPlayer(1, ENSDeckTheme::SteamAge, 10);
    Fixture.Gameplay->RegisterPlayer(2, ENSDeckTheme::RoundTable, 10);
    Fixture.Gameplay->RegisterPlayer(3, ENSDeckTheme::PowerfulFamily, 20);
    Checks.Expect(Fixture.Gameplay->RegisterUnit(PharaohReceiver) &&
        Fixture.Gameplay->RegisterUnit(PharaohVictim) &&
        Fixture.Gameplay->RegisterUnit(SteamReceiver) &&
        Fixture.Gameplay->RegisterUnit(EqualityReference) &&
        Fixture.Gameplay->RegisterUnit(EqualityOther) &&
        Fixture.Gameplay->RegisterUnit(FortuneUnit),
        TEXT("real units register in four powers"));
    Fixture.Gameplay->BeginPreparation(1);
    FString Selection;
    Checks.Expect(Fixture.Gameplay->TrySetPressureReceiver(1,
            SteamReceiver->GetSourceCardInstanceId(), Selection),
        TEXT("real Steam receiver selected"));
    Checks.Expect(Fixture.Gameplay->TrySetEqualityReference(2,
            EqualityReference->GetSourceCardInstanceId(), Selection),
        TEXT("real Round Table reference selected"));
    Fixture.Gameplay->BeginCombat(1);
    Fixture.StartCombat();

    UNSManaComponent* SteamMana = SteamReceiver->GetManaComponent();
    if (SteamMana)
        SteamMana->Configure(Steam->ManaV2, Steam->SpecialV2,
            MakeStrategy(Steam->SpecialV2));
    SteamReceiver->ReceiveV2ActionDamage(30.0f, PharaohReceiver,
        false, 0.80f, ENSGameplayV2DamageKind::BasicAttack);
    const float PressureBefore =
        Fixture.Gameplay->GetDebugSnapshot(1).Pressure;
    int32 SteamConfirmed = 0;
    FName SteamConfirmedId;
    FDelegateHandle SteamHandle;
    if (SteamMana)
        SteamHandle = SteamMana->OnSpecialConfirmed().AddLambda(
            [&SteamConfirmed, &SteamConfirmedId](const FName SpecialId,
                ANSBoardUnit*, const float Applied,
                const FNSGameplayV2SpecialPowerContext&)
            {
                if (Applied > 0.0f)
                {
                    ++SteamConfirmed;
                    SteamConfirmedId = SpecialId;
                }
            });
    const bool bSteamManaAccepted = SteamMana &&
        SteamMana->AddManaForTest(100.0f);
    if (SteamMana)
        SteamMana->OnSpecialConfirmed().Remove(SteamHandle);
    Checks.Expect(PressureBefore > 0.0f && bSteamManaAccepted &&
        SteamConfirmed == 1 &&
        SteamConfirmedId == Steam->SpecialV2.SpecialId &&
        Fixture.Gameplay->GetDebugSnapshot(1).Pressure <
            PressureBefore,
        TEXT("Pressure strengthens and is consumed by real Steam special"));

    PharaohVictim->ReceiveStatusDamage(
        PharaohVictim->GetMaxHealth() * 2.0f, SteamReceiver);
    const FNSGameplayV2FactionDebugSnapshot PharaohSnapshot =
        Fixture.Gameplay->GetDebugSnapshot(0);
    const FNSGameplayV2FactionDebugSnapshot RoundSnapshot =
        Fixture.Gameplay->GetDebugSnapshot(2);
    const FNSGameplayV2FactionDebugSnapshot FamilySnapshot =
        Fixture.Gameplay->GetDebugSnapshot(3);
    Checks.Expect(PharaohSnapshot.EternitySouls == 1 &&
        PharaohReceiver->GetGameplayV2StatModifierSources().Contains(
            EternitySource), TEXT("Eternity reacts to real Pharaoh death"));
    Checks.Expect(RoundSnapshot.ActiveEqualityReference ==
            EqualityReference->GetSourceCardInstanceId() &&
        RoundSnapshot.EqualitySharedMagnitude > 0.0f &&
        !EqualityOther->GetGameplayV2StatModifierSources().IsEmpty(),
        TEXT("Equality uses real Round Table reference and unit"));
    Checks.Expect(FamilySnapshot.FortuneScalar > 1.0f &&
        !FortuneUnit->GetGameplayV2StatModifierSources().IsEmpty(),
        TEXT("Fortune strengthens real Family warrior"));

    Fixture.Gameplay->EndCombat();
    Fixture.Combat->StopCombatAndPrepare();
    Checks.Expect(Fixture.Gameplay->GetDebugSnapshot(0).EternitySouls == 0 &&
        FMath::IsNearlyZero(Fixture.Gameplay->GetDebugSnapshot(1).Pressure) &&
        !Fixture.Gameplay->GetDebugSnapshot(2).ActiveEqualityReference.IsValid(),
        TEXT("faction resources and active references clean at round end"));
    Checks.Expect(PharaohReceiver->GetGameplayV2StatModifierSources().IsEmpty() &&
        EqualityOther->GetGameplayV2StatModifierSources().IsEmpty() &&
        FortuneUnit->GetGameplayV2StatModifierSources().IsEmpty(),
        TEXT("named faction modifiers do not leak into next round"));
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Fixture.Units)
    {
        if (const ANSBoardUnit* Unit = Entry.Get())
            Checks.Expect(!Unit->GetStatusEffectComponent() ||
                Unit->GetStatusEffectComponent()->GetActiveStatuses().IsEmpty(),
                FString::Printf(TEXT("%s has no status leak"),
                    *Unit->GetCardId().ToString()));
    }

    Fixture.Gameplay->BeginPreparation(2);
    Fixture.Gameplay->BeginCombat(2);
    Fixture.StartCombat();
    Checks.Expect(Fixture.Gameplay->GetDebugSnapshot(0).EternitySouls == 0 &&
        FMath::IsNearlyZero(Fixture.Gameplay->GetDebugSnapshot(1).Pressure) &&
        Fixture.Gameplay->GetDebugSnapshot(2).ActiveEqualityReference ==
            EqualityReference->GetSourceCardInstanceId() &&
        EqualityOther->GetGameplayV2StatModifierSources().Contains(
            EqualitySource),
        TEXT("second round resets resources and reapplies selected power once"));
    Fixture.Gameplay->EndCombat();
    Fixture.Combat->StopCombatAndPrepare();
    Checks.Expect(PharaohReceiver->GetGameplayV2StatModifierSources().IsEmpty() &&
        EqualityOther->GetGameplayV2StatModifierSources().IsEmpty() &&
        FortuneUnit->GetGameplayV2StatModifierSources().IsEmpty(),
        TEXT("second consecutive round also cleans all named modifiers"));
}
}

bool FNSPharaohV2TestSuite::Run(UWorld* World, FString& OutDetails)
{
    FChecks Checks;
    if (!World || World->GetNetMode() == NM_Client)
    {
        Checks.Expect(false, TEXT("authoritative World unavailable"));
        return Checks.Finish(OutDetails);
    }
    TestRosterAndForty(World, Checks);
    TestSobekAndTahtib(World, Checks);
    TestBastetAndEternityChain(World, Checks);
    TestAnubisAndHeka(World, Checks);
    TestDotsAndRa(World, Checks);
    TestSustainAndTaunt(World, Checks);
    TestManaAutoSpecialForRoster(World, Checks);
    TestEternityEligibility(World, Checks);
    TestFourRealPowersAndCleanup(World, Checks);
    return Checks.Finish(OutDetails);
}
