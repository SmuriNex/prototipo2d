#include "UI/Strategy/NSDoctrineRouletteWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Styling/CoreStyle.h"
#include "UI/Strategy/NSDoctrineChoiceCardWidget.h"
#include "UI/Style/NSUIStyle.h"

namespace NSDoctrineRouletteUMG
{
    const FName Categories[] = {
        TEXT("vanguard"), TEXT("rearguard"), TEXT("legion"), TEXT("dispersion"),
        TEXT("elite"), TEXT("economy"), TEXT("base_development") };

    template <typename T>
    T* Add(UWidgetTree* Tree, UCanvasPanel* Canvas, const FName Name,
        const int32 Z = 0)
    {
        T* Widget = Tree->ConstructWidget<T>(T::StaticClass(), Name);
        Canvas->AddChildToCanvas(Widget)->SetZOrder(Z);
        return Widget;
    }
}

void UNSDoctrineRouletteWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;

    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("DoctrineRouletteRoot"));
    WidgetTree->RootWidget = RootCanvas;
    Backdrop = NSDoctrineRouletteUMG::Add<UBorder>(WidgetTree, RootCanvas, TEXT("DoctrineBackdrop"), 0);
    Backdrop->SetBrush(NSUIStyle::MakePanelBrush(FLinearColor(0.006f, 0.012f, 0.020f, 0.78f), 0.0f));
    Backdrop->SetVisibility(ESlateVisibility::Visible);
    Modal = NSDoctrineRouletteUMG::Add<UBorder>(WidgetTree, RootCanvas, TEXT("DoctrineModal"), 1);
    Modal->SetPadding(FMargin(12.0f));
    TitleText = NSDoctrineRouletteUMG::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("DoctrineTitle"), 3);
    InstructionText = NSDoctrineRouletteUMG::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("DoctrineInstruction"), 3);
    TimerText = NSDoctrineRouletteUMG::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("DoctrineTimer"), 3);
    StatusText = NSDoctrineRouletteUMG::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("DoctrineStatus"), 3);

    NSUIStyle::SetTextStyle(TitleText, 22, NSUIStyle::Gold(), ETextJustify::Center);
    NSUIStyle::SetTextStyle(InstructionText, 11, NSUIStyle::Text(), ETextJustify::Center);
    NSUIStyle::SetTextStyle(TimerText, 13, NSUIStyle::Teal(), ETextJustify::Right);
    NSUIStyle::SetTextStyle(StatusText, 10, NSUIStyle::MutedText(), ETextJustify::Center);
    TitleText->SetText(FText::FromString(TEXT("DOUTRINA DE GUERRA")));
    InstructionText->SetText(FText::FromString(TEXT("A roda revela a diretriz já definida para sua partida")));
    StatusText->SetAutoWrapText(true);

    WheelGroup = NSDoctrineRouletteUMG::Add<UCanvasPanel>(WidgetTree, RootCanvas, TEXT("DoctrineWheelGroup"), 3);
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(NSDoctrineRouletteUMG::Categories); ++Index)
    {
        UBorder* Slice = NSDoctrineRouletteUMG::Add<UBorder>(WidgetTree, WheelGroup,
            *FString::Printf(TEXT("DoctrineSlice%d"), Index), 1);
        Slice->SetPadding(FMargin(3.0f));
        UTextBlock* Label = NSDoctrineRouletteUMG::Add<UTextBlock>(WidgetTree, WheelGroup,
            *FString::Printf(TEXT("DoctrineSliceLabel%d"), Index), 2);
        NSUIStyle::SetTextStyle(Label, 8, NSUIStyle::Text(), ETextJustify::Center);
        Label->SetAutoWrapText(true);
        Label->SetText(FText::FromString(NSUIStyle::HumanizeCategory(NSDoctrineRouletteUMG::Categories[Index]).ToUpper()));
        SliceFrames.Add(Slice);
        SliceLabels.Add(Label);
    }
    WheelCenter = NSDoctrineRouletteUMG::Add<UBorder>(WidgetTree, WheelGroup, TEXT("DoctrineWheelCenter"), 4);
    WheelCenter->SetPadding(FMargin(8.0f));
    WheelCenterText = NSDoctrineRouletteUMG::Add<UTextBlock>(WidgetTree, WheelGroup, TEXT("DoctrineWheelCenterText"), 5);
    NSUIStyle::SetTextStyle(WheelCenterText, 12, NSUIStyle::Gold(), ETextJustify::Center);
    WheelCenterText->SetAutoWrapText(true);
    PointerText = NSDoctrineRouletteUMG::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("DoctrinePointer"), 6);
    NSUIStyle::SetTextStyle(PointerText, 20, NSUIStyle::Gold(), ETextJustify::Center);
    PointerText->SetText(FText::FromString(TEXT("▼")));

    for (int32 Index = 0; Index < 2; ++Index)
    {
        UNSDoctrineChoiceCardWidget* Card = NSDoctrineRouletteUMG::Add<UNSDoctrineChoiceCardWidget>(
            WidgetTree, RootCanvas, *FString::Printf(TEXT("DoctrineChoice%d"), Index), 8);
        Card->OnArmed.AddDynamic(this, &UNSDoctrineRouletteWidget::HandleChoiceArmed);
        Card->OnConfirmed.AddDynamic(this, &UNSDoctrineRouletteWidget::HandleChoiceConfirmed);
        ChoiceCards.Add(Card);
    }
    SetVisibility(ESlateVisibility::Collapsed);
}

