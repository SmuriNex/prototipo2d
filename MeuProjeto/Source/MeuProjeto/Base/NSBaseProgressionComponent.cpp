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
    if (!CanUpgrade(PlayerState)) return false;
    const int32 Cost = GetNextUpgradeCost();
    if (!PlayerState->TrySpendGold(Cost)) return false;
    ++CurrentLevel;
    return true;
}

void UNSBaseProgressionComponent::RollbackLastUpgrade(ANSBoardPlayerState* PlayerState, const int32 Refund)
{
    CurrentLevel = FMath::Max(1, CurrentLevel - 1);
    if (PlayerState && Refund > 0) PlayerState->AddGold(Refund);
}
