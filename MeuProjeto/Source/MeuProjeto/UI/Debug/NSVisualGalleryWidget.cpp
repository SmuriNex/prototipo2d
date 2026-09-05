#include "UI/Debug/NSVisualGalleryWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HighResScreenshot.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Visual/NSVisualBrush.h"
#include "Visual/NSVisualCatalogSubsystem.h"
#include "Visual/NSPrototypePrimitiveProfiles.h"

namespace NSVisualGallery
{
    constexpr int32 RequiredWidth = 1920;
    constexpr int32 RequiredHeight = 1080;
    constexpr int32 RequiredThemes = 4;
    constexpr int32 V2WarriorsPerTheme = 10;
    constexpr int32 RequiredActiveWarriors = V2WarriorsPerTheme * RequiredThemes;
    constexpr int32 RequiredPages = 12;
    constexpr int32 CardsPerPage = 4;
    constexpr float OuterMargin = 34.0f;
    constexpr float HeaderHeight = 84.0f;
    constexpr float HeaderBottomGap = 18.0f;
    constexpr float TileGap = 18.0f;
    constexpr float CaptureDelay = 0.35f;
    constexpr float VerifyDelay = 1.00f;
    const TCHAR* const GalleryReworkDirectory = TEXT("ActiveRuntime_V2_40");

    const ENSDeckTheme GalleryThemes[] = {
        ENSDeckTheme::LandsOfPharaoh,
        ENSDeckTheme::SteamAge,
        ENSDeckTheme::RoundTable,
        ENSDeckTheme::PowerfulFamily
    };

    int32 ExpectedWarriors(const ENSDeckTheme Theme)
    {
        return Theme == ENSDeckTheme::None ? 0 : V2WarriorsPerTheme;
    }

    int32 ExpectedPages(const ENSDeckTheme Theme)
    {
        return FMath::DivideAndRoundUp(ExpectedWarriors(Theme), CardsPerPage);
    }

    bool UsesPrototypePrimitives(const ENSDeckTheme Theme)
    {
        return Theme != ENSDeckTheme::None;
    }

    template <typename T>
    T* AddFixed(UWidgetTree* Tree, UCanvasPanel* Canvas, const FName Name,
        const FVector2D Position, const FVector2D Size, const int32 ZOrder = 0)
    {
        T* Widget = Tree->ConstructWidget<T>(T::StaticClass(), Name);
        UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
        Slot->SetPosition(Position);
        Slot->SetSize(Size);
        Slot->SetZOrder(ZOrder);
        return Widget;
    }

    template <typename T>
    T* AddFill(UWidgetTree* Tree, UCanvasPanel* Canvas, const FName Name,
        const int32 ZOrder = 0)
    {
        T* Widget = Tree->ConstructWidget<T>(T::StaticClass(), Name);
        UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
        Slot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
        Slot->SetOffsets(FMargin(0.0f));
        Slot->SetZOrder(ZOrder);
        return Widget;
    }

