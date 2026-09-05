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
}

bool ANSBoardPlayerState::TrySpendGold(const int32 Cost)
{
    if (!CanAfford(Cost))
    {
        return false;
    }
    SetGold(Gold - Cost);
    return true;
}

void ANSBoardPlayerState::AddGold(const int32 Amount)
{
    SetGold(static_cast<int64>(Gold) + FMath::Max(0, Amount));
}

void ANSBoardPlayerState::ResetEconomy()
{
    const UGameInstance* GameInstance = GetGameInstance();
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    SetGold(Catalog && Catalog->IsCatalogValid() ? Catalog->GetBalance().InitialGold : 10);
}

void ANSBoardPlayerState::OnRep_Gold()
{
    GoldChanged.Broadcast(Gold);
}

void ANSBoardPlayerState::SetGold(const int64 NewGold)
{
    // No gameplay cap or interest tier exists. The only bound is the storage
    // type's representable range, guarded here to avoid integer overflow.
    const int32 SafeGold = static_cast<int32>(FMath::Clamp<int64>(
        NewGold, 0, MAX_int32));
    if (Gold == SafeGold)
    {
        return;
    }
    Gold = SafeGold;
    GoldChanged.Broadcast(Gold);
}
