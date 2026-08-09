#pragma once

#include "CoreMinimal.h"

// Contrato de tempo entre a simulacao de combate e sua apresentacao. Estes
// valores sao dados de combate: o dano usa a mesma janela de chegada que o
// efeito desenha, mas nunca le estado do VFX para decidir um acerto.
namespace NSCombatImpactTiming
{
    inline constexpr float SteamMortarFlightSeconds = 1.05f;
    inline constexpr float RailCannonChargeSeconds = 0.34f;
    inline constexpr float RailCannonBeamTravelSeconds = 0.56f;
    inline constexpr float ImpactFeedbackSeconds = 0.36f;

    inline float RailCannonImpactDelay(const float DistanceFromMuzzle,
        const float FullBeamDistance)
    {
        const float TravelFraction = FullBeamDistance > KINDA_SMALL_NUMBER
            ? FMath::Clamp(DistanceFromMuzzle / FullBeamDistance, 0.0f, 1.0f)
            : 1.0f;
        return RailCannonChargeSeconds + RailCannonBeamTravelSeconds * TravelFraction;
    }
}