    UTextBlock* AddText(UWidgetTree* Tree, UCanvasPanel* Canvas, const FName Name,
        const FString& Text, const FVector2D Position, const FVector2D Size,
        const int32 FontSize, const FLinearColor& Color, const int32 ZOrder = 0,
        const bool bCenter = false)
    {
        UTextBlock* Label = AddFixed<UTextBlock>(Tree, Canvas, Name, Position, Size, ZOrder);
        Label->SetText(FText::FromString(Text));
        Label->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), FontSize));
        Label->SetColorAndOpacity(FSlateColor(Color));
        Label->SetAutoWrapText(true);
        Label->SetJustification(bCenter ? ETextJustify::Center : ETextJustify::Left);
        return Label;
    }

    FString ThemeLabel(const ENSDeckTheme Theme)
    {
        switch (Theme)
        {
        case ENSDeckTheme::LandsOfPharaoh: return TEXT("TERRAS DO FARAÓ");
        case ENSDeckTheme::SteamAge: return TEXT("IMPÉRIO DO VAPOR");
        case ENSDeckTheme::RoundTable: return TEXT("TÁVOLA");
        case ENSDeckTheme::PowerfulFamily: return TEXT("FAMÍLIA DOS RATOS");
        default: return TEXT("SEM FACÇÃO");
        }
    }

    FString ThemeFileLabel(const ENSDeckTheme Theme)
    {
        switch (Theme)
        {
        case ENSDeckTheme::LandsOfPharaoh: return TEXT("Farao");
        case ENSDeckTheme::SteamAge: return TEXT("Vapor");
        case ENSDeckTheme::RoundTable: return TEXT("Tavola");
        case ENSDeckTheme::PowerfulFamily: return TEXT("Ratos");
        default: return TEXT("Indefinida");
        }
    }

    FLinearColor ThemeAccent(const ENSDeckTheme Theme)
    {
        switch (Theme)
        {
        case ENSDeckTheme::LandsOfPharaoh: return FLinearColor(0.94f, 0.69f, 0.22f);
        case ENSDeckTheme::SteamAge: return FLinearColor(0.22f, 0.78f, 0.90f);
        case ENSDeckTheme::RoundTable: return FLinearColor(0.36f, 0.60f, 0.96f);
        case ENSDeckTheme::PowerfulFamily: return FLinearColor(0.82f, 0.36f, 0.42f);
        default: return FLinearColor::White;
        }
    }

    FString RoleLabel(const ENSWarriorRole Role)
    {
        switch (Role)
        {
        case ENSWarriorRole::Tank: return TEXT("TANQUE");
        case ENSWarriorRole::Duelist: return TEXT("DUELISTA");
        case ENSWarriorRole::Assassin: return TEXT("ASSASSINO");
        case ENSWarriorRole::Support: return TEXT("SUPORTE");
        case ENSWarriorRole::Marksman: return TEXT("ATIRADOR");
        default: return TEXT("SEM PAPEL");
        }
    }

    FString RoleBadge(const ENSWarriorRole Role)
    {
        switch (Role)
        {
        case ENSWarriorRole::Tank: return TEXT("TAN");
        case ENSWarriorRole::Duelist: return TEXT("DUE");
        case ENSWarriorRole::Assassin: return TEXT("ASS");
        case ENSWarriorRole::Support: return TEXT("SUP");
        case ENSWarriorRole::Marksman: return TEXT("ATI");
        default: return TEXT("COM");
        }
    }

    FString IdentityModeLabel(const ENSVisualIdentityMode Mode)
    {
        switch (Mode)
        {
        case ENSVisualIdentityMode::Canonical: return TEXT("CANÔNICO");
        case ENSVisualIdentityMode::ApprovedShared: return TEXT("COMPARTILHADO DECLARADO");
        case ENSVisualIdentityMode::TemporaryPlaceholder: return TEXT("PLACEHOLDER EXPLÍCITO");
        case ENSVisualIdentityMode::RuntimeFallback: return TEXT("FALLBACK DE RUNTIME");
        default: return TEXT("DESCONHECIDO");
        }
    }

    FLinearColor IdentityModeColor(const ENSVisualIdentityMode Mode)
    {
        switch (Mode)
        {
        case ENSVisualIdentityMode::Canonical: return FLinearColor(0.40f, 0.95f, 0.55f);
        case ENSVisualIdentityMode::ApprovedShared: return FLinearColor(0.96f, 0.75f, 0.28f);
        case ENSVisualIdentityMode::TemporaryPlaceholder: return FLinearColor(1.0f, 0.58f, 0.18f);
        case ENSVisualIdentityMode::RuntimeFallback: return FLinearColor(1.0f, 0.30f, 0.34f);
        default: return FLinearColor::White;
        }
    }

    const FNSVisualRegion& GetBoardIdleRegion(const UNSVisualCatalogSubsystem* Catalog,
        const FNSCardDefinition& Definition)
    {
        const FNSUnitAnimationSet& Animation = Catalog->GetUnitAnimation(
            Definition.VisualId, Definition.Deck, Definition.UnitVariant);
        if (Animation.IdleFrames.IsValidIndex(0) && Animation.IdleFrames[0].IsValid())
            return Animation.IdleFrames[0];
        return Catalog->GetUnitVisual(Definition.VisualId, Definition.Deck,
            Definition.UnitVariant);
    }

    void ApplyGalleryImage(UImage* Image, const FNSVisualRegion& Region,
        const FVector2D& Pivot, const FVector2D& Scale)
    {
        if (!Image || !Region.Texture) return;
        NSVisualBrush::ApplyRegion(Image, Region);
        Image->SetRenderTransformPivot(Pivot);
        Image->SetRenderScale(Scale);
        Image->SetColorAndOpacity(Region.bFallback
            ? FLinearColor(1.0f, 0.35f, 0.45f) : FLinearColor::White);
        Image->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
}

void UNSVisualGalleryWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;
    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),
        TEXT("VisualGalleryRoot"));
    RootCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    WidgetTree->RootWidget = RootCanvas;
}

void UNSVisualGalleryWidget::NativeDestruct()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(CaptureTimer);
        World->GetTimerManager().ClearTimer(VerifyTimer);
    }
    Super::NativeDestruct();
}

