#include "Visual/NSUnitVisualWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Styling/SlateBrush.h"
#include "Styling/CoreStyle.h"
#include "Visual/NSVisualBrush.h"
#include "Visual/NSVisualValidation.h"

namespace NSUnitWidget
{
    template <typename T>
    T* AddToCanvas(UWidgetTree* Tree, UCanvasPanel* Canvas, const FName Name,
        const FVector2D Position, const FVector2D Size, const int32 ZOrder = 0)
    {
        T* Widget = Tree->ConstructWidget<T>(T::StaticClass(), Name);
        UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
        Slot->SetPosition(Position);
        Slot->SetSize(Size);
        Slot->SetZOrder(ZOrder);
        return Widget;
    }
}

void UNSUnitVisualWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;

    RootScaleBox = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("UnitScale"));
    RootScaleBox->SetStretch(EStretch::ScaleToFit);
    RootScaleBox->SetStretchDirection(EStretchDirection::Both);
    WidgetTree->RootWidget = RootScaleBox;
    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("UnitRoot"));
    RootCanvas->SetVisibility(ESlateVisibility::HitTestInvisible);
    RootScaleBox->AddChild(RootCanvas);

    TargetRing = NSUnitWidget::AddToCanvas<UBorder>(WidgetTree, RootCanvas, TEXT("TargetRing"),
        FVector2D(13.0f, 18.0f), FVector2D(134.0f, 134.0f), 0);
    TargetRing->SetBrushColor(FLinearColor(0.05f, 0.08f, 0.10f, 0.24f));
    TargetRing->SetPadding(FMargin(3.0f));
    TargetRing->SetVisibility(ESlateVisibility::Collapsed);

    CharacterImage = NSUnitWidget::AddToCanvas<UImage>(WidgetTree, RootCanvas, TEXT("Character"),
        FVector2D(5.0f, 8.0f), FVector2D(150.0f, 150.0f), 1);

    // Selo de evolucao deliberadamente geometrico: ele deixa NV1..NV5 claros
    // sem introduzir uma segunda familia de ilustracao, arma ou silhueta.
    // A arte da unidade continua sendo a identidade canonica do catalogo.
    EvolutionBadge = NSUnitWidget::AddToCanvas<UBorder>(WidgetTree, RootCanvas,
        TEXT("EvolutionBadge"), FVector2D(7.0f, 20.0f), FVector2D(44.0f, 18.0f), 7);
    EvolutionBadge->SetBrushColor(FLinearColor(0.035f, 0.055f, 0.075f, 0.90f));
    EvolutionBadge->SetPadding(FMargin(1.0f));
    EvolutionBadge->SetVisibility(ESlateVisibility::Collapsed);

    EvolutionBadgeAccent = NSUnitWidget::AddToCanvas<UBorder>(WidgetTree, RootCanvas,
        TEXT("EvolutionBadgeAccent"), FVector2D(7.0f, 36.0f), FVector2D(44.0f, 2.0f), 8);
    EvolutionBadgeAccent->SetVisibility(ESlateVisibility::Collapsed);

    EvolutionBadgeText = NSUnitWidget::AddToCanvas<UTextBlock>(WidgetTree, RootCanvas,
        TEXT("EvolutionBadgeText"), FVector2D(7.0f, 20.0f), FVector2D(44.0f, 18.0f), 9);
    EvolutionBadgeText->SetJustification(ETextJustify::Center);
    EvolutionBadgeText->SetShadowOffset(FVector2D(1.0f, 1.0f));
    EvolutionBadgeText->SetShadowColorAndOpacity(FLinearColor::Black);
    EvolutionBadgeText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 8));
    EvolutionBadgeText->SetVisibility(ESlateVisibility::Collapsed);

