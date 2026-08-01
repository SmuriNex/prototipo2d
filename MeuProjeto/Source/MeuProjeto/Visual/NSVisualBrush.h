#pragma once

#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Visual/NSVisualTypes.h"

namespace NSVisualBrush
{
    inline FBox2d MakeSafeUVRegion(const FNSVisualRegion& Region)
    {
        if (!Region.Texture) return FBox2d(FVector2d::ZeroVector, FVector2d(1.0, 1.0));
        const FVector2d HalfTexel(
            Region.Texture->GetSizeX() > 0 ? 0.5 / Region.Texture->GetSizeX() : 0.0,
            Region.Texture->GetSizeY() > 0 ? 0.5 / Region.Texture->GetSizeY() : 0.0);
        return FBox2d(FVector2d(Region.UVMin) + HalfTexel,
            FVector2d(Region.UVMax) - HalfTexel);
    }

    inline void ApplyRegion(UImage* Image, const FNSVisualRegion& Region,
        const bool bMatchSize = true)
    {
        if (!Image || !Region.Texture) return;
        Image->SetBrushFromTexture(Region.Texture, bMatchSize);
        FSlateBrush Brush = Image->GetBrush();
        // Slate usa filtragem bilinear. Recortar exatamente na borda da célula pode
        // buscar pixels da pose vizinha (ou fazer wrap na borda do atlas). Um pequeno
        // inset de meio texel mantém todo o elenco dentro de sua própria célula.
        Brush.SetUVRegion(MakeSafeUVRegion(Region));
        Brush.Tiling = ESlateBrushTileType::NoTile;
        Image->SetBrush(Brush);
    }
}