bool UNSVisualGalleryWidget::StartVisualGalleryTest(UWorld* World,
    FNSVisualGalleryRuntimeComplete Completion)
{
    using namespace NSVisualGallery;
    if (!World || !GEngine || !GEngine->GameViewport || !GEngine->GameViewport->Viewport)
    {
        UE_LOG(LogTemp, Error, TEXT("[Visual-Active] VISUAL_GALLERY_RUNTIME_START_FAILED: WorldOrViewportUnavailable"));
        return false;
    }

    const FIntPoint ViewportSize = GEngine->GameViewport->Viewport->GetSizeXY();
    if (ViewportSize.X != RequiredWidth || ViewportSize.Y != RequiredHeight)
    {
        UE_LOG(LogTemp, Error, TEXT("[Visual-Active] VISUAL_GALLERY_RUNTIME_START_FAILED: Required=%dx%d Actual=%dx%d"),
            RequiredWidth, RequiredHeight, ViewportSize.X, ViewportSize.Y);
        return false;
    }

    APlayerController* PlayerController = World->GetFirstPlayerController();
    if (!PlayerController)
    {
        UE_LOG(LogTemp, Error, TEXT("[Visual-Active] VISUAL_GALLERY_RUNTIME_START_FAILED: PlayerControllerUnavailable"));
        return false;
    }

    UNSVisualGalleryWidget* Gallery = CreateWidget<UNSVisualGalleryWidget>(PlayerController,
        UNSVisualGalleryWidget::StaticClass());
    if (!Gallery)
    {
        UE_LOG(LogTemp, Error, TEXT("[Visual-Active] VISUAL_GALLERY_RUNTIME_START_FAILED: WidgetCreationFailed"));
        return false;
    }

    FString Failure;
    if (!Gallery->InitializeRuntimeTest(World, MoveTemp(Completion), Failure))
    {
        UE_LOG(LogTemp, Error, TEXT("[Visual-Active] VISUAL_GALLERY_RUNTIME_START_FAILED: %s"), *Failure);
        return false;
    }

    Gallery->AddToViewport(9000);
    Gallery->BuildCurrentPage();
    World->GetTimerManager().SetTimer(Gallery->CaptureTimer, Gallery,
        &UNSVisualGalleryWidget::CaptureCurrentPage, CaptureDelay, false);
    UE_LOG(LogTemp, Display,
            TEXT("[Visual-Active] VISUAL_GALLERY_RUNTIME_STARTED: Resolution=%dx%d Pages=%d Output=Saved/TestLogs/VisualValidation/ActiveRuntime_V2_40"),
        RequiredWidth, RequiredHeight, Gallery->Pages.Num());
    return true;
}

bool UNSVisualGalleryWidget::InitializeRuntimeTest(UWorld* World,
    FNSVisualGalleryRuntimeComplete Completion, FString& OutFailure)
{
    if (!World || !World->GetGameInstance())
    {
        OutFailure = TEXT("GameInstance indisponível");
        return false;
    }
    CardCatalog = World->GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>();
    VisualCatalog = World->GetGameInstance()->GetSubsystem<UNSVisualCatalogSubsystem>();
    PrimitiveProfiles =
        World->GetGameInstance()->GetSubsystem<UNSPrototypePrimitiveProfileSubsystem>();
    if (!CardCatalog || !VisualCatalog || !PrimitiveProfiles ||
        !PrimitiveProfiles->IsConfigValid() || !CardCatalog->IsCatalogValid())
    {
        OutFailure = TEXT("Catálogo de cartas ou visual indisponível");
        return false;
    }
    CompletionCallback = MoveTemp(Completion);
    return BuildPages(OutFailure) && ValidateAllVisualConsumers(OutFailure);
}

bool UNSVisualGalleryWidget::BuildPages(FString& OutFailure)
{
    using namespace NSVisualGallery;
    Pages.Reset();
    if (!CardCatalog)
    {
        OutFailure = TEXT("CardCatalog indisponível");
        return false;
    }

    for (const ENSDeckTheme Theme : GalleryThemes)
    {
        TArray<const FNSCardDefinition*> Cards;
        CardCatalog->GetCardsForDeck(Theme, Cards, true);
        TArray<FName> WarriorIds;
        for (const FNSCardDefinition* Card : Cards)
        {
            if (Card && Card->Type == ENSCardType::Warrior)
                WarriorIds.Add(Card->CardId);
        }
        const int32 ExpectedCount = ExpectedWarriors(Theme);
        if (WarriorIds.Num() != ExpectedCount)
        {
            OutFailure = FString::Printf(TEXT("%s possui %d guerreiros ativos; esperado=%d"),
                *ThemeLabel(Theme), WarriorIds.Num(), ExpectedCount);
            return false;
        }

        const int32 ThemePages = ExpectedPages(Theme);
        for (int32 Page = 0; Page < ThemePages; ++Page)
        {
            FGalleryPage& GalleryPage = Pages.Emplace_GetRef();
            GalleryPage.Theme = Theme;
            GalleryPage.PageNumber = Page + 1;
            const int32 StartIndex = Page * CardsPerPage;
            const int32 EndIndex = FMath::Min(StartIndex + CardsPerPage, WarriorIds.Num());
            for (int32 CardIndex = StartIndex; CardIndex < EndIndex; ++CardIndex)
                GalleryPage.CardIds.Add(WarriorIds[CardIndex]);
        }
    }

    if (Pages.Num() != RequiredPages)
    {
        OutFailure = FString::Printf(TEXT("Páginas criadas=%d; esperado=%d"), Pages.Num(),
            RequiredPages);
        return false;
    }
    return true;
}

