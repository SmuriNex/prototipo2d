#include "UI/NSEntityInspectionPanel.h"

#include "Blueprint/WidgetTree.h"
#include "Board/NSBoardField.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Units/NSBoardUnit.h"
#include "Visual/NSVisualBrush.h"
#include "Visual/NSVisualCatalogSubsystem.h"

namespace
{
    constexpr FLinearColor PanelInk(0.018f, 0.027f, 0.034f, 0.975f);
    constexpr FLinearColor PanelLine(0.18f, 0.25f, 0.27f, 0.98f);
    constexpr FLinearColor QuietText(0.68f, 0.75f, 0.75f, 1.0f);
    constexpr FLinearColor BodyText(0.88f, 0.91f, 0.86f, 1.0f);
    constexpr FLinearColor LabelText(0.62f, 0.86f, 0.88f, 1.0f);

    UTextBlock* MakeLine(UWidgetTree* Tree, UVerticalBox* Box, const FName Name,
        const int32 Size, const FLinearColor Color, const FMargin& Padding = FMargin())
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
        const FLinearColor& Tint)
    {
        UBorder* Section = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
        Section->SetBrush(FSlateRoundedBoxBrush(Tint, 4.0f, FLinearColor(0.18f, 0.28f, 0.30f, 0.60f), 0.8f));
        Section->SetPadding(FMargin(7.0f, 5.0f));
        if (UVerticalBoxSlot* Slot = Parent->AddChildToVerticalBox(Section))
            Slot->SetPadding(FMargin(0.0f, 3.0f));
        return Section;
    }

    const FNSCardDefinition* DefinitionFor(const UWorld* World, const FName CardId)
    {
        const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
        const UNSCardCatalogSubsystem* Catalog = GI
            ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        return Catalog ? Catalog->FindCard(CardId) : nullptr;
    }

    FString NameFor(const UWorld* World, const FName CardId)
    {
        const FNSCardDefinition* Definition = DefinitionFor(World, CardId);
        return Definition ? Definition->DisplayName : CardId.ToString();
    }

    // Soldados da Base e invasores simples nao nascem de uma carta do deck.
    // Nunca deixe a ficha deles herdar o NAME_None como nome: para o jogador
    // eles continuam sendo unidades legiveis e importantes do combate.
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
        case ENSCombatRole::Ranged: return TEXT("DISTANCIA");
        case ENSCombatRole::Bruiser: return TEXT("BRIGAO");
        case ENSCombatRole::Support: return TEXT("SUPORTE");
        case ENSCombatRole::Disruptor: return TEXT("CONTROLE");
        case ENSCombatRole::AntiTank: return TEXT("ANTI-TANQUE");
        default: return TEXT("VERSATIL");
        }
    }

    FString UnitRoleLabel(const ANSBoardUnit* Unit, const FNSCardDefinition* Definition,
        const ENSCombatRole Role)
    {
        // O papel das tropas sem CardId e definido pelo seu tipo de gameplay,
        // nao pelo valor padrao "None" do catalogo de cartas.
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
        case ENSCardRarity::Rare: return FLinearColor(0.28f, 0.62f, 1.0f);
        case ENSCardRarity::Epic: return FLinearColor(0.76f, 0.36f, 0.96f);
        default: return FLinearColor(0.90f, 0.78f, 0.35f);
        }
    }

    FString SideLabel(const ENSBoardUnitTeam Team)
    {
        return Team == ENSBoardUnitTeam::Player ? TEXT("SEU CAMPO") : TEXT("CAMPO INIMIGO");
    }

    FString CellLabel(const int32 Row, const int32 Column)
    {
        const TCHAR ColumnLetter = static_cast<TCHAR>(TEXT('A') + FMath::Max(0, Column));
        return FString::Printf(TEXT("%c%d"), ColumnLetter, FMath::Max(0, Row) + 1);
    }

    FString PersistenceLabel(const ENSBuffPersistence Persistence)
    {
        switch (Persistence)
        {
        case ENSBuffPersistence::PermanentMatch: return TEXT("PARTIDA");
        case ENSBuffPersistence::TemporaryRound: return TEXT("RODADA");
        default: return TEXT("COMBATE");
        }
    }

    FString BuffLine(const FNSBuffInstance& Buff)
    {
        const FString Source = Buff.Source.IsNone() ? TEXT("ORIGEM DESCONHECIDA") : Buff.Source.ToString();
        FString Line = FString::Printf(TEXT("- %s  [%s / %s]"), *Buff.DisplayName,
            *Source, *PersistenceLabel(Buff.Persistence));
        if (Buff.Stacks > 1)
            Line += FString::Printf(TEXT(" x%d"), Buff.Stacks);
        if (!Buff.IsPermanent() && Buff.RemainingDuration > 0.0f)
            Line += FString::Printf(TEXT("  %.1fs"), Buff.RemainingDuration);
        return Line;
    }

    FString LimitedBuffLines(const TArray<FNSBuffInstance>& Buffs)
    {
        if (Buffs.IsEmpty()) return TEXT("Nenhum efeito ativo");
        FString Lines;
        const int32 VisibleCount = FMath::Min(3, Buffs.Num());
        for (int32 Index = 0; Index < VisibleCount; ++Index)
        {
            if (!Lines.IsEmpty()) Lines += TEXT("\n");
            Lines += BuffLine(Buffs[Index]);
        }
        if (Buffs.Num() > VisibleCount)
            Lines += FString::Printf(TEXT("\n+%d efeitos adicionais"), Buffs.Num() - VisibleCount);
        return Lines;
    }

    void ApplyPortrait(UImage* Portrait, UBorder* Frame, const UWorld* World,
        const FNSCardDefinition* Definition, const FLinearColor& Accent)
    {
        if (!Portrait || !Frame) return;
        Frame->SetBrush(FSlateRoundedBoxBrush(FLinearColor(Accent.R * 0.18f,
            Accent.G * 0.18f, Accent.B * 0.18f, 1.0f), 6.0f, Accent, 1.2f));
        Portrait->SetVisibility(ESlateVisibility::Collapsed);
        if (!World || !Definition) return;
        const UGameInstance* GI = World->GetGameInstance();
        const UNSVisualCatalogSubsystem* Catalog = GI
            ? GI->GetSubsystem<UNSVisualCatalogSubsystem>() : nullptr;
        if (!Catalog) return;
        const FNSVisualRegion& Region = Catalog->GetCardVisual(Definition->VisualId,
            Definition->Type, Definition->Deck, Definition->UnitVariant);
        if (!Region.Texture || Region.bFallback) return;
        NSVisualBrush::ApplyRegion(Portrait, Region);
        Portrait->SetColorAndOpacity(FLinearColor::White);
        Portrait->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
}

