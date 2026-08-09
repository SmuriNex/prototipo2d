#include "Combat/NSCombatCoordinatorComponent.h"
#include "Board/NSBoardField.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Visual/NSVisualEffectSubsystem.h"

UNSCombatCoordinatorComponent::UNSCombatCoordinatorComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickInterval = 0.20f;
}

void UNSCombatCoordinatorComponent::TickComponent(const float DeltaTime,
    const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    RecalculateSynergies();
}

void UNSCombatCoordinatorComponent::RegisterUnit(ANSBoardUnit* Unit)
{
    if (!IsValid(Unit)) return;
    if (!Units.ContainsByPredicate([Unit](const TWeakObjectPtr<ANSBoardUnit>& Entry)
        { return Entry.Get() == Unit; })) Units.Add(Unit);
    Unit->SetCombatCoordinator(this);
}

void UNSCombatCoordinatorComponent::UnregisterUnit(ANSBoardUnit* Unit)
{
    Units.RemoveAll([Unit](const TWeakObjectPtr<ANSBoardUnit>& Entry)
    {
        return !Entry.IsValid() || Entry.Get() == Unit;
    });
}

void UNSCombatCoordinatorComponent::ResetUnits() { Units.Reset(); Fields.Reset(); }

void UNSCombatCoordinatorComponent::RegisterField(ANSBoardField* Field)
{
    if (!IsValid(Field)) return;
    if (!Fields.ContainsByPredicate([Field](const TWeakObjectPtr<ANSBoardField>& Entry)
        { return Entry.Get() == Field; })) Fields.Add(Field);
    Field->SetCombatCoordinator(this);
}

void UNSCombatCoordinatorComponent::UnregisterField(ANSBoardField* Field)
{
    Fields.RemoveAll([Field](const TWeakObjectPtr<ANSBoardField>& Entry)
    { return !Entry.IsValid() || Entry.Get() == Field; });
}

void UNSCombatCoordinatorComponent::StartCombat()
{
    RecalculateSynergies();
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (ANSBoardUnit* Unit = Entry.Get()) Unit->BeginAutoCombat();
    for (const TWeakObjectPtr<ANSBoardField>& Entry : Fields)
        if (ANSBoardField* Field = Entry.Get()) Field->BeginCombat();
}

void UNSCombatCoordinatorComponent::StopCombatAndPrepare()
{
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (ANSBoardUnit* Unit = Entry.Get()) Unit->ResetForPreparation();
    for (const TWeakObjectPtr<ANSBoardField>& Entry : Fields)
        if (ANSBoardField* Field = Entry.Get()) Field->EndCombat();
    RecalculateSynergies();
}

void UNSCombatCoordinatorComponent::GetEnemies(const ENSBoardUnitTeam Team,
    TArray<ANSBoardUnit*>& OutEnemies) const
{
    OutEnemies.Reset();
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (ANSBoardUnit* Unit = Entry.Get(); Unit && Unit->IsUnitAlive() && Unit->GetUnitTeam() != Team)
            OutEnemies.Add(Unit);
}

void UNSCombatCoordinatorComponent::GetFields(TArray<ANSBoardField*>& OutFields) const
{
    OutFields.Reset();
    for (const TWeakObjectPtr<ANSBoardField>& Entry : Fields)
        if (ANSBoardField* Field = Entry.Get()) OutFields.Add(Field);
}

float UNSCombatCoordinatorComponent::GetGuardianDamageReduction(const ANSBoardUnit* Unit) const
{
    if (!Unit) return 0.0f;
    float Reduction = 0.0f;
    for (const TWeakObjectPtr<ANSBoardField>& Entry : Fields)
        if (const ANSBoardField* Field = Entry.Get())
            Reduction = FMath::Max(Reduction, Field->GetGuardianReductionFor(Unit));
    return FMath::Clamp(Reduction, 0.0f, 0.75f);
}

