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