void UNSEntityInspectionPanel::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;

    Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("InspectBackground"));
    Background->SetBrush(FSlateRoundedBoxBrush(PanelInk, 8.0f, PanelLine, 1.3f));
    Background->SetPadding(FMargin(8.0f));
    WidgetTree->RootWidget = Background;
    UVerticalBox* Root = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InspectRoot"));
    Background->SetContent(Root);

    HeaderBackground = MakeSection(WidgetTree, Root, TEXT("InspectHeader"),
        FLinearColor(0.055f, 0.085f, 0.095f, 0.98f));
    HeaderBackground->SetPadding(FMargin(6.0f));
    UHorizontalBox* HeaderRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("InspectHeaderRow"));
    HeaderBackground->SetContent(HeaderRow);
    USizeBox* PortraitSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("InspectPortraitSize"));
    PortraitSize->SetWidthOverride(46.0f);
    PortraitSize->SetHeightOverride(46.0f);
    PortraitFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("InspectPortraitFrame"));
    PortraitFrame->SetPadding(FMargin(2.0f));
    Portrait = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("InspectPortrait"));
    PortraitFrame->SetContent(Portrait);
    PortraitSize->AddChild(PortraitFrame);
    if (UHorizontalBoxSlot* PortraitSlot = HeaderRow->AddChildToHorizontalBox(PortraitSize))
        PortraitSlot->SetPadding(FMargin(0.0f, 0.0f, 7.0f, 0.0f));
    UVerticalBox* HeaderText = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InspectHeaderText"));
    if (UHorizontalBoxSlot* HeaderSlot = HeaderRow->AddChildToHorizontalBox(HeaderText))
        HeaderSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Title = MakeLine(WidgetTree, HeaderText, TEXT("InspectTitle"), 12,
        FLinearColor(1.0f, 0.83f, 0.30f));
    Identity = MakeLine(WidgetTree, HeaderText, TEXT("InspectIdentity"), 8, QuietText,
        FMargin(0.0f, 2.0f, 0.0f, 0.0f));

    UBorder* VitalSection = MakeSection(WidgetTree, Root, TEXT("InspectVitals"),
        FLinearColor(0.032f, 0.062f, 0.070f, 0.98f));
    UVerticalBox* Vitals = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InspectVitalLines"));
    VitalSection->SetContent(Vitals);
    HealthLabel = MakeLine(WidgetTree, Vitals, TEXT("InspectHealth"), 9, LabelText);
    HealthBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("InspectHealthBar"));
    HealthBar->SetPercent(1.0f);
    HealthBar->SetFillColorAndOpacity(FLinearColor(0.22f, 0.83f, 0.46f));
    if (UVerticalBoxSlot* HealthBarSlot = Vitals->AddChildToVerticalBox(HealthBar))
        HealthBarSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 4.0f));
    Stats = MakeLine(WidgetTree, Vitals, TEXT("InspectStats"), 8, BodyText);

    UBorder* DetailsSection = MakeSection(WidgetTree, Root, TEXT("InspectDetailsSection"),
        FLinearColor(0.030f, 0.045f, 0.053f, 0.98f));
    UVerticalBox* DetailsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InspectDetailLines"));
    DetailsSection->SetContent(DetailsBox);
    Details = MakeLine(WidgetTree, DetailsBox, TEXT("InspectDetails"), 8, QuietText);

    Footer = MakeLine(WidgetTree, Root, TEXT("InspectFooter"), 7,
        FLinearColor(0.58f, 0.66f, 0.68f), FMargin(3.0f, 4.0f, 3.0f, 0.0f));
    Footer->SetJustification(ETextJustify::Center);
    ClearEntity();
}