void UNSCombatCoordinatorComponent::RecalculateSynergies()
{
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSGameplayBalance Balance = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance() : FNSGameplayBalance();
    TArray<ANSBoardUnit*> LiveUnits;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (ANSBoardUnit* Unit = Entry.Get(); Unit && Unit->IsUnitAlive())
        {
            Unit->ResetSynergyModifiers();
            LiveUnits.Add(Unit);
        }
    TArray<FName> NewActive;
    auto Activate = [&NewActive](const FName Name) { NewActive.AddUnique(Name); };
    auto Near = [&Balance](const ANSBoardUnit* A, const ANSBoardUnit* B)
    {
        return A && B && A->GetUnitTeam() == B->GetUnitTeam() &&
            FVector2D::Distance(FVector2D(A->GetVisualColumn(), A->GetVisualRow()),
                FVector2D(B->GetVisualColumn(), B->GetVisualRow())) <= Balance.SynergyProximityRange;
    };
    auto ProtectedBehind = [&Near](const ANSBoardUnit* Ranged, const ANSBoardUnit* Guard)
    {
        if (!Near(Ranged, Guard)) return false;
        const float DeltaColumn = Ranged->GetVisualColumn() - Guard->GetVisualColumn();
        return Guard->IsInvasionAttacker() ? DeltaColumn > -0.15f : DeltaColumn < 0.15f;
    };
    auto NearField = [&Balance](const ANSBoardUnit* Unit, const ANSBoardField* Field)
    {
        return Unit && Field && Unit->GetUnitTeam() == Field->GetOwningTeam() &&
            FVector2D::Distance(FVector2D(Unit->GetVisualColumn(), Unit->GetVisualRow()),
                FVector2D(Field->GetGridColumn(), Field->GetGridRow())) <= Balance.SynergyProximityRange;
    };
    auto IsIsolated = [&LiveUnits](const ANSBoardUnit* Candidate, const float Radius)
    {
        if (!Candidate || !Candidate->IsUnitAlive()) return false;
        const FVector2D CandidatePosition(Candidate->GetVisualColumn(), Candidate->GetVisualRow());
        return !LiveUnits.ContainsByPredicate([Candidate, CandidatePosition, Radius]
            (const ANSBoardUnit* Other)
        {
            return Other && Other != Candidate && Other->IsUnitAlive() &&
                Other->GetUnitTeam() == Candidate->GetUnitTeam() &&
                FVector2D::Distance(CandidatePosition,
                    FVector2D(Other->GetVisualColumn(), Other->GetVisualRow())) <= Radius;
        });
    };

    for (ANSBoardUnit* Unit : LiveUnits)
    {
        if (Unit->GetAbility() == ENSCardAbility::NileFireArrow)
            for (ANSBoardUnit* Other : LiveUnits)
                if (Other->GetAbility() == ENSCardAbility::MedjayBaseGuard && ProtectedBehind(Unit, Other))
                {
                    Unit->AddSynergyModifier(TEXT("MedjayArcher"), 1.0f,
                        1.0f - Balance.PharaohArcherProtection);
                    Activate(TEXT("MEDJAY + ARQUEIRO")); break;
                }
        if (Unit->GetAbility() == ENSCardAbility::PressureRifle)
            for (ANSBoardUnit* Other : LiveUnits)
                if (Other->GetAbility() == ENSCardAbility::KeyGuard && ProtectedBehind(Unit, Other))
                {
                    Unit->AddSynergyModifier(TEXT("KeyGuardRifle"), 1.0f, 1.0f,
                        1.0f / (1.0f + Balance.SteamRifleAttackSpeedBonus));
                    Activate(TEXT("GUARDA-CHAVES + FUZILEIRO")); break;
                }
        if (Unit->GetAbility() == ENSCardAbility::BastetCritical)
        {
            const bool bControlledEnemy = LiveUnits.ContainsByPredicate([Unit](const ANSBoardUnit* Enemy)
            { return Enemy && Enemy->GetUnitTeam() != Unit->GetUnitTeam() &&
                (Enemy->IsRooted() || Enemy->IsSlowed()); });
            if (bControlledEnemy)
            {
                Unit->AddSynergyModifier(TEXT("BastetControlled"), 1.0f, 1.0f, 1.0f,
                    1.0f, Balance.PharaohBastetCritBonus);
                Activate(TEXT("BASTET + CONTROLE"));
            }
        }
        if (Unit->GetAbility() == ENSCardAbility::DesertChariotPush)
        {
            const bool bControlledEnemy = LiveUnits.ContainsByPredicate([Unit](const ANSBoardUnit* Enemy)
            { return Enemy && Enemy->GetUnitTeam() != Unit->GetUnitTeam() &&
                (Enemy->IsRooted() || Enemy->IsSlowed()); });
            if (bControlledEnemy)
            {
                Unit->AddSynergyModifier(TEXT("ChariotQuicksand"), 1.0f, 1.0f, 1.0f,
                    1.0f, 0.0f, 1.0f + Balance.PharaohChariotImpactBonus);
                Activate(TEXT("CARRUAGEM + AREIA"));
            }
        }
        if (Unit->GetAbility() == ENSCardAbility::ArmoredWelder)
        {
            const bool bHeavyEnemy = LiveUnits.ContainsByPredicate([Unit](const ANSBoardUnit* Enemy)
            { return Enemy && Enemy->GetUnitTeam() != Unit->GetUnitTeam() && Enemy->GetMaxHealth() >= 140.0f; });
            if (bHeavyEnemy)
            {
                Unit->AddSynergyModifier(TEXT("WelderHeavyTarget"),
                    1.0f + Balance.SteamWelderHighHealthDamageBonus);
                Activate(TEXT("SOLDADOR + ALVO PESADO"));
            }
        }
        if (Unit->GetAbility() == ENSCardAbility::BoilerWorker ||
            Unit->GetAbility() == ENSCardAbility::CoalColossus)
            for (ANSBoardUnit* Other : LiveUnits)
                if (Other != Unit && Near(Unit, Other) &&
                    ((Unit->GetAbility() == ENSCardAbility::BoilerWorker && Other->GetAbility() == ENSCardAbility::CoalColossus) ||
                     (Unit->GetAbility() == ENSCardAbility::CoalColossus && Other->GetAbility() == ENSCardAbility::BoilerWorker)))
                {
                    if (Unit->GetAbility() == ENSCardAbility::BoilerWorker)
                        Unit->AddSynergyModifier(TEXT("WorkerColossus"), 1.0f,
                            1.0f - Balance.SteamWorkerColossusBonus);
                    else
                        Unit->AddSynergyModifier(TEXT("WorkerColossus"), 1.0f, 1.0f,
                            1.0f / (1.0f + Balance.SteamWorkerColossusBonus));
                    Activate(TEXT("OPERARIO + COLOSSO")); break;
                }

        // Távola Redonda: sinergias pequenas de 5-15%, orientadas por formação
        // e não por combos obrigatórios. Todas usam a mesma regra de proximidade
        // do sistema atual e são recalculadas quando alguém se move/morre.
        if (Unit->GetAbility() == ENSCardAbility::RoundTableArthurCleave)
            for (ANSBoardUnit* Other : LiveUnits)
                if (Other != Unit && Other->GetAbility() == ENSCardAbility::RoundTableTableGuardian &&
                    Near(Unit, Other))
                {
                    Unit->AddSynergyModifier(TEXT("ArthurGuardian"), 1.08f);
                    Other->AddSynergyModifier(TEXT("ArthurGuardian"), 1.0f, 0.90f);
                    Activate(TEXT("ARTHUR + GUARDIÃO")); break;
                }
        if (Unit->GetAbility() == ENSCardAbility::RoundTableMerlinWard)
            for (const TWeakObjectPtr<ANSBoardField>& Entry : Fields)
                if (const ANSBoardField* Field = Entry.Get(); Field && Field->IsAlive() &&
                    Field->GetAbility() == ENSCardAbility::RoundTableAvalonMist && NearField(Unit, Field))
                {
                    Unit->AddSynergyModifier(TEXT("MerlinAvalon"), 1.0f, 1.0f, 1.0f, 1.12f);
                    Activate(TEXT("MERLIN + AVALON")); break;
                }
        if (Unit->GetAbility() == ENSCardAbility::RoundTableGalahadGrail)
            for (const TWeakObjectPtr<ANSBoardField>& Entry : Fields)
                if (const ANSBoardField* Field = Entry.Get(); Field && Field->IsAlive() &&
                    (Field->GetAbility() == ENSCardAbility::RoundTableCamelotBanner ||
                        Field->GetAbility() == ENSCardAbility::RoundTableRoundTable) && NearField(Unit, Field))
                {
                    Unit->AddSynergyModifier(TEXT("GalahadStructure"), 1.0f, 0.92f, 1.0f, 1.10f);
                    Activate(TEXT("GALAHAD + ESTRUTURA")); break;
                }
        if (Unit->GetAbility() == ENSCardAbility::RoundTableLancelotDuel)
        {
            const bool bIsolatedEnemy = LiveUnits.ContainsByPredicate([&IsIsolated, Unit](const ANSBoardUnit* Enemy)
            {
                return Enemy && Enemy->GetUnitTeam() != Unit->GetUnitTeam() &&
                    IsIsolated(Enemy, 1.05f);
            });
            if (bIsolatedEnemy)
            {
                Unit->AddSynergyModifier(TEXT("LancelotIsolated"), 1.10f, 1.0f, 1.0f,
                    1.0f, 0.04f);
                Activate(TEXT("LANCELOT + ALVO ISOLADO"));
            }
        }
        if (Unit->GetAbility() == ENSCardAbility::RoundTableRoyalArcher)
            for (ANSBoardUnit* Other : LiveUnits)
                if (Other != Unit && Other->GetCombatRole() == ENSCombatRole::Tank && Near(Unit, Other))
                {
                    Unit->AddSynergyModifier(TEXT("RoyalArcherTank"), 1.08f, 1.0f, 1.0f,
                        1.0f, 0.05f);
                    Activate(TEXT("ARQUEIRO + TANQUE")); break;
                }
        if (Unit->GetAbility() == ENSCardAbility::RoundTableGawainSolar)
            for (ANSBoardUnit* Other : LiveUnits)
                if (Other != Unit && Other->GetAbility() == ENSCardAbility::RoundTableArthurCleave &&
                    Near(Unit, Other))
                {
                    Unit->AddSynergyModifier(TEXT("GawainArthur"), 1.0f, 0.90f);
                    Other->AddSynergyModifier(TEXT("GawainArthur"), 1.0f, 1.0f, 0.92f);
                    Activate(TEXT("GAWAIN + ARTHUR")); break;
                }

        // Poderosa Familia: bonus pequenos e legiveis, sempre opcionais.
        if (Unit->GetAbility() == ENSCardAbility::PowerfulFamilyDonCommand)
            for (ANSBoardUnit* Other : LiveUnits)
                if (Other != Unit && Near(Unit, Other) &&
                    Other->GetAbility() == ENSCardAbility::PowerfulFamilyCaporegimeCommand)
                {
                    Unit->AddSynergyModifier(TEXT("DonCaporegime"), 1.08f);
                    Other->AddSynergyModifier(TEXT("DonCaporegime"), 1.06f, 0.94f);
                    Activate(TEXT("DON + CAPOREGIME")); break;
                }
        if (Unit->GetAbility() == ENSCardAbility::PowerfulFamilyConsigliereMark)
            for (ANSBoardUnit* Other : LiveUnits)
                if (Other != Unit && Near(Unit, Other) &&
                    Other->GetAbility() == ENSCardAbility::PowerfulFamilyDonCommand)
                {
                    Unit->AddSynergyModifier(TEXT("ConsigliereDon"), 1.08f, 1.0f, 0.94f);
                    Activate(TEXT("CONSIGLIERE + DON")); break;
                }
        if (Unit->GetAbility() == ENSCardAbility::PowerfulFamilyBodyguardIntercept)
            for (ANSBoardUnit* Other : LiveUnits)
                if (Other != Unit && Near(Unit, Other) &&
                    Other->GetAbility() == ENSCardAbility::PowerfulFamilyDonCommand)
                {
                    Unit->AddSynergyModifier(TEXT("BodyguardDon"), 1.0f, 0.88f);
                    Other->AddSynergyModifier(TEXT("BodyguardDon"), 1.0f, 0.94f);
                    Activate(TEXT("GUARDA-COSTAS + DON")); break;
                }
        if (Unit->GetAbility() == ENSCardAbility::PowerfulFamilyInfiltratorAmbush)
        {
            const bool bMarkedEnemy = LiveUnits.ContainsByPredicate([Unit](const ANSBoardUnit* Enemy)
            { return Enemy && Enemy->GetUnitTeam() != Unit->GetUnitTeam() && Enemy->IsTargetMarked(); });
            if (bMarkedEnemy)
            {
                Unit->AddSynergyModifier(TEXT("InfiltratorMarked"), 1.12f, 1.0f, 0.94f);
                Activate(TEXT("INFILTRADOR + ALVO MARCADO"));
            }
        }
        if (Unit->GetAbility() == ENSCardAbility::PowerfulFamilyDemolitionistBlast)
            for (const TWeakObjectPtr<ANSBoardField>& Entry : Fields)
                if (const ANSBoardField* Field = Entry.Get(); Field && Field->IsAlive() &&
                    Field->GetAbility() == ENSCardAbility::PowerfulFamilyCarBarricade && NearField(Unit, Field))
                {
                    Unit->AddSynergyModifier(TEXT("DemolitionBarricade"), 1.10f, 0.95f);
                    Activate(TEXT("DEMOLIDOR + BARRICADA")); break;
                }
        if (Unit->GetAbility() == ENSCardAbility::PowerfulFamilyUndergroundMedic)
            for (ANSBoardUnit* Other : LiveUnits)
                if (Other != Unit && Near(Unit, Other) && Other->GetCombatRole() == ENSCombatRole::Bruiser)
                {
                    Unit->AddSynergyModifier(TEXT("MedicBruiser"), 1.0f, 1.0f, 0.94f, 1.12f);
                    Activate(TEXT("MEDICO + BRUTAMONTES")); break;
                }
    }

    // A Mesa da Távola é uma estrutura de apoio: ela reforça qualquer aliado
    // dentro da formação, inclusive quando os seis pares acima não estão ativos.
    for (const TWeakObjectPtr<ANSBoardField>& Entry : Fields)
        if (const ANSBoardField* Field = Entry.Get(); Field && Field->IsAlive() &&
            Field->GetAbility() == ENSCardAbility::RoundTableRoundTable)
            for (ANSBoardUnit* Unit : LiveUnits)
                if (NearField(Unit, Field))
                {
                    Unit->AddSynergyModifier(TEXT("RoundTableFormation"),
                        Field->GetAbilityParameter(TEXT("synergy_damage_multiplier"), 1.05f),
                        Field->GetAbilityParameter(TEXT("synergy_damage_taken_multiplier"), 0.94f),
                        1.0f / FMath::Max(0.1f, Field->GetAbilityParameter(
                            TEXT("synergy_attack_speed_multiplier"), 1.05f)));
                    Activate(TEXT("MESA DA TÁVOLA"));
                }

    for (ANSBoardUnit* Unit : LiveUnits)
        if (Unit->GetAbility() == ENSCardAbility::RaAreaHeal)
            for (const TWeakObjectPtr<ANSBoardField>& Entry : Fields)
                if (const ANSBoardField* Field = Entry.Get(); Field && Field->IsAlive() &&
                    Field->GetOwningTeam() == Unit->GetUnitTeam() &&
                    Field->GetAbility() == ENSCardAbility::GuardianStatue &&
                    FVector2D::Distance(FVector2D(Unit->GetVisualColumn(), Unit->GetVisualRow()),
                        FVector2D(Field->GetGridColumn(), Field->GetGridRow())) <= Balance.SynergyProximityRange)
                {
                    Unit->AddSynergyModifier(TEXT("PriestGuardian"), 1.0f, 1.0f, 1.0f,
                        1.0f + Balance.PharaohPriestHealBonus);
                    Activate(TEXT("SACERDOTE + ESTATUA")); break;
                }

    for (const TWeakObjectPtr<ANSBoardField>& AEntry : Fields)
        if (const ANSBoardField* A = AEntry.Get(); A && A->IsAlive() &&
            A->GetAbility() == ENSCardAbility::GiantElectromagnet)
            for (const TWeakObjectPtr<ANSBoardField>& BEntry : Fields)
                if (const ANSBoardField* B = BEntry.Get(); B && B->IsAlive() &&
                    B->GetOwningTeam() == A->GetOwningTeam() && B->GetAbility() == ENSCardAbility::SteamMortar)
                    Activate(TEXT("ELETROIMA + MORTEIRO"));

    NewActive.Sort(FNameLexicalLess());
    const TArray<FName> PreviousActive = ActiveSynergies;
    if (NewActive != ActiveSynergies)
    {
        ActiveSynergies = NewActive;
        UE_LOG(LogTemp, Display, TEXT("SYNERGY_STATE_CHANGED: Active=%s"),
            *FString::JoinBy(ActiveSynergies, TEXT(","), [](const FName Name) { return Name.ToString(); }));
        if (!ActiveSynergies.IsEmpty() && !LiveUnits.IsEmpty())
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
                Effects->EmitAt(ENSVisualEffectType::Buff,
                    FVector2D(LiveUnits[0]->GetVisualColumn(), LiveUnits[0]->GetVisualRow()), 0.7f);
    }

    SynergyStatuses.Reset();
    auto AddStatus = [this, &LiveUnits](const TCHAR* Id, const TCHAR* Description,
        const ENSCardAbility A, const ENSCardAbility B, const bool bSecondIsField = false)
    {
        FNSSynergyStatus Status;
        Status.Id = FName(Id);
        Status.DisplayName = Id;
        Status.Description = Description;
        FGuid FirstContributor;
        FGuid SecondContributor;
        for (ANSBoardUnit* Unit : LiveUnits)
        {
            if (!Unit || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player) continue;
            if (!FirstContributor.IsValid() && A != ENSCardAbility::None && Unit->GetAbility() == A)
                FirstContributor = Unit->GetSourceCardInstanceId();
            if (!SecondContributor.IsValid() && !bSecondIsField && Unit->GetAbility() == B)
                SecondContributor = Unit->GetSourceCardInstanceId();
        }
        if (bSecondIsField)
            for (const TWeakObjectPtr<ANSBoardField>& Entry : Fields)
                if (const ANSBoardField* Field = Entry.Get(); Field && Field->IsAlive() &&
                    Field->GetOwningTeam() == ENSBoardUnitTeam::Player && Field->GetAbility() == B &&
                    !SecondContributor.IsValid())
                    SecondContributor = Field->GetSourceCardInstanceId();
        if (FirstContributor.IsValid()) Status.Contributors.Add(FirstContributor);
        if (SecondContributor.IsValid()) Status.Contributors.Add(SecondContributor);
        Status.Current = Status.Contributors.Num();
        Status.bActive = ActiveSynergies.Contains(Status.Id);
        if (Status.Current > 0 || Status.bActive) SynergyStatuses.Add(MoveTemp(Status));
    };
    AddStatus(TEXT("MEDJAY + ARQUEIRO"), TEXT("Arqueiro protegido recebe reducao de dano."),
        ENSCardAbility::MedjayBaseGuard, ENSCardAbility::NileFireArrow);
    AddStatus(TEXT("GUARDA-CHAVES + FUZILEIRO"), TEXT("Fuzileiro protegido ataca mais rapido."),
        ENSCardAbility::KeyGuard, ENSCardAbility::PressureRifle);
    AddStatus(TEXT("SACERDOTE + ESTATUA"), TEXT("Aumenta a cura do Sacerdote proximo."),
        ENSCardAbility::RaAreaHeal, ENSCardAbility::GuardianStatue, true);
    AddStatus(TEXT("OPERARIO + COLOSSO"), TEXT("Operario resiste e Colosso ataca mais rapido."),
        ENSCardAbility::BoilerWorker, ENSCardAbility::CoalColossus);
    AddStatus(TEXT("CARRUAGEM + AREIA"), TEXT("Controle da Areia amplifica o impacto da Carruagem."),
        ENSCardAbility::DesertChariotPush, ENSCardAbility::Quicksand, true);
    AddStatus(TEXT("ARTHUR + GUARDIÃO"),
        TEXT("Arthur causa +8% dano; o Guardião recebe 10% menos dano quando juntos."),
        ENSCardAbility::RoundTableArthurCleave, ENSCardAbility::RoundTableTableGuardian);
    AddStatus(TEXT("MERLIN + AVALON"),
        TEXT("A Névoa de Avalon fortalece em 12% as proteções de Merlin próximo."),
        ENSCardAbility::RoundTableMerlinWard, ENSCardAbility::RoundTableAvalonMist, true);
    AddStatus(TEXT("GALAHAD + ESTRUTURA"),
        TEXT("Galahad próximo de uma estrutura recebe resistência e cura 10% mais."),
        ENSCardAbility::RoundTableGalahadGrail, ENSCardAbility::RoundTableCamelotBanner, true);
    AddStatus(TEXT("GAWAIN + ARTHUR"),
        TEXT("Gawain recebe 10% de resistência e Arthur ataca 8% mais rápido em formação."),
        ENSCardAbility::RoundTableGawainSolar, ENSCardAbility::RoundTableArthurCleave);
    AddStatus(TEXT("DON + CAPOREGIME"), TEXT("Comando próximo reforça dano e resistência."),
        ENSCardAbility::PowerfulFamilyDonCommand, ENSCardAbility::PowerfulFamilyCaporegimeCommand);
    AddStatus(TEXT("CONSIGLIERE + DON"), TEXT("Planos do Consigliere aceleram a pressão do Don."),
        ENSCardAbility::PowerfulFamilyConsigliereMark, ENSCardAbility::PowerfulFamilyDonCommand);
    AddStatus(TEXT("GUARDA-COSTAS + DON"), TEXT("Ambos recebem proteção enquanto mantêm formação."),
        ENSCardAbility::PowerfulFamilyBodyguardIntercept, ENSCardAbility::PowerfulFamilyDonCommand);
    AddStatus(TEXT("DEMOLIDOR + BARRICADA"), TEXT("Cobertura próxima reforça o Demolidor."),
        ENSCardAbility::PowerfulFamilyDemolitionistBlast,
        ENSCardAbility::PowerfulFamilyCarBarricade, true);
    auto AddConditionalStatus = [this, &LiveUnits](const TCHAR* Id, const TCHAR* Description,
        const ENSCardAbility Protagonist, TFunctionRef<bool()> IsConditionMet)
    {
        FNSSynergyStatus Status;
        Status.Id = FName(Id);
        Status.DisplayName = Id;
        Status.Description = Description;
        for (const ANSBoardUnit* Unit : LiveUnits)
            if (Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player &&
                Unit->GetAbility() == Protagonist)
            {
                Status.Contributors.Add(Unit->GetSourceCardInstanceId());
                break;
            }
        if (IsConditionMet()) Status.Current = FMath::Min(2, Status.Contributors.Num() + 1);
        else Status.Current = Status.Contributors.Num();
        Status.bActive = ActiveSynergies.Contains(Status.Id);
        if (Status.Current > 0 || Status.bActive) SynergyStatuses.Add(MoveTemp(Status));
    };
    AddConditionalStatus(TEXT("BASTET + CONTROLE"),
        TEXT("Bastet ganha critico contra inimigo sob controle."), ENSCardAbility::BastetCritical,
        [&LiveUnits]() { return LiveUnits.ContainsByPredicate([](const ANSBoardUnit* Unit)
            { return Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy &&
                (Unit->IsRooted() || Unit->IsSlowed()); }); });
    AddConditionalStatus(TEXT("SOLDADOR + ALVO PESADO"),
        TEXT("Soldador causa mais dano contra alvo de muita Vida."), ENSCardAbility::ArmoredWelder,
        [&LiveUnits]() { return LiveUnits.ContainsByPredicate([](const ANSBoardUnit* Unit)
        { return Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy &&
                Unit->GetMaxHealth() >= 140.0f; }); });
    AddConditionalStatus(TEXT("LANCELOT + ALVO ISOLADO"),
        TEXT("Lancelot causa +10% dano e ganha crítico contra uma unidade separada."),
        ENSCardAbility::RoundTableLancelotDuel, [&LiveUnits, &IsIsolated]()
        {
            return LiveUnits.ContainsByPredicate([&IsIsolated](const ANSBoardUnit* Unit)
            {
                return Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy &&
                    IsIsolated(Unit, 1.05f);
            });
        });
    AddConditionalStatus(TEXT("ARQUEIRO + TANQUE"),
        TEXT("Arqueiro Real próximo de um Tanque recebe +8% dano e +5% crítico."),
        ENSCardAbility::RoundTableRoyalArcher, [&LiveUnits, &Near]()
        {
            return LiveUnits.ContainsByPredicate([&LiveUnits, &Near](const ANSBoardUnit* Archer)
            {
                if (!Archer || Archer->GetUnitTeam() != ENSBoardUnitTeam::Player ||
                    Archer->GetAbility() != ENSCardAbility::RoundTableRoyalArcher) return false;
                return LiveUnits.ContainsByPredicate([Archer, &Near](const ANSBoardUnit* Other)
                {
                    return Other && Other != Archer && Other->GetCombatRole() == ENSCombatRole::Tank &&
                        Near(Archer, Other);
                });
            });
        });
    AddConditionalStatus(TEXT("INFILTRADOR + ALVO MARCADO"),
        TEXT("O Infiltrador ganha dano e cadência contra um alvo marcado."),
        ENSCardAbility::PowerfulFamilyInfiltratorAmbush, [&LiveUnits]()
        {
            return LiveUnits.ContainsByPredicate([](const ANSBoardUnit* Unit)
            { return Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy && Unit->IsTargetMarked(); });
        });
    AddConditionalStatus(TEXT("MEDICO + BRUTAMONTES"),
        TEXT("O Médico cura mais e age mais rápido próximo de um Brutamontes."),
        ENSCardAbility::PowerfulFamilyUndergroundMedic, [&LiveUnits, &Near]()
        {
            return LiveUnits.ContainsByPredicate([&LiveUnits, &Near](const ANSBoardUnit* Medic)
            {
                if (!Medic || Medic->GetUnitTeam() != ENSBoardUnitTeam::Player ||
                    Medic->GetAbility() != ENSCardAbility::PowerfulFamilyUndergroundMedic) return false;
                return LiveUnits.ContainsByPredicate([Medic, &Near](const ANSBoardUnit* Other)
                { return Other && Other != Medic && Other->GetCombatRole() == ENSCombatRole::Bruiser &&
                    Near(Medic, Other); });
            });
        });
    FNSSynergyStatus MagnetMortar;
    MagnetMortar.Id = TEXT("ELETROIMA + MORTEIRO");
    MagnetMortar.DisplayName = TEXT("ELETROIMA + MORTEIRO");
    MagnetMortar.Description = TEXT("Combo de controle e dano em area.");
    FGuid MagnetId;
    FGuid MortarId;
    for (const TWeakObjectPtr<ANSBoardField>& Entry : Fields)
        if (const ANSBoardField* Field = Entry.Get(); Field && Field->IsAlive() &&
            Field->GetOwningTeam() == ENSBoardUnitTeam::Player)
        {
            if (!MagnetId.IsValid() && Field->GetAbility() == ENSCardAbility::GiantElectromagnet)
                MagnetId = Field->GetSourceCardInstanceId();
            if (!MortarId.IsValid() && Field->GetAbility() == ENSCardAbility::SteamMortar)
                MortarId = Field->GetSourceCardInstanceId();
        }
    if (MagnetId.IsValid()) MagnetMortar.Contributors.Add(MagnetId);
    if (MortarId.IsValid()) MagnetMortar.Contributors.Add(MortarId);
    MagnetMortar.Current = MagnetMortar.Contributors.Num();
    MagnetMortar.bActive = ActiveSynergies.Contains(MagnetMortar.Id);
    if (MagnetMortar.Current > 0 || MagnetMortar.bActive)
        SynergyStatuses.Add(MoveTemp(MagnetMortar));

    FNSSynergyStatus RoundTableFormation;
    RoundTableFormation.Id = TEXT("MESA DA TÁVOLA");
    RoundTableFormation.DisplayName = TEXT("MESA DA TÁVOLA");
    RoundTableFormation.Description = TEXT("Aliados em formação recebem +10% dano, 9% resistência e 8% cadência.");
    const ANSBoardField* PlayerRoundTable = nullptr;
    for (const TWeakObjectPtr<ANSBoardField>& Entry : Fields)
        if (const ANSBoardField* Field = Entry.Get(); Field && Field->IsAlive() &&
            Field->GetOwningTeam() == ENSBoardUnitTeam::Player &&
            Field->GetAbility() == ENSCardAbility::RoundTableRoundTable)
        {
            PlayerRoundTable = Field;
            RoundTableFormation.Contributors.Add(Field->GetSourceCardInstanceId());
            break;
        }
    if (PlayerRoundTable)
        for (const ANSBoardUnit* Unit : LiveUnits)
            if (Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player && NearField(Unit, PlayerRoundTable))
            {
                RoundTableFormation.Contributors.Add(Unit->GetSourceCardInstanceId());
                break;
            }
    RoundTableFormation.Current = RoundTableFormation.Contributors.Num();
    RoundTableFormation.bActive = ActiveSynergies.Contains(RoundTableFormation.Id);
    if (RoundTableFormation.Current > 0 || RoundTableFormation.bActive)
        SynergyStatuses.Add(MoveTemp(RoundTableFormation));

    if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
    {
        for (const FName Name : ActiveSynergies)
            if (!PreviousActive.Contains(Name))
            {
                FNSVisualGameplayEvent Event;
                Event.Type = ENSVisualGameplayEventType::SynergyActivated;
                Event.Context = Name.ToString();
                Effects->EmitGameplayEvent(Event);
            }
        for (const FName Name : PreviousActive)
            if (!ActiveSynergies.Contains(Name))
            {
                FNSVisualGameplayEvent Event;
                Event.Type = ENSVisualGameplayEventType::SynergyDeactivated;
                Event.Context = Name.ToString();
                Effects->EmitGameplayEvent(Event);
            }
    }
}