#if !UE_BUILD_SHIPPING
    if (FNSVisualValidation::IsBoundsDebugEnabled())
    {
        // O contorno usa exatamente o mesmo slot, transformacao e pivô do
        // sprite. Assim o modo de depuracao revela recortes e pivos fora do
        // esperado sem alterar a camada de jogo nem interceptar o mouse.
        BoundsDebugOverlay = NSUnitWidget::AddToCanvas<UCanvasPanel>(WidgetTree, RootCanvas,
            TEXT("VisualBoundsDebugOverlay"), FVector2D(5.0f, 8.0f), FVector2D(150.0f, 150.0f), 99);
        BoundsDebugOverlay->SetVisibility(ESlateVisibility::HitTestInvisible);

        const FLinearColor BoundsColor(0.12f, 1.0f, 0.86f, 0.92f);
        const FLinearColor PivotColor(1.0f, 0.36f, 0.08f, 0.96f);
        const auto AddDebugLine = [this, &BoundsColor](const FName Name,
            const FVector2D Position, const FVector2D Size)
        {
            UBorder* Line = NSUnitWidget::AddToCanvas<UBorder>(WidgetTree,
                BoundsDebugOverlay, Name, Position, Size, 0);
            Line->SetBrushColor(BoundsColor);
            Line->SetVisibility(ESlateVisibility::HitTestInvisible);
            return Line;
        };
        AddDebugLine(TEXT("BoundsTop"), FVector2D::ZeroVector, FVector2D(150.0f, 1.5f));
        AddDebugLine(TEXT("BoundsBottom"), FVector2D(0.0f, 148.5f), FVector2D(150.0f, 1.5f));
        AddDebugLine(TEXT("BoundsLeft"), FVector2D::ZeroVector, FVector2D(1.5f, 150.0f));
        AddDebugLine(TEXT("BoundsRight"), FVector2D(148.5f, 0.0f), FVector2D(1.5f, 150.0f));

        BoundsDebugPivotHorizontal = NSUnitWidget::AddToCanvas<UBorder>(WidgetTree,
            BoundsDebugOverlay, TEXT("BoundsPivotHorizontal"), FVector2D::ZeroVector,
            FVector2D(11.0f, 1.5f), 1);
        BoundsDebugPivotHorizontal->SetBrushColor(PivotColor);
        BoundsDebugPivotHorizontal->SetVisibility(ESlateVisibility::HitTestInvisible);
        BoundsDebugPivotVertical = NSUnitWidget::AddToCanvas<UBorder>(WidgetTree,
            BoundsDebugOverlay, TEXT("BoundsPivotVertical"), FVector2D::ZeroVector,
            FVector2D(1.5f, 11.0f), 1);
        BoundsDebugPivotVertical->SetBrushColor(PivotColor);
        BoundsDebugPivotVertical->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
#endif

    HealthBar = NSUnitWidget::AddToCanvas<UProgressBar>(WidgetTree, RootCanvas, TEXT("Health"),
        FVector2D(20.0f, 2.0f), FVector2D(120.0f, 8.0f), 5);
    HealthBar->SetFillColorAndOpacity(FLinearColor(0.16f, 0.84f, 0.32f));
    HealthBar->SetPercent(1.0f);

    ShieldBar = NSUnitWidget::AddToCanvas<UProgressBar>(WidgetTree, RootCanvas, TEXT("Shield"),
        FVector2D(20.0f, 11.0f), FVector2D(120.0f, 5.0f), 5);
    ShieldBar->SetFillColorAndOpacity(FLinearColor(0.12f, 0.68f, 1.0f));
    ShieldBar->SetPercent(0.0f);

    LevelRoleText = NSUnitWidget::AddToCanvas<UTextBlock>(WidgetTree, RootCanvas, TEXT("LevelRole"),
        FVector2D(5.0f, 151.0f), FVector2D(150.0f, 20.0f), 5);
    LevelRoleText->SetJustification(ETextJustify::Center);
    LevelRoleText->SetColorAndOpacity(FSlateColor(FLinearColor(0.96f, 0.92f, 0.74f)));
    LevelRoleText->SetShadowOffset(FVector2D(1.0f, 1.0f));
    LevelRoleText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
    LevelRoleText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 8));
    // O selo EvolutionBadge e o rótulo legado exibiam o mesmo NVx. Mantemos o
    // widget legado apenas por compatibilidade de árvore, mas ele nunca volta
    // a desenhar: há uma única fonte visual de nível no tabuleiro.
    LevelRoleText->SetVisibility(ESlateVisibility::Collapsed);

    StatusText = NSUnitWidget::AddToCanvas<UTextBlock>(WidgetTree, RootCanvas, TEXT("Status"),
        FVector2D(5.0f, 170.0f), FVector2D(150.0f, 18.0f), 5);
    StatusText->SetJustification(ETextJustify::Center);
    StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.40f, 0.90f, 1.0f)));
    StatusText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 7));

    FloatingText = NSUnitWidget::AddToCanvas<UTextBlock>(WidgetTree, RootCanvas, TEXT("Floating"),
        FVector2D(10.0f, 28.0f), FVector2D(140.0f, 28.0f), 10);
    FloatingText->SetJustification(ETextJustify::Center);
    FloatingText->SetVisibility(ESlateVisibility::Collapsed);
    FloatingText->SetShadowOffset(FVector2D(2.0f, 2.0f));
    FloatingText->SetShadowColorAndOpacity(FLinearColor::Black);
    FloatingText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 12));

}