void UNSEntityInspectionPanel::ShowUnit(const ANSBoardUnit* Unit)
{
    if (!Unit) { ClearEntity(); return; }
    InspectedInstanceId = Unit->GetSourceCardInstanceId();
    const FNSResolvedUnitStats S = Unit->GetResolvedStats();
    const FNSCardDefinition* Definition = DefinitionFor(GetWorld(), Unit->GetCardId());
    const FLinearColor Accent = RarityColor(S.Rarity);
    HeaderBackground->SetBrush(FSlateRoundedBoxBrush(FLinearColor(Accent.R * 0.12f,
        Accent.G * 0.12f, Accent.B * 0.12f, 0.98f), 4.0f, Accent, 1.0f));
    ApplyPortrait(Portrait, PortraitFrame, GetWorld(), Definition, Accent);

    Title->SetColorAndOpacity(FSlateColor(Accent));
    Title->SetText(FText::FromString(FString::Printf(TEXT("%s%s"), *UnitNameFor(GetWorld(), Unit),
        S.bChampion ? TEXT("  ★") : TEXT(""))));
    Identity->SetText(FText::FromString(FString::Printf(TEXT("%s  |  %s  |  %s\n%s  •  NV %d  •  CELULA %s"),
        *UnitKindLabel(Unit), *UnitRoleLabel(Unit, Definition, S.CombatRole),
        *SideLabel(Unit->GetUnitTeam()), *RarityLabel(S.Rarity),
        S.Level, *CellLabel(Unit->GetGridRow(), Unit->GetGridColumn()))));
    HealthLabel->SetText(FText::FromString(FString::Printf(TEXT("VITAIS  %.0f / %.0f VIDA     ESCUDO %.0f"),
        S.CurrentHealth, S.MaxHealth, S.Shield)));
    HealthBar->SetPercent(S.MaxHealth > KINDA_SMALL_NUMBER
        ? FMath::Clamp(S.CurrentHealth / S.MaxHealth, 0.0f, 1.0f) : 0.0f);
    HealthBar->SetFillColorAndOpacity(S.CurrentHealth / FMath::Max(1.0f, S.MaxHealth) > 0.50f
        ? FLinearColor(0.22f, 0.83f, 0.46f) : FLinearColor(0.96f, 0.43f, 0.22f));
    const float Dps = S.Attack * S.AttackSpeed;
    Stats->SetText(FText::FromString(FString::Printf(
        TEXT("PODER\nATQ %.1f   DPS %.1f   DEF %.1f\nRITMO\nATQ/S %.2f   VEL %.2f   ALC %.2f\nCRIT %.0f%% x%.1f   VENDA %d OURO"),
        S.Attack, Dps, S.Defense, S.AttackSpeed, S.MoveSpeed, S.Range,
        S.CriticalChance * 100.0f, S.CriticalDamage, S.SaleValue)));

    TArray<FNSBuffInstance> Buffs;
    Unit->GetInspectionBuffs(Buffs);
    FString DetailsText = FString::Printf(TEXT("COMBATE ATUAL\nDANO %.0f  •  RECEBIDO %.0f  •  CURA %.0f  •  ELIM. %d"),
        Unit->GetCombatDamageDealt(), Unit->GetCombatDamageReceived(), Unit->GetCombatHealingDone(),
        Unit->GetCombatEliminations());
    DetailsText += FString::Printf(TEXT("\n\nSINERGIAS (%d)\n%s"), Unit->GetActiveSynergyCount(),
        Unit->GetActiveSynergySources().IsEmpty() ? TEXT("Nenhuma ativa")
            : *FString::JoinBy(Unit->GetActiveSynergySources(), TEXT("  • "),
                [](const FName Source) { return Source.ToString(); }));
    DetailsText += FString::Printf(TEXT("\n\nEFEITOS (%d)\n%s"), Buffs.Num(), *LimitedBuffLines(Buffs));
    if (Definition && !Definition->Description.IsEmpty())
        DetailsText += FString::Printf(TEXT("\n\nFUNCAO\n%s"), *Definition->Description);
    Details->SetText(FText::FromString(DetailsText));
    Footer->SetText(FText::FromString(TEXT("ESC ou clique em area vazia para fechar")));
    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UNSEntityInspectionPanel::ShowField(const ANSBoardField* Field)
{
    if (!Field) { ClearEntity(); return; }
    InspectedInstanceId = Field->GetSourceCardInstanceId();
    const FNSResolvedFieldStats S = Field->GetResolvedStats();
    const FNSCardDefinition* Definition = DefinitionFor(GetWorld(), Field->GetCardId());
    const FLinearColor Accent = Field->IsOffensiveMagic()
        ? FLinearColor(0.86f, 0.38f, 0.64f) : RarityColor(S.Rarity);
    HeaderBackground->SetBrush(FSlateRoundedBoxBrush(FLinearColor(Accent.R * 0.12f,
        Accent.G * 0.12f, Accent.B * 0.12f, 0.98f), 4.0f, Accent, 1.0f));
    ApplyPortrait(Portrait, PortraitFrame, GetWorld(), Definition, Accent);

    Title->SetColorAndOpacity(FSlateColor(Accent));
    Title->SetText(FText::FromString(NameFor(GetWorld(), Field->GetCardId())));
    Identity->SetText(FText::FromString(FString::Printf(TEXT("%s  |  %s\n%s  •  NV %d  •  CELULA %s"),
        Field->IsOffensiveMagic() ? TEXT("MAGIA DE CAMPO") : TEXT("ESTRUTURA"),
        *SideLabel(Field->GetOwningTeam()), *RarityLabel(S.Rarity), S.Level,
        *CellLabel(Field->GetGridRow(), Field->GetGridColumn()))));
    HealthLabel->SetText(FText::FromString(FString::Printf(TEXT("INTEGRIDADE  %.0f / %.0f VIDA     DEFESA %.1f"),
        S.CurrentHealth, S.MaxHealth, S.Defense)));
    HealthBar->SetPercent(S.MaxHealth > KINDA_SMALL_NUMBER
        ? FMath::Clamp(S.CurrentHealth / S.MaxHealth, 0.0f, 1.0f) : 0.0f);
    HealthBar->SetFillColorAndOpacity(Field->IsOffensiveMagic()
        ? FLinearColor(0.82f, 0.36f, 0.72f) : FLinearColor(0.24f, 0.72f, 0.86f));
    const float PulseDps = S.ActivationInterval > KINDA_SMALL_NUMBER
        ? S.Damage / S.ActivationInterval : S.Damage;
    Stats->SetText(FText::FromString(FString::Printf(
        TEXT("PULSO\nDANO %.1f   DPS %.1f   INTERVALO %.2fs\nCOBERTURA\nALC %.2f   AREA %.2f   ALVOS %d\nINTENSIDADE x%.2f   VENDA %d OURO"),
        S.Damage, PulseDps, S.ActivationInterval, S.Range, S.Area, S.AffectedTargets,
        S.EffectIntensity, S.SaleValue)));
    const TArray<FNSBuffInstance>& Buffs = Field->GetPermanentBuffs();
    FString DetailsText = FString::Printf(TEXT("COMBATE ATUAL\nATIVACOES %d  •  DANO CAUSADO %.0f"),
        Field->GetActivationCount(), Field->GetCombatDamageDealt());
    DetailsText += FString::Printf(TEXT("\n\nEFEITOS PERMANENTES (%d)\n%s"),
        Buffs.Num(), *LimitedBuffLines(Buffs));
    if (Definition && !Definition->Description.IsEmpty())
        DetailsText += FString::Printf(TEXT("\n\nFUNCAO\n%s"), *Definition->Description);
    Details->SetText(FText::FromString(DetailsText));
    Footer->SetText(FText::FromString(TEXT("ESC ou clique em area vazia para fechar")));
    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UNSEntityInspectionPanel::ClearEntity()
{
    InspectedInstanceId.Invalidate();
    if (Title) Title->SetText(FText::GetEmpty());
    if (Identity) Identity->SetText(FText::GetEmpty());
    if (HealthLabel) HealthLabel->SetText(FText::GetEmpty());
    if (HealthBar) HealthBar->SetPercent(0.0f);
    if (Stats) Stats->SetText(FText::GetEmpty());
    if (Details) Details->SetText(FText::GetEmpty());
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
    return Stats ? Stats->GetText().ToString() : FString();
}

FString UNSEntityInspectionPanel::GetRenderedDetails() const
{
    return Details ? Details->GetText().ToString() : FString();
}

bool UNSEntityInspectionPanel::HasRichLayout() const
{
    return Background && HeaderBackground && PortraitFrame && Portrait && Title && Identity &&
        HealthLabel && HealthBar && Stats && Details && Footer;
}
