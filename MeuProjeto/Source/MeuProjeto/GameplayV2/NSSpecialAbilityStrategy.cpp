#include "GameplayV2/NSSpecialAbilityStrategy.h"

#include "GameplayV2/PowerfulFamily/NSPowerfulFamilySpecialStrategies.h"
#include "GameplayV2/Pharaoh/NSPharaohSpecialStrategies.h"
#include "GameplayV2/RoundTable/NSRoundTableSpecialStrategies.h"
#include "GameplayV2/Steam/NSSteamSpecialStrategies.h"

#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSStatusEffectComponent.h"
#include "Engine/GameInstance.h"
#include "Units/NSBoardUnit.h"

namespace
{
class FNSPrototypeSpecialAbilityStrategy final
    : public INSGameplayV2SpecialAbilityStrategy
{
public:
    virtual bool CanExecute(
        const FNSGameplayV2SpecialExecutionRequest& Request) const override
    {
        const ANSBoardUnit* Caster = Request.Caster;
        return Caster && Request.Definition && Request.Definition->IsValid() &&
            Request.ScaledValue > 0.0f && Caster->IsUnitAlive() &&
            Caster->IsInCombat() &&
            (!Caster->GetStatusEffectComponent() ||
                !Caster->GetStatusEffectComponent()->IsStunned());
    }

    virtual ANSBoardUnit* SelectTarget(
        const FNSGameplayV2SpecialExecutionRequest& Request) const override
    {
        const ANSBoardUnit* Caster = Request.Caster;
        const FNSPrototypeSpecialDefinition* Definition = Request.Definition;
        UNSCombatCoordinatorComponent* Coordinator = Caster
            ? Caster->GetCombatCoordinator() : nullptr;
        if (!Caster || !Definition || !Coordinator) return nullptr;
        if (Definition->Target == ENSGameplayV2SpecialTarget::Self)
            return const_cast<ANSBoardUnit*>(Caster);

        TArray<ANSBoardUnit*> Candidates;
        if (Definition->Target == ENSGameplayV2SpecialTarget::Enemy)
            Coordinator->GetEnemies(Caster->GetUnitTeam(), Candidates);
        else
        {
            Coordinator->GetAllies(Caster, Candidates);
            Candidates.AddUnique(const_cast<ANSBoardUnit*>(Caster));
        }
        Candidates.RemoveAll([Caster, Definition](const ANSBoardUnit* Candidate)
        {
            if (!Candidate || !Candidate->IsUnitAlive()) return true;
            if (Definition->Target == ENSGameplayV2SpecialTarget::Enemy &&
                !Candidate->IsTargetableByEnemy()) return true;
            const float Distance = FVector2D::Distance(
                FVector2D(Caster->GetVisualColumn(), Caster->GetVisualRow()),
                FVector2D(Candidate->GetVisualColumn(), Candidate->GetVisualRow()));
            if (Definition->Range > 0.0f && Distance > Definition->Range)
                return true;
            return Definition->Type == ENSGameplayV2SpecialType::Heal &&
                Candidate->GetHealth() + KINDA_SMALL_NUMBER >=
                    Candidate->GetMaxHealth();
        });
        if (Candidates.IsEmpty()) return nullptr;

        auto StableTie = [](const ANSBoardUnit* A, const ANSBoardUnit* B)
        {
            return A->GetSourceCardInstanceId().ToString(EGuidFormats::Digits) <
                B->GetSourceCardInstanceId().ToString(EGuidFormats::Digits);
        };
        const FVector2D CasterPosition(Caster->GetVisualColumn(),
            Caster->GetVisualRow());
        Candidates.Sort([&](const ANSBoardUnit& A, const ANSBoardUnit& B)
        {
            if (Definition->Type == ENSGameplayV2SpecialType::Heal)
            {
                const float ARatio = A.GetHealth() /
                    FMath::Max(1.0f, A.GetMaxHealth());
                const float BRatio = B.GetHealth() /
                    FMath::Max(1.0f, B.GetMaxHealth());
                if (!FMath::IsNearlyEqual(ARatio, BRatio)) return ARatio < BRatio;
                return StableTie(&A, &B);
            }
            const float ADistance = FVector2D::DistSquared(CasterPosition,
                FVector2D(A.GetVisualColumn(), A.GetVisualRow()));
            const float BDistance = FVector2D::DistSquared(CasterPosition,
                FVector2D(B.GetVisualColumn(), B.GetVisualRow()));
            if (!FMath::IsNearlyEqual(ADistance, BDistance))
                return ADistance < BDistance;
            return StableTie(&A, &B);
        });
        return Candidates[0];
    }

    virtual float Execute(
        const FNSGameplayV2SpecialExecutionRequest& Request,
        ANSBoardUnit& Target) const override
    {
        ANSBoardUnit* Caster = Request.Caster;
        const FNSPrototypeSpecialDefinition* Definition = Request.Definition;
        if (!Caster || !Definition || Request.ScaledValue <= 0.0f) return 0.0f;

        switch (Definition->Type)
        {
        case ENSGameplayV2SpecialType::Damage:
        {
            const UGameInstance* GameInstance = Caster->GetGameInstance();
            const UNSCardCatalogSubsystem* Catalog = GameInstance
                ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
            const float MaxDefense = Catalog
                ? Catalog->GetBalance().MaxDefenseReduction : 0.80f;
            return Target.ReceiveV2ActionDamage(Request.ScaledValue, Caster,
                false, MaxDefense, ENSGameplayV2DamageKind::Special);
        }
        case ENSGameplayV2SpecialType::Heal:
        {
            const float Before = Target.GetHealth();
            Target.HealUnit(Request.ScaledValue, Caster);
            return FMath::Max(0.0f, Target.GetHealth() - Before);
        }
        default:
            return 0.0f;
        }
    }
};
}

TSharedRef<INSGameplayV2SpecialAbilityStrategy>
NSGameplayV2SpecialAbilityStrategies::MakePrototypeStrategy()
{
    return MakeShared<FNSPrototypeSpecialAbilityStrategy>();
}

TSharedRef<INSGameplayV2SpecialAbilityStrategy>
NSGameplayV2SpecialAbilityStrategies::MakeStrategyForDefinition(
    const FNSPrototypeSpecialDefinition& Definition)
{
    if (TSharedPtr<INSGameplayV2SpecialAbilityStrategy> Strategy =
        NSPharaohSpecialStrategies::Make(Definition))
    {
        return Strategy.ToSharedRef();
    }
    if (TSharedPtr<INSGameplayV2SpecialAbilityStrategy> Strategy =
        NSSteamSpecialStrategies::Make(Definition))
    {
        return Strategy.ToSharedRef();
    }
    if (TSharedPtr<INSGameplayV2SpecialAbilityStrategy> Strategy =
        NSRoundTableSpecialStrategies::Make(Definition))
    {
        return Strategy.ToSharedRef();
    }
    if (TSharedPtr<INSGameplayV2SpecialAbilityStrategy> Strategy =
        NSPowerfulFamilySpecialStrategies::Make(Definition))
    {
        return Strategy.ToSharedRef();
    }
    return MakePrototypeStrategy();
}