void UNSUnitVisualWidget::Configure(const FNSVisualRegion& Region,
    const FNSUnitAnimationSet& AnimationSet, const bool bEnemy,
    const FText& RoleLabel, const int32 Level, const bool bSoldier,
    const float PhaseOffset)
{
    // Os consumidores legados nao possuem um perfil individual, portanto
    // usam os mesmos valores neutros de escala/pivo definidos no contrato.
    const FNSVisualPresentationProfile DefaultPresentation;
    Configure(Region, AnimationSet, bEnemy, RoleLabel, Level, bSoldier,
        PhaseOffset, DefaultPresentation);
}

void UNSUnitVisualWidget::Configure(const FNSVisualRegion& Region,
    const FNSUnitAnimationSet& AnimationSet, const bool bEnemy,
    const FText& RoleLabel, const int32 Level, const bool bSoldier,
    const float PhaseOffset, const FNSVisualPresentationProfile& Presentation)
{
    const int32 PreviousLevel = CurrentUnitLevel;
    const int32 ClampedLevel = FMath::Clamp(Level, 1, 5);
    const bool bPromoted = bHasConfiguredUnitLevel && ClampedLevel > PreviousLevel;
    CurrentUnitLevel = ClampedLevel;
    EvolutionScaleMultiplier = ResolveEvolutionScaleMultiplier(CurrentUnitLevel);
    EvolutionPulseRemaining = bPromoted ? 0.82f : 0.0f;
    bHasConfiguredUnitLevel = true;
    bIsEnemy = bEnemy;
    bIsSoldier = bSoldier;
    StaticRegion = Region;
    CurrentRegion = Region;
    Frames = AnimationSet;
    PresentationProfile = Presentation;
    AnimationPhaseOffset = FMath::Frac(FMath::Abs(PhaseOffset));
    CurrentFrame = INDEX_NONE;
    // O primeiro desenho precisa permanecer no retrato/Idle_0 configurado
    // acima. Sem esta guarda, o offset determinÃ­stico pode selecionar Idle_1
    // no primeiro Tick e mostrar uma pose (ou um atlas legado) diferente da
    // carta antes de a animaÃ§Ã£o realmente comeÃ§ar.
    bAwaitingInitialIdlePresentation = Frames.IdleFrames.IsValidIndex(0) &&
        Frames.IdleFrames[0].IsValid();
    if (CharacterImage && Region.Texture)
    {
        NSVisualBrush::ApplyRegion(CharacterImage, Region);
        CharacterImage->SetColorAndOpacity(bEnemy
            ? FLinearColor(1.0f, 0.58f, 0.52f, 1.0f)
            : FLinearColor::White);
    }
    if (TargetRing)
    {
        TargetRing->SetBrushColor(FLinearColor(Region.Accent.R, Region.Accent.G,
            Region.Accent.B, 0.18f));
    }
    if (LevelRoleText) LevelRoleText->SetVisibility(ESlateVisibility::Collapsed);
    RefreshEvolutionPresentation();
    if (bPromoted)
    {
        ShowFloatingText(FText::Format(
            NSLOCTEXT("NSVisual", "UnitEvolutionFloating", "EVOLUCAO NV{0}"),
            FText::AsNumber(CurrentUnitLevel)),
            ResolveEvolutionAccent(CurrentUnitLevel, bIsEnemy), true);
    }
    RefreshOverlayVisibility();
    RefreshBoundsDebugOverlay(CharacterImage ? CharacterImage->GetRenderTransform()
        : FWidgetTransform());
}

