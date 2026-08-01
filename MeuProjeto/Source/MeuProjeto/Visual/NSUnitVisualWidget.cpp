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

    ChampionText = NSUnitWidget::AddToCanvas<UTextBlock>(WidgetTree, RootCanvas, TEXT("Champion"),
        FVector2D(60.0f, 14.0f), FVector2D(40.0f, 28.0f), 8);
    ChampionText->SetText(FText::FromString(TEXT("★")));
    ChampionText->SetJustification(ETextJustify::Center);
    ChampionText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.76f, 0.12f)));
    ChampionText->SetShadowOffset(FVector2D(1.0f, 1.0f));
    ChampionText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 15));
    ChampionText->SetVisibility(ESlateVisibility::Collapsed);
}

void UNSUnitVisualWidget::Configure(const FNSVisualRegion& Region,
    const FNSUnitAnimationSet& AnimationSet, const bool bEnemy,
    const FText& RoleLabel, const int32 Level, const bool bSoldier,
    const float PhaseOffset)
{
    bIsEnemy = bEnemy;
    bIsSoldier = bSoldier;
    StaticRegion = Region;
    CurrentRegion = Region;
    Frames = AnimationSet;
    AnimationPhaseOffset = FMath::Frac(FMath::Abs(PhaseOffset));
    CurrentFrame = INDEX_NONE;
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
    if (LevelRoleText)
    {
        LevelRoleText->SetVisibility(bSoldier
            ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
        if (!bSoldier)
        {
            LevelRoleText->SetText(FText::Format(
                NSLOCTEXT("NSVisual", "UnitLevelCompact", "NV{0}"),
                FText::AsNumber(Level)));
        }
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

void UNSUnitVisualWidget::SetChampion(const bool bChampion)
{
    bChampionVisible = bChampion;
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
    const int32 SynergyCount, const bool bInvasionMomentum)
{
    FString Label;
    if (bRooted) Label += TEXT("◈ PRESO  ");
    if (bSlowed) Label += TEXT("▼ LENTO  ");
    if (bBuffed) Label += TEXT("▲ BUFF");
    const int32 ExistingStatusCount = static_cast<int32>(bRooted) +
        static_cast<int32>(bSlowed) + static_cast<int32>(bBuffed);
    if (ExistingStatusCount < 3 && bInvasionMomentum) Label += TEXT(" MOMENTO ");
    if (ExistingStatusCount + static_cast<int32>(bInvasionMomentum) < 3 && SynergyCount > 0)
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
    if (Animation != CurrentAnimation)
    {
        CurrentAnimation = Animation;
        AnimationTime = 0.0f;
    }
    AnimationTime += DeltaSeconds;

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
    if (Sequence && !Sequence->IsEmpty())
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
    FVector2D Scale(FacingSign, 1.0f);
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
        Scale.Y = 0.94f;
        break;
    case ENSVisualAnimation::Hit:
        Translation.X = FMath::Sin(AnimationTime * 48.0f) * 4.0f;
        Scale.Y = 0.92f;
        CharacterImage->SetColorAndOpacity(FLinearColor(1.0f, 0.28f, 0.22f));
        break;
    case ENSVisualAnimation::Death:
    {
        // A rotação antiga deixava pedaços do corpo recortados no topo do widget
        // e mantinha pilhas de cadáveres durante todo o round. A morte agora é uma
        // dissipação limpa, dentro dos limites do sprite, e some por completo.
        const float Progress = FMath::Clamp(AnimationTime / 0.70f, 0.0f, 1.0f);
        Translation.Y = 12.0f * Progress;
        Scale.X = FacingSign * (1.0f - Progress * 0.10f);
        Scale.Y = 1.0f - Progress * 0.10f;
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
    CharacterImage->SetRenderTransformPivot(FVector2D(0.5f, 0.72f));
    CharacterImage->SetRenderTransform(Transform);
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
        TEXT("Texture=%s Presentation=UMGAtlasRegion Frame=%d SourceRect=(%.0f,%.0f)-(%.0f,%.0f) TextureSize=%.0fx%.0f Pivot=(0.50,0.72) Scale=(%.2f,%.2f) Direction=%s Material=SlateTextureBrush WidgetChildren=%d VisibleChildren=%d BodyVisible=%s"),
        Texture ? *Texture->GetName() : TEXT("None"), CurrentFrame,
        SourceMin.X, SourceMin.Y, SourceMax.X, SourceMax.Y,
        TextureSize.X, TextureSize.Y, Transform.Scale.X, Transform.Scale.Y,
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
        if (ChampionText) ChampionText->SetVisibility(ESlateVisibility::Collapsed);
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
        IsUnmirrored(ChampionText) && IsUnmirrored(StatusText);
}

void UNSUnitVisualWidget::RefreshOverlayVisibility()
{
    const bool bDead = CurrentAnimation == ENSVisualAnimation::Death;
    if (HealthBar) HealthBar->SetVisibility(bDead
        ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    if (ShieldBar) ShieldBar->SetVisibility(!bDead && LastShieldRatio > KINDA_SMALL_NUMBER
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (LevelRoleText) LevelRoleText->SetVisibility(!bDead && !bIsSoldier
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (StatusText) StatusText->SetVisibility(!bDead && bStatusVisible
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (ChampionText) ChampionText->SetVisibility(!bDead && bChampionVisible
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (TargetRing) TargetRing->SetVisibility(!bDead && bSelected
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

bool UNSUnitVisualWidget::AreDeathOverlaysHidden() const
{
    if (CurrentAnimation != ENSVisualAnimation::Death) return false;
    const auto Hidden = [](const UWidget* Widget)
    {
        return Widget && Widget->GetVisibility() == ESlateVisibility::Collapsed;
    };
    return Hidden(HealthBar) && Hidden(ShieldBar) && Hidden(LevelRoleText) &&
        Hidden(StatusText) && Hidden(ChampionText) && Hidden(TargetRing);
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
        LevelRoleText && (bIsSoldier ||
            LevelRoleText->GetVisibility() == ESlateVisibility::HitTestInvisible);
}
