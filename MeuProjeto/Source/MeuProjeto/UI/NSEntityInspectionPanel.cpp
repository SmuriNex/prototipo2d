#include "UI/NSEntityInspectionPanel.h"

#include "Blueprint/WidgetTree.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSStatusEffectComponent.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "GameplayV2/NSManaComponent.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Units/NSBoardUnit.h"
#include "Visual/NSVisualBrush.h"
#include "Visual/NSVisualCatalogSubsystem.h"
#include "Visual/NSVisualRepresentationSubsystem.h"

namespace
{
    // A ficha usa a identidade neutra do HUD: azul-carvao para leitura, dourado
    // para identidade/raridade e teal apenas para informacao estrategica. Ela
    // nunca herda a cor inteira da faccao, que tornava a tela cansativa.
    constexpr FLinearColor InspectionPanelInk(0.025f, 0.042f, 0.055f, 0.985f);
    constexpr FLinearColor InspectionPanelLine(0.21f, 0.35f, 0.39f, 0.98f);
    constexpr FLinearColor InspectionSectionInk(0.042f, 0.071f, 0.085f, 0.98f);
    constexpr FLinearColor InspectionQuietText(0.66f, 0.75f, 0.77f, 1.0f);
    constexpr FLinearColor InspectionBodyText(0.90f, 0.93f, 0.89f, 1.0f);
    constexpr FLinearColor InspectionLabelText(0.42f, 0.88f, 0.84f, 1.0f);
    constexpr FLinearColor InspectionGold(1.0f, 0.79f, 0.31f, 1.0f);
    constexpr FLinearColor InspectionPositive(0.32f, 0.90f, 0.57f, 1.0f);
    constexpr FLinearColor InspectionNegative(1.0f, 0.46f, 0.35f, 1.0f);
    constexpr FLinearColor InspectionMana(0.48f, 0.82f, 1.0f, 1.0f);