bool UNSVisualGalleryWidget::ValidateAllVisualConsumers(FString& OutFailure) const
{
    if (!CardCatalog || !VisualCatalog || !PrimitiveProfiles)
    {
        OutFailure = TEXT("Catálogos indisponíveis");
        return false;
    }
    int32 ValidatedCards = 0;
    for (const FGalleryPage& Page : Pages)
    {
        for (const FName CardId : Page.CardIds)
        {
            const FNSCardDefinition* Definition = CardCatalog->FindCard(CardId);
            if (!Definition || Definition->VisualId.IsNone())
            {
                OutFailure = FString::Printf(TEXT("CardId=%s não possui VisualId"), *CardId.ToString());
                return false;
            }
            if (NSVisualGallery::UsesPrototypePrimitives(Definition->Deck))
            {
                FNSPrototypePrimitiveVisualProfile Profile;
                if (!PrimitiveProfiles->ResolveWarriorProfile(*Definition, Profile) ||
                    !Profile.IsValid() || Profile.bFallback)
                {
                    OutFailure = FString::Printf(
                        TEXT("CardId=%s VisualId=%s não possui perfil PrototypePrimitive3D válido"),
                        *CardId.ToString(), *Definition->VisualId.ToString());
                    return false;
                }
                ++ValidatedCards;
                continue;
            }
            const FNSVisualRegion& Card = VisualCatalog->GetCardVisual(Definition->VisualId,
                Definition->Type, Definition->Deck, Definition->UnitVariant);
            const FNSVisualRegion& Inspect = VisualCatalog->GetPortraitVisual(Definition->VisualId,
                Definition->Deck, Definition->UnitVariant);
            const FNSVisualRegion& Board = NSVisualGallery::GetBoardIdleRegion(VisualCatalog,
                *Definition);
            const FName Canonical = VisualCatalog->GetCanonicalVisualId(Definition->VisualId,
                Definition->Deck, Definition->UnitVariant);
            if (!Card.IsValid() || Card.bFallback || !Inspect.IsValid() || Inspect.bFallback ||
                !Board.IsValid() || Board.bFallback || Canonical.IsNone())
            {
                OutFailure = FString::Printf(
                    TEXT("CardId=%s VisualId=%s falhou em carta/tabuleiro/inspeção/canônico"),
                    *CardId.ToString(), *Definition->VisualId.ToString());
                return false;
            }
            ++ValidatedCards;
        }
    }
    return ValidatedCards == NSVisualGallery::RequiredActiveWarriors;
}

