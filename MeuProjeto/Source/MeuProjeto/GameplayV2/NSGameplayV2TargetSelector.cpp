#include "GameplayV2/NSGameplayV2TargetSelector.h"

#include "Combat/NSCombatCoordinatorComponent.h"
#include "Units/NSBoardUnit.h"

ANSBoardUnit* NSGameplayV2TargetSelector::Select(const ANSBoardUnit& Caster,
    const ENSGameplayV2SpecialTargetPolicy Policy, const float Range)
{
    if (Policy == ENSGameplayV2SpecialTargetPolicy::Self)
        return const_cast<ANSBoardUnit*>(&Caster);

    UNSCombatCoordinatorComponent* Coordinator = Caster.GetCombatCoordinator();
    if (!Coordinator) return nullptr;
    TArray<ANSBoardUnit*> Candidates;
    if (Policy == ENSGameplayV2SpecialTargetPolicy::NearestAlly)
        Coordinator->GetAllies(&Caster, Candidates);
    else
        Coordinator->GetEnemies(Caster.GetUnitTeam(), Candidates);

    const FVector2D CasterPosition(Caster.GetVisualColumn(), Caster.GetVisualRow());
    Candidates.RemoveAll([&](const ANSBoardUnit* Candidate)
    {
        if (!Candidate || Candidate == &Caster || !Candidate->IsUnitAlive()) return true;
        if (Policy != ENSGameplayV2SpecialTargetPolicy::NearestAlly &&
            !Candidate->IsTargetableByEnemy()) return true;
        return Range > 0.0f && FVector2D::Distance(CasterPosition,
            FVector2D(Candidate->GetVisualColumn(), Candidate->GetVisualRow())) > Range;
    });
    if (Candidates.IsEmpty()) return nullptr;

    auto StableKey = [](const ANSBoardUnit& Unit)
    {
        const FGuid& Id = Unit.GetSourceCardInstanceId();
        return Id.IsValid() ? Id.ToString(EGuidFormats::Digits) :
            FString::Printf(TEXT("%s_%d_%d"), *Unit.GetCardId().ToString(),
                Unit.GetGridRow(), Unit.GetGridColumn());
    };
    auto DistanceSquared = [&](const ANSBoardUnit& Unit)
    {
        return FVector2D::DistSquared(CasterPosition,
            FVector2D(Unit.GetVisualColumn(), Unit.GetVisualRow()));
    };
    Candidates.Sort([&](const ANSBoardUnit& A, const ANSBoardUnit& B)
    {
        switch (Policy)
        {
        case ENSGameplayV2SpecialTargetPolicy::LowestHealthEnemy:
        {
            if (!FMath::IsNearlyEqual(A.GetHealth(), B.GetHealth()))
                return A.GetHealth() < B.GetHealth();
            break;
        }
        case ENSGameplayV2SpecialTargetPolicy::HighestHealthEnemy:
            if (!FMath::IsNearlyEqual(A.GetHealth(), B.GetHealth()))
                return A.GetHealth() > B.GetHealth();
            break;
        default:
            if (!FMath::IsNearlyEqual(DistanceSquared(A), DistanceSquared(B)))
                return DistanceSquared(A) < DistanceSquared(B);
            break;
        }
        return StableKey(A) < StableKey(B);
    });
    return Candidates[0];
}