    UTextBlock* MakeLine(UWidgetTree* Tree, UVerticalBox* Box, const FName Name,
        const int32 Size, const FLinearColor& Color, const FMargin& Padding = FMargin())
    {
        UTextBlock* Text = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
        Text->SetAutoWrapText(true);
        Text->SetColorAndOpacity(FSlateColor(Color));
        Text->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), Size));
        if (UVerticalBoxSlot* Slot = Box->AddChildToVerticalBox(Text))
            Slot->SetPadding(Padding);
        return Text;
    }

    UBorder* MakeSection(UWidgetTree* Tree, UVerticalBox* Parent, const FName Name,
        const FLinearColor& Fill = InspectionSectionInk,
        const FLinearColor& Border = InspectionPanelLine)
    {
        UBorder* Section = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
        Section->SetBrush(FSlateRoundedBoxBrush(Fill, 5.0f, Border, 0.85f));
        Section->SetPadding(FMargin(7.0f, 5.0f));
        if (UVerticalBoxSlot* Slot = Parent->AddChildToVerticalBox(Section))
            Slot->SetPadding(FMargin(0.0f, 3.0f));
        return Section;
    }

    UBorder* MakeDetailSection(UWidgetTree* Tree, UVerticalBox* Parent, const FName Name,
        const FString& Heading, const FLinearColor& Accent, TObjectPtr<UTextBlock>& OutDetails)
    {
        UBorder* Section = MakeSection(Tree, Parent, Name,
            FLinearColor(0.030f, 0.055f, 0.067f, 0.98f),
            FLinearColor(Accent.R, Accent.G, Accent.B, 0.48f));
        UVerticalBox* Box = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),
            *FString::Printf(TEXT("%sBox"), *Name.ToString()));
        Section->SetContent(Box);
        MakeLine(Tree, Box, *FString::Printf(TEXT("%sHeading"), *Name.ToString()), 9,
            Accent)->SetText(FText::FromString(Heading));
        OutDetails = MakeLine(Tree, Box, *FString::Printf(TEXT("%sText"), *Name.ToString()), 9,
            InspectionQuietText, FMargin(0.0f, 2.0f, 0.0f, 0.0f));
        return Section;
    }

    const FNSCardDefinition* DefinitionFor(const UWorld* World, const FName CardId)
    {
        const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
        const UNSCardCatalogSubsystem* Catalog = GI
            ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        return Catalog ? Catalog->FindCard(CardId) : nullptr;
    }

    FString UnitNameFor(const UWorld* World, const ANSBoardUnit* Unit)
    {
        if (!Unit) return TEXT("UNIDADE DESCONHECIDA");
        if (const FNSCardDefinition* Definition = DefinitionFor(World, Unit->GetCardId()))
            return Definition->DisplayName;

        switch (Unit->GetUnitKind())
        {
        case ENSBoardUnitKind::Soldier:
            return Unit->GetUnitTeam() == ENSBoardUnitTeam::Player
                ? TEXT("SOLDADO DA BASE") : TEXT("SOLDADO ADVERSARIO");
        case ENSBoardUnitKind::Enemy:
            return TEXT("INVASOR INIMIGO");
        default:
            return TEXT("GUERREIRO SEM CARTA");
        }
    }

    FString UnitKindLabel(const ANSBoardUnit* Unit)
    {
        if (!Unit) return TEXT("UNIDADE");
        switch (Unit->GetUnitKind())
        {
        case ENSBoardUnitKind::Soldier: return TEXT("TROPA DA BASE");
        case ENSBoardUnitKind::Enemy: return TEXT("TROPA DE INVASAO");
        default: return TEXT("GUERREIRO");
        }
    }

    FString RoleLabel(const ENSCombatRole Role)
    {
        switch (Role)
        {
        case ENSCombatRole::Tank: return TEXT("TANQUE");
        case ENSCombatRole::Assassin: return TEXT("ASSASSINO");
        case ENSCombatRole::Ranged: return TEXT("A DISTANCIA");
        case ENSCombatRole::Bruiser: return TEXT("BRIGAO");
        case ENSCombatRole::Support: return TEXT("SUPORTE");
        case ENSCombatRole::Disruptor: return TEXT("CONTROLE");
        case ENSCombatRole::AntiTank: return TEXT("ANTI-TANQUE");
        default: return TEXT("VERSATIL");
        }
    }

    FString RoleLabelV2(const ENSWarriorRole Role)
    {
        switch (Role)
        {
        case ENSWarriorRole::Tank: return TEXT("TANQUE");
        case ENSWarriorRole::Duelist: return TEXT("DUELISTA");
        case ENSWarriorRole::Assassin: return TEXT("ASSASSINO");
        case ENSWarriorRole::Support: return TEXT("SUPORTE");
        case ENSWarriorRole::Marksman: return TEXT("ATIRADOR");
        default: return TEXT("COMBATENTE");
        }
    }

    FString PrototypeRoleBadge(const ENSWarriorRole Role)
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

    FString UnitRoleLabel(const ANSBoardUnit* Unit, const FNSCardDefinition* Definition,
        const ENSCombatRole Role)
    {
        if (!Definition)
        {
            if (Unit && Unit->GetUnitKind() == ENSBoardUnitKind::Soldier)
                return TEXT("DEFESA DA BASE");
            if (Unit && Unit->GetUnitKind() == ENSBoardUnitKind::Enemy)
                return TEXT("FORCA INVASORA");
            return TEXT("COMBATENTE");
        }
        return RoleLabel(Role);
    }

    FString RarityLabel(const ENSCardRarity Rarity)
    {
        switch (Rarity)
        {
        case ENSCardRarity::Uncommon: return TEXT("INCOMUM");
        case ENSCardRarity::Rare: return TEXT("RARA");
        case ENSCardRarity::Epic: return TEXT("EPICA");
        default: return TEXT("COMUM");
        }
    }

    FLinearColor RarityColor(const ENSCardRarity Rarity)
    {
        switch (Rarity)
        {
        case ENSCardRarity::Uncommon: return FLinearColor(0.26f, 0.84f, 0.48f);
        case ENSCardRarity::Rare: return FLinearColor(1.0f, 0.78f, 0.22f);
        case ENSCardRarity::Epic: return FLinearColor(0.76f, 0.36f, 0.96f);
        default: return FLinearColor(0.88f, 0.88f, 0.88f);
        }
    }

    FString SideLabel(const ENSBoardUnitTeam Team)
    {
        return Team == ENSBoardUnitTeam::Player ? TEXT("SEU LADO") : TEXT("LADO INIMIGO");
    }

    FString CellLabel(const int32 Row, const int32 Column)
    {
        const TCHAR ColumnLetter = static_cast<TCHAR>(TEXT('A') + FMath::Max(0, Column));
        return FString::Printf(TEXT("%c%d"), ColumnLetter, FMath::Max(0, Row) + 1);
    }

    FString PublicName(const FName InternalName)
    {
        FString Value = InternalName.IsNone() ? TEXT("SEM NOME") : InternalName.ToString();
        Value.ReplaceInline(TEXT("_"), TEXT(" "));
        return Value.ToUpper();
    }

    FString PersistenceLabel(const ENSBuffPersistence Persistence)
    {
        switch (Persistence)
        {
        case ENSBuffPersistence::PermanentMatch: return TEXT("NA PARTIDA");
        case ENSBuffPersistence::TemporaryRound: return TEXT("NESTA RODADA");
        default: return TEXT("NESTE COMBATE");
        }
    }

    FString BuffLine(const FNSBuffInstance& Buff)
    {
        const FString Name = Buff.DisplayName.IsEmpty() ? PublicName(Buff.Source) : Buff.DisplayName;
        FString Line = FString::Printf(TEXT("- %s — %s"), *Name, *PersistenceLabel(Buff.Persistence));
        if (Buff.Stacks > 1)
            Line += FString::Printf(TEXT("  x%d"), Buff.Stacks);
        if (!Buff.IsPermanent() && Buff.RemainingDuration > 0.0f)
            Line += FString::Printf(TEXT("  %.1fs"), Buff.RemainingDuration);
        return Line;
    }

    FString BuildEffectLines(const ANSBoardUnit* Unit)
    {
        if (!Unit) return TEXT("Nenhum efeito ativo");
        TArray<FString> Lines;
        TArray<FNSBuffInstance> Buffs;
        Unit->GetInspectionBuffs(Buffs);
        const int32 VisibleBuffs = FMath::Min(5, Buffs.Num());
        for (int32 Index = 0; Index < VisibleBuffs; ++Index)
            Lines.Add(BuffLine(Buffs[Index]));
        if (Buffs.Num() > VisibleBuffs)
            Lines.Add(FString::Printf(TEXT("+%d efeitos adicionais"), Buffs.Num() - VisibleBuffs));

        if (const UNSStatusEffectComponent* StatusComponent = Unit->GetStatusEffectComponent())
        {
            const TArray<FNSActiveStatusEffect>& Statuses = StatusComponent->GetActiveStatuses();
            const int32 VisibleStatuses = FMath::Min(4, Statuses.Num());
            for (int32 Index = 0; Index < VisibleStatuses; ++Index)
            {
                const FNSActiveStatusEffect& Status = Statuses[Index];
                FString Line = FString::Printf(TEXT("%s %s  %.1fs"),
                    Status.bPositive ? TEXT("+ ") : TEXT("- "), *Status.DisplayName,
                    Status.RemainingDuration);
                if (Status.CurrentStacks > 1)
                    Line += FString::Printf(TEXT("  x%d"), Status.CurrentStacks);
                Lines.Add(Line);
            }
            if (Statuses.Num() > VisibleStatuses)
                Lines.Add(FString::Printf(TEXT("+%d estados adicionais"), Statuses.Num() - VisibleStatuses));
        }
        return Lines.IsEmpty() ? TEXT("Nenhum efeito ativo") : FString::Join(Lines, TEXT("\n"));
    }

    ENSDeckTheme ThemeForVisualId(const FName VisualId, const FNSCardDefinition* Definition)
    {
        if (Definition && Definition->Deck != ENSDeckTheme::None)
            return Definition->Deck;
        const FString Id = VisualId.ToString().ToLower();
        if (Id.Contains(TEXT("steam")) || Id.Contains(TEXT("brass")) || Id.Contains(TEXT("tesla")))
            return ENSDeckTheme::SteamAge;
        if (Id.Contains(TEXT("round")) || Id.Contains(TEXT("arthur")) || Id.Contains(TEXT("avalon")))
            return ENSDeckTheme::RoundTable;
        if (Id.Contains(TEXT("family")) || Id.Contains(TEXT("rat")) || Id.Contains(TEXT("mafia")))
            return ENSDeckTheme::PowerfulFamily;
        return ENSDeckTheme::LandsOfPharaoh;
    }

    void ApplyPortrait(UImage* Portrait, UTextBlock* PrototypeGlyph, UBorder* Frame,
        const UWorld* World,
        const ANSBoardUnit* Unit, const FNSCardDefinition* Definition,
        const FLinearColor& Accent)
    {
        if (!Portrait || !PrototypeGlyph || !Frame) return;
        Frame->SetBrush(FSlateRoundedBoxBrush(FLinearColor(Accent.R * 0.16f,
            Accent.G * 0.16f, Accent.B * 0.16f, 1.0f), 6.0f, Accent, 1.2f));
        Portrait->SetVisibility(ESlateVisibility::Collapsed);
        PrototypeGlyph->SetVisibility(ESlateVisibility::Collapsed);
        // A ficha nunca inventa uma ilustracao de carta: somente a VisualId da
        // unidade atualmente em campo pode preencher o retrato.
        if (!World || !Unit || Unit->GetVisualId().IsNone()) return;

        // O backend de primitives nao possui retratos finais por contrato. Em vez
        // de consultar o catalogo historico (e exibir um quadro vazio/fallback), a
        // ficha usa o mesmo badge geometrico de funcao para todas as faccoes.
        // Isto deixa explicito que a representacao e provisoria sem inventar arte.
        const UNSVisualRepresentationSubsystem* Representation =
            World->GetSubsystem<UNSVisualRepresentationSubsystem>();
        if (Representation && Representation->GetEffectiveRepresentationMode() ==
            ENSVisualRepresentationMode::PrototypePrimitive3D)
        {
            Frame->SetBrush(FSlateRoundedBoxBrush(FLinearColor(Accent.R * 0.24f,
                Accent.G * 0.24f, Accent.B * 0.24f, 1.0f), 6.0f, Accent, 1.2f));
            PrototypeGlyph->SetText(FText::FromString(FString::Printf(TEXT("3D\n%s"),
                *PrototypeRoleBadge(Unit->GetPrimaryRoleV2()))));
            PrototypeGlyph->SetColorAndOpacity(FSlateColor(Accent));
            PrototypeGlyph->SetVisibility(ESlateVisibility::HitTestInvisible);
            return;
        }

        const UGameInstance* GI = World->GetGameInstance();
        const UNSVisualCatalogSubsystem* Catalog = GI
            ? GI->GetSubsystem<UNSVisualCatalogSubsystem>() : nullptr;
        if (!Catalog) return;
        const ENSDeckTheme Theme = ThemeForVisualId(Unit->GetVisualId(), Definition);
        const FNSVisualRegion& Region = Catalog->GetPortraitVisual(Unit->GetVisualId(),
            Theme, Unit->GetVariant());
        if (!Region.Texture || Region.bFallback) return;
        NSVisualBrush::ApplyRegion(Portrait, Region);
        const FNSVisualPresentationProfile& Presentation = Catalog->GetPresentationProfile(
            Unit->GetVisualId(), Theme, Unit->GetVariant());
        Portrait->SetRenderTransformPivot(Presentation.PortraitPivot);
        Portrait->SetRenderScale(Presentation.PortraitScale);
        Portrait->SetColorAndOpacity(FLinearColor::White);
        Portrait->SetVisibility(ESlateVisibility::HitTestInvisible);
    }

    FString BuildSynergyText(const ANSBoardUnit* Unit)
    {
        if (!Unit || Unit->GetActiveSynergySources().IsEmpty())
            return TEXT("Nenhuma sinergia ativa");
        TArray<FString> Names;
        Names.Reserve(Unit->GetActiveSynergySources().Num());
        for (const FName Source : Unit->GetActiveSynergySources())
            Names.Add(PublicName(Source));
        return FString::Join(Names, TEXT("  |  "));
    }

    FString SpecialTypeLabel(const ENSGameplayV2SpecialType Type)
    {
        switch (Type)
        {
        case ENSGameplayV2SpecialType::Damage: return TEXT("DANO");
        case ENSGameplayV2SpecialType::Heal: return TEXT("CURA");
        case ENSGameplayV2SpecialType::Utility: return TEXT("UTILIDADE");
        default: return TEXT("SEM EFEITO");
        }
    }

    FString SpecialTargetLabel(const ENSGameplayV2SpecialTarget Target)
    {
        switch (Target)
        {
        case ENSGameplayV2SpecialTarget::Ally: return TEXT("ALIADO");
        case ENSGameplayV2SpecialTarget::Self: return TEXT("PROPRIA UNIDADE");
        default: return TEXT("INIMIGO");
        }
    }
}