void UNSVisualGalleryWidget::BuildCurrentPage()
{
    using namespace NSVisualGallery;
    if (!RootCanvas || !Pages.IsValidIndex(CurrentPageIndex) || !CardCatalog ||
        !VisualCatalog || !PrimitiveProfiles)
    {
        FinishRuntimeTest(false, TEXT("Página da galeria não pôde ser construída"));
        return;
    }

    RootCanvas->ClearChildren();
    const FGalleryPage& Page = Pages[CurrentPageIndex];
    const FLinearColor Accent = ThemeAccent(Page.Theme);
    const auto PageName = [this](const TCHAR* Name)
    {
        return FName(*FString::Printf(TEXT("VisualGalleryPage_%02d_%s"),
            CurrentPageIndex + 1, Name));
    };

    UBorder* Background = AddFill<UBorder>(WidgetTree, RootCanvas,
        PageName(TEXT("Background")), 0);
    Background->SetBrushColor(FLinearColor(0.018f, 0.027f, 0.040f, 1.0f));
    UBorder* Header = AddFixed<UBorder>(WidgetTree, RootCanvas, PageName(TEXT("Header")),
        FVector2D(OuterMargin, OuterMargin), FVector2D(RequiredWidth - OuterMargin * 2.0f,
            HeaderHeight), 1);
    Header->SetBrush(FSlateRoundedBoxBrush(FLinearColor(Accent.R * 0.13f, Accent.G * 0.13f,
        Accent.B * 0.13f, 0.98f), 9.0f, Accent, 2.0f));

    AddText(WidgetTree, RootCanvas, PageName(TEXT("Title")), FString::Printf(
        TEXT("GALERIA VISUAL — %s"), *ThemeLabel(Page.Theme)),
        FVector2D(OuterMargin + 24.0f, OuterMargin + 11.0f), FVector2D(820.0f, 33.0f),
        24, FLinearColor(0.98f, 0.96f, 0.86f), 2);
    AddText(WidgetTree, RootCanvas, PageName(TEXT("Subtitle")), FString::Printf(
        TEXT("Página %d/%d  •  %d Guerreiros ativos  •  Carta ↔ Tabuleiro ↔ Inspeção"),
        Page.PageNumber, ExpectedPages(Page.Theme), ExpectedWarriors(Page.Theme)),
        FVector2D(OuterMargin + 24.0f, OuterMargin + 47.0f), FVector2D(900.0f, 22.0f),
        13, FLinearColor(0.70f, 0.76f, 0.78f), 2);
    AddText(WidgetTree, RootCanvas, PageName(TEXT("Meta")),
        TEXT("TESTE DE RUNTIME • 1920×1080 • aliases ficam visíveis"),
        FVector2D(1110.0f, OuterMargin + 30.0f), FVector2D(730.0f, 28.0f),
        14, Accent, 2, true);

    const float GridTop = OuterMargin + HeaderHeight + HeaderBottomGap;
    const float TileWidth = (RequiredWidth - OuterMargin * 2.0f - TileGap) * 0.5f;
    const float TileHeight = (RequiredHeight - GridTop - OuterMargin - TileGap) * 0.5f;
    for (int32 TileIndex = 0; TileIndex < Page.CardIds.Num(); ++TileIndex)
    {
        const FNSCardDefinition* Definition = CardCatalog->FindCard(Page.CardIds[TileIndex]);
        if (!Definition) continue;
        const int32 Column = TileIndex % 2;
        const int32 Row = TileIndex / 2;
        const FVector2D TilePosition(OuterMargin + Column * (TileWidth + TileGap),
            GridTop + Row * (TileHeight + TileGap));
        const FName TileName(*FString::Printf(TEXT("VisualGalleryPage_%02d_Tile_%d"),
            CurrentPageIndex + 1, TileIndex));
        UBorder* Tile = AddFixed<UBorder>(WidgetTree, RootCanvas, TileName, TilePosition,
            FVector2D(TileWidth, TileHeight), 1);
        Tile->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.045f, 0.061f, 0.080f, 0.99f),
            8.0f, FLinearColor(Accent.R * 0.58f, Accent.G * 0.58f, Accent.B * 0.58f, 0.95f),
            1.4f));

        const FString Prefix = FString::Printf(TEXT("P%d_G%d_"), CurrentPageIndex + 1, TileIndex);
        if (UsesPrototypePrimitives(Definition->Deck))
        {
            FNSPrototypePrimitiveVisualProfile Profile;
            if (!PrimitiveProfiles->ResolveWarriorProfile(*Definition, Profile) ||
                !Profile.IsValid() || Profile.bFallback)
            {
                FinishRuntimeTest(false, FString::Printf(
                    TEXT("Perfil primitive invalido durante render: %s"),
                    *Definition->VisualId.ToString()));
                return;
            }

            AddText(WidgetTree, RootCanvas,
                FName(*FString::Printf(TEXT("%sName"), *Prefix)),
                Definition->DisplayName, TilePosition + FVector2D(18.0f, 14.0f),
                FVector2D(520.0f, 28.0f), 19,
                FLinearColor(0.98f, 0.96f, 0.86f), 3);
            AddText(WidgetTree, RootCanvas,
                FName(*FString::Printf(TEXT("%sRole"), *Prefix)),
                FString::Printf(TEXT("PAPEL: %s"), *RoleLabel(Definition->PrimaryRole)),
                TilePosition + FVector2D(TileWidth - 285.0f, 18.0f),
                FVector2D(267.0f, 22.0f), 13, Profile.AccentColor, 3, true);

            const FVector2D ImageOrigin = TilePosition + FVector2D(18.0f, 64.0f);
            constexpr float ImageWidth = 150.0f;
            constexpr float ImageHeight = 166.0f;
            constexpr float ImageGap = 13.0f;
            const FString Glyphs[] = {
                FString::Printf(TEXT("CARTA\n3D %s"),
                    *RoleBadge(Definition->PrimaryRole)),
                FString::Printf(TEXT("TABULEIRO\n%s\n%s"),
                    *RoleLabel(Definition->PrimaryRole),
                    UNSPrototypePrimitiveProfileSubsystem::GetAccessoryName(
                        Profile.RoleAccessory)),
                FString::Printf(TEXT("INSPECAO\n3D %s"),
                    *RoleBadge(Definition->PrimaryRole))
            };
            const TCHAR* Labels[] = {
                TEXT("BADGE PROVISORIO"), TEXT("PRIMITIVE 3D"), TEXT("BADGE PROVISORIO")
            };
            for (int32 ImageIndex = 0; ImageIndex < UE_ARRAY_COUNT(Glyphs); ++ImageIndex)
            {
                const FVector2D ImagePosition = ImageOrigin +
                    FVector2D(ImageIndex * (ImageWidth + ImageGap), 0.0f);
                UBorder* ImageFrame = AddFixed<UBorder>(WidgetTree, RootCanvas,
                    FName(*FString::Printf(TEXT("%sFrame_%d"), *Prefix, ImageIndex)),
                    ImagePosition, FVector2D(ImageWidth, ImageHeight), 2);
                const FLinearColor Fill = ImageIndex == 1
                    ? FLinearColor(Profile.PrimaryColor.R * 0.28f,
                        Profile.PrimaryColor.G * 0.28f,
                        Profile.PrimaryColor.B * 0.28f, 0.98f)
                    : FLinearColor(0.015f, 0.022f, 0.031f, 0.95f);
                ImageFrame->SetBrush(FSlateRoundedBoxBrush(Fill, 4.0f,
                    Profile.AccentColor, 1.2f));
                AddText(WidgetTree, RootCanvas,
                    FName(*FString::Printf(TEXT("%sPrimitive_%d"), *Prefix, ImageIndex)),
                    Glyphs[ImageIndex], ImagePosition + FVector2D(10.0f, 42.0f),
                    FVector2D(ImageWidth - 20.0f, 88.0f), 15,
                    Profile.AccentColor, 3, true);
                AddText(WidgetTree, RootCanvas,
                    FName(*FString::Printf(TEXT("%sImageLabel_%d"), *Prefix, ImageIndex)),
                    Labels[ImageIndex], ImagePosition + FVector2D(0.0f, ImageHeight + 5.0f),
                    FVector2D(ImageWidth, 18.0f), 10,
                    FLinearColor(0.64f, 0.70f, 0.71f), 3, true);
            }

            const FVector2D MetadataOrigin = TilePosition + FVector2D(520.0f, 66.0f);
            const FVector2D MetadataSize(TileWidth - 538.0f, 33.0f);
            const FString Metadata[] = {
                FString::Printf(TEXT("CARD ID: %s"), *Definition->CardId.ToString()),
                FString::Printf(TEXT("VISUAL ID: %s"), *Definition->VisualId.ToString()),
                FString::Printf(TEXT("PERFIL: %s"), *Profile.ProfileId.ToString()),
                FString::Printf(TEXT("ACESSORIO: %s"),
                    UNSPrototypePrimitiveProfileSubsystem::GetAccessoryName(
                        Profile.RoleAccessory)),
                TEXT("STATUS: PROTOTYPE PRIMITIVE 3D")
            };
            for (int32 MetadataIndex = 0; MetadataIndex < UE_ARRAY_COUNT(Metadata);
                ++MetadataIndex)
            {
                const FLinearColor Color = MetadataIndex == UE_ARRAY_COUNT(Metadata) - 1
                    ? Profile.AccentColor : FLinearColor(0.77f, 0.82f, 0.82f);
                AddText(WidgetTree, RootCanvas,
                    FName(*FString::Printf(TEXT("%sMeta_%d"), *Prefix, MetadataIndex)),
                    Metadata[MetadataIndex],
                    MetadataOrigin + FVector2D(0.0f, MetadataIndex * 47.0f),
                    MetadataSize, MetadataIndex == 0 ? 14 : 12, Color, 3);
            }
            AddText(WidgetTree, RootCanvas,
                FName(*FString::Printf(TEXT("%sFooter"), *Prefix)),
                FString::Printf(
                    TEXT("Raridade: %d | Variante: %d | Corpo: %.2f / %.2f / %.2f | ARTE FINAL: NAO"),
                    static_cast<int32>(Definition->Rarity), Definition->UnitVariant,
                    Profile.BodyScale.X, Profile.BodyScale.Y, Profile.BodyScale.Z),
                TilePosition + FVector2D(18.0f, TileHeight - 32.0f),
                FVector2D(TileWidth - 36.0f, 20.0f), 11,
                FLinearColor(0.62f, 0.69f, 0.70f), 3, true);
            continue;
        }

        const FNSVisualPresentationProfile& Presentation = VisualCatalog->GetPresentationProfile(
            Definition->VisualId, Definition->Deck, Definition->UnitVariant);
        const FName Canonical = VisualCatalog->GetCanonicalVisualId(Definition->VisualId,
            Definition->Deck, Definition->UnitVariant);
        const FNSVisualRegion& CardRegion = VisualCatalog->GetCardVisual(Definition->VisualId,
            Definition->Type, Definition->Deck, Definition->UnitVariant);
        const FNSVisualRegion& BoardRegion = GetBoardIdleRegion(VisualCatalog, *Definition);
        const FNSVisualRegion& InspectionRegion = VisualCatalog->GetPortraitVisual(
            Definition->VisualId, Definition->Deck, Definition->UnitVariant);

        AddText(WidgetTree, RootCanvas, FName(*FString::Printf(TEXT("%sName"), *Prefix)),
            Definition->DisplayName, TilePosition + FVector2D(18.0f, 14.0f),
            FVector2D(520.0f, 28.0f), 19, FLinearColor(0.98f, 0.96f, 0.86f), 3);
        AddText(WidgetTree, RootCanvas, FName(*FString::Printf(TEXT("%sRole"), *Prefix)),
            FString::Printf(TEXT("PAPEL: %s"), *RoleLabel(Definition->PrimaryRole)),
            TilePosition + FVector2D(TileWidth - 285.0f, 18.0f), FVector2D(267.0f, 22.0f),
            13, Accent, 3, true);

        const FVector2D ImageOrigin = TilePosition + FVector2D(18.0f, 64.0f);
        constexpr float ImageWidth = 150.0f;
        constexpr float ImageHeight = 166.0f;
        constexpr float ImageGap = 13.0f;
        const FNSVisualRegion* Regions[] = { &CardRegion, &BoardRegion, &InspectionRegion };
        const TCHAR* Labels[] = { TEXT("CARTA"), TEXT("TABULEIRO / IDLE"), TEXT("INSPEÇÃO") };
        for (int32 ImageIndex = 0; ImageIndex < UE_ARRAY_COUNT(Regions); ++ImageIndex)
        {
            const FVector2D ImagePosition = ImageOrigin + FVector2D(ImageIndex * (ImageWidth + ImageGap), 0.0f);
            UBorder* ImageFrame = AddFixed<UBorder>(WidgetTree, RootCanvas,
                FName(*FString::Printf(TEXT("%sFrame_%d"), *Prefix, ImageIndex)), ImagePosition,
                FVector2D(ImageWidth, ImageHeight), 2);
            ImageFrame->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.015f, 0.022f, 0.031f, 0.95f),
                4.0f, Regions[ImageIndex]->Accent, 1.2f));
            UImage* Image = AddFixed<UImage>(WidgetTree, RootCanvas,
                FName(*FString::Printf(TEXT("%sImage_%d"), *Prefix, ImageIndex)),
                ImagePosition + FVector2D(4.0f, 4.0f), FVector2D(ImageWidth - 8.0f, ImageHeight - 8.0f), 3);
            const FVector2D Pivot = ImageIndex == 1 ? Presentation.BoardPivot : Presentation.PortraitPivot;
            const FVector2D Scale = ImageIndex == 1 ? Presentation.BoardScale : Presentation.PortraitScale;
            ApplyGalleryImage(Image, *Regions[ImageIndex], Pivot, Scale);
            AddText(WidgetTree, RootCanvas,
                FName(*FString::Printf(TEXT("%sImageLabel_%d"), *Prefix, ImageIndex)), Labels[ImageIndex],
                ImagePosition + FVector2D(0.0f, ImageHeight + 5.0f), FVector2D(ImageWidth, 18.0f),
                10, FLinearColor(0.64f, 0.70f, 0.71f), 3, true);
        }

        const FVector2D MetadataOrigin = TilePosition + FVector2D(520.0f, 66.0f);
        const FVector2D MetadataSize(TileWidth - 538.0f, 33.0f);
        const FString Alias = Presentation.IsAlias()
            ? FString::Printf(TEXT("ALIAS: %s"), *Canonical.ToString())
            : TEXT("ALIAS: nenhum");
        const FString CanonicalLine = FString::Printf(TEXT("CANÔNICO: %s"), *Canonical.ToString());
        const FString VisualLine = FString::Printf(TEXT("VISUAL ID: %s"), *Definition->VisualId.ToString());
        const FString CardLine = FString::Printf(TEXT("CARD ID: %s"), *Definition->CardId.ToString());
        const FString IdentityLine = FString::Printf(TEXT("STATUS: %s"),
            *IdentityModeLabel(Presentation.IdentityMode));
        const FString Metadata[] = { CardLine, VisualLine, CanonicalLine, Alias, IdentityLine };
        for (int32 MetadataIndex = 0; MetadataIndex < UE_ARRAY_COUNT(Metadata); ++MetadataIndex)
        {
            const FLinearColor Color = MetadataIndex == UE_ARRAY_COUNT(Metadata) - 1
                ? IdentityModeColor(Presentation.IdentityMode) : FLinearColor(0.77f, 0.82f, 0.82f);
            AddText(WidgetTree, RootCanvas,
                FName(*FString::Printf(TEXT("%sMeta_%d"), *Prefix, MetadataIndex)), Metadata[MetadataIndex],
                MetadataOrigin + FVector2D(0.0f, MetadataIndex * 47.0f), MetadataSize,
                MetadataIndex == 0 ? 14 : 12, Color, 3);
        }
        AddText(WidgetTree, RootCanvas, FName(*FString::Printf(TEXT("%sFooter"), *Prefix)),
            FString::Printf(TEXT("Raridade: %d  •  Variante: %d  •  Perfil: escala(%.2f, %.2f) pivot(%.2f, %.2f)"),
                static_cast<int32>(Definition->Rarity), Definition->UnitVariant,
                Presentation.BoardScale.X, Presentation.BoardScale.Y,
                Presentation.BoardPivot.X, Presentation.BoardPivot.Y),
            TilePosition + FVector2D(18.0f, TileHeight - 32.0f), FVector2D(TileWidth - 36.0f, 20.0f),
            11, FLinearColor(0.62f, 0.69f, 0.70f), 3, true);
    }

    // A quarta página tem três fichas; a última área vazia informa que o roster
    // foi dividido em 4+4+4+3, e não que uma unidade deixou de renderizar.
    for (int32 EmptyIndex = Page.CardIds.Num(); EmptyIndex < CardsPerPage; ++EmptyIndex)
    {
        const int32 Column = EmptyIndex % 2;
        const int32 Row = EmptyIndex / 2;
        const FVector2D EmptyPosition(OuterMargin + Column * (TileWidth + TileGap),
            GridTop + Row * (TileHeight + TileGap));
        UBorder* EmptyTile = AddFixed<UBorder>(WidgetTree, RootCanvas,
            FName(*FString::Printf(TEXT("VisualGalleryPage_%02d_RosterEnd_%d"),
                CurrentPageIndex + 1, EmptyIndex)),
            EmptyPosition, FVector2D(TileWidth, TileHeight), 1);
        EmptyTile->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.025f, 0.035f, 0.047f, 0.92f),
            8.0f, FLinearColor(0.26f, 0.31f, 0.36f, 0.95f), 1.0f));
        AddText(WidgetTree, RootCanvas,
            FName(*FString::Printf(TEXT("VisualGalleryPage_%02d_RosterEndText_%d"),
                CurrentPageIndex + 1, EmptyIndex)),
            EmptyIndex == Page.CardIds.Num()
                ? FString::Printf(TEXT("FIM DO ROSTER\n%d Guerreiros auditados nesta facção"),
                    ExpectedWarriors(Page.Theme))
                : TEXT("ESPAÇO NÃO UTILIZADO\nNenhuma identidade ausente"),
            EmptyPosition + FVector2D(60.0f, TileHeight * 0.42f), FVector2D(TileWidth - 120.0f, 65.0f),
            18, FLinearColor(0.63f, 0.70f, 0.73f), 3, true);
    }
}

