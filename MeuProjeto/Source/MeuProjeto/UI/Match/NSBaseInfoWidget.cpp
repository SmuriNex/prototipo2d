#include "UI/Match/NSBaseInfoWidget.h"

#include "Base/NSBaseProgressionComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Core/NSBoardPlayerState.h"
#include "UI/Style/NSUIStyle.h"

namespace NSBaseInfoPrivate
{
    template <typename T>
    T* Add(UWidgetTree* Tree, UCanvasPanel* Canvas, const FName Name, const int32 ZOrder = 0)
    {
        T* Widget = Tree->ConstructWidget<T>(T::StaticClass(), Name);
        UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
        Slot->SetZOrder(ZOrder);
        return Widget;
    }

    void Place(UWidget* Widget, const FVector2D& Position, const FVector2D& Size)
    {
        if (!Widget) return;
        if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Widget->Slot))
        {
            CanvasSlot->SetPosition(Position);
            CanvasSlot->SetSize(Size);
        }
    }
}

void UNSBaseInfoWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    BuildVisualTree();
}

void UNSBaseInfoWidget::BuildVisualTree()
{
    if (!WidgetTree || WidgetTree->RootWidget) return;
    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("BaseInfoRoot"));
    RootCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    WidgetTree->RootWidget = RootCanvas;
    Background = NSBaseInfoPrivate::Add<UBorder>(WidgetTree, RootCanvas, TEXT("BaseInfoBackground"));
    Background->SetVisibility(ESlateVisibility::HitTestInvisible);
    HeaderBand = NSBaseInfoPrivate::Add<UBorder>(WidgetTree, RootCanvas, TEXT("BaseInfoHeaderBand"), 1);
    HeaderBand->SetVisibility(ESlateVisibility::HitTestInvisible);
    Title = NSBaseInfoPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("BaseInfoTitle"), 2);
    LevelText = NSBaseInfoPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("BaseInfoLevel"), 2);
    ForceText = NSBaseInfoPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("BaseInfoForce"), 2);
    RarityText = NSBaseInfoPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("BaseInfoRarity"), 2);
    UpgradeText = NSBaseInfoPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("BaseInfoUpgrade"), 2);
    HintText = NSBaseInfoPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("BaseInfoHint"), 2);
    for (UTextBlock* Text : { Title.Get(), LevelText.Get(), ForceText.Get(), RarityText.Get(), UpgradeText.Get(), HintText.Get() })
    {
        Text->SetVisibility(ESlateVisibility::HitTestInvisible);
        Text->SetAutoWrapText(true);
    }
    SetVisibility(ESlateVisibility::Collapsed);
}

void UNSBaseInfoWidget::RefreshFromComponents(const FNSBoardScreenLayout& Layout,
    const UNSBaseProgressionComponent* Base, const ANSBoardPlayerState* PlayerState,
    FNSBaseInfoData PresentationData)
{
    if (Base)
    {
        PresentationData.Level = Base->GetLevel();
        PresentationData.SoldierCount = Base->GetSoldierCount();
        PresentationData.SoldierMultiplier = Base->GetSoldierStatMultiplier();
        PresentationData.UpgradeCost = Base->GetNextUpgradeCost();
    }
    if (PlayerState) PresentationData.Gold = PlayerState->GetGold();
    Refresh(Layout, PresentationData);
}

