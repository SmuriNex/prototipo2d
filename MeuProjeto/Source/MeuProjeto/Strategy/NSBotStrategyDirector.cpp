#include "Strategy/NSBotStrategyDirector.h"

#include "Board/NSBoardGrid.h"
#include "Board/NSPersistentBoardState.h"
#include "Cards/NSCardCatalogSubsystem.h"

UNSBotStrategyDirector::UNSBotStrategyDirector()
{
    PrimaryComponentTick.bCanEverTick = false;
}

FName UNSBotStrategyDirector::ChooseDirective(const TArray<FNSWarCouncilDirective>& Options,
    const FNSPersistentPlayerBoardState& Board, const int32 Gold) const
{
    float BestScore = -FLT_MAX;
    FName Best = NAME_None;
    for (const FNSWarCouncilDirective& Option : Options)
    {
        float Score = Option.DrawWeight;
        if (Option.FactionId.IsNone()) Score += 1.0f;
        if (Option.CompositionTags.Contains(TEXT("soldier"))) Score += Board.BaseSoldiers.Num() * 0.35f;
        if (Option.CompositionTags.Contains(TEXT("economy"))) Score += Gold < 6 ? 2.5f : 0.4f;
        if (Option.bRequiresWarriorTarget && Board.Warriors.IsEmpty()) Score -= 100.0f;
        if (Score > BestScore || (FMath::IsNearlyEqual(Score, BestScore) &&
            Option.DirectiveId.LexicalLess(Best)))
        { BestScore = Score; Best = Option.DirectiveId; }
    }
    return Best;
}

FGuid UNSBotStrategyDirector::ChooseDirectiveTarget(const FNSWarCouncilDirective& Directive,
    const FNSPersistentPlayerBoardState& Board) const
{
    if (!Directive.bRequiresWarriorTarget)
    {
        return FGuid();
    }

    const FNSPersistentUnitState* Best = nullptr;
    for (const FNSPersistentUnitState& Warrior : Board.Warriors)
    {
        if (Warrior.Kind != ENSBoardUnitKind::Warrior || !Warrior.InstanceId.IsValid())
        {
            continue;
        }

        if (!Best || Warrior.Level > Best->Level ||
            (Warrior.Level == Best->Level && Warrior.InstanceId.ToString(EGuidFormats::Digits)
                < Best->InstanceId.ToString(EGuidFormats::Digits)))
        {
            Best = &Warrior;
        }
    }
    return Best ? Best->InstanceId : FGuid();
}

FName UNSBotStrategyDirector::ChooseSpecialization(const FNSCardDefinition& Warrior,
    const FNSPersistentPlayerBoardState& Board) const
{
    if (Warrior.Specializations.Num() != 2) return NAME_None;
    float BestScore = -FLT_MAX;
    FName BestId = NAME_None;
    for (const FNSSpecializationDefinition& Spec : Warrior.Specializations)
    {
        const FNSBuffModifiers& M = Spec.Modifiers;
        float Score = (M.AttackMultiplier - 1.0f) * 10.0f +
            (M.MaxHealthMultiplier - 1.0f) * 8.0f +
            (M.AttackSpeedMultiplier - 1.0f) * 7.0f +
            M.DefenseBonus * 0.15f + M.ShieldBonus * 0.10f +
            M.CriticalChanceBonus * 6.0f + M.RangeBonus * 1.5f;
        if (Warrior.CombatRole == ENSCombatRole::Tank ||
            Warrior.CombatRole == ENSCombatRole::Bruiser)
            Score += (M.MaxHealthMultiplier - 1.0f) * 5.0f + M.ShieldBonus * 0.08f;
        if (Warrior.CombatRole == ENSCombatRole::Ranged ||
            Warrior.CombatRole == ENSCombatRole::Assassin)
            Score += (M.AttackMultiplier - 1.0f) * 5.0f + M.CriticalChanceBonus * 4.0f;
        // Pequena adaptacao ao tabuleiro: formacao curta favorece sobrevivencia;
        // formacao completa consegue converter melhor dano/ritmo.
        if (Board.Warriors.Num() < 3)
            Score += (M.MaxHealthMultiplier - 1.0f) * 3.0f + M.DefenseBonus * 0.05f;
        else
            Score += (M.AttackMultiplier - 1.0f) * 3.0f +
                (M.AttackSpeedMultiplier - 1.0f) * 2.0f;
        if (Score > BestScore)
        {
            BestScore = Score;
            BestId = Spec.SpecializationId;
        }
    }
    return BestId;
}

int32 UNSBotStrategyDirector::ChooseMarketOffer(const TArray<FNSWarMarketOffer>& Offers,
    const FNSPersistentPlayerBoardState& Board, const int32 Gold) const
{
    float BestScore = -FLT_MAX;
    int32 BestIndex = INDEX_NONE;
    for (int32 Index = 0; Index < Offers.Num(); ++Index)
    {
        const FNSWarMarketOffer& Offer = Offers[Index];
        if (Offer.bConsumed) continue;
        float Score = 0.0f;
        switch (Offer.Type)
        {
        case ENSWarMarketOfferType::Warrior:
            Score = Board.Warriors.ContainsByPredicate([&Offer](const FNSPersistentUnitState& Unit)
                { return Unit.CardId == Offer.CardId; }) ? 8.0f : 4.0f;
            break;
        case ENSWarMarketOfferType::Gold: Score = Gold < 6 ? 7.0f : 2.0f; break;
        case ENSWarMarketOfferType::BaseVoucher: Score = Board.BaseLevel < 5 ? 5.0f : 0.0f; break;
        case ENSWarMarketOfferType::CouncilSeal: Score = 0.0f; break;
        }
        if (Score > BestScore) { BestScore = Score; BestIndex = Index; }
    }
    return BestIndex;
}

