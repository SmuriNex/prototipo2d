#include "Core/NSBoardPlayerState.h"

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
    Gold -= Cost;
    return true;
}

void ANSBoardPlayerState::AddGold(const int32 Amount)
{
    Gold = FMath::Clamp(Gold + FMath::Max(0, Amount), 0, 999);
}

void ANSBoardPlayerState::ResetEconomy()
{
    Gold = 10;
}