ANSBoardUnit* UNSCombatCoordinatorComponent::SelectTarget(const ANSBoardUnit* Requester) const
{
    if (!Requester) return nullptr;
    ANSBoardUnit* Result = nullptr;
    float BestScore = TNumericLimits<float>::Max();
    const FVector2D Position(Requester->GetVisualColumn(), Requester->GetVisualRow());
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
    {
        ANSBoardUnit* Candidate = Entry.Get();
        if (!Candidate || Candidate == Requester || !Candidate->IsUnitAlive() ||
            Candidate->GetUnitTeam() == Requester->GetUnitTeam()) continue;
        const float Distance = FVector2D::Distance(Position,
            FVector2D(Candidate->GetVisualColumn(), Candidate->GetVisualRow()));
        float Score = Distance;
        switch (Requester->GetCombatRole())
        {
        case ENSCombatRole::Assassin:
            Score = Distance * 0.35f + Candidate->GetMaxHealth() * 0.018f;
            if (Candidate->GetCombatRole() == ENSCombatRole::Ranged ||
                Candidate->GetCombatRole() == ENSCombatRole::Support) Score -= 3.0f;
            break;
        case ENSCombatRole::AntiTank:
            Score = Distance * 0.25f - Candidate->GetMaxHealth() * 0.025f;
            break;
        case ENSCombatRole::Disruptor:
        {
            int32 NearbyEnemies = 0;
            const FVector2D CandidatePosition(Candidate->GetVisualColumn(), Candidate->GetVisualRow());
            for (const TWeakObjectPtr<ANSBoardUnit>& OtherEntry : Units)
                if (const ANSBoardUnit* Other = OtherEntry.Get(); Other && Other != Candidate &&
                    Other->IsUnitAlive() && Other->GetUnitTeam() == Candidate->GetUnitTeam() &&
                    FVector2D::Distance(CandidatePosition,
                        FVector2D(Other->GetVisualColumn(), Other->GetVisualRow())) < 1.1f) ++NearbyEnemies;
            Score = Distance - static_cast<float>(NearbyEnemies) * 1.25f;
            break;
        }
        case ENSCombatRole::Tank:
            Score = Distance * 0.8f;
            break;
        default:
            break;
        }
        if (Requester->GetAbility() == ENSCardAbility::RoundTableLancelotDuel)
        {
            bool bCandidateIsolated = true;
            const FVector2D CandidatePosition(Candidate->GetVisualColumn(), Candidate->GetVisualRow());
            for (const TWeakObjectPtr<ANSBoardUnit>& OtherEntry : Units)
                if (const ANSBoardUnit* Other = OtherEntry.Get(); Other && Other != Candidate &&
                    Other->IsUnitAlive() && Other->GetUnitTeam() == Candidate->GetUnitTeam() &&
                    FVector2D::Distance(CandidatePosition,
                        FVector2D(Other->GetVisualColumn(), Other->GetVisualRow())) <= 1.05f)
                {
                    bCandidateIsolated = false;
                    break;
                }
            if (bCandidateIsolated) Score -= 2.40f;
        }
        if (Score < BestScore) { BestScore = Score; Result = Candidate; }
    }
    return Result;
}