FName UNSBotStrategyDirector::ChooseRecruitmentFocus(
    const FNSPersistentPlayerBoardState& Board) const
{
    const FNSPersistentUnitState* Best = nullptr;
    for (const FNSPersistentUnitState& Unit : Board.Warriors)
        if (!Best || Unit.Level > Best->Level) Best = &Unit;
    return Best ? Best->CardId : NAME_None;
}

float UNSBotStrategyDirector::GetCombatV2CompositionWeight(
    const FNSCardDefinition& Candidate, const FNSPersistentPlayerBoardState& Board,
    const UNSCardCatalogSubsystem* Catalog) const
{
    if (!Catalog || Candidate.CombatDesignVersion != ENSCombatDesignVersion::ModularV2)
        return 1.0f;
    const float SecondaryWeight = Catalog->GetBalance().SecondaryRoleCompositionWeight;
    TMap<ENSWarriorRole, float> Roles;
    int32 PureSupports = 0;
    for (const FNSPersistentUnitState& Unit : Board.Warriors)
    {
        const FNSCardDefinition* Owned = Catalog->FindCard(Unit.CardId);
        if (!Owned || Owned->CombatDesignVersion != ENSCombatDesignVersion::ModularV2) continue;
        Roles.FindOrAdd(Owned->PrimaryRole) += 1.0f;
        if (Owned->SecondaryRole != ENSWarriorRole::None)
            Roles.FindOrAdd(Owned->SecondaryRole) += SecondaryWeight;
        if (Owned->PrimaryRole == ENSWarriorRole::Support &&
            Owned->SecondaryRole == ENSWarriorRole::None) ++PureSupports;
    }
    if (Candidate.PrimaryRole == ENSWarriorRole::Support &&
        Candidate.SecondaryRole == ENSWarriorRole::None &&
        PureSupports >= Catalog->GetBalance().MaxPureSupportsForBots)
        return 0.05f;

    const auto Count = [&Roles](const ENSWarriorRole Role)
        { return Roles.FindRef(Role); };
    float Weight = 1.0f;
    if (Candidate.PrimaryRole == ENSWarriorRole::Tank && Count(ENSWarriorRole::Tank) < 1.0f)
        Weight += 1.8f;
    const bool bDamageRole = Candidate.PrimaryRole == ENSWarriorRole::Duelist ||
        Candidate.PrimaryRole == ENSWarriorRole::Assassin ||
        Candidate.PrimaryRole == ENSWarriorRole::Marksman;
    const float DamageCount = Count(ENSWarriorRole::Duelist) + Count(ENSWarriorRole::Assassin) +
        Count(ENSWarriorRole::Marksman);
    if (bDamageRole && DamageCount < 2.0f) Weight += 1.25f;
    if (Candidate.PrimaryRole == ENSWarriorRole::Support && Count(ENSWarriorRole::Support) < 1.0f)
        Weight += 0.65f;
    return Weight;
}

bool UNSBotStrategyDirector::ShouldUpgradeBase(
    const FNSPersistentPlayerBoardState& Board, const int32 Gold,
    const int32 UpgradeCost, const int32 Round) const
{
    if (Board.BaseLevel >= 5 || UpgradeCost <= 0 || Gold < UpgradeCost)
        return false;

    // A IA prioriza a Base quando ja teve ao menos uma Preparacao completa em
    // seu nivel atual. Isso preserva uma decisao economica real (em vez de
    // receber nivel/atributos gratuitamente) e ainda deixa Ouro disponivel
    // para cartas nos demais turnos.
    return Round >= Board.BaseLevel + 1;
}

void UNSBotStrategyDirector::GetPlacementPreference(const FNSCardDefinition& Card,
    TArray<FIntPoint>& OutCells) const
{
    OutCells.Reset();
    const int32 Center = NSBoardGrid::CenterRow;
    const int32 Rows[] = { Center, Center - 1, Center + 1, 0, NSBoardGrid::Rows - 1 };
    TArray<int32> Columns;
    if (Card.CombatDesignVersion == ENSCombatDesignVersion::ModularV2)
    {
        switch (Card.PrimaryRole)
        {
        case ENSWarriorRole::Tank:
        case ENSWarriorRole::Duelist:
            Columns = { NSBoardGrid::PlayerFrontColumn, NSBoardGrid::PlayerFrontColumn - 1,
                NSBoardGrid::PlayerBackColumn + 1, NSBoardGrid::PlayerBackColumn };
            break;
        default:
            Columns = { NSBoardGrid::PlayerBackColumn, NSBoardGrid::PlayerBackColumn + 1,
                NSBoardGrid::PlayerFrontColumn - 1, NSBoardGrid::PlayerFrontColumn };
            break;
        }
    }
    else switch (Card.CombatRole)
    {
    case ENSCombatRole::Tank:
    case ENSCombatRole::Bruiser:
    case ENSCombatRole::Disruptor:
        Columns = { NSBoardGrid::PlayerFrontColumn, NSBoardGrid::PlayerFrontColumn - 1,
            NSBoardGrid::PlayerBackColumn + 1, NSBoardGrid::PlayerBackColumn };
        break;
    default:
        Columns = { NSBoardGrid::PlayerBackColumn, NSBoardGrid::PlayerBackColumn + 1,
            NSBoardGrid::PlayerFrontColumn - 1, NSBoardGrid::PlayerFrontColumn };
        break;
    }
    for (const int32 Column : Columns)
        for (const int32 Row : Rows) OutCells.Emplace(Row, Column);
}
