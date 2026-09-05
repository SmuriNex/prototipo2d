#include "UI/NSCardWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Styling/CoreStyle.h"
#include "Visual/NSVisualCatalogSubsystem.h"
#include "Visual/NSVisualBrush.h"

namespace NSCardVisual
{
    FLinearColor LevelAccent(const int32 Level)
    {
        // Paleta de progressão contida: ela usa os mesmos acentos saturados e
        // contornos escuros do restante da interface cartoon 2D, sem simular
        // materiais, brilho realista ou uma arte paralela para cada nível.
        switch (FMath::Clamp(Level, 1, 5))
        {
        case 1: return FLinearColor(0.76f, 0.55f, 0.20f); // bronze
        case 2: return FLinearColor(0.30f, 0.76f, 0.48f); // jade
        case 3: return FLinearColor(0.25f, 0.65f, 0.94f); // safira
        case 4: return FLinearColor(0.68f, 0.38f, 0.92f); // ametista
        default: return FLinearColor(0.98f, 0.77f, 0.24f); // ouro / maximo
        }
    }

    FLinearColor LevelFill(const FLinearColor& Accent)
    {
        return FLinearColor(Accent.R * 0.28f, Accent.G * 0.28f,
            Accent.B * 0.28f, 0.98f);
    }

    FString V2RoleLabel(const ENSWarriorRole Role)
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

    FString V2RoleBadge(const ENSWarriorRole Role)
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

    template <typename T>
    T* Add(UWidgetTree* Tree, UCanvasPanel* Canvas, const FName Name,
        const FVector2D Position, const FVector2D Size, const int32 Z)
    {
        T* Widget = Tree->ConstructWidget<T>(T::StaticClass(), Name);
        UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
        Slot->SetPosition(Position);
        Slot->SetSize(Size);
        Slot->SetZOrder(Z);
        return Widget;
    }
}

void UNSCardWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;

    RootScaleBox = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("CardScale"));
    RootScaleBox->SetStretch(EStretch::ScaleToFit);
    RootScaleBox->SetStretchDirection(EStretchDirection::Both);
    WidgetTree->RootWidget = RootScaleBox;
    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CardRoot"));
    RootCanvas->SetVisibility(ESlateVisibility::HitTestInvisible);
    RootScaleBox->AddChild(RootCanvas);

    OuterFrame = NSCardVisual::Add<UBorder>(WidgetTree, RootCanvas, TEXT("OuterFrame"),
        FVector2D(0.0f, 0.0f), FVector2D(180.0f, 250.0f), 0);
    OuterFrame->SetPadding(FMargin(5.0f));
    InnerFrame = NSCardVisual::Add<UBorder>(WidgetTree, RootCanvas, TEXT("InnerFrame"),
        FVector2D(5.0f, 5.0f), FVector2D(170.0f, 240.0f), 1);
    InnerFrame->SetBrushColor(FLinearColor(0.045f, 0.052f, 0.058f, 0.98f));

    Portrait = NSCardVisual::Add<UImage>(WidgetTree, RootCanvas, TEXT("Portrait"),
        FVector2D(12.0f, 48.0f), FVector2D(156.0f, 102.0f), 2);
    FallbackGlyph = NSCardVisual::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("FallbackGlyph"),
        FVector2D(12.0f, 52.0f), FVector2D(156.0f, 90.0f), 3);
    FallbackGlyph->SetJustification(ETextJustify::Center);
    FallbackGlyph->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 18));

    TypeText = NSCardVisual::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("Type"),
        FVector2D(10.0f, 8.0f), FVector2D(100.0f, 18.0f), 3);
    TypeText->SetColorAndOpacity(FSlateColor(FLinearColor(0.78f, 0.82f, 0.83f)));
    TypeText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 8));
    NameText = NSCardVisual::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("Name"),
        FVector2D(10.0f, 26.0f), FVector2D(160.0f, 24.0f), 3);
    NameText->SetJustification(ETextJustify::Center);
    NameText->SetColorAndOpacity(FSlateColor(FLinearColor(0.98f, 0.94f, 0.78f)));
    NameText->SetAutoWrapText(true);
    NameText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 12));

    // Selo de nível: o contorno e os cinco pips permanecem legíveis mesmo quando
    // a carta estiver pequena na mão. A composição não depende de uma imagem nova.
    LevelBadgeOuter = NSCardVisual::Add<UBorder>(WidgetTree, RootCanvas, TEXT("LevelBadgeOuter"),
        FVector2D(10.0f, 151.0f), FVector2D(66.0f, 21.0f), 3);
    LevelBadgeOuter->SetPadding(FMargin(2.0f));
    LevelBadgeFill = NSCardVisual::Add<UBorder>(WidgetTree, RootCanvas, TEXT("LevelBadgeFill"),
        FVector2D(12.0f, 153.0f), FVector2D(62.0f, 17.0f), 4);
    LevelBadgeFill->SetPadding(FMargin(0.0f));
    LevelText = NSCardVisual::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("Level"),
        FVector2D(12.0f, 153.0f), FVector2D(62.0f, 17.0f), 5);
    LevelText->SetJustification(ETextJustify::Center);
    LevelText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.95f, 0.78f)));
    LevelText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 9));
    LevelPips.Reset(5);
    for (int32 PipIndex = 0; PipIndex < 5; ++PipIndex)
    {
        UBorder* Pip = NSCardVisual::Add<UBorder>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("LevelPip_%d"), PipIndex + 1),
            FVector2D(10.0f + PipIndex * 13.0f, 174.0f), FVector2D(10.0f, 4.0f), 3);
        Pip->SetPadding(FMargin(0.0f));
        LevelPips.Add(Pip);
    }
    CostText = NSCardVisual::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("Cost"),
        FVector2D(98.0f, 151.0f), FVector2D(72.0f, 22.0f), 3);
    CostText->SetJustification(ETextJustify::Right);
    CostText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.77f, 0.24f)));
    CostText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 9));

    DescriptionText = NSCardVisual::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("Description"),
        FVector2D(12.0f, 182.0f), FVector2D(156.0f, 56.0f), 3);
    DescriptionText->SetAutoWrapText(true);
    DescriptionText->SetColorAndOpacity(FSlateColor(FLinearColor(0.77f, 0.80f, 0.79f)));
    DescriptionText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 8));

    MergeText = NSCardVisual::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("Merge"),
        FVector2D(50.0f, 218.0f), FVector2D(80.0f, 24.0f), 5);
    MergeText->SetText(NSLOCTEXT("NSVisual", "MergeReady", "▲ FUSÃO"));
    MergeText->SetJustification(ETextJustify::Center);
    MergeText->SetColorAndOpacity(FSlateColor(FLinearColor(0.28f, 1.0f, 0.50f)));
    MergeText->SetVisibility(ESlateVisibility::Collapsed);
    MergeText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 9));
}