float UNSUnitVisualWidget::ResolveEvolutionScaleMultiplier(const int32 Level)
{
    // Crescimento propositalmente moderado: comunica promocao sem deformar o
    // enquadramento, a anatomia ou o atlas aprovado da unidade.
    static constexpr float LevelScales[] = { 1.00f, 1.065f, 1.13f, 1.195f, 1.26f };
    return LevelScales[FMath::Clamp(Level, 1, 5) - 1];
}

FLinearColor UNSUnitVisualWidget::ResolveEvolutionAccent(const int32 Level,
    const bool bEnemy)
{
    // Paleta compartilhada da interface 2D cartoon: pedra -> turquesa ->
    // ouro. A variacao inimiga preserva o nivel, apenas aquece o tom.
    FLinearColor Accent;
    switch (FMath::Clamp(Level, 1, 5))
    {
    case 1: Accent = FLinearColor(0.48f, 0.66f, 0.72f); break;
    case 2: Accent = FLinearColor(0.18f, 0.82f, 0.74f); break;
    case 3: Accent = FLinearColor(0.98f, 0.78f, 0.28f); break;
    case 4: Accent = FLinearColor(1.00f, 0.55f, 0.18f); break;
    default: Accent = FLinearColor(1.00f, 0.88f, 0.46f); break;
    }
    if (!bEnemy) return Accent;

    constexpr float EnemyBlend = 0.34f;
    return FLinearColor(
        FMath::Lerp(Accent.R, 1.0f, EnemyBlend),
        FMath::Lerp(Accent.G, 0.30f, EnemyBlend),
        FMath::Lerp(Accent.B, 0.24f, EnemyBlend),
        Accent.A);
}

FText UNSUnitVisualWidget::BuildEvolutionBadgeText(const int32 Level)
{
    return FText::Format(NSLOCTEXT("NSVisual", "UnitEvolutionBadge", "NV{0}"),
        FText::AsNumber(FMath::Clamp(Level, 1, 5)));
}

void UNSUnitVisualWidget::RefreshEvolutionPresentation()
{
    const FLinearColor Accent = ResolveEvolutionAccent(CurrentUnitLevel, bIsEnemy);
    if (EvolutionBadge)
    {
        EvolutionBadge->SetBrushColor(FLinearColor(0.035f, 0.055f, 0.075f, 0.90f));
    }
    if (EvolutionBadgeAccent)
    {
        EvolutionBadgeAccent->SetBrushColor(FLinearColor(Accent.R, Accent.G, Accent.B, 0.96f));
    }
    if (EvolutionBadgeText)
    {
        EvolutionBadgeText->SetText(BuildEvolutionBadgeText(CurrentUnitLevel));
        EvolutionBadgeText->SetColorAndOpacity(FSlateColor(Accent));
    }
}

void UNSUnitVisualWidget::SetVitals(const float HealthRatio, const float ShieldRatio)
{
    LastShieldRatio = FMath::Clamp(ShieldRatio, 0.0f, 1.0f);
    if (HealthBar)
    {
        HealthBar->SetPercent(FMath::Clamp(HealthRatio, 0.0f, 1.0f));
        const FLinearColor Color = HealthRatio > 0.55f
            ? FLinearColor(0.16f, 0.84f, 0.32f)
            : (HealthRatio > 0.25f ? FLinearColor(0.95f, 0.65f, 0.12f)
                : FLinearColor(0.92f, 0.16f, 0.10f));
        HealthBar->SetFillColorAndOpacity(Color);
    }
    if (ShieldBar)
    {
        ShieldBar->SetPercent(LastShieldRatio);
    }
    RefreshOverlayVisibility();
}