void UNSDoctrineRouletteWidget::Refresh(const FNSBoardScreenLayout& Layout,
    const FNSDoctrinePlayerState& PlayerState, const TArray<FNSDoctrineDefinition>& Options,
    const float SecondsRemaining, const bool bCanChoose)
{
    const FName CategoryId = PlayerState.CategoryId;
    if (CategoryId.IsNone())
    {
        SetVisibility(ESlateVisibility::Collapsed);
        return;
    }
    SetVisibility(ESlateVisibility::Visible);
    if (RevealedCategoryId != CategoryId)
    {
        RevealedCategoryId = CategoryId;
        ArmedDoctrineId = NAME_None;
        StatusMessage.Empty();
        RevealElapsed = 0.0f;
    }

    const float Delta = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f;
    RevealElapsed = FMath::Min(RevealDuration, RevealElapsed + FMath::Max(0.0f, Delta));
    const float Scale = FMath::Max(0.85f, Layout.PixelScale);
    const float Progress = FMath::Clamp(RevealElapsed / RevealDuration, 0.0f, 1.0f);
    const bool bRevealComplete = Progress >= 1.0f;
    const float Margin = 24.0f * Scale;
    const FVector2D DesiredModalSize = bRevealComplete
        ? FVector2D(1080.0f, 600.0f) * Scale
        : FVector2D(760.0f, 520.0f) * Scale;
    const FVector2D MaximumModalSize(
        FMath::Max(1.0f, Layout.ViewWidth - Margin * 2.0f),
        FMath::Max(1.0f, Layout.ViewHeight - Margin * 2.0f));
    const FVector2D ModalSize(
        FMath::Min(DesiredModalSize.X, MaximumModalSize.X),
        FMath::Min(DesiredModalSize.Y, MaximumModalSize.Y));
    const FVector2D ModalOrigin((Layout.ViewWidth - ModalSize.X) * 0.5f,
        (Layout.ViewHeight - ModalSize.Y) * 0.5f);
    Place(Backdrop, FVector2D::ZeroVector, FVector2D(Layout.ViewWidth, Layout.ViewHeight));
    Modal->SetBrush(NSUIStyle::MakePanelBrush(NSUIStyle::Ink(), 14.0f, NSUIStyle::Teal(), 1.8f));
    Place(Modal, ModalOrigin, ModalSize);
    Place(TitleText, ModalOrigin + FVector2D(28.0f * Scale, 18.0f * Scale),
        FVector2D(ModalSize.X - 56.0f * Scale, 30.0f * Scale));
    Place(InstructionText, ModalOrigin + FVector2D(42.0f * Scale, 51.0f * Scale),
        FVector2D(ModalSize.X - 84.0f * Scale, 24.0f * Scale));
    Place(TimerText, ModalOrigin + FVector2D(ModalSize.X - 124.0f * Scale, 18.0f * Scale),
        FVector2D(92.0f * Scale, 25.0f * Scale));
    TimerText->SetText(FText::FromString(FString::Printf(TEXT("%02ds"),
        FMath::Max(0, FMath::CeilToInt(SecondsRemaining)))));
    TimerText->SetColorAndOpacity(FSlateColor(SecondsRemaining <= 5.0f ? NSUIStyle::Danger()
        : (SecondsRemaining <= 10.0f ? NSUIStyle::Warning() : NSUIStyle::Teal())));

    const float WheelSize = bRevealComplete
        ? FMath::Clamp(192.0f * Scale, 164.0f, 300.0f)
        : FMath::Clamp(ModalSize.Y * 0.60f, 280.0f * Scale, 360.0f * Scale);
    const float BodyTop = ModalOrigin.Y + 78.0f * Scale;
    const float BodyBottom = ModalOrigin.Y + ModalSize.Y - 52.0f * Scale;
    const float WheelY = bRevealComplete
        ? BodyTop
        : BodyTop + FMath::Max(0.0f, (BodyBottom - BodyTop - WheelSize) * 0.5f);
    const FVector2D WheelOrigin(ModalOrigin.X + (ModalSize.X - WheelSize) * 0.5f,
        WheelY);
    Place(WheelGroup, WheelOrigin, FVector2D(WheelSize, WheelSize));
    // Preserve a visible gutter between neighboring category labels. Long
    // Portuguese names such as RETAGUARDA otherwise overflow their slice and
    // visually merge with LEGIAO at the compact, post-reveal wheel size.
    const float Radius = WheelSize * 0.43f;
    const float SliceWidth = WheelSize * 0.32f;
    const float SliceHeight = WheelSize * 0.22f;
    const FVector2D Center(WheelSize * 0.5f, WheelSize * 0.5f);
    const int32 TargetIndex = FindCategoryIndex(CategoryId);
    const float Ease = 1.0f - FMath::Pow(1.0f - Progress, 3.0f);
    const float SliceAngleDegrees = 360.0f /
        static_cast<float>(UE_ARRAY_COUNT(NSDoctrineRouletteUMG::Categories));
    const float FinalAngle = -SliceAngleDegrees * TargetIndex;
    const float SpinAngleDegrees = (1080.0f + FinalAngle) * Ease;
    WheelGroup->SetRenderTransform(FWidgetTransform());
    for (int32 Index = 0; Index < SliceFrames.Num(); ++Index)
    {
        const float Angle = FMath::DegreesToRadians(
            -90.0f + Index * SliceAngleDegrees + SpinAngleDegrees);
        const FVector2D Position = Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius -
            FVector2D(SliceWidth * 0.5f, SliceHeight * 0.5f);
        const FName SliceCategory = NSDoctrineRouletteUMG::Categories[Index];
        const FLinearColor Color = NSUIStyle::CategoryColor(SliceCategory);
        const bool bWinner = Progress >= 1.0f && SliceCategory == CategoryId;
        SliceFrames[Index]->SetBrush(NSUIStyle::MakePanelBrush(
            FLinearColor(Color.R * (bWinner ? 0.34f : 0.16f), Color.G * (bWinner ? 0.34f : 0.16f),
                Color.B * (bWinner ? 0.34f : 0.16f), 1.0f), 7.0f, Color, bWinner ? 2.2f : 0.9f));
        SliceLabels[Index]->SetColorAndOpacity(FSlateColor(bWinner ? NSUIStyle::Gold() : NSUIStyle::Text()));
        NSUIStyle::SetTextStyle(SliceLabels[Index],
            FMath::RoundToInt(NSUIStyle::ScaledFont(bRevealComplete ? 8.0f : 9.0f, Scale)),
            bWinner ? NSUIStyle::Gold() : NSUIStyle::Text(), ETextJustify::Center);
        FWidgetTransform SliceRotation;
        SliceRotation.Angle = SpinAngleDegrees;
        SliceFrames[Index]->SetRenderTransform(SliceRotation);
        SliceFrames[Index]->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
        SliceLabels[Index]->SetRenderTransform(FWidgetTransform());
        SliceLabels[Index]->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
        Place(SliceFrames[Index], Position, FVector2D(SliceWidth, SliceHeight));
        Place(SliceLabels[Index], Position + FVector2D(4.0f, 4.0f), FVector2D(SliceWidth - 8.0f, SliceHeight - 8.0f));
    }
    WheelCenter->SetBrush(NSUIStyle::MakePanelBrush(NSUIStyle::Panel(), WheelSize * 0.5f,
        Progress >= 1.0f ? NSUIStyle::Gold() : NSUIStyle::Teal(), 1.4f));
    Place(WheelCenter, Center - FVector2D(WheelSize * 0.21f), FVector2D(WheelSize * 0.42f));
    WheelCenterText->SetText(FText::FromString(Progress >= 1.0f
        ? NSUIStyle::HumanizeCategory(CategoryId).ToUpper() : TEXT("REVELANDO")));
    WheelCenterText->SetRenderTransform(FWidgetTransform());
    WheelCenterText->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
    Place(WheelCenterText,
        Center - FVector2D(WheelSize * 0.19f, 10.0f * Scale),
        FVector2D(WheelSize * 0.38f, 20.0f * Scale));
    Place(PointerText, WheelOrigin + FVector2D(WheelSize * 0.5f - 15.0f, -11.0f), FVector2D(30.0f, 30.0f));

    const float CardsTop = WheelOrigin.Y + WheelSize + 22.0f * Scale;
    const float CardGap = 16.0f * Scale;
    const float CardWidth = (ModalSize.X - 62.0f * Scale - CardGap) * 0.5f;
    const float CardHeight = FMath::Max(172.0f * Scale, ModalOrigin.Y + ModalSize.Y - CardsTop - 50.0f * Scale);
    for (int32 Index = 0; Index < ChoiceCards.Num(); ++Index)
    {
        const FNSDoctrineDefinition* Definition = Options.IsValidIndex(Index) ? &Options[Index] : nullptr;
        ChoiceCards[Index]->Configure(Definition, bCanChoose && bRevealComplete,
            Definition && Definition->DoctrineId == ArmedDoctrineId, Scale);
        Place(ChoiceCards[Index], FVector2D(ModalOrigin.X + 31.0f * Scale + Index * (CardWidth + CardGap), CardsTop),
            FVector2D(CardWidth, CardHeight));
        ChoiceCards[Index]->SetVisibility(Definition && bRevealComplete
            ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    }
    const FString DefaultStatus = !bRevealComplete
        ? TEXT("A categoria foi definida pela semente da partida. Aguarde a revelacao.")
        : (bCanChoose ? TEXT("Primeiro clique destaca; o segundo confirma a sua Doutrina.")
            : TEXT("Doutrina registrada. Aguardando a transicao da partida."));
    StatusText->SetText(FText::FromString(StatusMessage.IsEmpty() ? DefaultStatus : StatusMessage));
    Place(StatusText, FVector2D(ModalOrigin.X + 35.0f * Scale, ModalOrigin.Y + ModalSize.Y - 34.0f * Scale),
        FVector2D(ModalSize.X - 70.0f * Scale, 20.0f * Scale));
}

void UNSDoctrineRouletteWidget::SetStatusMessage(const FString& InMessage)
{
    StatusMessage = InMessage;
}

void UNSDoctrineRouletteWidget::HandleChoiceArmed(const FName DoctrineId)
{
    ArmedDoctrineId = DoctrineId;
    StatusMessage = TEXT("Escolha destacada. Clique novamente nela para confirmar.");
}

void UNSDoctrineRouletteWidget::HandleChoiceConfirmed(const FName DoctrineId)
{
    if (DoctrineId.IsNone()) return;
    OnDoctrineConfirmed.Broadcast(DoctrineId);
}

int32 UNSDoctrineRouletteWidget::FindCategoryIndex(const FName CategoryId)
{
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(NSDoctrineRouletteUMG::Categories); ++Index)
        if (NSDoctrineRouletteUMG::Categories[Index] == CategoryId) return Index;
    return 0;
}

void UNSDoctrineRouletteWidget::Place(UWidget* Widget, const FVector2D& Position,
    const FVector2D& Size) const
{
    if (!Widget) return;
    if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Widget->Slot))
    {
        CanvasSlot->SetPosition(Position);
        CanvasSlot->SetSize(Size);
    }
}
