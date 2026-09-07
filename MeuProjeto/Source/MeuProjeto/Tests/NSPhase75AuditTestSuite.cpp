#include "Tests/NSPhase75AuditTestSuite.h"

#include "Board/NSBoardGrid.h"
#include "Board/NSBoardGameMode.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSCombatSummaryComponent.h"
#include "Combat/NSStatusEffectComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayV2/NSManaComponent.h"
#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"
#include "GameplayV2/NSSpecialAbilityStrategy.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Match/NSMatchRandomComponent.h"
#include "Core/NSMatchGameState.h"
#include "Strategy/NSDoctrineCatalogSubsystem.h"
#include "Strategy/NSDoctrineComponent.h"
#include "Strategy/NSCouncilCatalogSubsystem.h"
#include "Strategy/NSWarCouncilV2Component.h"
#include "Telemetry/NSLocalTelemetrySubsystem.h"
#include "Units/NSBoardUnit.h"

namespace
{
struct FAuditChecks
{
    int32 Total = 0;
    int32 Failed = 0;
    void Check(const FString& Scenario, const bool bPass, const FString& Evidence)
    {
        ++Total;
        Failed += bPass ? 0 : 1;
        UE_LOG(LogTemp, Display, TEXT("PHASE75_CASE: %s Result=%s %s"),
            *Scenario, bPass ? TEXT("PASS") : TEXT("FAIL"), *Evidence);
    }
};

struct FFixture
{
    UWorld* World;
    AActor* Owner = nullptr;
    UNSCombatCoordinatorComponent* Combat = nullptr;
    UNSCardCatalogSubsystem* Catalog = nullptr;
    TArray<TWeakObjectPtr<ANSBoardUnit>> Spawned;
    uint32 NextId = 1;

    explicit FFixture(UWorld* InWorld) : World(InWorld)
    {
        Catalog = World && World->GetGameInstance()
            ? World->GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        Owner = World ? World->SpawnActor<AActor>() : nullptr;
        if (Owner)
        {
            Combat = NewObject<UNSCombatCoordinatorComponent>(Owner);
            Owner->AddInstanceComponent(Combat);
            Combat->RegisterComponent();
            Combat->SetPresentationVisible(false);
        }
    }
    ~FFixture()
    {
        if (Combat) Combat->StopCombatAndPrepare();
        if (Combat) Combat->ResetUnits();
        for (const auto& Entry : Spawned)
            if (ANSBoardUnit* Unit = Entry.Get()) Unit->Destroy();
        if (Owner) Owner->Destroy();
    }
    ANSBoardUnit* Spawn(const ENSBoardUnitTeam Team, const int32 Row,
        const int32 Column, const FNSCardDefinition* Card = nullptr,
        const float Health = 10000.0f)
    {
        ANSBoardUnit* Unit = World && Combat ? World->SpawnActor<ANSBoardUnit>() : nullptr;
        if (!Unit) return nullptr;
        const uint32 Id = NextId++;
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
            Card ? Card->UnitVariant : 1, 1, 1, Card ? Card->VisualId : NAME_None,
            Card ? Card->Ability : ENSCardAbility::None, FGuid(0x75, 0, 0, Id),
            Card ? Card->CardId : FName(*FString::Printf(TEXT("audit_dummy_%u"), Id)));
        Unit->ConfigureGameplayV2Ownership(Team == ENSBoardUnitTeam::Player ? 0 : 1,
            Card ? Card->Deck : ENSDeckTheme::PowerfulFamily);
        Unit->SetCombatRandomSeedForTest(7500 + Id);
        if (!Card)
        {
            FNSWarriorStatsV2 Stats;
            Stats.MaxHealth = Health;
            Stats.Attack = 10.0f;
            Stats.Defense = 0.0f;
            Stats.AttackSpeed = 0.1f;
            Stats.MoveSpeed = 1.0f;
            Stats.AttackRange = 1.0f;
            Stats.CriticalChance = 0.0f;
            FNSWarriorActionDefinition Action;
            Action.ActionId = TEXT("audit_basic");
            Action.DisplayName = TEXT("Audit Basic");
            Action.ActionType = ENSCombatActionType::Damage;
            Action.TargetType = ENSCombatTargetType::Enemy;
            Action.TargetPriority = ENSCombatTargetPriority::Nearest;
            Action.BaseValue = 10.0f;
            Action.Range = 1.0f;
            Action.ActionRateScale = 0.1f;
            Action.bCanCritical = false;
            Unit->ConfigureCombatV2ForTest(Stats, Action, ENSWarriorRole::Tank);
        }
        Combat->RegisterUnit(Unit);
        Spawned.Add(Unit);
        return Unit;
    }
    const FNSCardDefinition* FindSpecial(const FName SpecialId) const
    {
        if (!Catalog) return nullptr;
        for (const ENSDeckTheme Theme : {ENSDeckTheme::PowerfulFamily,
            ENSDeckTheme::RoundTable, ENSDeckTheme::SteamAge, ENSDeckTheme::LandsOfPharaoh})
        {
            TArray<const FNSCardDefinition*> Cards;
            Catalog->GetCardsForDeck(Theme, Cards, true);
            for (const auto* Card : Cards)
                if (Card && Card->SpecialV2.SpecialId == SpecialId) return Card;
        }
        return nullptr;
    }
};

FNSStatusEffectDefinition Status(const FName Id, const ENSStatusEffectType Type,
    const float Duration, const float Magnitude = 0.0f, const float Interval = 0.0f)
{
    FNSStatusEffectDefinition D;
    D.EffectId = Id;
    D.DisplayName = Id.ToString();
    D.EffectType = Type;
    D.Duration = Duration;
    D.Magnitude = Magnitude;
    D.TickInterval = Interval;
    D.bPositive = Type == ENSStatusEffectType::Shield ||
        Type == ENSStatusEffectType::Invisibility;
    return D;
}