void UNSEntityInspectionPanel::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;

    Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("InspectBackground"));
    Background->SetBrush(FSlateRoundedBoxBrush(InspectionPanelInk, 8.0f,
        InspectionPanelLine, 1.35f));
    Background->SetPadding(FMargin(8.0f));
    WidgetTree->RootWidget = Background;
    UVerticalBox* Root = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InspectRoot"));
    Background->SetContent(Root);

    HeaderBackground = MakeSection(WidgetTree, Root, TEXT("InspectHeader"),
        FLinearColor(0.055f, 0.085f, 0.098f, 0.99f));
    HeaderBackground->SetPadding(FMargin(6.0f));
    UHorizontalBox* HeaderRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("InspectHeaderRow"));
    HeaderBackground->SetContent(HeaderRow);

    USizeBox* PortraitSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("InspectPortraitSize"));
    PortraitSize->SetWidthOverride(62.0f);
    PortraitSize->SetHeightOverride(62.0f);
    PortraitFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("InspectPortraitFrame"));
    PortraitFrame->SetPadding(FMargin(2.0f));
    UOverlay* PortraitLayers = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("InspectPortraitLayers"));
    Portrait = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("InspectPortrait"));
    PortraitLayers->AddChildToOverlay(Portrait);
    PortraitGlyph = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("InspectPrototypeGlyph"));
    PortraitGlyph->SetJustification(ETextJustify::Center);
    PortraitGlyph->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 11));
    PortraitGlyph->SetShadowOffset(FVector2D(1.0f, 1.0f));
    PortraitGlyph->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f));
    if (UOverlaySlot* GlyphSlot = PortraitLayers->AddChildToOverlay(PortraitGlyph))
    {
        GlyphSlot->SetHorizontalAlignment(HAlign_Center);
        GlyphSlot->SetVerticalAlignment(VAlign_Center);
    }
    PortraitFrame->SetContent(PortraitLayers);
    PortraitSize->AddChild(PortraitFrame);
    if (UHorizontalBoxSlot* PortraitSlot = HeaderRow->AddChildToHorizontalBox(PortraitSize))
        PortraitSlot->SetPadding(FMargin(0.0f, 0.0f, 7.0f, 0.0f));

    UVerticalBox* HeaderText = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InspectHeaderText"));
    if (UHorizontalBoxSlot* HeaderSlot = HeaderRow->AddChildToHorizontalBox(HeaderText))
        HeaderSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Title = MakeLine(WidgetTree, HeaderText, TEXT("InspectTitle"), 14, InspectionGold);
    Identity = MakeLine(WidgetTree, HeaderText, TEXT("InspectIdentity"), 9,
        InspectionQuietText,
        FMargin(0.0f, 2.0f, 0.0f, 0.0f));

    UBorder* VitalSection = MakeSection(WidgetTree, Root, TEXT("InspectVitals"),
        FLinearColor(0.032f, 0.068f, 0.072f, 0.98f), FLinearColor(0.24f, 0.70f, 0.61f, 0.58f));
    UVerticalBox* Vitals = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InspectVitalLines"));
    VitalSection->SetContent(Vitals);
    MakeLine(WidgetTree, Vitals, TEXT("InspectVitalHeading"), 9,
        InspectionLabelText)->SetText(FText::FromString(TEXT("RESISTENCIA")));
    HealthLabel = MakeLine(WidgetTree, Vitals, TEXT("InspectHealth"), 10,
        InspectionBodyText,
        FMargin(0.0f, 2.0f, 0.0f, 0.0f));
    HealthBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("InspectHealthBar"));
    HealthBar->SetPercent(1.0f);
    HealthBar->SetFillColorAndOpacity(InspectionPositive);
    if (UVerticalBoxSlot* HealthBarSlot = Vitals->AddChildToVerticalBox(HealthBar))
        HealthBarSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 3.0f));
    ShieldLabel = MakeLine(WidgetTree, Vitals, TEXT("InspectShield"), 9,
        FLinearColor(0.48f, 0.76f, 1.0f));
    ShieldBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("InspectShieldBar"));
    ShieldBar->SetPercent(0.0f);
    ShieldBar->SetFillColorAndOpacity(FLinearColor(0.30f, 0.66f, 0.96f));
    if (UVerticalBoxSlot* ShieldBarSlot = Vitals->AddChildToVerticalBox(ShieldBar))
        ShieldBarSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
    ManaLabel = MakeLine(WidgetTree, Vitals, TEXT("InspectMana"), 9,
        InspectionMana, FMargin(0.0f, 4.0f, 0.0f, 0.0f));
    ManaBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("InspectManaBar"));
    ManaBar->SetPercent(0.0f);
    ManaBar->SetFillColorAndOpacity(InspectionMana);
    if (UVerticalBoxSlot* ManaBarSlot = Vitals->AddChildToVerticalBox(ManaBar))
        ManaBarSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));

    UBorder* AttributeSection = MakeSection(WidgetTree, Root, TEXT("InspectAttributes"),
        FLinearColor(0.038f, 0.056f, 0.072f, 0.98f), FLinearColor(0.28f, 0.42f, 0.52f, 0.52f));
    UVerticalBox* AttributeBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InspectAttributeBox"));
    AttributeSection->SetContent(AttributeBox);
    MakeLine(WidgetTree, AttributeBox, TEXT("InspectAttributeHeading"), 9,
        InspectionLabelText)->SetText(FText::FromString(TEXT("ATRIBUTOS")));
    UHorizontalBox* StatColumns = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("InspectStatColumns"));
    if (UVerticalBoxSlot* ColumnsSlot = AttributeBox->AddChildToVerticalBox(StatColumns))
        ColumnsSlot->SetPadding(FMargin(0.0f, 2.0f));
    UVerticalBox* PowerColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InspectPowerColumn"));
    UVerticalBox* TempoColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InspectTempoColumn"));
    if (UHorizontalBoxSlot* PowerSlot = StatColumns->AddChildToHorizontalBox(PowerColumn))
        PowerSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    if (UHorizontalBoxSlot* TempoSlot = StatColumns->AddChildToHorizontalBox(TempoColumn))
        TempoSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Stats = MakeLine(WidgetTree, PowerColumn, TEXT("InspectStats"), 9,
        InspectionBodyText);
    TempoStats = MakeLine(WidgetTree, TempoColumn, TEXT("InspectTempoStats"), 9,
        InspectionBodyText);

    UBorder* DetailsSection = MakeSection(WidgetTree, Root, TEXT("InspectDetailsSection"),
        FLinearColor(0.028f, 0.046f, 0.060f, 0.985f), FLinearColor(0.20f, 0.36f, 0.40f, 0.58f));
    DetailsScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("InspectDetailsScroll"));
    DetailsScroll->SetScrollBarVisibility(ESlateVisibility::Visible);
    DetailsSection->SetContent(DetailsScroll);
    DetailsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InspectDetailLines"));
    DetailsScroll->AddChild(DetailsBox);
    CombatSection = MakeDetailSection(WidgetTree, DetailsBox, TEXT("InspectCombatSection"),
        TEXT("REGISTRO DO COMBATE"), InspectionGold, CombatDetails);
    SynergySection = MakeDetailSection(WidgetTree, DetailsBox, TEXT("InspectSynergySection"),
        TEXT("SINERGIAS"), InspectionLabelText, SynergyDetails);
    EffectsSection = MakeDetailSection(WidgetTree, DetailsBox, TEXT("InspectEffectsSection"),
        TEXT("EFEITOS ATIVOS"), FLinearColor(0.55f, 0.72f, 1.0f), EffectsDetails);
    ActionSection = MakeDetailSection(WidgetTree, DetailsBox, TEXT("InspectActionSection"),
        TEXT("HABILIDADE"), FLinearColor(0.78f, 0.63f, 1.0f), ActionDetails);
    if (UVerticalBoxSlot* DetailsSlot = Cast<UVerticalBoxSlot>(DetailsSection->Slot))
        DetailsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

    Footer = MakeLine(WidgetTree, Root, TEXT("InspectFooter"), 8,
        FLinearColor(0.58f, 0.66f, 0.68f), FMargin(3.0f, 4.0f, 3.0f, 0.0f));
    Footer->SetJustification(ETextJustify::Center);
    ClearEntity();
}

