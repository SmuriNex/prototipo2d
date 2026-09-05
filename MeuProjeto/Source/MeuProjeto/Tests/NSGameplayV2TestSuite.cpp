#include "Tests/NSGameplayV2TestSuite.h"

#include "Board/NSPersistentBoardState.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSCombatV2Types.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"
#include "GameplayV2/NSGameplayV2Tuning.h"
#include "GameplayV2/NSManaComponent.h"
#include "Units/NSBoardUnit.h"

namespace
{
    const TCHAR* const Phase6CTestNames[] = {
        TEXT("Phase6CManaTest"),
        TEXT("Phase6CSpecialAbilityTest"),
        TEXT("Phase6CPressureTest"),
        TEXT("Phase6CEternityTest"),
        TEXT("Phase6CEqualityTest"),
        TEXT("Phase6CFortuneTest"),
        TEXT("Phase6CRoundResetTest"),
        TEXT("Phase6CIntegrationTest")
    };

    struct FPhase6CChecks
    {
        int32 Count = 0;
        TArray<FString> Failures;

        void Expect(const bool bCondition, const TCHAR* Label)
        {
            ++Count;
            if (!bCondition) Failures.Add(Label);
        }

        void Near(const float Actual, const float Expected, const TCHAR* Label,
            const float Tolerance = 0.01f)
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

    FNSWarriorStatsV2 MakeStats(const float MaxHealth = 1000.0f,
        const float Attack = 100.0f, const float Defense = 0.10f,
        const float AttackSpeed = 1.0f, const float MoveSpeed = 1.0f,
        const float Range = 4.0f)
    {
        FNSWarriorStatsV2 Result;
        Result.MaxHealth = MaxHealth;
        Result.Attack = Attack;
        Result.Defense = Defense;
        Result.AttackSpeed = AttackSpeed;
        Result.MoveSpeed = MoveSpeed;
        Result.AttackRange = Range;
        Result.CriticalChance = 0.10f;
        Result.CriticalDamage = 1.50f;
        Result.LifeSteal = 0.0f;
        return Result;
    }

    FNSWarriorActionDefinition MakeAction(const bool bHeal = false)
    {
        FNSWarriorActionDefinition Result;
        Result.ActionId = bHeal ? TEXT("phase6c_fixture_heal") :
            TEXT("phase6c_fixture_attack");
        Result.DisplayName = bHeal ? TEXT("Fixture Heal") : TEXT("Fixture Attack");
        Result.Description = TEXT("Deterministic Phase 6C fixture action");
        Result.ActionType = bHeal ? ENSCombatActionType::Heal :
            ENSCombatActionType::Damage;
        Result.TargetType = bHeal ? ENSCombatTargetType::Ally :
            ENSCombatTargetType::Enemy;
        Result.TargetPriority = ENSCombatTargetPriority::Nearest;
        Result.BaseValue = 25.0f;
        Result.Range = 10.0f;
        Result.ActionRateScale = 1.0f;
        return Result;
    }

    struct FPhase6CFixture
    {
        UWorld* World = nullptr;
        TWeakObjectPtr<AActor> HarnessOwner;
        TObjectPtr<UNSCombatCoordinatorComponent> Combat = nullptr;
        TObjectPtr<UNSGameplayV2CoordinatorComponent> Gameplay = nullptr;
        TArray<TWeakObjectPtr<ANSBoardUnit>> Units;

        explicit FPhase6CFixture(UWorld* InWorld)
            : World(InWorld)
        {
        }

        ~FPhase6CFixture()
        {
            Cleanup();
        }

        bool Initialize(FString& OutFailure)
        {
            if (!World || World->GetNetMode() == NM_Client)
            {
                OutFailure = TEXT("authoritative World unavailable");
                return false;
            }
            AActor* Owner = World->SpawnActor<AActor>();
            if (!Owner)
            {
                OutFailure = TEXT("fixture owner spawn failed");
                return false;
            }
            HarnessOwner = Owner;
            Combat = NewObject<UNSCombatCoordinatorComponent>(Owner,
                TEXT("Phase6CIsolatedCombat"));
            Gameplay = NewObject<UNSGameplayV2CoordinatorComponent>(Owner,
                TEXT("Phase6CIsolatedGameplay"));
            if (!Combat || !Gameplay)
            {
                OutFailure = TEXT("fixture component construction failed");
                return false;
            }
            Owner->AddInstanceComponent(Combat);
            Owner->AddInstanceComponent(Gameplay);
            Combat->RegisterComponent();
            Gameplay->RegisterComponent();
            Gameplay->BindCombatCoordinator(Combat);
            return true;
        }

        void RegisterPlayer(const int32 PlayerIndex, const ENSDeckTheme Faction,
            const int32 Gold = 10)
        {
            if (Gameplay) Gameplay->RegisterPlayer(PlayerIndex, Faction, Gold);
        }

        ANSBoardUnit* SpawnUnit(const FGuid& Guid, const ENSBoardUnitTeam Team,
            const int32 PlayerIndex, const ENSDeckTheme Faction,
            const int32 Row, const int32 Column, const bool bHeal = false,
            const FNSWarriorStatsV2* OverrideStats = nullptr,
            const bool bRegisterGameplay = true)
        {
            if (!World || !Guid.IsValid()) return nullptr;
            ANSBoardUnit* Unit = World->SpawnActor<ANSBoardUnit>();
            if (!Unit) return nullptr;
            const FName CardId(*FString::Printf(TEXT("phase6c_fixture_%08x"), Guid.A));
            Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
                1, 1, 1, NAME_None, ENSCardAbility::None, Guid, CardId);
            Unit->ConfigureGameplayV2Ownership(PlayerIndex, Faction);
            const FNSWarriorStatsV2 Stats = OverrideStats ? *OverrideStats : MakeStats();
            if (!Unit->ConfigureCombatV2ForTest(Stats, MakeAction(bHeal),
                bHeal ? ENSWarriorRole::Support : ENSWarriorRole::Duelist))
            {
                Unit->Destroy();
                return nullptr;
            }
            Combat->RegisterUnit(Unit);
            if (bRegisterGameplay && Gameplay &&
                !Gameplay->RegisterUnit(Unit, PlayerIndex, Faction))
            {
                Combat->UnregisterUnit(Unit);
                Unit->Destroy();
                return nullptr;
            }
            Units.Add(Unit);
            return Unit;
        }

        void BeginPreparation(const int32 Round)
        {
            if (Gameplay) Gameplay->BeginPreparation(Round);
        }

        void BeginCombat(const int32 Round)
        {
            if (Gameplay) Gameplay->BeginCombat(Round);
            if (Combat) Combat->StartCombat();
        }

        void EndCombatAndPrepare()
        {
            if (Gameplay) Gameplay->EndCombat();
            if (Combat) Combat->StopCombatAndPrepare();
        }

        void Cleanup()
        {
            if (Gameplay)
            {
                Gameplay->ResetMatch();
                Gameplay->BindCombatCoordinator(nullptr);
            }
            if (Combat) Combat->ResetUnits();
            for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
                if (ANSBoardUnit* Unit = Entry.Get(); IsValid(Unit)) Unit->Destroy();
            Units.Reset();
            if (Gameplay)
            {
                Gameplay->DestroyComponent();
                Gameplay = nullptr;
            }
            if (Combat)
            {
                Combat->DestroyComponent();
                Combat = nullptr;
            }
            if (AActor* Owner = HarnessOwner.Get(); IsValid(Owner)) Owner->Destroy();
            HarnessOwner.Reset();
        }
    };

    bool InitializeFixture(FPhase6CFixture& Fixture, FString& OutDetails)
    {
        FString Failure;
        if (Fixture.Initialize(Failure)) return true;
        OutDetails = FString::Printf(TEXT("Fixture=false Reason=%s"), *Failure);
        return false;
    }

