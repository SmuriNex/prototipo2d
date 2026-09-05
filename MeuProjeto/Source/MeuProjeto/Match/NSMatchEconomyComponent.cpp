#include "Match/NSMatchEconomyComponent.h"

#include "Core/NSMatchGameState.h"

UNSMatchEconomyComponent::UNSMatchEconomyComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UNSMatchEconomyComponent::Configure(const FNSGameplayBalance& Balance)
{
    VictoryIncome = FMath::Max(0, Balance.VictoryIncome);
    DefeatIncome = FMath::Clamp(Balance.DefeatIncome, 0, VictoryIncome);
    LossProtectionThreshold = FMath::Max(1, Balance.LossProtectionThreshold);
}

int32 UNSMatchEconomyComponent::RegisterRoundResult(ANSMatchGameState* State,
    const int32 PlayerIndex, const ENSRoundResult Result) const
{
    const FNSMatchPlayerData* Current = State ? State->FindMatchPlayer(PlayerIndex) : nullptr;
    if (!Current || Current->bEliminated || Result == ENSRoundResult::None)
    {
        return 0;
    }

    int32 Losses = Current->ConsecutiveLosses;
    bool bProtected = Current->bLossProtectionActive;
    int32 Income = 0;
    switch (Result)
    {
    case ENSRoundResult::Victory:
        Losses = 0;
        bProtected = false;
        Income = VictoryIncome;
        break;
    case ENSRoundResult::Defeat:
        ++Losses;
        bProtected = Losses >= LossProtectionThreshold;
        Income = bProtected ? VictoryIncome : DefeatIncome;
        break;
    case ENSRoundResult::Draw:
        // A draw neither starts nor resets a loss streak. It receives the
        // lower neutral income until Phase 7D closes final draw policy.
        Income = DefeatIncome;
        break;
    default:
        return 0;
    }

    if (!State->SetPlayerRoundEconomy(PlayerIndex, Result, Losses, bProtected, Income))
    {
        return 0;
    }
    UE_LOG(LogTemp, Display,
        TEXT("ROUND_ECONOMY_REGISTERED: Player=%d Result=%d Income=%d Losses=%d Protected=%s"),
        PlayerIndex + 1, static_cast<int32>(Result), Income, Losses,
        bProtected ? TEXT("true") : TEXT("false"));
    return Income;
}

int32 UNSMatchEconomyComponent::ConsumePendingIncome(ANSMatchGameState* State,
    const int32 PlayerIndex) const
{
    return State ? State->ConsumePendingRoundIncome(PlayerIndex) : 0;
}
