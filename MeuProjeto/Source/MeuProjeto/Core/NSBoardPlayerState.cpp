#include "Core/NSBoardPlayerState.h"

#include "Cards/NSCardCatalogSubsystem.h"
#include "Engine/GameInstance.h"
#include "Net/UnrealNetwork.h"

ANSBoardPlayerState::ANSBoardPlayerState()
{
    bReplicates = true;
}

void ANSBoardPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ANSBoardPlayerState, Gold);
    DOREPLIFETIME(ANSBoardPlayerState, bChampionTokenAvailable);
    DOREPLIFETIME(ANSBoardPlayerState, ChampionInstanceId);
}

bool ANSBoardPlayerState::TrySpendGold(const int32 Cost)
{
    if (!CanAfford(Cost))
    {
        return false;
    }
    Gold -= Cost;
    return true;
}

void ANSBoardPlayerState::AddGold(const int32 Amount)
{
    Gold = FMath::Clamp(Gold + FMath::Max(0, Amount), 0, 999);
}

void ANSBoardPlayerState::ResetEconomy()
{
    const UGameInstance* GameInstance = GetGameInstance();
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    Gold = Catalog && Catalog->IsCatalogValid() ? Catalog->GetBalance().InitialGold : 10;
    bChampionTokenAvailable = true;
    ChampionInstanceId.Invalidate();
}

bool ANSBoardPlayerState::TryConsumeChampionToken(const FGuid& UnitInstanceId)
{
    if (!bChampionTokenAvailable || !UnitInstanceId.IsValid()) return false;
    bChampionTokenAvailable = false;
    ChampionInstanceId = UnitInstanceId;
    return true;
}

void ANSBoardPlayerState::ReturnChampionToken(const FGuid& UnitInstanceId)
{
    if (ChampionInstanceId != UnitInstanceId) return;
    ChampionInstanceId.Invalidate();
    bChampionTokenAvailable = true;
}