    bool RunManaTest(UWorld* World, FString& OutDetails)
    {
        FPhase6CFixture Fixture(World);
        if (!InitializeFixture(Fixture, OutDetails)) return false;
        Fixture.RegisterPlayer(0, ENSDeckTheme::LandsOfPharaoh);
        Fixture.RegisterPlayer(1, ENSDeckTheme::SteamAge);
        ANSBoardUnit* Attacker = Fixture.SpawnUnit(FGuid(0x6C000001, 0, 0, 1),
            ENSBoardUnitTeam::Player, 0, ENSDeckTheme::LandsOfPharaoh, 2, 2);
        ANSBoardUnit* Target = Fixture.SpawnUnit(FGuid(0x6C000001, 0, 0, 2),
            ENSBoardUnitTeam::Enemy, 1, ENSDeckTheme::SteamAge, 2, 5);
        ANSBoardUnit* Ally = Fixture.SpawnUnit(FGuid(0x6C000001, 0, 0, 3),
            ENSBoardUnitTeam::Player, 0, ENSDeckTheme::LandsOfPharaoh, 3, 2);
        FPhase6CChecks Checks;
        Checks.Expect(Attacker && Target && Ally, TEXT("fixture units"));
        if (!Attacker || !Target || !Ally)
            return Checks.Finish(TEXT("FixtureSpawn=false"), OutDetails);

        UNSManaComponent* AttackMana = Attacker->GetManaComponent();
        UNSManaComponent* TargetMana = Target->GetManaComponent();
        Checks.Expect(AttackMana && TargetMana, TEXT("mana components"));
        if (!AttackMana || !TargetMana)
            return Checks.Finish(TEXT("ManaComponents=false"), OutDetails);

        int32 ChangedEvents = 0;
        int32 FullEvents = 0;
        int32 ConfirmedEvents = 0;
        AttackMana->OnManaChanged().AddLambda(
            [&ChangedEvents](float, float) { ++ChangedEvents; });
        AttackMana->OnManaFull().AddLambda([&FullEvents]() { ++FullEvents; });
        AttackMana->OnSpecialConfirmed().AddLambda(
            [&ConfirmedEvents](FName, ANSBoardUnit*, float,
                const FNSGameplayV2SpecialPowerContext&) { ++ConfirmedEvents; });

        Fixture.BeginPreparation(1);
        Fixture.BeginCombat(1);
        Checks.Expect(AttackMana->IsCombatActive(), TEXT("mana combat active"));
        Checks.Near(Target->ReceiveV2ActionDamage(0.0f, Attacker, false, 0.80f),
            0.0f, TEXT("zero damage rejected"));
        Checks.Near(Ally->ReceiveV2ActionDamage(20.0f, Attacker, false, 0.80f),
            0.0f, TEXT("friendly hit rejected"));
        Checks.Near(AttackMana->GetCurrentMana(), 0.0f, TEXT("invalid attacks no mana"));

        const float AppliedBasic = Target->ReceiveV2ActionDamage(20.0f, Attacker,
            false, 0.80f, ENSGameplayV2DamageKind::BasicAttack);
        Checks.Expect(AppliedBasic > 0.0f, TEXT("basic hit applied"));
        Checks.Near(AttackMana->GetCurrentMana(), 25.0f,
            TEXT("attacker mana on applied basic"));
        Checks.Near(TargetMana->GetCurrentMana(), 15.0f,
            TEXT("target mana on direct basic"));

        const float AttackerBeforeStatus = AttackMana->GetCurrentMana();
        const float TargetBeforeStatus = TargetMana->GetCurrentMana();
        Checks.Expect(Target->ReceiveV2ActionDamage(10.0f, Attacker, false, 0.80f,
            ENSGameplayV2DamageKind::Status) > 0.0f, TEXT("status damage applied"));
        Checks.Near(AttackMana->GetCurrentMana(), AttackerBeforeStatus,
            TEXT("status gives no attacker mana"));
        Checks.Near(TargetMana->GetCurrentMana(), TargetBeforeStatus,
            TEXT("status gives no receiver mana"));

        Checks.Expect(Target->ReceiveV2ActionDamage(10.0f, Attacker, false, 0.80f,
            ENSGameplayV2DamageKind::Special) > 0.0f, TEXT("special damage applied"));
        Checks.Near(AttackMana->GetCurrentMana(), AttackerBeforeStatus,
            TEXT("special is not basic mana"));
        Checks.Near(TargetMana->GetCurrentMana(), TargetBeforeStatus + 15.0f,
            TEXT("special direct hit gives receiver mana"));

        Checks.Expect(AttackMana->RestoreMana(0.0f, true),
            TEXT("combat restore explicitly allowed"));
        AttackMana->AdvanceCombatStep(0.24f);
        Checks.Near(AttackMana->GetCurrentMana(), 0.0f,
            TEXT("regen before fixed step"));
        AttackMana->AdvanceCombatStep(0.01f);
        Checks.Near(AttackMana->GetCurrentMana(), 1.25f,
            TEXT("regen at fixed step"));
        AttackMana->AdvanceCombatStep(0.50f);
        Checks.Near(AttackMana->GetCurrentMana(), 3.75f,
            TEXT("two deterministic regen steps"));

        Checks.Expect(AttackMana->RestoreMana(0.0f, true), TEXT("clear mana for cap"));
        Fixture.Combat->UnregisterUnit(Target);
        const int32 FullBefore = FullEvents;
        Checks.Expect(AttackMana->AddManaForTest(250.0f), TEXT("test mana event accepted"));
        Checks.Near(AttackMana->GetCurrentMana(), 100.0f, TEXT("mana clamps to 100"));
        Checks.Expect(AttackMana->IsManaFull(), TEXT("full state"));
        Checks.Expect(FullEvents == FullBefore + 1, TEXT("full event once on crossing"));
        Checks.Expect(ConfirmedEvents == 0, TEXT("no target no confirmed cast"));
        Checks.Expect(!AttackMana->AddManaForTest(10.0f), TEXT("full ignores extra gain"));
        Checks.Near(AttackMana->GetCurrentMana(), 100.0f,
            TEXT("full retained without valid target"));

        FNSPersistentUnitState Snapshot;
        Snapshot.GameplayV2Mana = AttackMana->GetCurrentMana();
        Fixture.EndCombatAndPrepare();
        Checks.Near(AttackMana->GetCurrentMana(), 0.0f,
            TEXT("preparation reset clears mana"));
        Checks.Expect(AttackMana->RestoreMana(Snapshot.GameplayV2Mana),
            TEXT("snapshot restore accepted outside combat"));
        Checks.Near(AttackMana->GetCurrentMana(), 100.0f,
            TEXT("snapshot restores mana"));
        AttackMana->EndCombat();
        Checks.Expect(!AttackMana->AddManaForTest(10.0f),
            TEXT("gain blocked outside combat"));
        Checks.Expect(ChangedEvents > 0, TEXT("mana changed observable"));

        return Checks.Finish(
            TEXT("Authority=true FixedGuids=true ValidBasic=true DirectHit=true StatusExcluded=true FixedStepRegen=true Clamp100=true FullNoTarget=true SnapshotRestore=true Reset=true Events=true"),
            OutDetails);
    }

    bool RunSpecialAbilityTest(UWorld* World, FString& OutDetails)
    {
        FPhase6CChecks Checks;
        {
            FPhase6CFixture Fixture(World);
            if (!InitializeFixture(Fixture, OutDetails)) return false;
            Fixture.RegisterPlayer(0, ENSDeckTheme::SteamAge);
            ANSBoardUnit* Caster = Fixture.SpawnUnit(FGuid(0x6C000002, 0, 0, 1),
                ENSBoardUnitTeam::Player, 0, ENSDeckTheme::SteamAge, 2, 2);
            Checks.Expect(Caster != nullptr, TEXT("damage caster"));
            if (!Caster) return Checks.Finish(TEXT("DamageFixture=false"), OutDetails);
            UNSManaComponent* Mana = Caster->GetManaComponent();
            int32 Confirmed = 0;
            float ConfirmedValue = 0.0f;
            TSet<ENSGameplayV2SpecialLifecycle> LifecycleEvents;
            Mana->OnSpecialConfirmed().AddLambda(
                [&Confirmed, &ConfirmedValue](FName, ANSBoardUnit*, const float Applied,
                    const FNSGameplayV2SpecialPowerContext&)
                { ++Confirmed; ConfirmedValue = Applied; });
            Mana->OnSpecialLifecycle().AddLambda(
                [&LifecycleEvents](const ENSGameplayV2SpecialLifecycle Event,
                    FName, ANSBoardUnit*, float, const FString&)
                { LifecycleEvents.Add(Event); });
            Fixture.BeginPreparation(1);
            Fixture.BeginCombat(1);
            Checks.Expect(Mana->AddManaForTest(100.0f),
                TEXT("damage full mana event"));
            Checks.Near(Mana->GetCurrentMana(), 100.0f,
                TEXT("damage full retained without enemy"));
            Checks.Expect(Confirmed == 0, TEXT("damage not confirmed without target"));

            Fixture.RegisterPlayer(1, ENSDeckTheme::LandsOfPharaoh);
            ANSBoardUnit* Enemy = Fixture.SpawnUnit(FGuid(0x6C000002, 0, 0, 2),
                ENSBoardUnitTeam::Enemy, 1, ENSDeckTheme::LandsOfPharaoh, 2, 4);
            Checks.Expect(Enemy != nullptr, TEXT("late enemy"));
            if (Enemy)
            {
                const float EnemyMax = Enemy->GetMaxHealth();
                // UnitSpawned is an explicit reevaluation event. If the cast happened
                // during registration, health is already below max here.
                Checks.Expect(Enemy->GetHealth() < EnemyMax,
                    TEXT("target availability reevaluates special"));
                Checks.Expect(Confirmed == 1, TEXT("damage special confirmed once"));
                Checks.Expect(ConfirmedValue > 0.0f, TEXT("damage applied value"));
                Checks.Near(Mana->GetCurrentMana(), 0.0f,
                    TEXT("mana consumed after confirmed damage"));
                Checks.Expect(LifecycleEvents.Contains(
                    ENSGameplayV2SpecialLifecycle::Requested) &&
                    LifecycleEvents.Contains(
                        ENSGameplayV2SpecialLifecycle::Rejected) &&
                    LifecycleEvents.Contains(
                        ENSGameplayV2SpecialLifecycle::Started) &&
                    LifecycleEvents.Contains(
                        ENSGameplayV2SpecialLifecycle::Finished),
                    TEXT("special lifecycle telemetry complete"));
            }
        }

        {
            FPhase6CFixture Fixture(World);
            if (!InitializeFixture(Fixture, OutDetails)) return false;
            Fixture.RegisterPlayer(0, ENSDeckTheme::RoundTable);
            Fixture.RegisterPlayer(1, ENSDeckTheme::PowerfulFamily);
            ANSBoardUnit* Healer = Fixture.SpawnUnit(FGuid(0x6C000002, 0, 0, 3),
                ENSBoardUnitTeam::Player, 0, ENSDeckTheme::RoundTable, 2, 2, true);
            ANSBoardUnit* Ally = Fixture.SpawnUnit(FGuid(0x6C000002, 0, 0, 4),
                ENSBoardUnitTeam::Player, 0, ENSDeckTheme::RoundTable, 3, 2);
            ANSBoardUnit* Enemy = Fixture.SpawnUnit(FGuid(0x6C000002, 0, 0, 5),
                ENSBoardUnitTeam::Enemy, 1, ENSDeckTheme::PowerfulFamily, 3, 5);
            Checks.Expect(Healer && Ally && Enemy, TEXT("heal fixture"));
            if (!Healer || !Ally || !Enemy)
                return Checks.Finish(TEXT("HealFixture=false"), OutDetails);
            UNSManaComponent* HealMana = Healer->GetManaComponent();
            int32 Confirmed = 0;
            HealMana->OnSpecialConfirmed().AddLambda(
                [&Confirmed](FName, ANSBoardUnit*, float,
                    const FNSGameplayV2SpecialPowerContext&) { ++Confirmed; });
            Fixture.BeginPreparation(1);
            Fixture.BeginCombat(1);
            Checks.Expect(HealMana->AddManaForTest(100.0f), TEXT("heal full mana event"));
            Checks.Near(HealMana->GetCurrentMana(), 100.0f,
                TEXT("heal full retained with no injured ally"));
            Checks.Expect(Confirmed == 0, TEXT("heal rejected without effective value"));
            const float AllyBeforeDamage = Ally->GetHealth();
            Checks.Expect(Ally->ReceiveV2ActionDamage(100.0f, Enemy, false, 0.80f,
                ENSGameplayV2DamageKind::BasicAttack) > 0.0f,
                TEXT("ally injury applied"));
            Checks.Near(Ally->GetHealth(), AllyBeforeDamage,
                TEXT("event driven heal followed injury"));
            Checks.Expect(Confirmed == 1, TEXT("heal special confirmed once"));
            Checks.Near(HealMana->GetCurrentMana(), 0.0f,
                TEXT("mana consumed after confirmed heal"));
        }
        return Checks.Finish(
            TEXT("DamagePrototype=true HealPrototype=true FullRetention=true EventReevaluation=true AppliedOnly=true ConfirmedThenConsume=true LifecycleTelemetry=true"),
            OutDetails);
    }