void UNSVisualGalleryWidget::CaptureCurrentPage()
{
    if (bFinished || !Pages.IsValidIndex(CurrentPageIndex)) return;
    ActiveCapturePath = GetCapturePathForCurrentPage();
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(ActiveCapturePath), true);
    FScreenshotRequest::RequestScreenshot(ActiveCapturePath, true, false);
    UE_LOG(LogTemp, Display, TEXT("[Visual-Active] VISUAL_GALLERY_CAPTURE_REQUESTED: Page=%d/%d Path=%s"),
        CurrentPageIndex + 1, Pages.Num(), *ActiveCapturePath);
    GetWorld()->GetTimerManager().SetTimer(VerifyTimer, this,
        &UNSVisualGalleryWidget::VerifyCurrentCapture, NSVisualGallery::VerifyDelay, false);
}

void UNSVisualGalleryWidget::VerifyCurrentCapture()
{
    if (bFinished) return;
    if (ActiveCapturePath.IsEmpty() || !IFileManager::Get().FileExists(*ActiveCapturePath))
    {
        FinishRuntimeTest(false, FString::Printf(TEXT("Screenshot não foi gravado: %s"),
            *ActiveCapturePath));
        return;
    }
    CapturedPaths.Add(ActiveCapturePath);
    ++CurrentPageIndex;
    if (!Pages.IsValidIndex(CurrentPageIndex))
    {
        const FString ManifestPath = WriteRuntimeManifest();
        if (ManifestPath == TEXT("WRITE_FAILED"))
        {
            FinishRuntimeTest(false, FString::Printf(
                TEXT("Capturas=%d, mas o manifesto de runtime não foi gravado"),
                CapturedPaths.Num()));
            return;
        }
        FinishRuntimeTest(true, FString::Printf(TEXT("Capturas=%d Manifest=%s"),
            CapturedPaths.Num(), *ManifestPath));
        return;
    }
    BuildCurrentPage();
    GetWorld()->GetTimerManager().SetTimer(CaptureTimer, this,
        &UNSVisualGalleryWidget::CaptureCurrentPage, NSVisualGallery::CaptureDelay, false);
}

