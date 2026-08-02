#include "Base/NSBaseProgressionComponent.h"

#include "Cards/NSCardCatalogSubsystem.h"
#include "Core/NSBoardPlayerState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UNSBaseProgressionComponent::UNSBaseProgressionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UNSBaseProgressionComponent::ResetProgression() { CurrentLevel = 1; }

const FNSBaseLevelDefinition* UNSBaseProgressionComponent::FindLevel(const int32 Level) const
{
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog) return nullptr;
    return Catalog->GetBalance().BaseLevels.FindByPredicate([Level](const FNSBaseLevelDefinition& Entry)
    {
        return Entry.Level == Level;
    });
}

int32 UNSBaseProgressionComponent::GetSoldierCount() const
{
    const FNSBaseLevelDefinition* Level = FindLevel(CurrentLevel);
    return Level ? Level->SoldierCount : 5;
}

float UNSBaseProgressionComponent::GetSoldierStatMultiplier() const
{
    const FNSBaseLevelDefinition* Level = FindLevel(CurrentLevel);
    return Level ? Level->SoldierStatMultiplier : 1.0f;
}

int32 UNSBaseProgressionComponent::GetNextUpgradeCost() const
{
    const FNSBaseLevelDefinition* Next = FindLevel(CurrentLevel + 1);
    return Next ? Next->UpgradeCost : INDEX_NONE;
}

bool UNSBaseProgressionComponent::CanUpgrade(const ANSBoardPlayerState* PlayerState) const
{
    const int32 Cost = GetNextUpgradeCost();
    return PlayerState && Cost >= 0 && PlayerState->CanAfford(Cost);
}

bool UNSBaseProgressionComponent::TryUpgrade(ANSBoardPlayerState* PlayerState)
{
    int32 PaidCost = 0;
    return TryUpgradeWithDiscount(PlayerState, 0, PaidCost);
}

bool UNSBaseProgressionComponent::TryUpgradeWithDiscount(ANSBoardPlayerState* PlayerState,
    const int32 Discount, int32& OutPaidCost)
{
    const int32 BaseCost = GetNextUpgradeCost();
    if (!PlayerState || BaseCost < 0) return false;
    OutPaidCost = FMath::Max(0, BaseCost - FMath::Max(0, Discount));
    if (!PlayerState->TrySpendGold(OutPaidCost)) return false;
    ++CurrentLevel;
    return true;
}

void UNSBaseProgressionComponent::RollbackLastUpgrade(ANSBoardPlayerState* PlayerState, const int32 Refund)
{
    CurrentLevel = FMath::Max(1, CurrentLevel - 1);
    if (PlayerState && Refund > 0) PlayerState->AddGold(Refund);
}