void UNSCombatCoordinatorComponent::GetAllies(const ANSBoardUnit* Requester,
    TArray<ANSBoardUnit*>& OutAllies) const
{
    OutAllies.Reset();
    if (!Requester) return;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
    {
        ANSBoardUnit* Unit = Entry.Get();
        if (Unit && Unit != Requester && Unit->IsUnitAlive() &&
            Unit->GetUnitTeam() == Requester->GetUnitTeam()) OutAllies.Add(Unit);
    }
}

void UNSCombatCoordinatorComponent::GetUnits(TArray<ANSBoardUnit*>& OutUnits) const
{
    OutUnits.Reset();
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (ANSBoardUnit* Unit = Entry.Get()) OutUnits.Add(Unit);
}

int32 UNSCombatCoordinatorComponent::CountAlive(const ENSBoardUnitTeam Team) const
{
    int32 Count = 0;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (const ANSBoardUnit* Unit = Entry.Get(); Unit && Unit->GetUnitTeam() == Team && Unit->IsUnitAlive())
            Count += Unit->GetCombatUnitCount();
    return Count;
}

float UNSCombatCoordinatorComponent::SumAliveHealth(const ENSBoardUnitTeam Team) const
{
    float Health = 0.0f;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (const ANSBoardUnit* Unit = Entry.Get(); Unit && Unit->GetUnitTeam() == Team && Unit->IsUnitAlive())
            Health += Unit->GetHealth();
    return Health;
}