void TestForty(UWorld* World, FAuditChecks& Checks)
{
    UNSCardCatalogSubsystem* Catalog = World->GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>();
    ANSBoardGameMode* Mode = World->GetAuthGameMode<ANSBoardGameMode>();
    UNSGameplayV2CoordinatorComponent* Powers = Mode ? Mode->GetGameplayV2Coordinator() : nullptr;
    int32 Warriors = 0;
    for (const ENSDeckTheme Theme : {ENSDeckTheme::PowerfulFamily,
        ENSDeckTheme::RoundTable, ENSDeckTheme::SteamAge, ENSDeckTheme::LandsOfPharaoh})
    {
        TArray<const FNSCardDefinition*> Cards;
        Catalog->GetCardsForDeck(Theme, Cards, true);
        // Contabile's real strategy requires the GameMode faction service, as
        // in the existing dedicated faction fixture. Prepare this dependency;
        // never treat its absence from an isolated fixture as a gameplay bug.
        if (Powers)
        {
            Powers->RegisterPlayer(0, Theme, 10);
            Powers->BeginPreparation(75);
            Powers->BeginCombat(75);
        }
        for (const FNSCardDefinition* Card : Cards)
        {
            if (!Card) continue;
            ++Warriors;
            FFixture F(World);
            ANSBoardUnit* Caster = F.Spawn(ENSBoardUnitTeam::Player, 2, 2, Card);
            ANSBoardUnit* Ally = F.Spawn(ENSBoardUnitTeam::Player, 1, 2);
            ANSBoardUnit* Enemy = F.Spawn(ENSBoardUnitTeam::Enemy, 2, 3);
            const FString Prefix = TEXT("WARRIOR.") + Card->CardId.ToString();
            Checks.Check(Prefix + TEXT(".spawn"), Caster && Ally && Enemy,
                TEXT("Real catalog definition, isolated authoritative actors"));
            if (!Caster || !Ally || !Enemy) continue;
            Caster->ReceiveStatusDamage(Caster->GetMaxHealth() * 0.3f);
            Ally->ReceiveStatusDamage(5000.0f);
            UNSManaComponent* Mana = Caster->GetManaComponent();
            F.Combat->StartCombat();
            const FNSPredictedTarget Target = F.Combat->PredictCurrentTarget(Caster);
            Checks.Check(Prefix + TEXT(".target"), Target.IsValid(),
                FString::Printf(TEXT("Target=%s Rule=%s"), *Target.TargetCardId.ToString(), *Target.Rule.ToString()));
            for (int32 Step = 0; Step < 30 && !Caster->HasAttackedDuringCombat(); ++Step)
                Caster->Tick(0.1f);
            Checks.Check(Prefix + TEXT(".basic"), Caster->HasAttackedDuringCombat(),
                FString::Printf(TEXT("Damage=%.2f Healing=%.2f"), Caster->GetCombatDamageDealt(), Caster->GetCombatHealingDone()));
            Checks.Check(Prefix + TEXT(".mana_attack"), Mana && Mana->GetCurrentMana() > 0.0f,
                FString::Printf(TEXT("Mana=%.2f"), Mana ? Mana->GetCurrentMana() : -1.0f));
            if (!Mana) continue;
            int32 Confirmed = 0;
            float Applied = 0.0f;
            const FDelegateHandle Handle = Mana->OnSpecialConfirmed().AddLambda(
                [&Confirmed, &Applied](FName, ANSBoardUnit*, float Value, const FNSGameplayV2SpecialPowerContext&)
                { ++Confirmed; Applied += Value; });
            Mana->RestoreMana(0.0f, true);
            Mana->AddManaForTest(100.0f);
            Mana->OnSpecialConfirmed().Remove(Handle);
            Checks.Check(Prefix + TEXT(".special"), Confirmed == 1 && Applied > 0.0f && FMath::IsNearlyZero(Mana->GetCurrentMana()),
                FString::Printf(TEXT("Special=%s Confirmed=%d Applied=%.2f Mana=%.2f"),
                    *Card->SpecialV2.SpecialId.ToString(), Confirmed, Applied, Mana->GetCurrentMana()));
            Caster->ReceiveStatusDamage(1000000.0f, Enemy);
            Checks.Check(Prefix + TEXT(".death"), !Caster->IsUnitAlive() &&
                Caster->GetStatusEffectComponent()->GetActiveStatuses().IsEmpty(), TEXT("Lethal damage clears status state"));
            Caster->ResetForPreparation();
            Checks.Check(Prefix + TEXT(".reset"), Caster->IsUnitAlive() && !Caster->IsInCombat() &&
                FMath::IsNearlyEqual(Caster->GetHealth(), Caster->GetMaxHealth()) &&
                FMath::IsNearlyZero(Mana->GetCurrentMana()) &&
                Caster->GetStatusEffectComponent()->GetActiveStatuses().IsEmpty(), TEXT("Alive, max HP, zero Mana and no combat statuses"));
        }
    }
    Checks.Check(TEXT("WARRIOR.roster40"), Warriors == 40, FString::Printf(TEXT("Executed=%d"), Warriors));
    if (Powers) Powers->EndCombat();
}

void TestPeriodicAndDeath(UWorld* World, FAuditChecks& Checks)
{
    for (const float Step : {0.1f, 1.0f})
    {
        FFixture F(World);
        ANSBoardUnit* Unit = F.Spawn(ENSBoardUnitTeam::Player, 2, 2, nullptr, 1000.0f);
        if (!Unit) continue;
        auto* Effects = Unit->GetStatusEffectComponent();
        Effects->ApplyStatus(Status(TEXT("audit_burn_duration"), ENSStatusEffectType::Burn, 0.5f, 10.0f, 0.25f), nullptr);
        for (float Time = 0.0f; Time < 1.0f - KINDA_SMALL_NUMBER; Time += Step)
            Effects->TickComponent(Step, LEVELTICK_All, nullptr);
        const float Damage = 1000.0f - Unit->GetHealth();
        Checks.Check(FString::Printf(TEXT("STATUS.periodic_duration.step_%.1f"), Step),
            FMath::IsNearlyEqual(Damage, 20.0f),
            FString::Printf(TEXT("Duration=0.5 TickInterval=0.25 Magnitude=10 ExpectedDamage=20 ActualDamage=%.2f"), Damage));
    }
    {
        FFixture F(World);
        ANSBoardUnit* Unit = F.Spawn(ENSBoardUnitTeam::Player, 2, 2,
            nullptr, 1000.0f);
        if (Unit)
        {
            UNSStatusEffectComponent* Effects = Unit->GetStatusEffectComponent();
            Effects->ApplyStatus(Status(TEXT("audit_exact_boundary"),
                ENSStatusEffectType::Burn, 0.25f, 10.0f, 0.25f), nullptr);
            Effects->TickComponent(0.25f, LEVELTICK_All, nullptr);
            Effects->TickComponent(1.0f, LEVELTICK_All, nullptr);
            const float Damage = 1000.0f - Unit->GetHealth();
            Checks.Check(TEXT("STATUS.periodic_exact_expiration_boundary"),
                FMath::IsNearlyEqual(Damage, 10.0f) &&
                    Effects->GetActiveStatuses().IsEmpty(),
                FString::Printf(TEXT("ExpectedDamage=10 ActualDamage=%.2f Expired=%s"),
                    Damage, Effects->GetActiveStatuses().IsEmpty()
                        ? TEXT("true") : TEXT("false")));
        }
    }
    {
        FFixture F(World);
        ANSBoardUnit* Unit = F.Spawn(ENSBoardUnitTeam::Player, 2, 2,
            nullptr, 1000.0f);
        if (Unit)
        {
            UNSStatusEffectComponent* Effects = Unit->GetStatusEffectComponent();
            Effects->ApplyStatus(Status(TEXT("audit_before_first_tick"),
                ENSStatusEffectType::Burn, 0.24f, 10.0f, 0.25f), nullptr);
            Effects->TickComponent(1.0f, LEVELTICK_All, nullptr);
            const float Damage = 1000.0f - Unit->GetHealth();
            Checks.Check(TEXT("STATUS.periodic_expires_before_first_tick"),
                FMath::IsNearlyZero(Damage) &&
                    Effects->GetActiveStatuses().IsEmpty(),
                FString::Printf(TEXT("ExpectedDamage=0 ActualDamage=%.2f"), Damage));
        }
    }
    {
        FFixture F(World);
        ANSBoardUnit* Unit = F.Spawn(ENSBoardUnitTeam::Player, 2, 2,
            nullptr, 1000.0f);
        if (Unit)
        {
            UNSStatusEffectComponent* Effects = Unit->GetStatusEffectComponent();
            FNSStatusEffectDefinition Poison = Status(TEXT("audit_poison_stack"),
                ENSStatusEffectType::Poison, 0.5f, 10.0f, 0.25f);
            Poison.StackPolicy = ENSStatusStackPolicy::StackIntensity;
            Poison.MaxStacks = 2;
            Effects->ApplyStatus(Poison, nullptr);
            Effects->ApplyStatus(Poison, nullptr);
            Effects->TickComponent(1.0f, LEVELTICK_All, nullptr);
            const float Damage = 1000.0f - Unit->GetHealth();
            Checks.Check(TEXT("STATUS.periodic_stacked_poison_long_delta"),
                FMath::IsNearlyEqual(Damage, 40.0f),
                FString::Printf(TEXT("ExpectedDamage=40 ActualDamage=%.2f"), Damage));
        }
    }
    {
        FFixture F(World);
        ANSBoardUnit* Unit = F.Spawn(ENSBoardUnitTeam::Player, 2, 2,
            nullptr, 100.0f);
        if (Unit)
        {
            Unit->ReceiveStatusDamage(50.0f);
            UNSStatusEffectComponent* Effects = Unit->GetStatusEffectComponent();
            FNSStatusEffectDefinition Regeneration = Status(
                TEXT("audit_regeneration_duration"),
                ENSStatusEffectType::Regeneration, 0.5f, 10.0f, 0.25f);
            Regeneration.bPositive = true;
            Effects->ApplyStatus(Regeneration, nullptr);
            Effects->TickComponent(1.0f, LEVELTICK_All, nullptr);
            Checks.Check(TEXT("STATUS.periodic_regeneration_long_delta"),
                FMath::IsNearlyEqual(Unit->GetHealth(), 70.0f) &&
                    Effects->GetActiveStatuses().IsEmpty(),
                FString::Printf(TEXT("ExpectedHealth=70 ActualHealth=%.2f"),
                    Unit->GetHealth()));
        }
    }
    for (int32 Repeat = 0; Repeat < 20; ++Repeat)
    {
        FFixture F(World);
        ANSBoardUnit* Unit = F.Spawn(ENSBoardUnitTeam::Player, 2, 2, nullptr, 5.0f);
        if (!Unit) continue;
        auto* Effects = Unit->GetStatusEffectComponent();
        Effects->ApplyStatus(Status(TEXT("audit_mark"), ENSStatusEffectType::Marked, 2.0f), nullptr);
        Effects->ApplyStatus(Status(TEXT("audit_lethal_dot"), ENSStatusEffectType::Burn, 2.0f, 10.0f, 0.1f), nullptr);
        Effects->TickComponent(1.0f, LEVELTICK_All, nullptr);
        Checks.Check(FString::Printf(TEXT("STATUS.dot_death_%02d"), Repeat), !Unit->IsUnitAlive() &&
            Effects->GetActiveStatuses().IsEmpty(), TEXT("DoT clears array while iterating, no crash"));
    }
}

