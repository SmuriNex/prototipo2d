#pragma once

#include "CoreMinimal.h"
#include "Core/NSMatchTypes.h"
#include "Components/TextBlock.h"
#include "Styling/SlateBrush.h"

class UWidget;

/**
 * Paleta e pequenas convenções de apresentação compartilhadas pela UI de
 * partida. Esta classe não conhece GameMode, regras ou estado autoritativo:
 * ela só transforma dados já resolvidos em uma linguagem visual consistente.
 */
class MEUPROJETO_API FNSUIStyle
{
public:
    static FLinearColor Ink();
    static FLinearColor Panel();
    static FLinearColor PanelRaised();
    static FLinearColor PanelSoft();
    static FLinearColor Text();
    static FLinearColor MutedText();
    static FLinearColor Gold();
    static FLinearColor Teal();
    static FLinearColor Danger();
    static FLinearColor Success();
    static FLinearColor Warning();
    static FLinearColor HealthGood();
    static FLinearColor HealthLow();

    /** Cores semânticas, compartilhadas entre Doutrina, Conselho e HUD. */
    static FLinearColor CategoryColor(FName CategoryId);
    static FString HumanizeCategory(FName CategoryId);
    static FString HumanizePhase(ENSMatchPhase Phase);

    static FSlateBrush MakePanelBrush(const FLinearColor& Fill, float Radius = 8.0f,
        const FLinearColor& Border = FLinearColor(0.0f, 0.0f, 0.0f, 0.0f),
        float Thickness = 0.0f);
    static void SetTextStyle(UTextBlock* TextBlock, int32 PointSize,
        const FLinearColor& Color, ETextJustify::Type Justification = ETextJustify::Left);
    static float ScaledFont(float BasePoint, float PixelScale);

    /** Microfeedback visual discreto. O proprietário controla a duração. */
    static void Pulse(UWidget* Widget, float Amount = 0.045f);
};

using NSUIStyle = FNSUIStyle;