void UNSBaseInfoWidget::Refresh(const FNSBoardScreenLayout& Layout, const FNSBaseInfoData& Data)
{
    if (!RootCanvas) BuildVisualTree();
    if (!RootCanvas) return;

    if (LastLevel != INDEX_NONE && Data.Level > LastLevel) LevelPulseRemaining = 0.78f;
    LastLevel = Data.Level;
    const bool bShow = Data.bVisible || Data.bHovered || Data.bConfirmationPending || LevelPulseRemaining > 0.0f;
    SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (!bShow) return;

    const FBox2D TooltipBox = CalculateTooltipBox(Layout);
    PlaceSelf(TooltipBox);
    const FVector2D Size = TooltipBox.GetSize();
    const float Scale = Layout.PixelScale;
    const float InnerPadding = 8.0f * Scale;
    const float HeaderHeight = 27.0f * Scale;
    NSBaseInfoPrivate::Place(Background, FVector2D::ZeroVector, Size);
    NSBaseInfoPrivate::Place(HeaderBand, FVector2D::ZeroVector, FVector2D(Size.X, HeaderHeight));
    NSBaseInfoPrivate::Place(Title, FVector2D(InnerPadding, 3.0f * Scale), FVector2D(Size.X - InnerPadding * 2.0f, HeaderHeight - 2.0f * Scale));
    const float LineHeight = 20.0f * Scale;
    NSBaseInfoPrivate::Place(LevelText, FVector2D(InnerPadding, HeaderHeight + 5.0f * Scale), FVector2D(Size.X - InnerPadding * 2.0f, LineHeight));
    NSBaseInfoPrivate::Place(ForceText, FVector2D(InnerPadding, HeaderHeight + 5.0f * Scale + LineHeight), FVector2D(Size.X - InnerPadding * 2.0f, LineHeight));
    NSBaseInfoPrivate::Place(RarityText, FVector2D(InnerPadding, HeaderHeight + 5.0f * Scale + LineHeight * 2.0f), FVector2D(Size.X - InnerPadding * 2.0f, LineHeight * 1.25f));
    NSBaseInfoPrivate::Place(UpgradeText, FVector2D(InnerPadding, Size.Y - 42.0f * Scale), FVector2D(Size.X - InnerPadding * 2.0f, 19.0f * Scale));
    NSBaseInfoPrivate::Place(HintText, FVector2D(InnerPadding, Size.Y - 22.0f * Scale), FVector2D(Size.X - InnerPadding * 2.0f, 17.0f * Scale));

    const FLinearColor Accent = Data.Accent.A <= KINDA_SMALL_NUMBER ? FNSUIStyle::Gold() : Data.Accent;
    const FLinearColor Fill(Accent.R * (Data.bHovered ? 0.18f : 0.10f), Accent.G * (Data.bHovered ? 0.18f : 0.10f),
        Accent.B * (Data.bHovered ? 0.18f : 0.10f), 0.985f);
    Background->SetBrush(FNSUIStyle::MakePanelBrush(Fill, 8.0f, Accent, Data.bHovered ? 1.8f : 1.1f));
    HeaderBand->SetBrush(FNSUIStyle::MakePanelBrush(FLinearColor(Accent.R * 0.26f, Accent.G * 0.26f,
        Accent.B * 0.26f, 0.99f), 7.0f));
    const bool bHasRarity = Data.CommonWeight > 0.0f || Data.UncommonWeight > 0.0f ||
        Data.RareWeight > 0.0f || Data.EpicWeight > 0.0f;
    Title->SetText(FText::FromString(FString::Printf(TEXT("BASE  •  %s"), *Data.DisplayName.ToUpper())));
    LevelText->SetText(FText::FromString(FString::Printf(TEXT("NÍVEL %d"), FMath::Max(1, Data.Level))));
    ForceText->SetText(FText::FromString(FString::Printf(TEXT("%d SOLDADOS  •  FORÇA x%.2f"),
        FMath::Max(0, Data.SoldierCount), FMath::Max(0.0f, Data.SoldierMultiplier))));
    RarityText->SetText(FText::FromString(bHasRarity ? FString::Printf(
        TEXT("RECRUTAMENTO  C %.0f%%  I %.0f%%  R %.0f%%"), Data.CommonWeight,
        Data.UncommonWeight, Data.RareWeight) : TEXT("RECRUTAMENTO: DISTRIBUIÇÃO ATUAL DA BASE")));
    FString Upgrade = Data.bReadOnly ? TEXT("VISUALIZAÇÃO: BASE DO ADVERSÁRIO")
        : (Data.UpgradeCost < 0 ? TEXT("NÍVEL MÁXIMO")
            : (Data.Gold >= Data.UpgradeCost ? FString::Printf(TEXT("MELHORAR  •  %d OURO"), Data.UpgradeCost)
                : FString::Printf(TEXT("MELHORAR  •  FALTAM %d OURO"), Data.UpgradeCost - Data.Gold)));
    UpgradeText->SetText(FText::FromString(Upgrade));
    const FString Hint = Data.bConfirmationPending ? TEXT("CLIQUE NOVAMENTE PARA CONFIRMAR")
        : (!Data.ContextNote.IsEmpty() ? Data.ContextNote : (Data.bReadOnly ? TEXT("SOMENTE LEITURA") : TEXT("PASSE O MOUSE PARA CONSULTAR")));
    HintText->SetText(FText::FromString(Hint));
    FNSUIStyle::SetTextStyle(Title, FMath::RoundToInt(FNSUIStyle::ScaledFont(9.5f, Scale)), FNSUIStyle::Text(), ETextJustify::Left);
    FNSUIStyle::SetTextStyle(LevelText, FMath::RoundToInt(FNSUIStyle::ScaledFont(12.0f, Scale)), Accent, ETextJustify::Left);
    FNSUIStyle::SetTextStyle(ForceText, FMath::RoundToInt(FNSUIStyle::ScaledFont(9.0f, Scale)), FNSUIStyle::Text(), ETextJustify::Left);
    FNSUIStyle::SetTextStyle(RarityText, FMath::RoundToInt(FNSUIStyle::ScaledFont(8.0f, Scale)), FNSUIStyle::MutedText(), ETextJustify::Left);
    const bool bCanPayUpgrade = !Data.bReadOnly && Data.UpgradeCost >= 0 && Data.Gold >= Data.UpgradeCost;
    FNSUIStyle::SetTextStyle(UpgradeText, FMath::RoundToInt(FNSUIStyle::ScaledFont(9.0f, Scale)),
        Data.bReadOnly || Data.UpgradeCost < 0 ? FNSUIStyle::MutedText()
            : (bCanPayUpgrade ? FNSUIStyle::Gold() : FNSUIStyle::Warning()), ETextJustify::Left);
    FNSUIStyle::SetTextStyle(HintText, FMath::RoundToInt(FNSUIStyle::ScaledFont(8.0f, Scale)),
        Data.bConfirmationPending ? FNSUIStyle::Success() : FNSUIStyle::MutedText(), ETextJustify::Left);
    RenderedText = FString::Printf(TEXT("%s | NÍVEL %d | %d SOLDADOS | FORÇA x%.2f | %s"),
        *Data.DisplayName, Data.Level, Data.SoldierCount, Data.SoldierMultiplier, *Upgrade);
}