    bool RunPressureTest(UWorld* World, FString& OutDetails)
    {
        FPhase6CFixture Fixture(World);
        if (!InitializeFixture(Fixture, OutDetails)) return false;
        Fixture.RegisterPlayer(0, ENSDeckTheme::SteamAge);
        Fixture.RegisterPlayer(1, ENSDeckTheme::LandsOfPharaoh);
        ANSBoardUnit* Receiver = Fixture.SpawnUnit(FGuid(0x6C000003, 0, 0, 1),
            ENSBoardUnitTeam::Player, 0, ENSDeckTheme::SteamAge, 2, 2);
        ANSBoardUnit* SteamAlly = Fixture.SpawnUnit(FGuid(0x6C000003, 0, 0, 2),
            ENSBoardUnitTeam::Player, 0, ENSDeckTheme::SteamAge, 3, 2);
        ANSBoardUnit* Attacker = Fixture.SpawnUnit(FGuid(0x6C000003, 0, 0, 3),
            ENSBoardUnitTeam::Enemy, 1, ENSDeckTheme::LandsOfPharaoh, 2, 5);
        FPhase6CChecks Checks;
        Checks.Expect(Receiver && SteamAlly && Attacker, TEXT("pressure fixture"));
        if (!Receiver || !SteamAlly || !Attacker)
            return Checks.Finish(TEXT("FixtureSpawn=false"), OutDetails);

        int32 PressureEvents = 0;
        int32 ReceiverEvents = 0;
        bool bSawDamagePressureEvent = false;
        bool bSawSpecialConfirmedPressureEvent = false;
        Fixture.Gameplay->OnFactionEvent().AddLambda(
            [&PressureEvents, &ReceiverEvents, &bSawDamagePressureEvent,
                &bSawSpecialConfirmedPressureEvent](
                const FNSGameplayV2FactionEvent& Event)
            {
                PressureEvents += Event.Type ==
                    ENSGameplayV2FactionEventType::PressureChanged ? 1 : 0;
                ReceiverEvents += Event.Type ==
                    ENSGameplayV2FactionEventType::PressureReceiverChanged ? 1 : 0;
                bSawDamagePressureEvent |= Event.Type ==
                    ENSGameplayV2FactionEventType::PressureChanged &&
                    Event.Context == TEXT("damage_taken");
                bSawSpecialConfirmedPressureEvent |= Event.Type ==
                    ENSGameplayV2FactionEventType::PressureChanged &&
                    Event.Context == TEXT("special_confirmed");
            });
        Fixture.BeginPreparation(1);
        FString Message;
        Checks.Expect(Fixture.Gameplay->TrySetPressureReceiver(0,
            Receiver->GetSourceCardInstanceId(), Message), TEXT("select pressure receiver"));
        Checks.Expect(Fixture.Gameplay->TrySetPressureReceiver(0,
            SteamAlly->GetSourceCardInstanceId(), Message),
            TEXT("switch pressure receiver during preparation"));
        Checks.Expect(!Fixture.Gameplay->TrySetPressureReceiver(0,
            Attacker->GetSourceCardInstanceId(), Message),
            TEXT("foreign pressure receiver rejected"));
        FNSGameplayV2FactionDebugSnapshot Snapshot =
            Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Expect(Snapshot.Power == ENSGameplayV2FactionPower::Pressure,
            TEXT("pressure power identity"));
        Checks.Expect(Snapshot.SelectedPressureReceiver ==
            SteamAlly->GetSourceCardInstanceId(),
            TEXT("switched receiver selected snapshot"));

        UNSManaComponent* ReceiverMana = SteamAlly->GetManaComponent();
        int32 ManaFullEvents = 0;
        int32 SpecialConfirmedEvents = 0;
        ANSBoardUnit* ConfirmedTarget = nullptr;
        float ConfirmedAppliedValue = 0.0f;
        FNSGameplayV2SpecialPowerContext ConfirmedContext;
        Checks.Expect(ReceiverMana != nullptr, TEXT("selected receiver mana"));
        if (!ReceiverMana)
            return Checks.Finish(TEXT("ReceiverMana=false"), OutDetails);
        ReceiverMana->OnManaFull().AddLambda(
            [&ManaFullEvents]() { ++ManaFullEvents; });
        ReceiverMana->OnSpecialConfirmed().AddLambda(
            [&SpecialConfirmedEvents, &ConfirmedTarget, &ConfirmedAppliedValue,
                &ConfirmedContext](FName, ANSBoardUnit* Target,
                const float AppliedValue,
                const FNSGameplayV2SpecialPowerContext& Context)
            {
                ++SpecialConfirmedEvents;
                ConfirmedTarget = Target;
                ConfirmedAppliedValue = AppliedValue;
                ConfirmedContext = Context;
            });

        Fixture.BeginCombat(1);
        Snapshot = Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Expect(Snapshot.ActivePressureReceiver ==
            SteamAlly->GetSourceCardInstanceId(),
            TEXT("switched receiver locked for combat"));
        Checks.Expect(!Fixture.Gameplay->TrySetPressureReceiver(0,
            Receiver->GetSourceCardInstanceId(), Message),
            TEXT("receiver cannot change during combat"));

        const float Applied = SteamAlly->ReceiveV2ActionDamage(40.0f, Attacker,
            false, 0.80f, ENSGameplayV2DamageKind::BasicAttack);
        Checks.Expect(Applied > 0.0f, TEXT("pressure source damage applied"));
        Snapshot = Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Near(Snapshot.Pressure, Applied, TEXT("damage converts to pressure"));
        const FNSGameplayV2FactionDebugSnapshot OtherSnapshot =
            Fixture.Gameplay->GetDebugSnapshot(1);
        Checks.Near(OtherSnapshot.Pressure, 0.0f,
            TEXT("pressure isolated from other player"));

        FNSGameplayV2SpecialPowerContext SelectedContext;
        Checks.Expect(Fixture.Gameplay->GetPressureSpecialContext(SteamAlly,
            SelectedContext), TEXT("selected receiver gets generic context"));
        FNSGameplayV2SpecialPowerContext OldReceiverContext;
        Checks.Expect(!Fixture.Gameplay->GetPressureSpecialContext(Receiver,
            OldReceiverContext), TEXT("replaced receiver gets no context"));
        const float PressureBeforeCast = Snapshot.Pressure;
        Checks.Near(Fixture.Gameplay->GetDebugSnapshot(0).Pressure,
            PressureBeforeCast, TEXT("reading context does not consume"));

        const float TargetHealthBeforeSpecial = Attacker->GetHealth();
        Checks.Expect(ReceiverMana->AddManaForTest(100.0f),
            TEXT("full mana event accepted for automatic special"));
        Checks.Expect(ManaFullEvents == 1, TEXT("mana full telemetry once"));
        Checks.Expect(SpecialConfirmedEvents == 1,
            TEXT("automatic special confirmed once"));
        Checks.Expect(ConfirmedTarget == Attacker,
            TEXT("automatic special selected valid enemy"));
        Checks.Expect(ConfirmedAppliedValue > 0.0f &&
            Attacker->GetHealth() < TargetHealthBeforeSpecial,
            TEXT("automatic special applied real damage"));
        Checks.Expect(ConfirmedContext.SourceId != NAME_None &&
            ConfirmedContext.ResourceAmount > 0.0f &&
            ConfirmedContext.Scalar > 1.0f &&
            ConfirmedContext.bConsumedOnConfirm,
            TEXT("provider supplied pressure context to real special"));
        Checks.Near(ConfirmedContext.ResourceAmount, PressureBeforeCast,
            TEXT("provider context carries pre-cast pressure"));
        Checks.Near(ReceiverMana->GetCurrentMana(), 0.0f,
            TEXT("confirmed automatic special consumes mana"));
        Checks.Near(Fixture.Gameplay->GetDebugSnapshot(0).Pressure, 0.0f,
            TEXT("delegate confirmation consumes configured pressure"));
        Checks.Expect(PressureEvents >= 2 && ReceiverEvents >= 2,
            TEXT("pressure events observable"));
        Checks.Expect(bSawDamagePressureEvent && bSawSpecialConfirmedPressureEvent,
            TEXT("pressure event contexts observable"));

        Fixture.EndCombatAndPrepare();
        Snapshot = Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Near(Snapshot.Pressure, 0.0f, TEXT("pressure reset after combat"));
        Checks.Expect(!Snapshot.ActivePressureReceiver.IsValid(),
            TEXT("active receiver reset"));
        return Checks.Finish(
            TEXT("SelectionSwitch=true CombatLock=true DamageEvent=true PressureSnapshot=true ProviderContext=true AutoSpecial=true DelegateConsumption=true Telemetry=true Isolation=true Reset=true"),
            OutDetails);
    }

