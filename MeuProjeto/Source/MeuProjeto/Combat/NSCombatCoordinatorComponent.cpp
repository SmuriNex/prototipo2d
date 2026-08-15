#include "Combat/NSCombatCoordinatorComponent.h"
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

void UNSCombatCoordinatorComponent::ResetUnits() { Units.Reset(); }

void UNSCombatCoordinatorComponent::StartCombat()
{
    RecalculateSynergies();
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (ANSBoardUnit* Unit = Entry.Get()) Unit->BeginAutoCombat();
}

void UNSCombatCoordinatorComponent::StopCombatAndPrepare()
{
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (ANSBoardUnit* Unit = Entry.Get()) Unit->ResetForPreparation();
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

void UNSCombatCoordinatorComponent::RecalculateSynergies()
{
    TArray<ANSBoardUnit*> LiveUnits;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (ANSBoardUnit* Unit = Entry.Get(); Unit && Unit->IsUnitAlive())
        {
            Unit->ResetSynergyModifiers();
            LiveUnits.Add(Unit);
        }
    auto Near = [](const ANSBoardUnit* A, const ANSBoardUnit* B)
    {
        return A && B && A->GetUnitTeam() == B->GetUnitTeam() &&
            FVector2D::Distance(FVector2D(A->GetVisualColumn(), A->GetVisualRow()),
                FVector2D(B->GetVisualColumn(), B->GetVisualRow())) <= 1.75f;
    };
    auto HasPair = [&LiveUnits, &Near](const ENSCardAbility A, const ENSCardAbility B)
    {
        return LiveUnits.ContainsByPredicate([&](const ANSBoardUnit* Left)
        {
            return Left && Left->GetAbility() == A && LiveUnits.ContainsByPredicate(
                [&](const ANSBoardUnit* Right)
                { return Right && Right != Left && Right->GetAbility() == B && Near(Left, Right); });
        });
    };
    struct FUnitPair { const TCHAR* Id; const TCHAR* Description; ENSCardAbility A; ENSCardAbility B; };
    const FUnitPair Pairs[] = {
        {TEXT("MEDJAY + ARQUEIRO"), TEXT("Arqueiro protegido recebe resistência."), ENSCardAbility::MedjayBaseGuard, ENSCardAbility::NileFireArrow},
        {TEXT("GUARDA-CHAVES + FUZILEIRO"), TEXT("Fuzileiro protegido ganha cadência."), ENSCardAbility::KeyGuard, ENSCardAbility::PressureRifle},
        {TEXT("OPERÁRIO + COLOSSO"), TEXT("Linha de frente reforçada."), ENSCardAbility::BoilerWorker, ENSCardAbility::CoalColossus},
        {TEXT("ARTHUR + GUARDIÃO"), TEXT("Dano e resistência em formação."), ENSCardAbility::RoundTableArthurCleave, ENSCardAbility::RoundTableTableGuardian},
        {TEXT("GAWAIN + ARTHUR"), TEXT("Formação solar reforçada."), ENSCardAbility::RoundTableGawainSolar, ENSCardAbility::RoundTableArthurCleave},
        {TEXT("DON + CAPOREGIME"), TEXT("Comando reforça a família."), ENSCardAbility::PowerfulFamilyDonCommand, ENSCardAbility::PowerfulFamilyCaporegimeCommand},
        {TEXT("CONSIGLIERE + DON"), TEXT("Pressão coordenada."), ENSCardAbility::PowerfulFamilyConsigliereMark, ENSCardAbility::PowerfulFamilyDonCommand},
        {TEXT("GUARDA-COSTAS + DON"), TEXT("Proteção do chefe."), ENSCardAbility::PowerfulFamilyBodyguardIntercept, ENSCardAbility::PowerfulFamilyDonCommand},
        {TEXT("MÉDICO + BRUTAMONTES"), TEXT("Suporte de combate próximo."), ENSCardAbility::PowerfulFamilyUndergroundMedic, ENSCardAbility::PowerfulFamilyShotgunnerCone}
    };
    ActiveSynergies.Reset();
    SynergyStatuses.Reset();
    for (const FUnitPair& Pair : Pairs)
    {
        FNSSynergyStatus Status;
        Status.Id = FName(Pair.Id); Status.DisplayName = Pair.Id; Status.Description = Pair.Description;
        for (ANSBoardUnit* Unit : LiveUnits)
            if (Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player &&
                (Unit->GetAbility() == Pair.A || Unit->GetAbility() == Pair.B))
                Status.Contributors.AddUnique(Unit->GetSourceCardInstanceId());
        Status.Current = Status.Contributors.Num();
        Status.bActive = HasPair(Pair.A, Pair.B);
        if (Status.bActive)
        {
            ActiveSynergies.Add(Status.Id);
            for (ANSBoardUnit* Unit : LiveUnits)
                if (Unit && (Unit->GetAbility() == Pair.A || Unit->GetAbility() == Pair.B))
                    Unit->AddSynergyModifier(Status.Id, 1.06f, 0.94f, 0.94f);
        }
        if (Status.Current > 0 || Status.bActive) SynergyStatuses.Add(MoveTemp(Status));
    }
    // O elenco V2 define ações no dado e mantém a enumeração de habilidade em None.
    // Esta sinergia é identificada pelos dois Guerreiros reais, não por um recurso territorial.
    ANSBoardUnit* Medjay = nullptr;
    ANSBoardUnit* RaArcher = nullptr;
    for (ANSBoardUnit* Unit : LiveUnits)
    {
        if (!Unit || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player) continue;
        if (Unit->GetCardId() == TEXT("pharaoh_medjay_warrior")) Medjay = Unit;
        if (Unit->GetCardId() == TEXT("pharaoh_ra_archer")) RaArcher = Unit;
    }
    if (Medjay || RaArcher)
    {
        FNSSynergyStatus Status;
        Status.Id = TEXT("MEDJAY + ARQUEIRO");
        Status.DisplayName = TEXT("MEDJAY + ARQUEIRO");
        Status.Description = TEXT("O Arqueiro de Rá luta protegido pelo Guerreiro Medjay.");
        if (Medjay) Status.Contributors.Add(Medjay->GetSourceCardInstanceId());
        if (RaArcher) Status.Contributors.Add(RaArcher->GetSourceCardInstanceId());
        Status.Current = Status.Contributors.Num();
        Status.bActive = Medjay && RaArcher && Near(Medjay, RaArcher);
        if (Status.bActive)
        {
            ActiveSynergies.AddUnique(Status.Id);
            Medjay->AddSynergyModifier(Status.Id, 1.04f, 0.94f);
            RaArcher->AddSynergyModifier(Status.Id, 1.06f, 0.92f, 0.94f);
        }
        SynergyStatuses.RemoveAll([&Status](const FNSSynergyStatus& Existing)
            { return Existing.Id == Status.Id; });
        SynergyStatuses.Add(MoveTemp(Status));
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

int32 UNSCombatCoordinatorComponent::CountAliveCombatants(const ENSBoardUnitTeam Team) const
{
    return CountAlive(Team);
}

float UNSCombatCoordinatorComponent::SumAliveCombatHealth(const ENSBoardUnitTeam Team) const
{
    return SumAliveHealth(Team);
}

bool UNSCombatCoordinatorComponent::HasAliveCombatPresence(const ENSBoardUnitTeam Team) const
{
    return CountAliveCombatants(Team) > 0;
}
