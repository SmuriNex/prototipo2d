#include "UI/Style/NSUIStyle.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/TextBlock.h"
#include "Styling/CoreStyle.h"

FLinearColor FNSUIStyle::Ink()
{
    return FLinearColor(0.035f, 0.055f, 0.070f, 1.0f);
}

FLinearColor FNSUIStyle::Panel()
{
    return FLinearColor(0.075f, 0.105f, 0.122f, 0.975f);
}

FLinearColor FNSUIStyle::PanelRaised()
{
    return FLinearColor(0.105f, 0.142f, 0.158f, 0.99f);
}

FLinearColor FNSUIStyle::PanelSoft()
{
    return FLinearColor(0.135f, 0.180f, 0.192f, 0.94f);
}

FLinearColor FNSUIStyle::Text()
{
    return FLinearColor(0.940f, 0.955f, 0.925f, 1.0f);
}

FLinearColor FNSUIStyle::MutedText()
{
    return FLinearColor(0.630f, 0.715f, 0.730f, 1.0f);
}

FLinearColor FNSUIStyle::Gold()
{
    return FLinearColor(0.965f, 0.760f, 0.285f, 1.0f);
}

FLinearColor FNSUIStyle::Teal()
{
    return FLinearColor(0.265f, 0.815f, 0.780f, 1.0f);
}

FLinearColor FNSUIStyle::Danger()
{
    return FLinearColor(0.930f, 0.310f, 0.300f, 1.0f);
}

FLinearColor FNSUIStyle::Success()
{
    return FLinearColor(0.320f, 0.860f, 0.560f, 1.0f);
}

FLinearColor FNSUIStyle::Warning()
{
    return FLinearColor(1.000f, 0.635f, 0.220f, 1.0f);
}

FLinearColor FNSUIStyle::HealthGood()
{
    return FLinearColor(0.300f, 0.850f, 0.545f, 1.0f);
}

FLinearColor FNSUIStyle::HealthLow()
{
    return FLinearColor(0.960f, 0.380f, 0.300f, 1.0f);
}

FLinearColor FNSUIStyle::CategoryColor(const FName CategoryId)
{
    const FString Id = CategoryId.ToString().ToLower();
    if (Id == TEXT("vanguard") || Id == TEXT("army")) return FLinearColor(0.95f, 0.43f, 0.30f, 1.0f);
    if (Id == TEXT("rearguard") || Id == TEXT("formation")) return FLinearColor(0.38f, 0.70f, 0.96f, 1.0f);
    if (Id == TEXT("legion") || Id == TEXT("recovery")) return FLinearColor(0.36f, 0.84f, 0.58f, 1.0f);
    if (Id == TEXT("dispersion") || Id == TEXT("card_manipulation")) return FLinearColor(0.72f, 0.48f, 0.96f, 1.0f);
    if (Id == TEXT("elite")) return FLinearColor(0.97f, 0.72f, 0.30f, 1.0f);
    if (Id == TEXT("swarm")) return FLinearColor(0.48f, 0.88f, 0.68f, 1.0f);
    if (Id == TEXT("economy")) return Gold();
    if (Id == TEXT("base_development")) return FLinearColor(0.38f, 0.80f, 0.86f, 1.0f);
    return Teal();
}

FString FNSUIStyle::HumanizeCategory(const FName CategoryId)
{
    const FString Id = CategoryId.ToString().ToLower();
    if (Id == TEXT("vanguard")) return TEXT("Vanguarda");
    if (Id == TEXT("rearguard")) return TEXT("Retaguarda");
    if (Id == TEXT("legion")) return TEXT("Legião");
    if (Id == TEXT("dispersion")) return TEXT("Dispersão");
    if (Id == TEXT("elite")) return TEXT("Elite");
    if (Id == TEXT("swarm")) return TEXT("Enxame");
    if (Id == TEXT("economy")) return TEXT("Economia");
    if (Id == TEXT("base_development")) return TEXT("Desenvolvimento da Base");
    if (Id == TEXT("army")) return TEXT("Exército");
    if (Id == TEXT("formation")) return TEXT("Formação");
    if (Id == TEXT("recovery")) return TEXT("Recuperação");
    if (Id == TEXT("card_manipulation")) return TEXT("Cartas");

    FString Result = CategoryId.ToString();
    Result.ReplaceInline(TEXT("_"), TEXT(" "));
    return Result.IsEmpty() ? TEXT("Estratégia") : Result;
}

FString FNSUIStyle::HumanizePhase(const ENSMatchPhase Phase)
{
    switch (Phase)
    {
    case ENSMatchPhase::DeckSelection: return TEXT("ESCOLHA DE FACÇÃO");
    case ENSMatchPhase::Doctrine: return TEXT("DOUTRINA DE GUERRA");
    case ENSMatchPhase::Preparation: return TEXT("PREPARAÇÃO");
    case ENSMatchPhase::Combat: return TEXT("COMBATE");
    case ENSMatchPhase::Resolution: return TEXT("RESULTADO");
    case ENSMatchPhase::WarCouncil: return TEXT("CONSELHO DE GUERRA");
    case ENSMatchPhase::WarMarket: return TEXT("MERCADO DE GUERRA");
    case ENSMatchPhase::MatchEnded: return TEXT("FIM DA PARTIDA");
    case ENSMatchPhase::MatchSetup: return TEXT("CONFIGURANDO PARTIDA");
    case ENSMatchPhase::PreCombat: return TEXT("PRÉ-COMBATE");
    case ENSMatchPhase::BaseRankingResolution: return TEXT("BASE E CLASSIFICAÇÃO");
    case ENSMatchPhase::PostRound: return TEXT("PÓS-RODADA");
    default: return TEXT("PARTIDA");
    }
}

FSlateBrush FNSUIStyle::MakePanelBrush(const FLinearColor& Fill, const float Radius,
    const FLinearColor& Border, const float Thickness)
{
    return FSlateRoundedBoxBrush(Fill, Radius, Border, Thickness);
}

void FNSUIStyle::SetTextStyle(UTextBlock* TextBlock, const int32 PointSize,
    const FLinearColor& Color, const ETextJustify::Type Justification)
{
    if (!TextBlock) return;
    TextBlock->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), FMath::Max(1, PointSize)));
    TextBlock->SetColorAndOpacity(FSlateColor(Color));
    TextBlock->SetJustification(Justification);
    TextBlock->SetShadowOffset(FVector2D(1.0f, 1.0f));
    TextBlock->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.64f));
}

float FNSUIStyle::ScaledFont(const float BasePoint, const float PixelScale)
{
    return FMath::Max(7.0f, FMath::RoundToFloat(BasePoint * FMath::Clamp(PixelScale, 0.85f, 1.55f)));
}

void FNSUIStyle::Pulse(UWidget* Widget, const float Amount)
{
    if (!Widget) return;
    const float SafeAmount = FMath::Clamp(Amount, 0.0f, 0.20f);
    Widget->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
    Widget->SetRenderScale(FVector2D(1.0f + SafeAmount, 1.0f + SafeAmount));
}