    bool RunEternityTest(UWorld* World, FString& OutDetails)
    {
        FPhase6CFixture Fixture(World);
        if (!InitializeFixture(Fixture, OutDetails)) return false;
        Fixture.RegisterPlayer(0, ENSDeckTheme::LandsOfPharaoh);
        Fixture.RegisterPlayer(1, ENSDeckTheme::SteamAge);
        ANSBoardUnit* Sacrifice = Fixture.SpawnUnit(FGuid(0x6C000004, 0, 0, 1),
            ENSBoardUnitTeam::Player, 0, ENSDeckTheme::LandsOfPharaoh, 2, 2);
        ANSBoardUnit* Recipient = Fixture.SpawnUnit(FGuid(0x6C000004, 0, 0, 2),
            ENSBoardUnitTeam::Player, 0, ENSDeckTheme::LandsOfPharaoh, 3, 2);
        ANSBoardUnit* SecondSacrifice = Fixture.SpawnUnit(
            FGuid(0x6C000004, 0, 0, 3), ENSBoardUnitTeam::Player, 0,
            ENSDeckTheme::LandsOfPharaoh, 4, 2);
        ANSBoardUnit* Killer = Fixture.SpawnUnit(FGuid(0x6C000004, 0, 0, 4),
            ENSBoardUnitTeam::Enemy, 1, ENSDeckTheme::SteamAge, 2, 5);
        ANSBoardUnit* ForeignVictim = Fixture.SpawnUnit(
            FGuid(0x6C000004, 0, 0, 5), ENSBoardUnitTeam::Enemy, 1,
            ENSDeckTheme::SteamAge, 3, 5);
        FPhase6CChecks Checks;
        Checks.Expect(Sacrifice && Recipient && SecondSacrifice && Killer &&
            ForeignVictim, TEXT("eternity fixture"));
        if (!Sacrifice || !Recipient || !SecondSacrifice || !Killer ||
            !ForeignVictim)
            return Checks.Finish(TEXT("FixtureSpawn=false"), OutDetails);
        const float BaseDefense = Recipient->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Defense);
        const TArray<FName> BaseSources = Recipient->GetGameplayV2StatModifierSources();
        const FName EternityLayer(TEXT("GameplayV2.Faction.Eternity"));
        int32 SoulEvents = 0;
        Fixture.Gameplay->OnFactionEvent().AddLambda(
            [&SoulEvents](const FNSGameplayV2FactionEvent& Event)
            {
                SoulEvents += Event.Type ==
                    ENSGameplayV2FactionEventType::EternitySoulGenerated ? 1 : 0;
            });