void UNSVisualGalleryWidget::FinishRuntimeTest(const bool bSuccess, const FString& Details)
{
    if (bFinished) return;
    bFinished = true;
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(CaptureTimer);
        World->GetTimerManager().ClearTimer(VerifyTimer);
    }
    if (bSuccess)
    {
        UE_LOG(LogTemp, Display, TEXT("[Visual-Active] VISUAL_GALLERY_RUNTIME_SUCCESS: %s"),
            *Details);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("[Visual-Active] VISUAL_GALLERY_RUNTIME_FAILED: %s"),
            *Details);
    }
    FNSVisualGalleryRuntimeComplete Callback = MoveTemp(CompletionCallback);
    RemoveFromParent();
    Callback.ExecuteIfBound(bSuccess, Details);
}

FString UNSVisualGalleryWidget::GetCapturePathForCurrentPage() const
{
    if (!Pages.IsValidIndex(CurrentPageIndex)) return FString();
    const FGalleryPage& Page = Pages[CurrentPageIndex];
    return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("TestLogs"), TEXT("VisualValidation"),
        NSVisualGallery::GalleryReworkDirectory,
        FString::Printf(TEXT("%02d_Faction_%s_Page_%02d.png"),
            CurrentPageIndex + 1, *NSVisualGallery::ThemeFileLabel(Page.Theme), Page.PageNumber));
}