void UNSEntityInspectionPanel::ShowUnit(const ANSBoardUnit* Unit)
{
    if (!Unit) { ClearEntity(); return; }
    bHasInspectedEntity = true;
    InspectedInstanceId = Unit->GetSourceCardInstanceId();
    const FNSResolvedUnitStats S = Unit->GetResolvedStats();
    const FNSCardDefinition* Definition = DefinitionFor(GetWorld(), Unit->GetCardId());
    const bool bV2 = Unit->GetCombatDesignVersion() == ENSCombatDesignVersion::ModularV2;
    const FLinearColor Accent = bV2 ? NSGetOfficialV2RarityColor(S.Rarity) : RarityColor(S.Rarity);
    HeaderBackground->SetBrush(FSlateRoundedBoxBrush(FLinearColor(Accent.R * 0.12f,
        Accent.G * 0.12f, Accent.B * 0.12f, 0.98f), 5.0f, Accent, 1.0f));
    ApplyPortrait(Portrait, PortraitGlyph, PortraitFrame, GetWorld(), Unit, Definition, Accent);

    Title->SetColorAndOpacity(FSlateColor(Accent));
    Title->SetText(FText::FromString(UnitNameFor(GetWorld(), Unit)));
    const FString Role = bV2
        ? RoleLabelV2(Unit->GetPrimaryRoleV2()) +
            (Unit->GetSecondaryRoleV2() != ENSWarriorRole::None
                ? TEXT(" / ") + RoleLabelV2(Unit->GetSecondaryRoleV2()) : TEXT(""))
        : UnitRoleLabel(Unit, Definition, S.CombatRole);
    Identity->SetText(FText::FromString(FString::Printf(TEXT("%s  |  %s  |  %s\n%s  |  NV %d  |  POSICAO %s"),
        *UnitKindLabel(Unit), *Role, *SideLabel(Unit->GetUnitTeam()), *RarityLabel(S.Rarity),
        S.Level, *CellLabel(Unit->GetGridRow(), Unit->GetGridColumn()))));

    const float HealthPercent = S.MaxHealth > KINDA_SMALL_NUMBER
        ? FMath::Clamp(S.CurrentHealth / S.MaxHealth, 0.0f, 1.0f) : 0.0f;
    HealthLabel->SetText(FText::FromString(FString::Printf(TEXT("VIDA  %.0f / %.0f"),
        S.CurrentHealth, S.MaxHealth)));
    HealthBar->SetPercent(HealthPercent);
    HealthBar->SetFillColorAndOpacity(HealthPercent > 0.50f ? InspectionPositive
        : (HealthPercent > 0.25f ? InspectionGold : InspectionNegative));
    ShieldLabel->SetText(FText::FromString(FString::Printf(TEXT("ESCUDO  %.0f"), S.Shield)));
    ShieldBar->SetPercent(S.MaxHealth > KINDA_SMALL_NUMBER
        ? FMath::Clamp(S.Shield / S.MaxHealth, 0.0f, 1.0f) : 0.0f);
    const UNSManaComponent* Mana = Unit->GetManaComponent();
    if (Mana && Mana->IsGameplayV2Enabled())
    {
        ManaLabel->SetText(FText::FromString(FString::Printf(TEXT("MANA  %.0f / %.0f"),
            Mana->GetCurrentMana(), Mana->GetMaxMana())));
        ManaBar->SetPercent(Mana->GetManaNormalized());
        ManaBar->SetFillColorAndOpacity(Mana->IsManaFull() ? InspectionGold : InspectionMana);
    }
    else
    {
        ManaLabel->SetText(FText::FromString(TEXT("MANA  INDISPONIVEL")));
        ManaBar->SetPercent(0.0f);
        ManaBar->SetFillColorAndOpacity(InspectionMana);
    }

    const float Dps = S.Attack * S.AttackSpeed;
    if (bV2)
    {
        const bool bDamageAction = Unit->GetActionDefinitionV2().IsOffensiveDamageAction();
        Stats->SetText(FText::FromString(FString::Printf(
            TEXT("VIDA MAX.  %.0f\nATAQUE  %.1f\nDEFESA  %.0f%%\nCRITICO  %.0f%% x%.2f"),
            S.MaxHealth, S.Attack, S.Defense * 100.0f, S.CriticalChance * 100.0f,
            S.CriticalDamage)));
        TempoStats->SetText(FText::FromString(FString::Printf(
            TEXT("%s  %.2f\nMOVIMENTO  %.2f\nALCANCE  %.2f\nROUBO DE VIDA  %.0f%%"),
            bDamageAction ? TEXT("ACOES/S") : TEXT("RITMO"), S.AttackSpeed,
            S.MoveSpeed, S.Range, S.LifeSteal * 100.0f)));
    }
    else
    {
        Stats->SetText(FText::FromString(FString::Printf(
            TEXT("ATAQUE  %.1f\nDANO/S  %.1f\nDEFESA  %.1f\nCRITICO  %.0f%% x%.1f"),
            S.Attack, Dps, S.Defense, S.CriticalChance * 100.0f, S.CriticalDamage)));
        TempoStats->SetText(FText::FromString(FString::Printf(
            TEXT("ATAQUES/S  %.2f\nMOVIMENTO  %.2f\nALCANCE  %.2f\nVENDA  %d OURO"),
            S.AttackSpeed, S.MoveSpeed, S.Range, S.SaleValue)));
    }

    CombatDetails->SetText(FText::FromString(FString::Printf(
        TEXT("DANO CAUSADO  %.0f  |  RECEBIDO  %.0f\nCURA  %.0f  |  ELIMINACOES  %d"),
        Unit->GetCombatDamageDealt(), Unit->GetCombatDamageReceived(), Unit->GetCombatHealingDone(),
        Unit->GetCombatEliminations())));
    SynergyDetails->SetText(FText::FromString(BuildSynergyText(Unit)));
    EffectsDetails->SetText(FText::FromString(BuildEffectLines(Unit)));

    FString AbilityText;
    if (bV2 && !Unit->GetActionDefinitionV2().DisplayName.IsEmpty())
    {
        AbilityText = Unit->GetActionDefinitionV2().DisplayName;
        if (!Unit->GetActionDefinitionV2().Description.IsEmpty())
            AbilityText += TEXT("\n") + Unit->GetActionDefinitionV2().Description;
    }
    else if (Definition && !Definition->Description.IsEmpty())
    {
        AbilityText = Definition->Description;
    }
    else
    {
        AbilityText = TEXT("Esta unidade nao possui habilidade adicional visivel.");
    }
    if (Mana && Mana->IsGameplayV2Enabled() &&
        Mana->GetSpecialDefinition().IsValid())
    {
        const FNSPrototypeSpecialDefinition& Special = Mana->GetSpecialDefinition();
        const FString SpecialName = Special.DisplayName.IsEmpty()
            ? PublicName(Special.SpecialId) : Special.DisplayName;
        FString SpecialText = FString::Printf(
            TEXT("ESPECIAL V2: %s\n%s  |  ALVO: %s  |  MANA: 100\nAUTOATIVA AO ATINGIR 100 MANA"),
            *SpecialName, *SpecialTypeLabel(Special.Type),
            *SpecialTargetLabel(Special.Target));
        if (!Special.Description.IsEmpty())
            SpecialText += TEXT("\n") + Special.Description;
        AbilityText = SpecialText + TEXT("\n\nATAQUE BASICO\n") + AbilityText;
    }
    ActionDetails->SetText(FText::FromString(AbilityText));
    Footer->SetText(FText::FromString(TEXT("ESC ou clique em uma area vazia para fechar")));
    SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UNSEntityInspectionPanel::ClearEntity()
{
    bHasInspectedEntity = false;
    InspectedInstanceId.Invalidate();
    if (Title) Title->SetText(FText::GetEmpty());
    if (Identity) Identity->SetText(FText::GetEmpty());
    if (HealthLabel) HealthLabel->SetText(FText::GetEmpty());
    if (HealthBar) HealthBar->SetPercent(0.0f);
    if (ShieldLabel) ShieldLabel->SetText(FText::GetEmpty());
    if (ShieldBar) ShieldBar->SetPercent(0.0f);
    if (ManaLabel) ManaLabel->SetText(FText::GetEmpty());
    if (ManaBar) ManaBar->SetPercent(0.0f);
    if (Stats) Stats->SetText(FText::GetEmpty());
    if (TempoStats) TempoStats->SetText(FText::GetEmpty());
    if (CombatDetails) CombatDetails->SetText(FText::GetEmpty());
    if (SynergyDetails) SynergyDetails->SetText(FText::GetEmpty());
    if (EffectsDetails) EffectsDetails->SetText(FText::GetEmpty());
    if (ActionDetails) ActionDetails->SetText(FText::GetEmpty());
    if (Footer) Footer->SetText(FText::GetEmpty());
    SetVisibility(ESlateVisibility::Collapsed);
}

FString UNSEntityInspectionPanel::GetRenderedTitle() const
{
    return Title ? Title->GetText().ToString() : FString();
}

FString UNSEntityInspectionPanel::GetRenderedIdentity() const
{
    return Identity ? Identity->GetText().ToString() : FString();
}

FString UNSEntityInspectionPanel::GetRenderedStats() const
{
    return FString::Printf(TEXT("ATRIBUTOS\n%s\n%s"),
        Stats ? *Stats->GetText().ToString() : TEXT(""),
        TempoStats ? *TempoStats->GetText().ToString() : TEXT(""));
}

FString UNSEntityInspectionPanel::GetRenderedDetails() const
{
    return FString::Printf(TEXT("REGISTRO DO COMBATE\n%s\n\nSINERGIAS\n%s\n\nEFEITOS ATIVOS\n%s\n\nHABILIDADE\n%s"),
        CombatDetails ? *CombatDetails->GetText().ToString() : TEXT(""),
        SynergyDetails ? *SynergyDetails->GetText().ToString() : TEXT(""),
        EffectsDetails ? *EffectsDetails->GetText().ToString() : TEXT(""),
        ActionDetails ? *ActionDetails->GetText().ToString() : TEXT(""));
}

FString UNSEntityInspectionPanel::GetRenderedManaText() const
{
    return ManaLabel ? ManaLabel->GetText().ToString() : FString();
}

float UNSEntityInspectionPanel::GetRenderedManaPercent() const
{
    return ManaBar ? ManaBar->GetPercent() : 0.0f;
}

FString UNSEntityInspectionPanel::GetRenderedSpecialText() const
{
    return ActionDetails ? ActionDetails->GetText().ToString() : FString();
}

bool UNSEntityInspectionPanel::HasRichLayout() const
{
    return Background && HeaderBackground && PortraitFrame && Portrait && Title && Identity &&
        HealthLabel && HealthBar && ShieldLabel && ShieldBar && ManaLabel && ManaBar &&
        Stats && TempoStats &&
        DetailsScroll && DetailsBox && CombatSection && CombatDetails && SynergySection &&
        SynergyDetails && EffectsSection && EffectsDetails && ActionSection && ActionDetails && Footer;
}