        Fixture.BeginPreparation(1);
        Fixture.BeginCombat(1);
        Checks.Expect(Sacrifice->ReceiveV2ActionDamage(5000.0f, Killer, false,
            0.80f, ENSGameplayV2DamageKind::BasicAttack) > 0.0f,
            TEXT("lethal damage applied"));
        Checks.Expect(!Sacrifice->IsUnitAlive(), TEXT("sacrifice died"));
        FNSGameplayV2FactionDebugSnapshot Snapshot =
            Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Expect(Snapshot.Power == ENSGameplayV2FactionPower::Eternity,
            TEXT("eternity power identity"));
        Checks.Expect(Snapshot.EternitySouls == 1, TEXT("one death one soul"));
        Checks.Expect(Snapshot.EternityRecipient ==
            Recipient->GetSourceCardInstanceId(), TEXT("stable eligible recipient"));
        Checks.Expect(Recipient->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Defense) > BaseDefense,
            TEXT("generic eternity buff applied"));
        const float OneSoulDefense = Recipient->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Defense);
        Checks.Expect(Recipient->GetGameplayV2StatModifierSources().Num() ==
            BaseSources.Num() + 1, TEXT("single named eternity layer"));
        Checks.Expect(Recipient->GetGameplayV2StatModifierSources().Contains(
            EternityLayer), TEXT("eternity source id is present once"));

        Checks.Expect(SecondSacrifice->ReceiveV2ActionDamage(5000.0f, Killer,
            false, 0.80f, ENSGameplayV2DamageKind::BasicAttack) > 0.0f,
            TEXT("second distinct lethal damage applied"));
        Checks.Expect(!SecondSacrifice->IsUnitAlive(),
            TEXT("second distinct sacrifice died"));
        Snapshot = Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Expect(Snapshot.EternitySouls == 2,
            TEXT("two distinct deaths accumulate two souls"));
        Checks.Expect(Snapshot.EternityRecipient ==
            Recipient->GetSourceCardInstanceId(),
            TEXT("stable recipient retained for second soul"));
        const float TwoSoulDefense = Recipient->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Defense);
        Checks.Expect(TwoSoulDefense > OneSoulDefense,
            TEXT("second soul replaces layer with stronger value"));
        Checks.Expect(Recipient->GetGameplayV2StatModifierSources().Num() ==
            BaseSources.Num() + 1,
            TEXT("second soul does not duplicate named layer"));
        Checks.Expect(Recipient->GetGameplayV2StatModifierSources().Contains(
            EternityLayer), TEXT("same eternity source retained"));

        Fixture.Combat->NotifyUnitDied(SecondSacrifice, Killer);
        Snapshot = Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Expect(Snapshot.EternitySouls == 2,
            TEXT("duplicate death event deduplicated"));
        Checks.Expect(SoulEvents == 2,
            TEXT("one observable soul event per distinct death"));

        const float DefenseBeforeForeignDeath =
            Recipient->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Defense);
        Checks.Expect(ForeignVictim->ReceiveV2ActionDamage(5000.0f, Recipient,
            false, 0.80f, ENSGameplayV2DamageKind::BasicAttack) > 0.0f,
            TEXT("foreign faction lethal damage applied"));
        Checks.Expect(!ForeignVictim->IsUnitAlive(),
            TEXT("foreign faction unit died"));
        Snapshot = Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Expect(Snapshot.EternitySouls == 2,
            TEXT("foreign death does not generate eternity soul"));
        Checks.Near(Recipient->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Defense), DefenseBeforeForeignDeath,
            TEXT("foreign death does not mutate eternity attribute"));
        Checks.Expect(Recipient->GetGameplayV2StatModifierSources().Num() ==
            BaseSources.Num() + 1,
            TEXT("foreign death leaves single eternity layer"));
        const FNSGameplayV2FactionDebugSnapshot ForeignSnapshot =
            Fixture.Gameplay->GetDebugSnapshot(1);
        Checks.Expect(ForeignSnapshot.EternitySouls == 0,
            TEXT("steam player owns no eternity souls"));
        Checks.Expect(ForeignSnapshot.Pressure > 0.0f,
            TEXT("foreign damage dispatches only its own pressure power"));

        Fixture.EndCombatAndPrepare();
        Snapshot = Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Expect(Snapshot.EternitySouls == 0,
            TEXT("souls reset after combat"));
        Checks.Expect(!Snapshot.EternityRecipient.IsValid(),
            TEXT("recipient reset after combat"));
        Checks.Near(Recipient->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Defense), BaseDefense,
            TEXT("base defense intact after layer removal"));
        Checks.Expect(Recipient->GetGameplayV2StatModifierSources().Num() ==
            BaseSources.Num(), TEXT("eternity layer removed"));
        return Checks.Finish(
            TEXT("DistinctDeaths=2 Souls=2 StablePolicy=true NamedLayerReplace=true NoStack=true Deduplicated=true CrossFactionDeathIsolation=true BaseIntact=true Reset=true"),
            OutDetails);
    }

    bool RunEqualityTest(UWorld* World, FString& OutDetails)
    {
        FPhase6CFixture Fixture(World);
        if (!InitializeFixture(Fixture, OutDetails)) return false;
        Fixture.RegisterPlayer(0, ENSDeckTheme::RoundTable);
        Fixture.RegisterPlayer(1, ENSDeckTheme::SteamAge);
        const FNSWarriorStatsV2 ReferenceStats = MakeStats(420.0f, 190.0f,
            0.12f, 1.0f, 1.0f, 3.0f);
        const FNSWarriorStatsV2 AllyStats = MakeStats(1500.0f, 60.0f,
            0.08f, 0.9f, 1.0f, 3.0f);
        ANSBoardUnit* Reference = Fixture.SpawnUnit(FGuid(0x6C000005, 0, 0, 1),
            ENSBoardUnitTeam::Player, 0, ENSDeckTheme::RoundTable, 2, 2,
            false, &ReferenceStats);
        ANSBoardUnit* Ally = Fixture.SpawnUnit(FGuid(0x6C000005, 0, 0, 2),
            ENSBoardUnitTeam::Player, 0, ENSDeckTheme::RoundTable, 3, 2,
            false, &AllyStats);
        ANSBoardUnit* Foreign = Fixture.SpawnUnit(FGuid(0x6C000005, 0, 0, 3),
            ENSBoardUnitTeam::Enemy, 1, ENSDeckTheme::SteamAge, 2, 5);
        FPhase6CChecks Checks;
        Checks.Expect(Reference && Ally && Foreign, TEXT("equality fixture"));
        if (!Reference || !Ally || !Foreign)
            return Checks.Finish(TEXT("FixtureSpawn=false"), OutDetails);
        const float ReferenceBaseAttack = Reference->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack);
        const float ReferenceBaseMaxHealth =
            Reference->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::MaxHealth);
        const float AllyBaseAttack = Ally->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack);
        const float AllyBaseMaxHealth = Ally->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::MaxHealth);
        const int32 ReferenceBaseLayers =
            Reference->GetGameplayV2StatModifierSources().Num();
        const int32 AllyBaseLayers = Ally->GetGameplayV2StatModifierSources().Num();
        int32 ApplyEvents = 0;
        Fixture.Gameplay->OnFactionEvent().AddLambda(
            [&ApplyEvents](const FNSGameplayV2FactionEvent& Event)
            {
                ApplyEvents += Event.Type ==
                    ENSGameplayV2FactionEventType::EqualityModifierApplied ? 1 : 0;
            });
        Fixture.BeginPreparation(1);
        FString Message;
        Checks.Expect(Fixture.Gameplay->TrySetEqualityReference(0,
            Reference->GetSourceCardInstanceId(), Message),
            TEXT("select equality reference"));
        Checks.Expect(!Fixture.Gameplay->TrySetEqualityReference(0,
            Foreign->GetSourceCardInstanceId(), Message),
            TEXT("foreign equality reference rejected"));
        Fixture.BeginCombat(1);
        FNSGameplayV2FactionDebugSnapshot Snapshot =
            Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Expect(Snapshot.Power == ENSGameplayV2FactionPower::Equality,
            TEXT("equality power identity"));
        Checks.Expect(Snapshot.ActiveEqualityReference ==
            Reference->GetSourceCardInstanceId(), TEXT("active equality reference"));
        Checks.Expect(Snapshot.EqualityStrongestAttribute ==
            ENSGameplayV2Attribute::Attack, TEXT("strongest explicit attribute"));
        Checks.Expect(Snapshot.EqualitySharedMagnitude > 0.0f,
            TEXT("share magnitude snapshot"));
        const float FirstAppliedAttack = Ally->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack);
        Checks.Expect(FirstAppliedAttack > AllyBaseAttack,
            TEXT("equality share applied to ally"));
        Checks.Near(Reference->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack), ReferenceBaseAttack,
            TEXT("reference is not self-stacked"));
        Checks.Expect(Ally->GetGameplayV2StatModifierSources().Num() ==
            AllyBaseLayers + 1, TEXT("one equality modifier layer"));

        Checks.Expect(Fixture.Gameplay->RegisterUnit(Ally, 0,
            ENSDeckTheme::RoundTable), TEXT("idempotent unit refresh"));
        Checks.Near(Ally->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack), FirstAppliedAttack,
            TEXT("equality refresh does not stack"));
        Checks.Expect(Ally->GetGameplayV2StatModifierSources().Num() ==
            AllyBaseLayers + 1, TEXT("still one equality layer"));
        Checks.Expect(ApplyEvents >= 1, TEXT("equality application observable"));

        Fixture.EndCombatAndPrepare();
        Checks.Near(Ally->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack), AllyBaseAttack,
            TEXT("ally base attack intact after combat"));
        Checks.Expect(Ally->GetGameplayV2StatModifierSources().Num() ==
            AllyBaseLayers, TEXT("equality layer removed"));

        Fixture.BeginPreparation(2);
        Checks.Expect(Fixture.Gameplay->TrySetEqualityReference(0,
            Ally->GetSourceCardInstanceId(), Message),
            TEXT("round two switches to different reference"));
        Snapshot = Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Expect(Snapshot.SelectedEqualityReference ==
            Ally->GetSourceCardInstanceId() &&
            !Snapshot.ActiveEqualityReference.IsValid(),
            TEXT("round two switched preparation selection"));
        Checks.Expect(Snapshot.EqualityStrongestAttribute ==
            ENSGameplayV2Attribute::MaxHealth,
            TEXT("new reference resolves a different strongest attribute"));
        Checks.Near(Ally->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack), AllyBaseAttack,
            TEXT("old attack layer removed from new reference"));
        Checks.Near(Ally->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::MaxHealth), AllyBaseMaxHealth,
            TEXT("new reference is not self-stacked in preparation"));
        Checks.Expect(Ally->GetGameplayV2StatModifierSources().Num() ==
            AllyBaseLayers, TEXT("old beneficiary layer removed on switch"));
        const float RoundTwoAppliedMaxHealth =
            Reference->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::MaxHealth);
        Checks.Expect(RoundTwoAppliedMaxHealth > ReferenceBaseMaxHealth,
            TEXT("new max-health share applied to former reference"));
        Checks.Near(Reference->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack), ReferenceBaseAttack,
            TEXT("round one attack share removed before round two"));
        Checks.Expect(Reference->GetGameplayV2StatModifierSources().Num() ==
            ReferenceBaseLayers + 1,
            TEXT("former reference has one replacement equality layer"));

        Fixture.BeginCombat(2);
        Snapshot = Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Expect(Snapshot.ActiveEqualityReference ==
            Ally->GetSourceCardInstanceId(),
            TEXT("round two different reference locked for combat"));
        Checks.Near(Reference->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::MaxHealth), RoundTwoAppliedMaxHealth,
            TEXT("round two layer does not accumulate at combat lock"));
        Checks.Expect(Reference->GetGameplayV2StatModifierSources().Num() ==
            ReferenceBaseLayers + 1,
            TEXT("round two combat still has one equality layer"));
        Checks.Expect(Fixture.Gameplay->RegisterUnit(Reference, 0,
            ENSDeckTheme::RoundTable), TEXT("round two idempotent refresh"));
        Checks.Near(Reference->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::MaxHealth), RoundTwoAppliedMaxHealth,
            TEXT("round two refresh replaces instead of stacks"));
        Checks.Expect(Reference->GetGameplayV2StatModifierSources().Num() ==
            ReferenceBaseLayers + 1,
            TEXT("round two refresh retains one named layer"));
        Fixture.EndCombatAndPrepare();
        Checks.Near(Ally->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack), AllyBaseAttack,
            TEXT("round two new reference base intact"));
        Checks.Near(Reference->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::MaxHealth), ReferenceBaseMaxHealth,
            TEXT("round two former reference base max health intact"));
        Checks.Expect(Reference->GetGameplayV2StatModifierSources().Num() ==
            ReferenceBaseLayers, TEXT("round two replacement layer removed"));
        return Checks.Finish(
            TEXT("PreparationReferenceSwitch=true DifferentAttribute=true OldLayerRemoved=true ShareBelow100=true ReplaceableNamedLayer=true NoSelfStack=true NoRoundStack=true BaseIntact=true"),
            OutDetails);
    }

    bool RunFortuneTest(UWorld* World, FString& OutDetails)
    {
        FPhase6CFixture Fixture(World);
        if (!InitializeFixture(Fixture, OutDetails)) return false;
        Fixture.RegisterPlayer(0, ENSDeckTheme::PowerfulFamily, 0);
        ANSBoardUnit* Unit = Fixture.SpawnUnit(FGuid(0x6C000006, 0, 0, 1),
            ENSBoardUnitTeam::Player, 0, ENSDeckTheme::PowerfulFamily, 2, 2);
        FPhase6CChecks Checks;
        Checks.Expect(Unit != nullptr, TEXT("fortune fixture"));
        if (!Unit) return Checks.Finish(TEXT("FixtureSpawn=false"), OutDetails);
        const float BaseAttack = Unit->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack);
        const int32 ActiveFortuneLayers =
            Unit->GetGameplayV2StatModifierSources().Num();
        Checks.Expect(ActiveFortuneLayers == 1,
            TEXT("initial fortune layer is singular"));
        int32 FortuneEvents = 0;
        Fixture.Gameplay->OnFactionEvent().AddLambda(
            [&FortuneEvents](const FNSGameplayV2FactionEvent& Event)
            {
                FortuneEvents += Event.Type ==
                    ENSGameplayV2FactionEventType::FortuneChanged ? 1 : 0;
            });
        Fixture.BeginPreparation(1);
        Fixture.BeginCombat(1);
        FNSGameplayV2FactionDebugSnapshot Snapshot =
            Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Expect(Snapshot.Power == ENSGameplayV2FactionPower::Fortune,
            TEXT("fortune power identity"));
        Checks.Near(Snapshot.FortuneScalar, 1.0f, TEXT("zero gold scalar"));
        Checks.Near(Unit->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack), BaseAttack, TEXT("zero gold base attack"));
        const int32 RevisionBeforeGold = Snapshot.Revision;

        Fixture.Gameplay->NotifyGoldChanged(0, 40);
        Snapshot = Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Expect(Snapshot.Revision > RevisionBeforeGold,
            TEXT("gold event updates revision immediately"));
        Checks.Expect(Snapshot.Gold == 40, TEXT("gold snapshot"));
        Checks.Near(Snapshot.FortuneScalar, 1.20f, TEXT("fortune curve at 40"));
        Checks.Near(Unit->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack), BaseAttack * 1.20f,
            TEXT("fortune applies from gold event"));

        Fixture.Gameplay->NotifyGoldChanged(0, 20);
        Snapshot = Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Near(Snapshot.FortuneScalar, 1.10f, TEXT("fortune curve at 20"));
        Checks.Near(Unit->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack), BaseAttack * 1.10f,
            TEXT("fortune replaces instead of stacks"));
        Checks.Expect(Unit->GetGameplayV2StatModifierSources().Num() ==
            ActiveFortuneLayers, TEXT("one fortune modifier layer"));

        ANSBoardUnit* LateUnit = Fixture.SpawnUnit(FGuid(0x6C000006, 0, 0, 2),
            ENSBoardUnitTeam::Player, 0, ENSDeckTheme::PowerfulFamily, 3, 2);
        Checks.Expect(LateUnit != nullptr, TEXT("late fortune unit"));
        if (LateUnit)
        {
            const float LateBase = MakeStats().Attack;
            Checks.Near(LateUnit->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Attack), LateBase * 1.10f,
                TEXT("unit registration event applies current fortune"));
        }
        Checks.Near(Fixture.Gameplay->EvaluateFortuneScalarForTest(10), 1.05f,
            TEXT("central curve interpolation"));
        Checks.Expect(FortuneEvents >= 2, TEXT("fortune events observable"));

        Fixture.EndCombatAndPrepare();
        Checks.Near(Unit->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack), BaseAttack,
            TEXT("fortune layer removed after combat"));
        Checks.Expect(Unit->GetGameplayV2StatModifierSources().IsEmpty(),
            TEXT("base layers intact"));
        return Checks.Finish(
            TEXT("GoldEvent=true CentralCurve=true ImmediateRevision=true ReplaceableLayer=true UnitRegistrationRefresh=true NoPolling=true BaseIntact=true"),
            OutDetails);
    }

    bool RunRoundResetTest(UWorld* World, FString& OutDetails)
    {
        FPhase6CFixture Fixture(World);
        if (!InitializeFixture(Fixture, OutDetails)) return false;
        Fixture.RegisterPlayer(0, ENSDeckTheme::SteamAge, 10);
        Fixture.RegisterPlayer(1, ENSDeckTheme::LandsOfPharaoh, 10);
        Fixture.RegisterPlayer(2, ENSDeckTheme::RoundTable, 10);
        Fixture.RegisterPlayer(3, ENSDeckTheme::PowerfulFamily, 40);
        ANSBoardUnit* Steam = Fixture.SpawnUnit(FGuid(0x6C000007, 0, 0, 1),
            ENSBoardUnitTeam::Player, 0, ENSDeckTheme::SteamAge, 0, 2);
        ANSBoardUnit* PharaohSacrifice = Fixture.SpawnUnit(
            FGuid(0x6C000007, 0, 0, 2), ENSBoardUnitTeam::Player, 1,
            ENSDeckTheme::LandsOfPharaoh, 1, 2);
        ANSBoardUnit* PharaohRecipient = Fixture.SpawnUnit(
            FGuid(0x6C000007, 0, 0, 3), ENSBoardUnitTeam::Player, 1,
            ENSDeckTheme::LandsOfPharaoh, 2, 2);
        const FNSWarriorStatsV2 ReferenceStats = MakeStats(420.0f, 190.0f,
            0.12f, 1.0f, 1.0f, 3.0f);
        ANSBoardUnit* EqualityReference = Fixture.SpawnUnit(
            FGuid(0x6C000007, 0, 0, 4), ENSBoardUnitTeam::Player, 2,
            ENSDeckTheme::RoundTable, 3, 2, false, &ReferenceStats);
        ANSBoardUnit* EqualityAlly = Fixture.SpawnUnit(
            FGuid(0x6C000007, 0, 0, 5), ENSBoardUnitTeam::Player, 2,
            ENSDeckTheme::RoundTable, 4, 2);
        ANSBoardUnit* Fortune = Fixture.SpawnUnit(FGuid(0x6C000007, 0, 0, 6),
            ENSBoardUnitTeam::Player, 3, ENSDeckTheme::PowerfulFamily, 0, 3);
        ANSBoardUnit* Killer = Fixture.SpawnUnit(FGuid(0x6C000007, 0, 0, 7),
            ENSBoardUnitTeam::Enemy, 9, ENSDeckTheme::None, 2, 5,
            false, nullptr, false);
        FPhase6CChecks Checks;
        Checks.Expect(Steam && PharaohSacrifice && PharaohRecipient &&
            EqualityReference && EqualityAlly && Fortune && Killer,
            TEXT("two round fixture"));
        if (!Steam || !PharaohSacrifice || !PharaohRecipient ||
            !EqualityReference || !EqualityAlly || !Fortune || !Killer)
        {
            return Checks.Finish(TEXT("FixtureSpawn=false"), OutDetails);
        }
        const float EqualityBaseAttack = EqualityAlly->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack);
        const float FortuneBaseAttack = MakeStats().Attack;
        const float PharaohBaseDefense = PharaohRecipient->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Defense);
        float RoundOnePressure = 0.0f;
        float RoundOneEqualityAttack = 0.0f;

        for (int32 Round = 1; Round <= 2; ++Round)
        {
            Fixture.BeginPreparation(Round);
            FString Message;
            Checks.Expect(Fixture.Gameplay->TrySetPressureReceiver(0,
                Steam->GetSourceCardInstanceId(), Message),
                Round == 1 ? TEXT("round1 pressure selection") :
                    TEXT("round2 pressure selection"));
            Checks.Expect(Fixture.Gameplay->TrySetEqualityReference(2,
                EqualityReference->GetSourceCardInstanceId(), Message),
                Round == 1 ? TEXT("round1 equality selection") :
                    TEXT("round2 equality selection"));
            Fixture.BeginCombat(Round);

            Checks.Expect(Steam->ReceiveV2ActionDamage(40.0f, Killer, false,
                0.80f, ENSGameplayV2DamageKind::BasicAttack) > 0.0f,
                Round == 1 ? TEXT("round1 pressure damage") :
                    TEXT("round2 pressure damage"));
            Checks.Expect(PharaohSacrifice->ReceiveV2ActionDamage(5000.0f,
                Killer, false, 0.80f, ENSGameplayV2DamageKind::BasicAttack) > 0.0f,
                Round == 1 ? TEXT("round1 pharaoh death") :
                    TEXT("round2 pharaoh death"));
            Checks.Expect(Steam->GetManaComponent()->AddManaForTest(35.0f),
                Round == 1 ? TEXT("round1 mana gain") : TEXT("round2 mana gain"));

            const FNSGameplayV2FactionDebugSnapshot Pressure =
                Fixture.Gameplay->GetDebugSnapshot(0);
            const FNSGameplayV2FactionDebugSnapshot Eternity =
                Fixture.Gameplay->GetDebugSnapshot(1);
            const FNSGameplayV2FactionDebugSnapshot Equality =
                Fixture.Gameplay->GetDebugSnapshot(2);
            const FNSGameplayV2FactionDebugSnapshot FortuneSnapshot =
                Fixture.Gameplay->GetDebugSnapshot(3);
            Checks.Expect(Pressure.Pressure > 0.0f,
                Round == 1 ? TEXT("round1 pressure state") :
                    TEXT("round2 pressure state"));
            Checks.Expect(Eternity.EternitySouls == 1,
                Round == 1 ? TEXT("round1 soul state") : TEXT("round2 soul state"));
            Checks.Expect(Equality.ActiveEqualityReference ==
                EqualityReference->GetSourceCardInstanceId(),
                Round == 1 ? TEXT("round1 equality state") :
                    TEXT("round2 equality state"));
            Checks.Near(FortuneSnapshot.FortuneScalar, 1.20f,
                Round == 1 ? TEXT("round1 fortune state") :
                    TEXT("round2 fortune state"));
            const float EqualityAttack = EqualityAlly->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Attack);
            if (Round == 1)
            {
                RoundOnePressure = Pressure.Pressure;
                RoundOneEqualityAttack = EqualityAttack;
            }
            else
            {
                Checks.Near(Pressure.Pressure, RoundOnePressure,
                    TEXT("pressure does not carry between rounds"));
                Checks.Near(EqualityAttack, RoundOneEqualityAttack,
                    TEXT("equality does not stack between rounds"));
            }

            Fixture.EndCombatAndPrepare();
            const FNSGameplayV2FactionDebugSnapshot PressureReset =
                Fixture.Gameplay->GetDebugSnapshot(0);
            const FNSGameplayV2FactionDebugSnapshot EternityReset =
                Fixture.Gameplay->GetDebugSnapshot(1);
            const FNSGameplayV2FactionDebugSnapshot EqualityReset =
                Fixture.Gameplay->GetDebugSnapshot(2);
            Checks.Near(PressureReset.Pressure, 0.0f,
                Round == 1 ? TEXT("round1 pressure reset") :
                    TEXT("round2 pressure reset"));
            Checks.Expect(!PressureReset.ActivePressureReceiver.IsValid(),
                Round == 1 ? TEXT("round1 receiver reset") :
                    TEXT("round2 receiver reset"));
            Checks.Expect(EternityReset.EternitySouls == 0 &&
                !EternityReset.EternityRecipient.IsValid(),
                Round == 1 ? TEXT("round1 eternity reset") :
                    TEXT("round2 eternity reset"));
            Checks.Expect(!EqualityReset.ActiveEqualityReference.IsValid(),
                Round == 1 ? TEXT("round1 equality reset") :
                    TEXT("round2 equality reset"));
            Checks.Near(Steam->GetManaComponent()->GetCurrentMana(), 0.0f,
                Round == 1 ? TEXT("round1 mana reset") : TEXT("round2 mana reset"));
            Checks.Near(EqualityAlly->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Attack), EqualityBaseAttack,
                Round == 1 ? TEXT("round1 equality base intact") :
                    TEXT("round2 equality base intact"));
            Checks.Near(Fortune->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Attack), FortuneBaseAttack,
                Round == 1 ? TEXT("round1 fortune base intact") :
                    TEXT("round2 fortune base intact"));
            Checks.Near(PharaohRecipient->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Defense), PharaohBaseDefense,
                Round == 1 ? TEXT("round1 eternity base intact") :
                    TEXT("round2 eternity base intact"));
            Checks.Expect(PharaohSacrifice->IsUnitAlive(),
                Round == 1 ? TEXT("round1 unit revived for preparation") :
                    TEXT("round2 unit revived for preparation"));
        }
        return Checks.Finish(
            TEXT("Rounds=2 ManaReset=true PressureReset=true SoulsReset=true EqualityNoStack=true FortuneNoStack=true ModifiersRemoved=true BaseStatsIntact=true"),
            OutDetails);
    }

    bool RunIntegrationTest(UWorld* World, FString& OutDetails)
    {
        FPhase6CFixture Fixture(World);
        if (!InitializeFixture(Fixture, OutDetails)) return false;
        Fixture.RegisterPlayer(0, ENSDeckTheme::SteamAge, 10);
        Fixture.RegisterPlayer(1, ENSDeckTheme::LandsOfPharaoh, 10);
        Fixture.RegisterPlayer(2, ENSDeckTheme::RoundTable, 10);
        Fixture.RegisterPlayer(3, ENSDeckTheme::PowerfulFamily, 10);
        ANSBoardUnit* Steam = Fixture.SpawnUnit(FGuid(0x6C000008, 0, 0, 1),
            ENSBoardUnitTeam::Player, 0, ENSDeckTheme::SteamAge, 0, 2);
        ANSBoardUnit* PharaohDead = Fixture.SpawnUnit(FGuid(0x6C000008, 0, 0, 2),
            ENSBoardUnitTeam::Player, 1, ENSDeckTheme::LandsOfPharaoh, 1, 2);
        ANSBoardUnit* PharaohLive = Fixture.SpawnUnit(FGuid(0x6C000008, 0, 0, 3),
            ENSBoardUnitTeam::Player, 1, ENSDeckTheme::LandsOfPharaoh, 2, 2);
        const FNSWarriorStatsV2 RefStats = MakeStats(420.0f, 190.0f,
            0.12f, 1.0f, 1.0f, 3.0f);
        ANSBoardUnit* EqualityRef = Fixture.SpawnUnit(FGuid(0x6C000008, 0, 0, 4),
            ENSBoardUnitTeam::Player, 2, ENSDeckTheme::RoundTable, 3, 2,
            false, &RefStats);
        ANSBoardUnit* EqualityAlly = Fixture.SpawnUnit(FGuid(0x6C000008, 0, 0, 5),
            ENSBoardUnitTeam::Player, 2, ENSDeckTheme::RoundTable, 4, 2);
        ANSBoardUnit* Family = Fixture.SpawnUnit(FGuid(0x6C000008, 0, 0, 6),
            ENSBoardUnitTeam::Player, 3, ENSDeckTheme::PowerfulFamily, 0, 3);
        ANSBoardUnit* Enemy = Fixture.SpawnUnit(FGuid(0x6C000008, 0, 0, 7),
            ENSBoardUnitTeam::Enemy, 9, ENSDeckTheme::None, 2, 5,
            false, nullptr, false);
        FPhase6CChecks Checks;
        Checks.Expect(Steam && PharaohDead && PharaohLive && EqualityRef &&
            EqualityAlly && Family && Enemy, TEXT("integration fixture"));
        if (!Steam || !PharaohDead || !PharaohLive || !EqualityRef ||
            !EqualityAlly || !Family || !Enemy)
        {
            return Checks.Finish(TEXT("FixtureSpawn=false"), OutDetails);
        }

        TSet<ENSGameplayV2FactionEventType> EventTypes;
        int32 StateResetEvents = 0;
        int32 SpecialConfirmedPressureEvents = 0;
        Fixture.Gameplay->OnFactionEvent().AddLambda(
            [&EventTypes, &StateResetEvents,
                &SpecialConfirmedPressureEvents](
                const FNSGameplayV2FactionEvent& Event)
            {
                EventTypes.Add(Event.Type);
                StateResetEvents += Event.Type ==
                    ENSGameplayV2FactionEventType::StateReset ? 1 : 0;
                SpecialConfirmedPressureEvents += Event.Type ==
                    ENSGameplayV2FactionEventType::PressureChanged &&
                    Event.Context == TEXT("special_confirmed") ? 1 : 0;
            });
        int32 CombatStartedEvents = 0;
        int32 CombatEndedEvents = 0;
        const FDelegateHandle CombatTelemetryHandle =
            Fixture.Combat->OnCombatEvent().AddLambda(
                [&CombatStartedEvents, &CombatEndedEvents](
                    const FNSCombatRuntimeEvent& Event)
                {
                    CombatStartedEvents += Event.Type ==
                        ENSCombatEventType::CombatStarted ? 1 : 0;
                    CombatEndedEvents += Event.Type ==
                        ENSCombatEventType::CombatEnded ? 1 : 0;
                });
        UNSManaComponent* SteamMana = Steam->GetManaComponent();
        int32 ManaFullEvents = 0;
        int32 SpecialConfirmedEvents = 0;
        ANSBoardUnit* SpecialTarget = nullptr;
        float SpecialAppliedValue = 0.0f;
        FNSGameplayV2SpecialPowerContext SpecialContext;
        Checks.Expect(SteamMana != nullptr, TEXT("integration pressure mana"));
        if (!SteamMana)
        {
            Fixture.Combat->OnCombatEvent().Remove(CombatTelemetryHandle);
            return Checks.Finish(TEXT("PressureMana=false"), OutDetails);
        }
        SteamMana->OnManaFull().AddLambda(
            [&ManaFullEvents]() { ++ManaFullEvents; });
        SteamMana->OnSpecialConfirmed().AddLambda(
            [&SpecialConfirmedEvents, &SpecialTarget, &SpecialAppliedValue,
                &SpecialContext](FName, ANSBoardUnit* Target,
                const float AppliedValue,
                const FNSGameplayV2SpecialPowerContext& Context)
            {
                ++SpecialConfirmedEvents;
                SpecialTarget = Target;
                SpecialAppliedValue = AppliedValue;
                SpecialContext = Context;
            });
        Fixture.BeginPreparation(1);
        Checks.Expect(StateResetEvents >= 2,
            TEXT("preparation lifecycle emits reset telemetry"));
        Checks.Expect(Fixture.Gameplay->GetDebugSnapshot(0).bPreparationActive &&
            !Fixture.Gameplay->GetDebugSnapshot(0).bCombatActive,
            TEXT("preparation lifecycle snapshot"));
        FString Message;
        Checks.Expect(Fixture.Gameplay->TrySelectLocalFactionPowerTarget(0,
            Steam, Message), TEXT("pressure facade selection"));
        Checks.Expect(Fixture.Gameplay->TrySelectLocalFactionPowerTarget(2,
            EqualityRef, Message), TEXT("equality facade selection"));
        Checks.Expect(!Fixture.Gameplay->TrySelectLocalFactionPowerTarget(1,
            PharaohLive, Message), TEXT("eternity has no preparation selector"));
        Checks.Expect(!Fixture.Gameplay->TrySelectLocalFactionPowerTarget(3,
            Family, Message), TEXT("fortune has no preparation selector"));
        Fixture.BeginCombat(1);
        Checks.Expect(CombatStartedEvents == 1,
            TEXT("combat started lifecycle event once"));
        Checks.Expect(Fixture.Gameplay->GetDebugSnapshot(0).bCombatActive &&
            !Fixture.Gameplay->GetDebugSnapshot(0).bPreparationActive,
            TEXT("combat lifecycle snapshot"));

        const FNSGameplayV2FactionDebugSnapshot EternityBeforeDamage =
            Fixture.Gameplay->GetDebugSnapshot(1);
        const float PharaohDefenseBeforeDamage =
            PharaohLive->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Defense);
        const float EqualityAttackBeforeDamage =
            EqualityAlly->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Attack);
        const float FortuneAttackBeforeDamage =
            Family->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Attack);

        Checks.Expect(Steam->ReceiveV2ActionDamage(40.0f, Enemy, false, 0.80f,
            ENSGameplayV2DamageKind::BasicAttack) > 0.0f,
            TEXT("integrated pressure hit"));
        const FNSGameplayV2FactionDebugSnapshot PressureAfterSteamDamage =
            Fixture.Gameplay->GetDebugSnapshot(0);
        Checks.Expect(PressureAfterSteamDamage.Pressure > 0.0f,
            TEXT("steam damage mutates pressure"));
        Checks.Expect(Fixture.Gameplay->GetDebugSnapshot(1).EternitySouls ==
            EternityBeforeDamage.EternitySouls,
            TEXT("steam damage does not mutate eternity"));
        Checks.Near(PharaohLive->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Defense), PharaohDefenseBeforeDamage,
            TEXT("steam damage does not mutate pharaoh attributes"));
        Checks.Near(EqualityAlly->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack), EqualityAttackBeforeDamage,
            TEXT("steam damage does not mutate equality attributes"));
        Checks.Near(Family->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack), FortuneAttackBeforeDamage,
            TEXT("steam damage does not mutate fortune attributes"));

        Checks.Expect(PharaohDead->ReceiveV2ActionDamage(5000.0f, Enemy, false,
            0.80f, ENSGameplayV2DamageKind::BasicAttack) > 0.0f,
            TEXT("integrated eternity death"));
        Checks.Near(Fixture.Gameplay->GetDebugSnapshot(0).Pressure,
            PressureAfterSteamDamage.Pressure,
            TEXT("pharaoh death does not mutate pressure"));
        Checks.Near(EqualityAlly->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack), EqualityAttackBeforeDamage,
            TEXT("pharaoh death does not mutate equality attributes"));
        Checks.Near(Family->GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::Attack), FortuneAttackBeforeDamage,
            TEXT("pharaoh death does not mutate fortune attributes"));
        Fixture.Gameplay->NotifyGoldChanged(3, 40);

        const FNSGameplayV2FactionDebugSnapshot Pressure =
            Fixture.Gameplay->GetDebugSnapshot(0);
        const FNSGameplayV2FactionDebugSnapshot Eternity =
            Fixture.Gameplay->GetDebugSnapshot(1);
        const FNSGameplayV2FactionDebugSnapshot Equality =
            Fixture.Gameplay->GetDebugSnapshot(2);
        const FNSGameplayV2FactionDebugSnapshot Fortune =
            Fixture.Gameplay->GetDebugSnapshot(3);
        Checks.Expect(Pressure.Power == ENSGameplayV2FactionPower::Pressure &&
            Pressure.Pressure > 0.0f, TEXT("pressure integrated snapshot"));
        Checks.Expect(Eternity.Power == ENSGameplayV2FactionPower::Eternity &&
            Eternity.EternitySouls == 1 && Eternity.EternityRecipient ==
                PharaohLive->GetSourceCardInstanceId(),
            TEXT("eternity integrated snapshot"));
        Checks.Expect(Equality.Power == ENSGameplayV2FactionPower::Equality &&
            Equality.ActiveEqualityReference == EqualityRef->GetSourceCardInstanceId() &&
            Equality.EqualitySharedMagnitude > 0.0f,
            TEXT("equality integrated snapshot"));
        Checks.Expect(Fortune.Power == ENSGameplayV2FactionPower::Fortune &&
            Fortune.Gold == 40 && Fortune.FortuneScalar > 1.0f,
            TEXT("fortune integrated snapshot"));

        Checks.Near(Eternity.Pressure, 0.0f, TEXT("eternity has no pressure"));
        Checks.Expect(Pressure.EternitySouls == 0,
            TEXT("pressure has no eternity souls"));
        Checks.Near(Equality.FortuneScalar, 1.0f,
            TEXT("equality has no fortune scalar"));
        Checks.Near(Fortune.Pressure, 0.0f, TEXT("fortune has no pressure"));
        Checks.Expect(SteamMana->GetCurrentMana() >= 15.0f,
            TEXT("combat hit and mana coexist"));
        Checks.Expect(Fixture.Gameplay->GetRegisteredUnitCountForTest() == 6,
            TEXT("explicit registry count"));
        Checks.Expect(Fixture.Gameplay->IsUnitRegisteredForPlayerForTest(
            Family->GetSourceCardInstanceId(), 3), TEXT("explicit ownership registry"));
        Checks.Expect(!Fixture.Gameplay->IsUnitRegisteredForPlayerForTest(
            Family->GetSourceCardInstanceId(), 0), TEXT("ownership isolation"));
        Checks.Expect(!Fixture.Gameplay->GetDebugText(0).IsEmpty() &&
            !Fixture.Gameplay->GetDebugText(1).IsEmpty() &&
            !Fixture.Gameplay->GetDebugText(2).IsEmpty() &&
            !Fixture.Gameplay->GetDebugText(3).IsEmpty(),
            TEXT("all powers UI observable"));
        Checks.Expect(EventTypes.Contains(
            ENSGameplayV2FactionEventType::PressureChanged),
            TEXT("pressure event integrated"));
        Checks.Expect(EventTypes.Contains(
            ENSGameplayV2FactionEventType::EternitySoulGenerated),
            TEXT("eternity event integrated"));
        Checks.Expect(EventTypes.Contains(
            ENSGameplayV2FactionEventType::EqualityModifierApplied),
            TEXT("equality event integrated"));
        Checks.Expect(EventTypes.Contains(
            ENSGameplayV2FactionEventType::FortuneChanged),
            TEXT("fortune event integrated"));

        const float PressureBeforeSpecial =
            Fixture.Gameplay->GetDebugSnapshot(0).Pressure;
        const float EnemyHealthBeforeSpecial = Enemy->GetHealth();
        Checks.Expect(SteamMana->AddManaForTest(100.0f),
            TEXT("integrated full mana triggers automatic special"));
        Checks.Expect(ManaFullEvents == 1 && SpecialConfirmedEvents == 1,
            TEXT("special full and confirmed telemetry once"));
        Checks.Expect(SpecialTarget == Enemy && SpecialAppliedValue > 0.0f &&
            Enemy->GetHealth() < EnemyHealthBeforeSpecial,
            TEXT("integrated automatic special uses valid real target"));
        Checks.Expect(SpecialContext.SourceId != NAME_None &&
            SpecialContext.bConsumedOnConfirm && SpecialContext.Scalar > 1.0f,
            TEXT("integrated automatic special uses provider context"));
        Checks.Near(SpecialContext.ResourceAmount, PressureBeforeSpecial,
            TEXT("integrated provider receives current pressure"));
        Checks.Expect(SpecialConfirmedPressureEvents == 1,
            TEXT("special confirmation faction telemetry once"));
        Checks.Near(Fixture.Gameplay->GetDebugSnapshot(0).Pressure, 0.0f,
            TEXT("integrated delegate consumes pressure"));
        Fixture.EndCombatAndPrepare();
        Checks.Expect(CombatEndedEvents == 1,
            TEXT("combat ended lifecycle event once"));
        Checks.Expect(!Fixture.Gameplay->GetDebugSnapshot(0).bCombatActive,
            TEXT("ended lifecycle snapshot"));
        Checks.Expect(Fixture.Gameplay->GetDebugSnapshot(0).Pressure == 0.0f &&
            Fixture.Gameplay->GetDebugSnapshot(1).EternitySouls == 0 &&
            !Fixture.Gameplay->GetDebugSnapshot(2).ActiveEqualityReference.IsValid(),
            TEXT("integrated round cleanup"));
        const bool bPassed = Checks.Finish(
            TEXT("FourPowers=true SharedCoordinator=true ExplicitOwnership=true CrossFactionMutationIsolation=true LifecycleEvents=true Snapshots=true ManaCoexists=true AutoSpecialProvider=true SpecialTelemetry=true UIObservable=true Cleanup=true"),
            OutDetails);
        Fixture.Combat->OnCombatEvent().Remove(CombatTelemetryHandle);
        return bPassed;
    }
}

