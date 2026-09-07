#include "Match/NSMatchResolutionComponent.h"

UNSMatchResolutionComponent::UNSMatchResolutionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UNSMatchResolutionComponent::Configure(const FNSGameplayBalance& Balance)
{
    InitialBaseHealth = FMath::Max(1, Balance.InitialBaseHealth);
    BaseDamageFlat = FMath::Max(0, Balance.BaseDamageFlat);
    BaseDamagePerSurvivor = FMath::Max(0, Balance.BaseDamagePerSurvivor);
    HealthTieTolerance = FMath::Clamp(Balance.CombatResultHealthTolerance,
        0.0f, 0.1f);
}

FNSMatchResolutionResult UNSMatchResolutionComponent::Resolve(
    const FNSMatchResolutionInput& Input) const
{
    FNSMatchResolutionResult Result;
    const int32 SurvivorsA = FMath::Max(0, Input.SurvivorsA);
    const int32 SurvivorsB = FMath::Max(0, Input.SurvivorsB);
    Result.SurvivingUnitDifference = FMath::Abs(SurvivorsA - SurvivorsB);

    bool bPlayerAWins = false;
    bool bPlayerBWins = false;
    if (SurvivorsA != SurvivorsB)
    {
        bPlayerAWins = SurvivorsA > SurvivorsB;
        bPlayerBWins = !bPlayerAWins;
    }
    else
    {
        const float HealthA = FMath::IsFinite(Input.RemainingTotalHealthA)
            ? FMath::Max(0.0f, Input.RemainingTotalHealthA) : 0.0f;
        const float HealthB = FMath::IsFinite(Input.RemainingTotalHealthB)
            ? FMath::Max(0.0f, Input.RemainingTotalHealthB) : 0.0f;
        const float HealthDifference = HealthA - HealthB;
        if (FMath::Abs(HealthDifference) > HealthTieTolerance)
        {
            bPlayerAWins = HealthDifference > 0.0f;
            bPlayerBWins = !bPlayerAWins;
        }
    }

    Result.bDraw = !bPlayerAWins && !bPlayerBWins;
    if (Result.bDraw)
    {
        // A total draw is the only result that deals no Base damage.
        Result.SurvivingUnitDifference = 0;
        Result.BaseDamage = 0;
        return Result;
    }

    Result.WinnerIndex = bPlayerAWins ? Input.PlayerA : Input.PlayerB;
    Result.LoserIndex = bPlayerAWins ? Input.PlayerB : Input.PlayerA;
    // When remaining Health breaks an equal-survivor result, the difference
    // remains zero and only the configurable flat damage is applied.
    Result.BaseDamage = CalculateBaseDamage(Result.SurvivingUnitDifference);
    return Result;
}

int32 UNSMatchResolutionComponent::CalculateBaseDamage(
    const int32 SurvivingUnitDifference) const
{
    const int64 Damage = static_cast<int64>(BaseDamageFlat) +
        static_cast<int64>(FMath::Max(0, SurvivingUnitDifference)) *
        static_cast<int64>(BaseDamagePerSurvivor);
    return static_cast<int32>(FMath::Min<int64>(Damage, MAX_int32));
}
