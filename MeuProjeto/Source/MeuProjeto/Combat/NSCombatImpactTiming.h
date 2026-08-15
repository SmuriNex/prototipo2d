#pragma once

#include "CoreMinimal.h"

// Contrato de tempo entre a simulacao de combate e sua apresentacao. Estes
// valores sao dados de combate: o dano usa a mesma janela de chegada que o
// efeito desenha, mas nunca le estado do VFX para decidir um acerto.
namespace NSCombatImpactTiming
{
    inline constexpr float ImpactFeedbackSeconds = 0.36f;
}