void UNSUnitVisualWidget::SetFacingRight(const bool bNewFacingRight)
{
    bFacingRight = bNewFacingRight;
}

void UNSUnitVisualWidget::SetSelected(const bool bNewSelected)
{
    bSelected = bNewSelected;
    if (TargetRing) TargetRing->SetVisibility(bNewSelected &&
        CurrentAnimation != ENSVisualAnimation::Death
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UNSUnitVisualWidget::SetStatuses(const bool bRooted, const bool bSlowed, const bool bBuffed,
    const int32 SynergyCount)
{
    FString Label;
    if (bRooted) Label += TEXT("◈ PRESO  ");
    if (bSlowed) Label += TEXT("▼ LENTO  ");
    if (bBuffed) Label += TEXT("▲ BUFF");
    const int32 ExistingStatusCount = static_cast<int32>(bRooted) +
        static_cast<int32>(bSlowed) + static_cast<int32>(bBuffed);
    if (ExistingStatusCount < 3 && SynergyCount > 0)
        Label += FString::Printf(TEXT(" SINERGIA x%d"), SynergyCount);
    if (StatusText)
    {
        StatusText->SetText(FText::FromString(Label));
        bStatusVisible = !Label.IsEmpty();
    }
    RefreshOverlayVisibility();
}

void UNSUnitVisualWidget::SetAnimation(const ENSVisualAnimation Animation, const float DeltaSeconds)
{
    if (!CharacterImage) return;
    const bool bPreserveInitialIdle = bAwaitingInitialIdlePresentation &&
        Animation == ENSVisualAnimation::Idle && CurrentAnimation == ENSVisualAnimation::Idle;
    if (bPreserveInitialIdle)
    {
        // Configure ja aplicou SpawnRegion (o retrato derivado de Idle_0).
        // Consuma a guarda sem avancar tempo/fase nesta primeira apresentaÃ§Ã£o.
        // A proxima chamada retoma o offset determinÃ­stico normal, portanto as
        // animaÃ§Ãµes posteriores e a dessicronizaÃ§Ã£o entre soldados permanecem.
        bAwaitingInitialIdlePresentation = false;
        CurrentFrame = 0;
    }
    else
    {
        bAwaitingInitialIdlePresentation = false;
        if (Animation != CurrentAnimation)
        {
            CurrentAnimation = Animation;
            AnimationTime = 0.0f;
        }
        AnimationTime += DeltaSeconds;
    }

    const TArray<FNSVisualRegion>* Sequence = nullptr;
    float FramesPerSecond = 1.0f;
    if (CurrentAnimation == ENSVisualAnimation::Walk && Frames.HasRealWalk())
    {
        Sequence = &Frames.WalkFrames;
        FramesPerSecond = Frames.WalkFramesPerSecond;
    }
    else if (Frames.HasRealIdle())
    {
        Sequence = &Frames.IdleFrames;
        FramesPerSecond = Frames.IdleFramesPerSecond;
    }
    if (!bPreserveInitialIdle && Sequence && !Sequence->IsEmpty())
    {
        const int32 Frame = FMath::FloorToInt(
            (AnimationTime + AnimationPhaseOffset) * FramesPerSecond) % Sequence->Num();
        if (Frame != CurrentFrame)
        {
            NSVisualBrush::ApplyRegion(CharacterImage, (*Sequence)[Frame]);
            CurrentRegion = (*Sequence)[Frame];
            CurrentFrame = Frame;
        }
    }

    FVector2D Translation(0.0f, 0.0f);
    const float FacingSign = bFacingRight ? 1.0f : -1.0f;
    float PromotionPulseScale = 1.0f;
    if (EvolutionPulseRemaining > 0.0f)
    {
        constexpr float EvolutionPulseDuration = 0.82f;
        const float Progress = 1.0f - FMath::Clamp(
            EvolutionPulseRemaining / EvolutionPulseDuration, 0.0f, 1.0f);
        PromotionPulseScale += FMath::Sin(Progress * PI) * 0.085f;
        EvolutionPulseRemaining = FMath::Max(0.0f,
            EvolutionPulseRemaining - FMath::Max(DeltaSeconds, 0.0f));
    }
    const float FinalEvolutionScale = EvolutionScaleMultiplier * PromotionPulseScale;
    FVector2D Scale(FacingSign * PresentationProfile.BoardScale.X * FinalEvolutionScale,
        PresentationProfile.BoardScale.Y * FinalEvolutionScale);
    float Angle = 0.0f;
    float Opacity = 1.0f;
    switch (CurrentAnimation)
    {
    case ENSVisualAnimation::Idle:
        break;
    case ENSVisualAnimation::Walk:
        break;
    case ENSVisualAnimation::Attack:
        Translation.X = FacingSign *
            FMath::Sin(FMath::Min(AnimationTime / 0.22f, 1.0f) * PI) * 13.0f;
        Scale.Y *= 0.94f;
        break;
    case ENSVisualAnimation::Hit:
        Translation.X = FMath::Sin(AnimationTime * 48.0f) * 4.0f;
        Scale.Y *= 0.92f;
        CharacterImage->SetColorAndOpacity(FLinearColor(1.0f, 0.28f, 0.22f));
        break;
    case ENSVisualAnimation::Death:
    {
        // A rotação antiga deixava pedaços do corpo recortados no topo do widget
        // e mantinha pilhas de cadáveres durante todo o round. A morte agora é uma
        // dissipação limpa, dentro dos limites do sprite, e some por completo.
        const float Progress = FMath::Clamp(AnimationTime / 0.70f, 0.0f, 1.0f);
        Translation.Y = 12.0f * Progress;
        Scale.X = FacingSign * PresentationProfile.BoardScale.X * FinalEvolutionScale *
            (1.0f - Progress * 0.10f);
        Scale.Y = PresentationProfile.BoardScale.Y * FinalEvolutionScale *
            (1.0f - Progress * 0.10f);
        Opacity = 1.0f - FMath::SmoothStep(0.05f, 0.70f, AnimationTime);
        break;
    }
    }
    if (CurrentAnimation != ENSVisualAnimation::Hit)
    {
        CharacterImage->SetColorAndOpacity(bIsEnemy
            ? FLinearColor(1.0f, 0.58f, 0.52f, Opacity)
            : FLinearColor(1.0f, 1.0f, 1.0f, Opacity));
    }
    FWidgetTransform Transform;
    Transform.Translation = Translation;
    Transform.Scale = Scale;
    Transform.Angle = Angle;
    CharacterImage->SetRenderTransformPivot(PresentationProfile.BoardPivot);
    CharacterImage->SetRenderTransform(Transform);
    RefreshBoundsDebugOverlay(Transform);
    RefreshOverlayVisibility();

    if (FloatingTime > 0.0f && FloatingText)
    {
        FloatingTime = FMath::Max(0.0f, FloatingTime - DeltaSeconds);
        FWidgetTransform TextTransform;
        TextTransform.Translation.Y = -24.0f * (1.0f - FloatingTime / 0.9f);
        FloatingText->SetRenderTransform(TextTransform);
        FloatingText->SetRenderOpacity(FMath::Clamp(FloatingTime / 0.28f, 0.0f, 1.0f));
        if (FloatingTime <= 0.0f) FloatingText->SetVisibility(ESlateVisibility::Collapsed);
    }
}

FString UNSUnitVisualWidget::BuildSpriteArtifactDiagnostic() const
{
    const UTexture2D* Texture = CurrentRegion.Texture;
    const FVector2D TextureSize(Texture ? Texture->GetSizeX() : 0,
        Texture ? Texture->GetSizeY() : 0);
    const FVector2D SourceMin(CurrentRegion.UVMin.X * TextureSize.X,
        CurrentRegion.UVMin.Y * TextureSize.Y);
    const FVector2D SourceMax(CurrentRegion.UVMax.X * TextureSize.X,
        CurrentRegion.UVMax.Y * TextureSize.Y);
    const FWidgetTransform Transform = CharacterImage
        ? CharacterImage->GetRenderTransform() : FWidgetTransform();
    int32 VisibleChildren = 0;
    const int32 ChildCount = RootCanvas ? RootCanvas->GetChildrenCount() : 0;
    for (int32 Index = 0; RootCanvas && Index < ChildCount; ++Index)
    {
        const UWidget* Child = RootCanvas->GetChildAt(Index);
        VisibleChildren += Child && Child->GetVisibility() != ESlateVisibility::Collapsed;
    }
    return FString::Printf(
        TEXT("Texture=%s Presentation=UMGAtlasRegion Identity=%s Canonical=%s Mode=%d Level=%d EvolutionScale=%.3f Frame=%d SourceRect=(%.0f,%.0f)-(%.0f,%.0f) TextureSize=%.0fx%.0f Pivot=(%.2f,%.2f) Scale=(%.2f,%.2f) Direction=%s Material=SlateTextureBrush WidgetChildren=%d VisibleChildren=%d BodyVisible=%s"),
        Texture ? *Texture->GetName() : TEXT("None"),
        *PresentationProfile.VisualId.ToString(),
        *PresentationProfile.CanonicalVisualId.ToString(),
        static_cast<int32>(PresentationProfile.IdentityMode), CurrentUnitLevel,
        EvolutionScaleMultiplier, CurrentFrame,
        SourceMin.X, SourceMin.Y, SourceMax.X, SourceMax.Y,
        TextureSize.X, TextureSize.Y, PresentationProfile.BoardPivot.X,
        PresentationProfile.BoardPivot.Y, Transform.Scale.X, Transform.Scale.Y,
        bFacingRight ? TEXT("Right") : TEXT("Left"), ChildCount, VisibleChildren,
        CharacterImage && CharacterImage->GetVisibility() != ESlateVisibility::Collapsed
            ? TEXT("true") : TEXT("false"));
}

void UNSUnitVisualWidget::SetSpriteArtifactDebugVisibility(const bool bBody,
    const bool bBars, const bool bIcons)
{
    if (CharacterImage) CharacterImage->SetVisibility(bBody
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (!bBars)
    {
        if (HealthBar) HealthBar->SetVisibility(ESlateVisibility::Collapsed);
        if (ShieldBar) ShieldBar->SetVisibility(ESlateVisibility::Collapsed);
    }
    if (!bIcons)
    {
        if (StatusText) StatusText->SetVisibility(ESlateVisibility::Collapsed);
        if (LevelRoleText) LevelRoleText->SetVisibility(ESlateVisibility::Collapsed);
    }
}

void UNSUnitVisualWidget::ShowFloatingText(const FText& Text, const FLinearColor& Color,
    const bool bCritical)
{
    if (!FloatingText) return;
    FloatingText->SetText(Text);
    FloatingText->SetColorAndOpacity(FSlateColor(Color));
    FloatingText->SetRenderScale(bCritical ? FVector2D(1.35f, 1.35f) : FVector2D(1.0f, 1.0f));
    FloatingText->SetVisibility(ESlateVisibility::HitTestInvisible);
    FloatingTime = 0.9f;
}

bool UNSUnitVisualWidget::IsUsingSafeStaticFallback() const
{
    return StaticRegion.IsValid() && CurrentFrame == INDEX_NONE &&
        !Frames.HasRealIdle() && !Frames.HasRealWalk();
}

bool UNSUnitVisualWidget::AreOverlayTransformsUnmirrored() const
{
    const auto IsUnmirrored = [](const UWidget* Widget)
    {
        return Widget && Widget->GetRenderTransform().Scale.X >= 0.0f;
    };
    return IsUnmirrored(HealthBar) && IsUnmirrored(ShieldBar) &&
        IsUnmirrored(StatusText);
}

bool UNSUnitVisualWidget::IsEvolutionPresentationActive() const
{
    const bool bVisible = !bIsSoldier && CurrentAnimation != ENSVisualAnimation::Death;
    return CurrentUnitLevel >= 1 && CurrentUnitLevel <= 5 &&
        FMath::IsNearlyEqual(EvolutionScaleMultiplier,
            ResolveEvolutionScaleMultiplier(CurrentUnitLevel)) &&
        EvolutionBadge && EvolutionBadgeAccent && EvolutionBadgeText &&
        (EvolutionBadge->GetVisibility() == (bVisible
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed)) &&
        (EvolutionBadgeAccent->GetVisibility() == (bVisible
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed)) &&
        (EvolutionBadgeText->GetVisibility() == (bVisible
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed));
}

void UNSUnitVisualWidget::RefreshOverlayVisibility()
{
    const bool bDead = CurrentAnimation == ENSVisualAnimation::Death;
    if (HealthBar) HealthBar->SetVisibility(bDead
        ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    if (ShieldBar) ShieldBar->SetVisibility(!bDead && LastShieldRatio > KINDA_SMALL_NUMBER
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (LevelRoleText) LevelRoleText->SetVisibility(ESlateVisibility::Collapsed);
    const ESlateVisibility EvolutionVisibility = !bDead && !bIsSoldier
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
    if (EvolutionBadge) EvolutionBadge->SetVisibility(EvolutionVisibility);
    if (EvolutionBadgeAccent) EvolutionBadgeAccent->SetVisibility(EvolutionVisibility);
    if (EvolutionBadgeText) EvolutionBadgeText->SetVisibility(EvolutionVisibility);
    if (StatusText) StatusText->SetVisibility(!bDead && bStatusVisible
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (TargetRing) TargetRing->SetVisibility(!bDead && bSelected
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UNSUnitVisualWidget::RefreshBoundsDebugOverlay(const FWidgetTransform& SpriteTransform)
{
#if !UE_BUILD_SHIPPING
    if (!BoundsDebugOverlay) return;

    BoundsDebugOverlay->SetRenderTransformPivot(PresentationProfile.BoardPivot);
    BoundsDebugOverlay->SetRenderTransform(SpriteTransform);

    constexpr float SpriteSize = 150.0f;
    constexpr float PivotHalfExtent = 5.5f;
    const FVector2D PivotPosition(
        PresentationProfile.BoardPivot.X * SpriteSize,
        PresentationProfile.BoardPivot.Y * SpriteSize);
    if (BoundsDebugPivotHorizontal)
    {
        if (UCanvasPanelSlot* PivotSlot = Cast<UCanvasPanelSlot>(
            BoundsDebugPivotHorizontal->Slot))
        {
            PivotSlot->SetPosition(PivotPosition - FVector2D(PivotHalfExtent, 0.75f));
        }
    }
    if (BoundsDebugPivotVertical)
    {
        if (UCanvasPanelSlot* PivotSlot = Cast<UCanvasPanelSlot>(
            BoundsDebugPivotVertical->Slot))
        {
            PivotSlot->SetPosition(PivotPosition - FVector2D(0.75f, PivotHalfExtent));
        }
    }
#endif
}

bool UNSUnitVisualWidget::AreDeathOverlaysHidden() const
{
    if (CurrentAnimation != ENSVisualAnimation::Death) return false;
    const auto Hidden = [](const UWidget* Widget)
    {
        return Widget && Widget->GetVisibility() == ESlateVisibility::Collapsed;
    };
    return Hidden(HealthBar) && Hidden(ShieldBar) && Hidden(LevelRoleText) &&
        Hidden(EvolutionBadge) && Hidden(EvolutionBadgeAccent) && Hidden(EvolutionBadgeText) &&
        Hidden(StatusText) && Hidden(TargetRing);
}

bool UNSUnitVisualWidget::IsDeathSpriteFullyFaded() const
{
    return CurrentAnimation == ENSVisualAnimation::Death && CharacterImage &&
        CharacterImage->GetColorAndOpacity().A <= KINDA_SMALL_NUMBER;
}

bool UNSUnitVisualWidget::AreLivingCoreOverlaysVisible() const
{
    return CurrentAnimation != ENSVisualAnimation::Death && HealthBar &&
        HealthBar->GetVisibility() == ESlateVisibility::HitTestInvisible &&
        IsEvolutionPresentationActive();
}