int32 UNSCombatCoordinatorComponent::CountAliveFields(const ENSBoardUnitTeam Team) const
{
    int32 Count = 0;
    for (const TWeakObjectPtr<ANSBoardField>& Entry : Fields)
        if (const ANSBoardField* Field = Entry.Get(); Field && Field->GetOwningTeam() == Team &&
            Field->IsAlive()) ++Count;
    return Count;
}

float UNSCombatCoordinatorComponent::SumAliveFieldHealth(const ENSBoardUnitTeam Team) const
{
    float Health = 0.0f;
    for (const TWeakObjectPtr<ANSBoardField>& Entry : Fields)
        if (const ANSBoardField* Field = Entry.Get(); Field && Field->GetOwningTeam() == Team &&
            Field->IsAlive()) Health += Field->GetHealth();
    return Health;
}

int32 UNSCombatCoordinatorComponent::CountAliveCombatants(const ENSBoardUnitTeam Team) const
{
    return CountAlive(Team) + CountAliveFields(Team);
}

float UNSCombatCoordinatorComponent::SumAliveCombatHealth(const ENSBoardUnitTeam Team) const
{
    return SumAliveHealth(Team) + SumAliveFieldHealth(Team);
}

bool UNSCombatCoordinatorComponent::HasAliveCombatPresence(const ENSBoardUnitTeam Team) const
{
    return CountAliveCombatants(Team) > 0;
}