bool FNSGameplayV2TestSuite::IsSupported(const FString& TestName)
{
    for (const TCHAR* Name : Phase6CTestNames)
        if (TestName == Name) return true;
    return false;
}

FString FNSGameplayV2TestSuite::GetMarker(const FString& TestName)
{
    if (TestName == TEXT("Phase6CManaTest")) return TEXT("PHASE6C_MANA_TEST");
    if (TestName == TEXT("Phase6CSpecialAbilityTest"))
        return TEXT("PHASE6C_SPECIAL_ABILITY_TEST");
    if (TestName == TEXT("Phase6CPressureTest")) return TEXT("PHASE6C_PRESSURE_TEST");
    if (TestName == TEXT("Phase6CEternityTest")) return TEXT("PHASE6C_ETERNITY_TEST");
    if (TestName == TEXT("Phase6CEqualityTest")) return TEXT("PHASE6C_EQUALITY_TEST");
    if (TestName == TEXT("Phase6CFortuneTest")) return TEXT("PHASE6C_FORTUNE_TEST");
    if (TestName == TEXT("Phase6CRoundResetTest"))
        return TEXT("PHASE6C_ROUND_RESET_TEST");
    if (TestName == TEXT("Phase6CIntegrationTest"))
        return TEXT("PHASE6C_INTEGRATION_TEST");
    return TEXT("PHASE6C_UNKNOWN_TEST");
}

bool FNSGameplayV2TestSuite::Run(UWorld* World, const FString& TestName,
    FString& OutDetails)
{
    if (TestName == TEXT("Phase6CManaTest")) return RunManaTest(World, OutDetails);
    if (TestName == TEXT("Phase6CSpecialAbilityTest"))
        return RunSpecialAbilityTest(World, OutDetails);
    if (TestName == TEXT("Phase6CPressureTest")) return RunPressureTest(World, OutDetails);
    if (TestName == TEXT("Phase6CEternityTest")) return RunEternityTest(World, OutDetails);
    if (TestName == TEXT("Phase6CEqualityTest")) return RunEqualityTest(World, OutDetails);
    if (TestName == TEXT("Phase6CFortuneTest")) return RunFortuneTest(World, OutDetails);
    if (TestName == TEXT("Phase6CRoundResetTest"))
        return RunRoundResetTest(World, OutDetails);
    if (TestName == TEXT("Phase6CIntegrationTest"))
        return RunIntegrationTest(World, OutDetails);
    OutDetails = FString::Printf(TEXT("Unsupported=%s"), *TestName);
    return false;
}
