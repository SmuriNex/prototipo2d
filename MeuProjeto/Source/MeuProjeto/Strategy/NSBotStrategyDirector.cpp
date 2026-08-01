#include "Strategy/NSBotStrategyDirector.h"

#include "Board/NSPersistentBoardState.h"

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
        if (Option.CompositionTags.Contains(TEXT("field"))) Score += Board.Fields.Num() * 0.8f;
        if (Option.CompositionTags.Contains(TEXT("economy"))) Score += Gold < 6 ? 2.5f : 0.4f;
        if (Option.bRequiresWarriorTarget && Board.Warriors.IsEmpty()) Score -= 100.0f;
        if (Score > BestScore || (FMath::IsNearlyEqual(Score, BestScore) &&
            Option.DirectiveId.LexicalLess(Best)))
        { BestScore = Score; Best = Option.DirectiveId; }
    }
    return Best;
}

FName UNSBotStrategyDirector::ChooseSpecialization(const FNSCardDefinition& Warrior,
    const FNSPersistentPlayerBoardState& Board) const
{
    if (Warrior.Specializations.IsEmpty()) return NAME_None;
    int32 Tanks = 0;
    for (const FNSPersistentUnitState& Unit : Board.Warriors)
        Tanks += Unit.CardId.ToString().Contains(TEXT("guard")) ||
            Unit.CardId.ToString().Contains(TEXT("automaton"));
    const int32 Index = Tanks == 0 ? 0 : FMath::Min(1, Warrior.Specializations.Num() - 1);
    return Warrior.Specializations[Index].SpecializationId;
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
        case ENSWarMarketOfferType::Field: Score = Board.Fields.Num() < 2 ? 4.5f : 0.5f; break;
        case ENSWarMarketOfferType::Gold: Score = Gold < 6 ? 7.0f : 2.0f; break;
        case ENSWarMarketOfferType::BaseVoucher: Score = Board.BaseLevel < 3 ? 5.0f : 0.0f; break;
        case ENSWarMarketOfferType::CouncilSeal: Score = Board.StrategicState.Directives.IsEmpty() ? 2.0f : 5.5f; break;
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
        if (!Best || Unit.Level > Best->Level ||
            (Unit.bChampion && !Best->bChampion)) Best = &Unit;
    return Best ? Best->CardId : NAME_None;
}