FBox2D UNSBaseInfoWidget::CalculateTooltipBox(const FNSBoardScreenLayout& Layout) const
{
    const float Scale = Layout.PixelScale;
    const float Width = FMath::Clamp(Layout.ArenaBox.GetSize().X * 0.225f, 230.0f * Scale, 326.0f * Scale);
    const float Height = 149.0f * Scale;
    const float Gap = 9.0f * Scale;
    float X = Layout.BaseBox.Max.X + Gap;
    if (X + Width > Layout.ArenaBox.Max.X - Gap) X = Layout.BaseBox.Min.X - Gap - Width;
    X = FMath::Clamp(X, Layout.ArenaBox.Min.X + Gap, Layout.ArenaBox.Max.X - Width - Gap);
    const float Y = FMath::Clamp(Layout.BaseBox.Min.Y + Layout.BaseBox.GetSize().Y * 0.5f - Height * 0.5f,
        Layout.ArenaBox.Min.Y + Gap, Layout.ArenaBox.Max.Y - Height - Gap);
    return FBox2D(FVector2D(X, Y), FVector2D(X + Width, Y + Height));
}

void UNSBaseInfoWidget::PlaceSelf(const FBox2D& Box)
{
    if (!Box.bIsValid) return;
    if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(this->Slot))
    {
        CanvasSlot->SetPosition(Box.Min);
        CanvasSlot->SetSize(Box.GetSize());
    }
}

void UNSBaseInfoWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
    LevelPulseRemaining = FMath::Max(0.0f, LevelPulseRemaining - InDeltaTime);
    const float Amount = LevelPulseRemaining > 0.0f
        ? FMath::Sin((1.0f - LevelPulseRemaining / 0.78f) * PI) * 0.07f : 0.0f;
    SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
    SetRenderScale(FVector2D(1.0f + Amount, 1.0f + Amount));
}