void TestMovementMana(UWorld* World, FAuditChecks& Checks)
{
    FFixture F(World);
    const FNSCardDefinition* Card = F.FindSpecial(TEXT("pharaoh_escamas_serrote"));
    ANSBoardUnit* Caster = F.Spawn(ENSBoardUnitTeam::Player, 2, 1, Card);
    ANSBoardUnit* Enemy = F.Spawn(ENSBoardUnitTeam::Enemy, 2, 4);
    if (!Card || !Caster || !Enemy) return;
    F.Combat->StartCombat();
    auto* Mana = Caster->GetManaComponent();
    Mana->AddManaForTest(100.0f);
    Checks.Check(TEXT("MANA.invalid_range_retains_100"), Mana->IsManaFull(), TEXT("Sobek at distance 3, Special range 2"));
    const float MoveStep = 0.1f;
    for (int32 Step = 0; Step < 100 && FMath::Abs(Enemy->GetVisualColumn() - Caster->GetVisualColumn()) > 1.9f; ++Step)
        Caster->Tick(MoveStep);
    const float Distance = FVector2D::Distance(FVector2D(Caster->GetVisualColumn(), Caster->GetVisualRow()),
        FVector2D(Enemy->GetVisualColumn(), Enemy->GetVisualRow()));
    const float BeforeReevaluation = Mana->GetCurrentMana();
    const bool bExplicitAccepted = Mana->RequestSpecialReevaluation();
    Checks.Check(TEXT("MANA.movement_enters_special_range"), BeforeReevaluation < 100.0f,
        FString::Printf(TEXT("Distance=%.3f Range=2 ManaBeforeManualReevaluation=%.1f ExplicitReevaluationCasts=%s ManaAfter=%.1f"),
            Distance, BeforeReevaluation, bExplicitAccepted ? TEXT("true") : TEXT("false"), Mana->GetCurrentMana()));
}

void TestBoundsAndTargeting(UWorld* World, FAuditChecks& Checks)
{
    for (const FVector2D Direction : {FVector2D(-1,0),FVector2D(1,0),FVector2D(0,-1),FVector2D(0,1)})
    {
        FFixture F(World);
        ANSBoardUnit* Unit = F.Spawn(ENSBoardUnitTeam::Player, 2, 2);
        if (!Unit) continue;
        F.Combat->StartCombat();
        Unit->ApplyForcedMovement(Direction, 100.0f, 0.5f);
        Unit->Tick(0.6f);
        const auto InBounds = [Unit]() { return Unit->GetVisualColumn() >= 0 && Unit->GetVisualColumn() <= 7 && Unit->GetVisualRow() >= 0 && Unit->GetVisualRow() <= 4; };
        Checks.Check(TEXT("BOUNDS.push.") + Direction.ToString(), InBounds(), TEXT("Hostile push clamped to playable board"));
        Unit->ApplySelfPropelledMovement(-Direction, 100.0f, 0.5f);
        Unit->Tick(0.6f);
        Checks.Check(TEXT("BOUNDS.charge.") + Direction.ToString(), InBounds(), TEXT("Self-propelled movement clamped"));
        Unit->ApplyCombatLeapTo(Direction * 100.0f);
        Checks.Check(TEXT("BOUNDS.jump.") + Direction.ToString(), InBounds(), TEXT("Instant leap clamped"));
    }
    FFixture F(World);
    ANSBoardUnit* Attacker = F.Spawn(ENSBoardUnitTeam::Player, 2, 2);
    ANSBoardUnit* Taunter = F.Spawn(ENSBoardUnitTeam::Enemy, 2, 3);
    ANSBoardUnit* Other = F.Spawn(ENSBoardUnitTeam::Enemy, 3, 3);
    if (!Attacker || !Taunter || !Other) return;
    F.Combat->StartCombat();
    Attacker->GetStatusEffectComponent()->ApplyStatus(Status(TEXT("audit_taunt"), ENSStatusEffectType::Taunt, 2.0f), Taunter);
    Attacker->Tick(0.1f);
    Taunter->GetStatusEffectComponent()->ApplyStatus(Status(TEXT("audit_invisible"), ENSStatusEffectType::Invisibility, 2.0f), Taunter);
    Checks.Check(TEXT("TARGET.invisibility_taunt_lock"), F.Combat->SelectCombatV2Target(Attacker) == Other,
        TEXT("Invisible Taunt source rejected; target lock moves to visible enemy"));
    Taunter->ReceiveStatusDamage(1000000.0f, Attacker);
    Attacker->GetStatusEffectComponent()->TickComponent(0.1f, LEVELTICK_All, nullptr);
    Checks.Check(TEXT("TARGET.taunt_source_death"), Attacker->GetStatusEffectComponent()->GetValidTauntSource() == nullptr,
        TEXT("Dead source removed safely"));
    Other->HealUnit(1000000.0f);
    Checks.Check(TEXT("HEAL.no_overheal"), Other->GetHealth() <= Other->GetMaxHealth(), TEXT("Heal clamped to maximum health"));
}
}