FString UNSVisualGalleryWidget::WriteRuntimeManifest() const
{
    const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("TestLogs"),
        TEXT("VisualValidation"), NSVisualGallery::GalleryReworkDirectory);
    IFileManager::Get().MakeDirectory(*Directory, true);
    const FString Path = FPaths::Combine(Directory, TEXT("VisualGalleryRuntimeManifest.json"));
    TArray<FString> Entries;
    for (const FString& Capture : CapturedPaths)
        Entries.Add(FString::Printf(TEXT("    \"%s\""), *Capture.Replace(TEXT("\\"), TEXT("\\\\"))));
    const FString Json = FString::Printf(
        TEXT("{\n  \"test\": \"VisualGalleryTest\",\n  \"audit_stage\": \"ActiveRuntimeV2\",\n  \"resolution\": \"1920x1080\",\n")
        TEXT("  \"page_policy\": \"3/3/3/3\",\n  \"warrior_policy\": \"10/10/10/10\",\n  \"active_warriors\": 40,\n  \"active_visual_identities_with_bases\": 44,\n  \"pharaoh_representation\": \"PrototypePrimitive3D\",\n  \"pharaoh_final_art\": false,\n  \"steam_representation\": \"PrototypePrimitive3D\",\n  \"steam_final_art\": false,\n  \"round_table_representation\": \"PrototypePrimitive3D\",\n  \"round_table_final_art\": false,\n  \"powerful_family_representation\": \"PrototypePrimitive3D\",\n  \"powerful_family_final_art\": false,\n")
        TEXT("  \"captured_screenshots\": [\n%s\n  ]\n}\n"), *FString::Join(Entries, TEXT(",\n")));
    return FFileHelper::SaveStringToFile(Json, *Path) ? Path : TEXT("WRITE_FAILED");
}