void UNSCardWidget::Configure(const FNSCardInstance* Card, const FNSCardDefinition* Definition,
    const ENSDeckTheme Theme, const UNSVisualCatalogSubsystem* VisualCatalog,
    const bool bHovered, const bool bDragged, const bool bMergePossible)
{
    if (!Card || !Definition)
    {
        SetVisibility(ESlateVisibility::Hidden);
        return;
    }
    SetVisibility(ESlateVisibility::HitTestInvisible);
    const FLinearColor Accent = TypeColor(Definition->Type, Theme);
    const FLinearColor RarityAccent = Definition->CombatDesignVersion ==
        ENSCombatDesignVersion::ModularV2
        ? NSGetOfficialV2RarityColor(Definition->Rarity) : RarityColor(Definition->Rarity);
    const FNSSpecializationDefinition* Specialization = Card->bSpecializationChosen
        ? Definition->Specializations.FindByPredicate([Card](const FNSSpecializationDefinition& Spec)
            { return Spec.SpecializationId == Card->SpecializationId; }) : nullptr;
    if (OuterFrame)
    {
        const FLinearColor BranchColor = Specialization
            ? (Definition->Specializations.IndexOfByPredicate([Specialization](
                const FNSSpecializationDefinition& Spec)
                { return Spec.SpecializationId == Specialization->SpecializationId; }) == 0
                ? FLinearColor(0.96f, 0.70f, 0.22f) : FLinearColor(0.24f, 0.78f, 0.88f))
            : RarityAccent;
        const FLinearColor FrameColor = bMergePossible
            ? FLinearColor(0.24f, 1.0f, 0.48f, 1.0f)
            : (bHovered ? FLinearColor::White : BranchColor);
        OuterFrame->SetBrushColor(FrameColor);
    }
    if (InnerFrame)
    {
        // Fundos preservam a mesma leitura escura de carta em todas as facções;
        // apenas a temperatura varia. Isso impede que uma nova coleção pareça
        // pertencer a outro jogo.
        const FLinearColor Base = Theme == ENSDeckTheme::SteamAge
            ? FLinearColor(0.055f, 0.065f, 0.075f, 0.98f)
            : (Theme == ENSDeckTheme::RoundTable
                ? FLinearColor(0.035f, 0.060f, 0.105f, 0.98f)
                : (Theme == ENSDeckTheme::PowerfulFamily
                    ? FLinearColor(0.090f, 0.030f, 0.040f, 0.98f)
                    : FLinearColor(0.095f, 0.065f, 0.025f, 0.98f)));
        InnerFrame->SetBrushColor(Base);
    }
    if (NameText) NameText->SetText(FText::FromString(Definition->DisplayName));
    if (TypeText) TypeText->SetText(FText::Format(
        NSLOCTEXT("NSVisual", "CardTypeRarity", "{0} - {1}"),
        TypeLabel(Definition->Type), RarityLabel(Definition->Rarity)));
    const int32 VisualLevel = FMath::Clamp(Card->Level, 1, 5);
    const FLinearColor LevelAccent = NSCardVisual::LevelAccent(VisualLevel);
    if (LevelBadgeOuter) LevelBadgeOuter->SetBrushColor(LevelAccent);
    if (LevelBadgeFill) LevelBadgeFill->SetBrushColor(NSCardVisual::LevelFill(LevelAccent));
    for (int32 PipIndex = 0; PipIndex < LevelPips.Num(); ++PipIndex)
        if (LevelPips[PipIndex])
            LevelPips[PipIndex]->SetBrushColor(PipIndex < VisualLevel
                ? LevelAccent : FLinearColor(0.12f, 0.15f, 0.16f, 1.0f));
    if (LevelText) LevelText->SetText(FText::FromString(FString::Printf(TEXT("NV %d%s"),
        VisualLevel, VisualLevel >= 4 ? TEXT(" MAX") : TEXT(""))));
    if (CostText) CostText->SetText(FText::Format(NSLOCTEXT("NSVisual", "CardCost", "{0} OURO"),
        FText::AsNumber(Definition->GoldCost)));
    if (DescriptionText)
    {
        FString Description = Definition->Description;
        if (Definition->CombatDesignVersion == ENSCombatDesignVersion::ModularV2 &&
            Definition->Type == ENSCardType::Warrior)
        {
            const FString Secondary = Definition->SecondaryRole != ENSWarriorRole::None
                ? TEXT(" / ") + NSCardVisual::V2RoleLabel(Definition->SecondaryRole) : TEXT("");
            Description = FString::Printf(
                TEXT("%s%s\nVIDA %.0f  ATQ %.0f  DEF %.0f%%\nACAO: %s\n%s"),
                *NSCardVisual::V2RoleLabel(Definition->PrimaryRole), *Secondary,
                Definition->WarriorStatsV2.MaxHealth, Definition->WarriorStatsV2.Attack,
                Definition->WarriorStatsV2.Defense * 100.0f,
                *Definition->ActionV2.DisplayName, *Definition->ActionV2.Description);
        }
        if (Specialization)
            Description = FString::Printf(TEXT("%s\nCAMINHO: %s%s\n%s"), *Description,
                *Specialization->DisplayName, VisualLevel >= 4 ? TEXT(" | PODER MAXIMO ATIVO") : TEXT(""),
                *Specialization->Description);
        const FString Synergy = SynergyHint(Definition->Ability);
        if (!Synergy.IsEmpty()) Description += TEXT("\nSINERGIA: ") + Synergy;
        DescriptionText->SetText(FText::FromString(Description));
    }
    if (MergeText) MergeText->SetVisibility(bMergePossible
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

    const bool bUsePrototypeBadge =
        (Definition->Deck == ENSDeckTheme::PowerfulFamily ||
            Definition->Deck == ENSDeckTheme::RoundTable) &&
        Definition->CombatDesignVersion == ENSCombatDesignVersion::ModularV2 &&
        Definition->Type == ENSCardType::Warrior;
    bool bUseFallbackGlyph = Definition->Type == ENSCardType::Support ||
        !VisualCatalog || bUsePrototypeBadge;
    if (VisualCatalog && Definition->Type != ENSCardType::Support &&
        !bUsePrototypeBadge)
    {
        const FNSVisualRegion& Region = VisualCatalog->GetCardVisual(Definition->VisualId,
            Definition->Type, Theme, Definition->UnitVariant);
        if (Portrait && Region.Texture)
        {
            NSVisualBrush::ApplyRegion(Portrait, Region);
            const FNSVisualPresentationProfile& Presentation =
                VisualCatalog->GetPresentationProfile(Definition->VisualId,
                    Theme, Definition->UnitVariant);
            Portrait->SetRenderTransformPivot(Presentation.PortraitPivot);
            Portrait->SetRenderScale(Presentation.PortraitScale);
            Portrait->SetColorAndOpacity(FLinearColor::White);
        }
        bUseFallbackGlyph = Region.bFallback;
    }
    if (Portrait) Portrait->SetVisibility(bUseFallbackGlyph
        ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    if (FallbackGlyph)
    {
        FallbackGlyph->SetText(bUsePrototypeBadge
            ? FText::FromString(FString::Printf(TEXT("3D\n%s"),
                *NSCardVisual::V2RoleBadge(Definition->PrimaryRole)))
            : (Definition->Type == ENSCardType::Support
                ? SupportGlyph(Definition->Ability) : FText::FromString(TEXT("?"))));
        FallbackGlyph->SetColorAndOpacity(FSlateColor(Accent));
        FallbackGlyph->SetVisibility(bUseFallbackGlyph
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }

    FWidgetTransform Transform;
    Transform.Scale = bHovered && !bDragged ? FVector2D(1.06f, 1.06f) : FVector2D(1.0f, 1.0f);
    Transform.Translation.Y = bHovered && !bDragged ? -8.0f : 0.0f;
    SetRenderTransformPivot(FVector2D(0.5f, 1.0f));
    SetRenderTransform(Transform);
    SetRenderOpacity(bDragged ? 0.35f : 1.0f);
}

FLinearColor UNSCardWidget::TypeColor(const ENSCardType Type, const ENSDeckTheme Theme)
{
    if (Type == ENSCardType::Support)
        return Theme == ENSDeckTheme::SteamAge
            ? FLinearColor(0.18f, 0.76f, 0.92f)
            : (Theme == ENSDeckTheme::RoundTable
                ? FLinearColor(0.54f, 0.82f, 0.96f)
                : (Theme == ENSDeckTheme::PowerfulFamily
                    ? FLinearColor(0.82f, 0.64f, 0.28f) : FLinearColor(0.18f, 0.72f, 0.84f)));
    return Theme == ENSDeckTheme::SteamAge
        ? FLinearColor(0.82f, 0.35f, 0.18f)
        : (Theme == ENSDeckTheme::RoundTable
            ? FLinearColor(0.92f, 0.70f, 0.24f)
            : (Theme == ENSDeckTheme::PowerfulFamily
                ? FLinearColor(0.74f, 0.18f, 0.24f) : FLinearColor(0.96f, 0.66f, 0.16f)));
}

FText UNSCardWidget::TypeLabel(const ENSCardType Type)
{
    if (Type == ENSCardType::Support) return NSLOCTEXT("NSVisual", "Support", "SUPORTE");
    return NSLOCTEXT("NSVisual", "Warrior", "GUERREIRO");
}

FText UNSCardWidget::SupportGlyph(const ENSCardAbility Ability)
{
    switch (Ability)
    {
    case ENSCardAbility::DesertWind: return FText::FromString(TEXT("VENTO"));
    case ENSCardAbility::EmbalmingShield: return FText::FromString(TEXT("ESCUDO"));
    case ENSCardAbility::NileRiches: return FText::FromString(TEXT("OURO"));
    case ENSCardAbility::PressureOverload: return FText::FromString(TEXT("PRESSÃO"));
    case ENSCardAbility::LubricatedGears: return FText::FromString(TEXT("MARCHA"));
    case ENSCardAbility::FactoryWhistle: return FText::FromString(TEXT("APITO"));
    default: return FText::FromString(TEXT("SUP"));
    }
}

FText UNSCardWidget::RarityLabel(const ENSCardRarity Rarity)
{
    switch (Rarity)
    {
    case ENSCardRarity::Common: return FText::FromString(TEXT("COMUM"));
    case ENSCardRarity::Uncommon: return FText::FromString(TEXT("INCOMUM"));
    case ENSCardRarity::Rare: return FText::FromString(TEXT("RARA"));
    case ENSCardRarity::Epic: return FText::FromString(TEXT("EPICA"));
    default: return FText::GetEmpty();
    }
}

FLinearColor UNSCardWidget::RarityColor(const ENSCardRarity Rarity)
{
    switch (Rarity)
    {
    case ENSCardRarity::Common: return FLinearColor(0.72f, 0.72f, 0.66f);
    case ENSCardRarity::Uncommon: return FLinearColor(0.26f, 0.82f, 0.48f);
    case ENSCardRarity::Rare: return FLinearColor(0.28f, 0.58f, 1.0f);
    case ENSCardRarity::Epic: return FLinearColor(0.72f, 0.34f, 0.94f);
    default: return FLinearColor::White;
    }
}

FString UNSCardWidget::SynergyHint(const ENSCardAbility Ability)
{
    switch (Ability)
    {
    case ENSCardAbility::MedjayBaseGuard:
    case ENSCardAbility::NileFireArrow: return TEXT("Medjay protege Arqueiro proximo (-10% dano)");
    case ENSCardAbility::RaAreaHeal: return TEXT("Sacerdote cura aliados proximos +15%");
    case ENSCardAbility::BastetCritical: return TEXT("Alvo controlado: +10% critico");
    case ENSCardAbility::DesertChariotPush: return TEXT("Carruagem abre espaco ao avancar");
    case ENSCardAbility::KeyGuard:
    case ENSCardAbility::PressureRifle: return TEXT("Fuzileiro protegido: +10% velocidade");
    case ENSCardAbility::ArmoredWelder: return TEXT("Alvo pesado: +10% dano");
    case ENSCardAbility::BoilerWorker:
    case ENSCardAbility::CoalColossus: return TEXT("Proximos: +8% resistencia/velocidade");
    default: return FString();
    }
}