bool FNSPhase75AuditTestSuite::Run(UWorld* World, FString& OutDetails)
{
    if (!World || !World->GetGameInstance()) { OutDetails = TEXT("World unavailable"); return false; }
    if (FParse::Param(FCommandLine::Get(), TEXT("Phase75ExtendedAudit")))
        return RunExtended(World, OutDetails);
    FAuditChecks Checks;
    TestForty(World, Checks);
    TestPeriodicAndDeath(World, Checks);
    TestMovementMana(World, Checks);
    TestBoundsAndTargeting(World, Checks);
    OutDetails = FString::Printf(TEXT("Scenarios=%d Passed=%d Failed=%d AuditOnly=true GameplayFixes=0"),
        Checks.Total, Checks.Total - Checks.Failed, Checks.Failed);
    return Checks.Failed == 0;
}

bool FNSPhase75AuditTestSuite::RunExtended(UWorld* World, FString& OutDetails)
{
    FAuditChecks Checks;
    ANSBoardGameMode* Mode = World ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (!Mode || !Mode->GameplayV2Coordinator || !Mode->CombatCoordinator) return false;
    // The entire method runs only under Phase75AuditTest + Phase75ExtendedAudit.
    // Actor components and strategies are production implementations; no rules
    // are replaced. Fixture mutations are discarded when this process exits.
    for (const ENSStatusEffectType Type : {ENSStatusEffectType::Stun, ENSStatusEffectType::Blind})
    {
        FFixture F(World);
        const auto* Card = F.FindSpecial(TEXT("pharaoh_escamas_serrote"));
        auto* Caster = F.Spawn(ENSBoardUnitTeam::Player, 2, 2, Card);
        auto* Enemy = F.Spawn(ENSBoardUnitTeam::Enemy, 2, 3);
        Checks.Check(TEXT("COMBO.control_fixture"), Card && Caster && Enemy, TEXT("Sobek, real status and Mana components"));
        if (!Card || !Caster || !Enemy) continue;
        F.Combat->StartCombat();
        auto* Effects = Caster->GetStatusEffectComponent();
        auto* Mana = Caster->GetManaComponent();
        Effects->ApplyStatus(Status(TEXT("audit_control"), Type, 0.3f, 1.0f), Enemy);
        Mana->AddManaForTest(100.0f);
        if (Type == ENSStatusEffectType::Stun)
        {
            Checks.Check(TEXT("COMBO.stun_retains_full_mana"), Mana->IsManaFull(), TEXT("Special blocked while stunned"));
            Effects->TickComponent(0.4f, LEVELTICK_All, nullptr);
            Checks.Check(TEXT("COMBO.stun_expiry_casts"), !Mana->IsManaFull() && Enemy->GetHealth() < Enemy->GetMaxHealth(),
                FString::Printf(TEXT("Mana=%.1f EnemyHP=%.1f"), Mana->GetCurrentMana(), Enemy->GetHealth()));
        }
        else
        {
            Checks.Check(TEXT("COMBO.blind_special_safe"), Caster->IsUnitAlive() && Mana->GetCurrentMana() >= 0 &&
                Mana->GetCurrentMana() <= 100, TEXT("Blind + auto-Special executes without invalid state; no new accuracy rule inferred"));
        }
    }
    {
        FFixture F(World);
        const auto* Card = F.FindSpecial(TEXT("pharaoh_executor"));
        auto* Caster = F.Spawn(ENSBoardUnitTeam::Player, 2, 2, Card);
        auto* Enemy = F.Spawn(ENSBoardUnitTeam::Enemy, 2, 3, nullptr, 1000);
        Checks.Check(TEXT("COMBO.execute_fixture"), Card && Caster && Enemy, TEXT("Anubis against shielded low-HP enemy"));
        if (Card && Caster && Enemy)
        {
            Enemy->ReceiveStatusDamage(900);
            Enemy->ApplyShield(5000);
            F.Combat->StartCombat();
            Caster->GetManaComponent()->AddManaForTest(100);
            Checks.Check(TEXT("COMBO.execute_ignores_shield_survival"), !Enemy->IsUnitAlive() && Caster->GetShield() > 0,
                FString::Printf(TEXT("TargetAlive=%s CasterShield=%.1f"), Enemy->IsUnitAlive()?TEXT("true"):TEXT("false"), Caster->GetShield()));
        }
    }
    {
        FFixture F(World);
        const auto* Card = F.FindSpecial(TEXT("pharaoh_garras_de_bastet"));
        auto* Caster = F.Spawn(ENSBoardUnitTeam::Player, 2, 2, Card);
        auto* Enemy = F.Spawn(ENSBoardUnitTeam::Enemy, 2, 3);
        Checks.Check(TEXT("COMBO.dead_target_fixture"), Card && Caster && Enemy, TEXT("Invisible last enemy, full Mana, then death"));
        if (Card && Caster && Enemy)
        {
            F.Combat->StartCombat();
            Enemy->GetStatusEffectComponent()->ApplyStatus(Status(TEXT("audit_hidden"), ENSStatusEffectType::Invisibility, 5), Enemy);
            Caster->GetManaComponent()->AddManaForTest(100);
            Checks.Check(TEXT("COMBO.hidden_target_retains_mana"), Caster->GetManaComponent()->IsManaFull(), TEXT("No target before death"));
            Enemy->ReceiveStatusDamage(1000000, Caster);
            Checks.Check(TEXT("COMBO.target_death_no_jump"), Caster->GetManaComponent()->IsManaFull() &&
                FMath::IsNearlyEqual(Caster->GetVisualColumn(), 2.0f), TEXT("Dead target causes no leap or invalid cast"));
            Caster->ReceiveStatusDamage(1000000);
            Checks.Check(TEXT("COMBO.death_at_full_mana"), !Caster->IsUnitAlive() &&
                !Caster->GetManaComponent()->RequestSpecialReevaluation(), TEXT("Dead caster cannot use stored Mana"));
        }
    }
    {
        FFixture F(World);
        const auto* Card = F.FindSpecial(TEXT("steam_mini_robos"));
        auto* Caster = F.Spawn(ENSBoardUnitTeam::Player, 2, 2, Card);
        auto* Enemy = F.Spawn(ENSBoardUnitTeam::Enemy, 2, 3);
        Checks.Check(TEXT("COMBO.summon_fixture"), Card && Caster && Enemy, TEXT("Mechanic with real two-robot Special"));
        if (Card && Caster && Enemy)
        {
            // The generic damage dummy has a prototype Mana strategy by default.
            // Disable its counter-casts to isolate death of the summoner from
            // legitimate robot deaths caused by unrelated enemy Specials.
            Enemy->GetManaComponent()->DisableGameplayV2();
            F.Combat->StartCombat();
            Caster->GetManaComponent()->AddManaForTest(100);
            TArray<ANSBoardUnit*> Units; F.Combat->GetUnits(Units);
            const auto Robots = Units.FilterByPredicate([](const ANSBoardUnit* Unit) { return Unit && Unit->IsTransientCombatEntity(); });
            Caster->ReceiveStatusDamage(1000000, Enemy);
            const float Before = Enemy->GetHealth();
            for (int32 Step=0; Step<80; ++Step)
                for (auto* Robot : Robots) if (IsValid(Robot) && Robot->IsUnitAlive()) Robot->Tick(0.2f);
            Checks.Check(TEXT("COMBO.summoner_death_independence"), Robots.Num()==2 &&
                Robots[0]->IsUnitAlive() && Robots[1]->IsUnitAlive() && Enemy->GetHealth()<Before,
                FString::Printf(TEXT("Robots=%d AliveCombatants=%d DamageAfterSummonerDeath=%.1f"),
                    Robots.Num(), F.Combat->CountAliveCombatants(ENSBoardUnitTeam::Player), Before-Enemy->GetHealth()));
            Checks.Check(TEXT("COMBO.summons_not_roster"), F.Combat->CountAlive(ENSBoardUnitTeam::Player)==0 &&
                F.Combat->CountAliveCombatants(ENSBoardUnitTeam::Player)==2, TEXT("Physical survival independent of roster count"));
            F.Combat->StopCombatAndPrepare(); F.Combat->GetUnits(Units);
            Checks.Check(TEXT("COMBO.summon_cleanup"), !Units.ContainsByPredicate([](const ANSBoardUnit* Unit) {
                return Unit && Unit->IsTransientCombatEntity(); }), TEXT("All temporary summons removed at round reset"));
        }
    }

    // Fracture uses production placement and movement paths. Starting-cell
    // application is explicit, exactly as CreateLiveRoundCombats performs it.
    const auto SavedBoards = Mode->PersistentBoards;
    for (int32 Movement = 0; Movement < 3; ++Movement)
    for (const bool bStartsInside : {true, false})
    {
        FFixture F(World);
        auto* Unit = F.Spawn(ENSBoardUnitTeam::Player, 4, bStartsInside ? 0 : 1);
        if (!Unit) { Checks.Check(TEXT("FRACTURE.fixture"), false, TEXT("Spawn failed")); continue; }
        F.Combat->UnregisterUnit(Unit);
        Mode->CombatCoordinator->RegisterUnit(Unit);
        auto& Board = Mode->PersistentBoards.FindOrAdd(0);
        Board.PlayerIndex = 0;
        auto& Fracture = Board.StrategicState.Fracture;
        Fracture.Reset(); Fracture.bActive = true; Fracture.bWarningSeen = true;
        Fracture.WarningRound = 10; Fracture.ActivationRound = 11;
        FNSFractureCellState Cell; Cell.Row=4; Cell.Column=0; Cell.BonusId=TEXT("fracture.attack");
        Fracture.Cells = {Cell}; // One relevant cell; no random draw in this fixture.
        const float BaseAttack = Unit->GetResolvedGameplayV2Attribute(ENSGameplayV2Attribute::Attack);
        Mode->ApplyStrategicEffectsToCombatUnit(0, Unit);
        Mode->CombatCoordinator->StartCombat();
        const float InitialAttack = Unit->GetResolvedGameplayV2Attribute(ENSGameplayV2Attribute::Attack);
        const float Destination = bStartsInside ? 1.0f : 0.0f;
        const FVector2D Direction(bStartsInside ? 1.0f : -1.0f, 0);
        if (Movement==0) Unit->ApplyForcedMovement(Direction, 1, 0.5f);
        else if (Movement==1) Unit->ApplySelfPropelledMovement(Direction, 1, 0.5f);
        else Unit->ApplyCombatLeapTo(FVector2D(Destination,4), 0);
        if (Movement < 2) for (int32 Step=0; Step<5; ++Step) Unit->Tick(0.1f);
        const float AfterAttack = Unit->GetResolvedGameplayV2Attribute(ENSGameplayV2Attribute::Attack);
        const bool bMoved = FMath::IsNearlyEqual(Unit->GetVisualColumn(), Destination, 0.05f);
        const bool bExpectedBuff = !bStartsInside;
        Checks.Check(FString::Printf(TEXT("FRACTURE.combat_%s.%s"),
            Movement==0?TEXT("push"):Movement==1?TEXT("charge"):TEXT("jump"), bStartsInside?TEXT("exit"):TEXT("entry")),
            bMoved && (bExpectedBuff ? AfterAttack>BaseAttack : FMath::IsNearlyEqual(AfterAttack,BaseAttack)),
            FString::Printf(TEXT("Moved=%s GridColumn=%d VisualColumn=%.2f BaseAttack=%.2f InitialAttack=%.2f AfterAttack=%.2f ExpectedBuff=%s"),
                bMoved?TEXT("true"):TEXT("false"), Unit->GetGridColumn(), Unit->GetVisualColumn(), BaseAttack, InitialAttack, AfterAttack,
                bExpectedBuff?TEXT("true"):TEXT("false")));
        Mode->CombatCoordinator->StopCombatAndPrepare();
        Mode->CombatCoordinator->UnregisterUnit(Unit);
    }
    Mode->PersistentBoards = SavedBoards;
    {
        FFixture F(World);
        auto* Powers = Mode->GameplayV2Coordinator.Get();
        const auto* Card = F.FindSpecial(TEXT("steam_mini_robos"));
        auto* Source = F.Spawn(ENSBoardUnitTeam::Player, 2, 2, Card);
        auto* Opponent = F.Spawn(ENSBoardUnitTeam::Player, 2, 4);
        Checks.Check(TEXT("GHOST.summon_fixture"), Card && Source && Opponent, TEXT("Real snapshot/spawn paths, isolated source 96 and Ghost 1097"));
        if (Card && Source && Opponent)
        {
            F.Combat->UnregisterUnit(Source);
            Opponent->GetManaComponent()->DisableGameplayV2();
            Powers->RegisterPlayer(96, ENSDeckTheme::SteamAge, 37);
            Powers->RegisterUnit(Source, 96, ENSDeckTheme::SteamAge);
            Powers->BeginPreparation(75);
            FString Message;
            Powers->TrySetPressureReceiver(96, Source->GetSourceCardInstanceId(), Message);
            Source->GetManaComponent()->RestoreMana(35);
            FNSPersistentPlayerBoardState Board;
            Board.PlayerIndex=96; Board.Faction=ENSDeckTheme::SteamAge; Board.Gold=37;
            FNSPersistentUnitState Entry;
            Entry.InstanceId=Source->GetSourceCardInstanceId(); Entry.CardId=Card->CardId;
            Entry.VisualId=Card->VisualId; Entry.Ability=Card->Ability; Entry.Kind=ENSBoardUnitKind::Warrior;
            Entry.Level=1; Entry.Variant=Card->UnitVariant; Entry.Row=2; Entry.Column=2;
            Entry.GameplayV2Mana=35;
            Board.Warriors={Entry}; Board.PressureReceiverInstanceId=Entry.InstanceId;
            Mode->PersistentBoards.Add(96, Board);
            FNSAuthoritativeMatchPairing Pair;
            Pair.PlayerA=97; Pair.PlayerB=97; Pair.bUsesGhost=true; Pair.GhostSourcePlayerIndex=96;
            Mode->PrepareGhostSnapshot(Pair);
            Mode->SpawnBoardInCombat(Mode->ActiveGhostSnapshot, ENSBoardUnitTeam::Enemy, F.Combat, false, true, false);
            TArray<ANSBoardUnit*> Units; F.Combat->GetUnits(Units);
            ANSBoardUnit* Ghost=nullptr;
            for (auto* Unit : Units) if (Unit && Unit->GetOwnerPlayerIndex()==1097) { Ghost=Unit; F.Spawned.Add(Unit); }
            Checks.Check(TEXT("GHOST.real_clone_created"), Ghost && Ghost->GetSourceCardInstanceId()!=Entry.InstanceId,
                TEXT("Combat actor has remapped identity"));
            if (Ghost)
            {
                Powers->SetExternallyManagedCombatLifecycle(true);
                Powers->BindAdditionalCombatCoordinator(F.Combat);
                Powers->BeginCombat(75);
                F.Combat->StartCombat();
                const auto Before=Powers->GetDebugSnapshot(96);
                const float SourceHP=Source->GetHealth();
                int32 GhostEvents=0, UntaggedGhostEvents=0;
                const auto Handle=Powers->OnFactionEvent().AddLambda([&](const FNSGameplayV2FactionEvent& Event) {
                    if (Event.PlayerIndex==1097) { ++GhostEvents; if (!Event.bGhostCombat) ++UntaggedGhostEvents; }
                });
                Ghost->GetManaComponent()->AddManaForTest(65);
                F.Combat->GetUnits(Units);
                const auto Robots=Units.FilterByPredicate([](const ANSBoardUnit* Unit) {
                    return Unit && Unit->IsTransientCombatEntity();
                });
                bool bRobotOwnership=Robots.Num()==2;
                for (auto* Robot : Robots) bRobotOwnership &= Robot->GetOwnerPlayerIndex()==1097 && !Robot->IsRosterSystemParticipant();
                Checks.Check(TEXT("GHOST.summon_owner_and_mana"), bRobotOwnership && FMath::IsNearlyZero(Ghost->GetManaComponent()->GetCurrentMana()) &&
                    FMath::IsNearlyEqual(Source->GetManaComponent()->GetCurrentMana(),35), TEXT("Two Ghost-owned robots; source Mana untouched"));
                Ghost->ReceiveV2ActionDamage(100, Opponent, false, 0.8f, ENSGameplayV2DamageKind::BasicAttack);
                Ghost->ReceiveStatusDamage(1000000, Opponent);
                Powers->NotifyGoldChanged(1097,3);
                for (auto* Robot : Robots) Robot->ReceiveStatusDamage(1000000, Opponent);
                Powers->OnFactionEvent().Remove(Handle);
                const auto After=Powers->GetDebugSnapshot(96);
                Checks.Check(TEXT("GHOST.summon_death_source_isolated"), Source->IsUnitAlive() && Source->GetHealth()==SourceHP &&
                    Before.Revision==After.Revision && Before.Pressure==After.Pressure && Before.RealGold==After.RealGold &&
                    Mode->PersistentBoards.FindChecked(96).Gold==37,
                    FString::Printf(TEXT("SourceRevision=%d/%d SourceGold=%d/%d SourcePressure=%.1f/%.1f"),
                        Before.Revision,After.Revision,Before.RealGold,After.RealGold,Before.Pressure,After.Pressure));
                Checks.Check(TEXT("GHOST.events_tagged"), GhostEvents>0 && UntaggedGhostEvents==0,
                    FString::Printf(TEXT("GhostEvents=%d Untagged=%d"),GhostEvents,UntaggedGhostEvents));
                Powers->EndCombat(); Powers->ClearAdditionalCombatCoordinators();
                Powers->SetExternallyManagedCombatLifecycle(false);
            }
            Powers->UnregisterPlayer(1097); Powers->UnregisterPlayer(96);
            Mode->ActiveGhostSnapshot=FNSPersistentPlayerBoardState();
            Mode->ActiveGhostRuntimePlayerIndex=INDEX_NONE; Mode->ActiveGhostSourcePlayerIndex=INDEX_NONE;
            Mode->ActiveGhostRecipientPlayerIndex=INDEX_NONE; Mode->GhostCombatGold=0;
            Mode->PersistentBoards=SavedBoards;
        }
    }
    {
        FFixture F(World);
        auto* Council=NewObject<UNSWarCouncilV2Component>(F.Owner);
        F.Owner->AddInstanceComponent(Council); Council->RegisterComponent();
        FNSMatchPlayerData First,Second,Eliminated;
        First.PlayerIndex=0; First.Health=20;
        Second.PlayerIndex=1; Second.Health=80;
        Eliminated.PlayerIndex=2; Eliminated.bEliminated=true;
        FString Message;
        const bool bFirst=Council->BeginCouncil({First,Second,Eliminated},1,4,90421,Message);
        const auto Initial=Council->GetPublicState().Options;
        FNSCouncilRewardDefinition Picked;
        const bool bPicking=bFirst && Council->BeginPicking(Message);
        const bool bInvalidRejected=bPicking && !Council->TryChooseReward(2,0,Picked,Message) &&
            !Council->TryChooseReward(0,999,Picked,Message) && Council->GetPublicState().Picks.IsEmpty();
        for (int32 Guard=0; Council->IsPicking() && Guard<2; ++Guard)
        {
            TArray<FNSCouncilRewardOption> Available;
            Council->GetAvailableOptions(Available);
            if (!Available.IsEmpty()) Council->TryChooseReward(Council->GetCurrentPlayerIndex(),Available[0].OptionIndex,Picked,Message);
        }
        const bool bFinished=Council->IsComplete() && Council->GetPublicState().Picks.Num()==2;
        const bool bSecond=Council->BeginCouncil({First,Second,Eliminated},2,20,90421,Message);
        int32 Reappeared=0;
        bool bFresh=bSecond && Council->GetPublicState().Picks.IsEmpty();
        for (const auto& Option : Council->GetPublicState().Options)
        {
            bFresh &= !Option.bConsumed && Option.ChosenByPlayerIndex==INDEX_NONE;
            Reappeared += Initial.ContainsByPredicate([&](const FNSCouncilRewardOption& Old){return Old.RewardId==Option.RewardId;}) ? 1 : 0;
        }
        Checks.Check(TEXT("COUNCIL.invalid_actions_no_consumption"),bInvalidRejected,TEXT("Eliminated participant and out-of-range option rejected"));
        Checks.Check(TEXT("COUNCIL.second_pool_fresh"),bFinished && bFresh && Reappeared>0 &&
            !Council->GetPublicState().PickOrder.Contains(2),FString::Printf(TEXT("Reappeared=%d NewPool=%d"),Reappeared,Council->GetPublicState().Options.Num()));
        Council->ResetCouncil();
        Checks.Check(TEXT("COUNCIL.reset_after_reappearance"),Council->GetPublicState().Options.IsEmpty() &&
            Council->GetPublicState().Picks.IsEmpty() && Council->GetCurrentPlayerIndex()==INDEX_NONE,TEXT("No stale pool, pick or participant"));
    }
    // Close the per-doctrine consumer coverage gap without changing game rules.
    {
        auto* Catalog=World->GetGameInstance()->GetSubsystem<UNSDoctrineCatalogSubsystem>();
        TArray<FName> Categories;
        if (Catalog) Catalog->GetCategories(Categories);
        int32 Tested=0;
        for (const FName Category : Categories)
        {
            TArray<FNSDoctrineDefinition> Variants;
            Catalog->GetVariants(Category,Variants);
            for (const auto& Definition : Variants)
            {
                FFixture F(World);
                Mode->PersistentBoards.Add(0,FNSPersistentPlayerBoardState());
                auto& Board=Mode->PersistentBoards.FindChecked(0);
                Board.PlayerIndex=0; Board.Faction=ENSDeckTheme::LandsOfPharaoh;
                bool bOffered=false;
                for (int32 Seed=1; Seed<=128 && !bOffered; ++Seed)
                {
                    Mode->Doctrine->BeginSelection({0},Seed);
                    bOffered=Mode->Doctrine->GetPendingOptions(0).ContainsByPredicate(
                        [&](const FNSDoctrineDefinition& Option){return Option.DoctrineId==Definition.DoctrineId;});
                }
                FString Message;
                const bool bChosen=bOffered && Mode->ResolveDoctrineChoiceForPlayer(0,Definition.DoctrineId,false,Message);
                const bool bPersisted=bChosen && Board.StrategicState.DoctrineId==Definition.DoctrineId &&
                    Board.StrategicState.ActiveEffects.Num()==Definition.Effects.Num();
                bool bApplied=bPersisted;
                TArray<const FNSCardDefinition*> Cards;
                F.Catalog->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh,Cards,true);
                const FNSCardDefinition* CommonRanged=nullptr;
                for (const auto* Card : Cards) if (Card && Card->Rarity==ENSCardRarity::Common &&
                    Card->PrimaryRole==ENSWarriorRole::Marksman) {CommonRanged=Card; break;}
                for (const auto& Effect : Definition.Effects)
                {
                    const auto& S=Board.StrategicState;
                    if (Effect.EffectType==TEXT("income_gold_bonus")) {bApplied &= S.IncomeGoldBonus==1; continue;}
                    if (Effect.EffectType==TEXT("card_cost_discount_rate")) {bApplied &= FMath::IsNearlyEqual(S.CardCostDiscountRate,0.15f); continue;}
                    if (Effect.EffectType==TEXT("offer_rarity_bonus")) {bApplied &= FMath::IsNearlyEqual(S.OfferRarityBonus,0.12f); continue;}
                    if (Effect.EffectType==TEXT("base_bonus_soldiers_per_level")) {bApplied &= S.BonusBaseSoldiersPerLevel==1; continue;}
                    if (Effect.EffectType==TEXT("base_soldier_power_per_upgrade")) {bApplied &= FMath::IsNearlyEqual(S.BaseSoldierPowerPerUpgrade,0.08f); continue;}
                    const int32 Row=Effect.ConditionId==TEXT("doctrine_row") ? S.DoctrineSelectedRow : 1;
                    const int32 Column=Effect.ConditionId==TEXT("single_frontline") ? NSBoardGrid::PlayerFrontColumn :
                        Effect.ConditionId==TEXT("single_second_line") ? NSBoardGrid::PlayerFrontColumn-1 : NSBoardGrid::PlayerBackColumn;
                    auto* Unit=F.Spawn(ENSBoardUnitTeam::Player,Row,Column,CommonRanged);
                    if (!Unit || !CommonRanged) {bApplied=false; continue;}
                    FNSPersistentUnitState Entry;
                    Entry.InstanceId=Unit->GetSourceCardInstanceId(); Entry.Row=Row; Entry.Column=Column;
                    Board.Warriors={Entry};
                    if (Effect.ConditionId==TEXT("nearby_scaling") || Effect.ConditionId==TEXT("separation_scaling"))
                    {
                        Entry.InstanceId=FGuid(75,99,4,2);
                        // Separation counts empty cells; adjacent allies have zero bonus.
                        Entry.Column=Column+(Effect.ConditionId==TEXT("separation_scaling") ? 2 : 1); Entry.Row=Row;
                        Board.Warriors.Add(Entry);
                    }
                    ENSGameplayV2Attribute Attribute=ENSGameplayV2Attribute::Attack;
                    if (Effect.EffectType==TEXT("stat_attack_speed")) Attribute=ENSGameplayV2Attribute::AttackSpeed;
                    if (Effect.EffectType==TEXT("stat_defense")) Attribute=ENSGameplayV2Attribute::Defense;
                    if (Effect.EffectType==TEXT("stat_max_health")) Attribute=ENSGameplayV2Attribute::MaxHealth;
                    if (Effect.EffectType==TEXT("stat_critical_chance")) Attribute=ENSGameplayV2Attribute::CriticalChance;
                    const float Before=Unit->GetResolvedGameplayV2Attribute(Attribute);
                    Mode->ApplyStrategicEffectsToCombatUnit(0,Unit);
                    if (Effect.EffectType==TEXT("combat_derived_shield")) bApplied &= Unit->GetShield()>0;
                    else if (Effect.EffectType==TEXT("mana_generation"))
                    {
                        const FName Source(*FString::Printf(TEXT("Strategic.Effect.%s.%s.0"),*Definition.DoctrineId.ToString(),*Effect.EffectType.ToString()));
                        bApplied &= Unit->GetManaComponent()->HasManaGenerationModifier(Source);
                    }
                    else bApplied &= Unit->GetResolvedGameplayV2Attribute(Attribute)>Before;
                }
                const int32 EffectCount=Board.StrategicState.ActiveEffects.Num();
                const bool bDuplicateRejected=!Mode->ResolveDoctrineChoiceForPlayer(0,Definition.DoctrineId,false,Message) &&
                    Board.StrategicState.ActiveEffects.Num()==EffectCount;
                Checks.Check(FString::Printf(TEXT("DOCTRINE.consumer.%s"),*Definition.DoctrineId.ToString()),
                    bApplied && bDuplicateRejected,FString::Printf(TEXT("Chosen=%s Applied=%s DuplicateRejected=%s"),
                        bChosen?TEXT("true"):TEXT("false"),bApplied?TEXT("true"):TEXT("false"),bDuplicateRejected?TEXT("true"):TEXT("false")));
                ++Tested;
            }
        }
        Checks.Check(TEXT("DOCTRINE.all_consumers"),Tested==14,TEXT("Fourteen real selections and effect consumers"));
        Mode->Doctrine->ResetMatch();
        Mode->PersistentBoards=SavedBoards;
    }
    // Emit an actual strategic offer for comparison across independent processes.
    // The command-line seed/round let Phase 8 validate both Council milestones.
    {
        auto* Catalog=World->GetGameInstance()->GetSubsystem<UNSCouncilCatalogSubsystem>();
        const FName Source=TEXT("council.cards.arsenal_choice");
        const auto* Reward=Catalog ? Catalog->FindReward(Source) : nullptr;
        auto* State=Mode->GetNSMatchGameState();
        if (Reward && State && Mode->MatchRandom)
        {
            int32 AuditSeed=90421;
            int32 AuditRound=1;
            FParse::Value(FCommandLine::Get(),TEXT("Phase8RngSeed="),AuditSeed);
            FParse::Value(FCommandLine::Get(),TEXT("Phase8RngRound="),AuditRound);
            AuditSeed=FMath::Max(1,AuditSeed);
            AuditRound=FMath::Max(1,AuditRound);
            const int32 SavedSeed=Mode->MatchRandom->GetMatchSeed();
            const int32 SavedRound=State->GetRoundNumber();
            Mode->MatchRandom->InitializeMatch(AuditSeed);
            State->SetRoundNumber(AuditRound);
            Mode->PersistentBoards.Add(0,FNSPersistentPlayerBoardState());
            Mode->PersistentBoards.FindChecked(0).Faction=ENSDeckTheme::LandsOfPharaoh;
            Mode->ApplyStrategicEffect(0,Source,Reward->Effect,true);
            const auto Choices=Mode->GetLocalPendingArsenalChoices();
            Checks.Check(TEXT("RNG.actual_arsenal_offer"),Choices.Num()==3,FString::Printf(
                TEXT("Seed=%d Player=0 Round=%d Source=%s TextCRC=%u Choices=%s"),
                AuditSeed,AuditRound,*Source.ToString(),FCrc::StrCrc32(*Source.ToString()),
                *FString::JoinBy(Choices,TEXT(","),[](FName Name){return Name.ToString();})));
            Mode->PersistentBoards=SavedBoards;
            State->SetRoundNumber(SavedRound);
            if (SavedSeed!=0) Mode->MatchRandom->InitializeMatch(SavedSeed);
            else Mode->MatchRandom->ResetMatch();
        }
        else Checks.Check(TEXT("RNG.offer_fixture"),false,TEXT("Missing runtime service"));
    }
    {
        FFixture F(World);
        auto* Alive=F.Spawn(ENSBoardUnitTeam::Player,0,0);
        auto* Dead=F.Spawn(ENSBoardUnitTeam::Player,1,0);
        auto* Summary=NewObject<UNSCombatSummaryComponent>(F.Owner);
        F.Owner->AddInstanceComponent(Summary); Summary->RegisterComponent();
        auto* Telemetry=World->GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>();
        if (Alive && Dead && Summary && Telemetry)
        {
            Dead->ReceiveStatusDamage(1000000);
            Summary->BuildSummary(F.Combat,FNSPlayerStrategicState(),75,true,0);
            Telemetry->StartSession(TEXT("phase75_audit_fixture"));
            Telemetry->RecordCombatSummary(Summary->GetLastSummary(),false,false);
            const FString Reported=Telemetry->GetLastEventField(TEXT("combat_summary"),TEXT("surviving_warriors"));
            Checks.Check(TEXT("TELEMETRY.surviving_warriors_excludes_dead"),
                Summary->GetLastSummary().Units.Num()==2 &&
                Summary->GetLastSummary().SurvivingWarriors==1 && Reported==TEXT("1"),
                FString::Printf(TEXT("Historical=%d ActualAlive=%d ActualDead=1 RecordedSurvivingWarriors=%s"),
                    Summary->GetLastSummary().Units.Num(),
                    Summary->GetLastSummary().SurvivingWarriors,*Reported));

            auto* DeadB=F.Spawn(ENSBoardUnitTeam::Player,2,0);
            auto* DeadC=F.Spawn(ENSBoardUnitTeam::Player,3,0);
            auto* Summon=F.Spawn(ENSBoardUnitTeam::Player,4,0);
            auto* Ghost=F.Spawn(ENSBoardUnitTeam::Enemy,0,7);
            auto* Removed=F.Spawn(ENSBoardUnitTeam::Player,4,1);
            if (DeadB && DeadC && Summon && Ghost && Removed)
            {
                DeadB->ReceiveStatusDamage(1000000);
                DeadC->ReceiveStatusDamage(1000000);
                Summon->SetCombatEntityCategory(ENSCombatEntityCategory::NonRosterSummon);
                Ghost->ConfigureGameplayV2Ownership(1097,ENSDeckTheme::SteamAge);
                F.Combat->UnregisterUnit(Removed);
                Removed->Destroy();
                Summary->BuildSummary(F.Combat,FNSPlayerStrategicState(),75,true,0);
                const FNSCombatSummary MultipleDeaths=Summary->GetLastSummary();
                Checks.Check(TEXT("TELEMETRY.multiple_dead_summon_ghost_excluded"),
                    MultipleDeaths.Units.Num()==4 && MultipleDeaths.SurvivingWarriors==1,
                    FString::Printf(TEXT("Historical=%d Survivors=%d SummonRoster=%s GhostOwner=%d"),
                        MultipleDeaths.Units.Num(),MultipleDeaths.SurvivingWarriors,
                        Summon->IsRosterSystemParticipant()?TEXT("true"):TEXT("false"),
                        Ghost->GetOwnerPlayerIndex()));

                Telemetry->RecordCombatSummary(MultipleDeaths,true,false);
                Checks.Check(TEXT("TELEMETRY.ghost_kind_keeps_local_count"),
                    Telemetry->GetLastEventField(TEXT("combat_summary"),TEXT("combat_kind"))==TEXT("GhostCombat") &&
                    Telemetry->GetLastEventField(TEXT("combat_summary"),TEXT("surviving_warriors"))==TEXT("1"),
                    FString::Printf(TEXT("Kind=%s Survivors=%s"),
                        *Telemetry->GetLastEventField(TEXT("combat_summary"),TEXT("combat_kind")),
                        *Telemetry->GetLastEventField(TEXT("combat_summary"),TEXT("surviving_warriors"))));

                F.Combat->StartCombat();
                F.Combat->FreezeCombat();
                Summary->BuildSummary(F.Combat,FNSPlayerStrategicState(),75,true,0);
                Checks.Check(TEXT("TELEMETRY.post_cleanup_authoritative_count"),
                    Summary->GetLastSummary().Units.Num()==4 &&
                    Summary->GetLastSummary().SurvivingWarriors==1,
                    FString::Printf(TEXT("Historical=%d Survivors=%d"),
                        Summary->GetLastSummary().Units.Num(),
                        Summary->GetLastSummary().SurvivingWarriors));

                Alive->ReceiveStatusDamage(1000000);
                Summary->BuildSummary(F.Combat,FNSPlayerStrategicState(),75,false,0);
                Telemetry->RecordCombatSummary(Summary->GetLastSummary(),false,true);
                Checks.Check(TEXT("TELEMETRY.last_survivor_dies_draw_zero"),
                    Summary->GetLastSummary().Units.Num()==4 &&
                    Summary->GetLastSummary().SurvivingWarriors==0 &&
                    Telemetry->GetLastEventField(TEXT("combat_summary"),TEXT("surviving_warriors"))==TEXT("0") &&
                    Telemetry->GetLastEventField(TEXT("combat_summary"),TEXT("result"))==TEXT("draw") &&
                    Telemetry->GetLastEventField(TEXT("combat_summary"),TEXT("health_damage"))==TEXT("0"),
                    FString::Printf(TEXT("Historical=%d Survivors=%s Result=%s Damage=%s"),
                        Summary->GetLastSummary().Units.Num(),
                        *Telemetry->GetLastEventField(TEXT("combat_summary"),TEXT("surviving_warriors")),
                        *Telemetry->GetLastEventField(TEXT("combat_summary"),TEXT("result")),
                        *Telemetry->GetLastEventField(TEXT("combat_summary"),TEXT("health_damage"))));
            }
            else Checks.Check(TEXT("TELEMETRY.extended_fixture"),false,
                TEXT("Missing death/summon/Ghost fixtures"));
        }
        else Checks.Check(TEXT("TELEMETRY.fixture"),false,TEXT("Missing summary/telemetry services"));
    }
    OutDetails = FString::Printf(TEXT("ExtendedScenarios=%d Passed=%d Failed=%d AuditOnly=true GameplayFixes=0"),
        Checks.Total, Checks.Total-Checks.Failed, Checks.Failed);
    return Checks.Failed==0;
}
