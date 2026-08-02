#include "UI/NSEntityInspectionPanel.h"

#include "Blueprint/WidgetTree.h"
#include "Board/NSBoardField.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/GameInstance.h"
#include "Styling/CoreStyle.h"
#include "Units/NSBoardUnit.h"

namespace
{
    UTextBlock* MakeLine(UWidgetTree* Tree, UVerticalBox* Box, const FName Name,
        const int32 Size, const FLinearColor Color)
    {
        UTextBlock* Text = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
        Text->SetAutoWrapText(true);
        Text->SetColorAndOpacity(FSlateColor(Color));
        Text->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), Size));
        Box->AddChildToVerticalBox(Text);
        return Text;
    }

    FString NameFor(const UWorld* World, const FName CardId)
    {
        const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
        const UNSCardCatalogSubsystem* Catalog = GI
            ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(CardId) : nullptr;
        return Definition ? Definition->DisplayName : CardId.ToString();
    }
}

void UNSEntityInspectionPanel::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;
    Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("InspectBackground"));
    Background->SetBrushColor(FLinearColor(0.018f, 0.028f, 0.035f, 0.96f));
    Background->SetPadding(FMargin(10.0f));
    WidgetTree->RootWidget = Background;
    UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InspectLines"));
    Background->SetContent(Box);
    Title = MakeLine(WidgetTree, Box, TEXT("InspectTitle"), 12,
        FLinearColor(1.0f, 0.78f, 0.22f));
    Stats = MakeLine(WidgetTree, Box, TEXT("InspectStats"), 9,
        FLinearColor(0.90f, 0.92f, 0.86f));
    Details = MakeLine(WidgetTree, Box, TEXT("InspectDetails"), 8,
        FLinearColor(0.55f, 0.82f, 0.88f));
    ClearEntity();
}

void UNSEntityInspectionPanel::ShowUnit(const ANSBoardUnit* Unit)
{
    if (!Unit) { ClearEntity(); return; }
    InspectedInstanceId = Unit->GetSourceCardInstanceId();
    const FNSResolvedUnitStats S = Unit->GetResolvedStats();
    Title->SetText(FText::FromString(FString::Printf(TEXT("%s  •  NV %d%s"),
        *NameFor(GetWorld(), Unit->GetCardId()), S.Level, S.bChampion ? TEXT("  ★ CAMPEÃO") : TEXT(""))));
    Stats->SetText(FText::FromString(FString::Printf(
        TEXT("VIDA %.0f/%.0f   ESCUDO %.0f\nATAQUE %.1f   DEFESA %.1f   VEL %.2f\nATQ/s %.2f   ALCANCE %.2f   CRIT %.0f%% x%.1f"),
        S.CurrentHealth, S.MaxHealth, S.Shield, S.Attack, S.Defense, S.MoveSpeed,
        S.AttackSpeed, S.Range, S.CriticalChance * 100.0f, S.CriticalDamage)));
    TArray<FNSBuffInstance> Buffs;
    Unit->GetInspectionBuffs(Buffs);
    FString Info = Unit->GetActiveSynergySources().IsEmpty() ? TEXT("SINERGIAS: nenhuma")
        : FString::Printf(TEXT("SINERGIAS: %s"), *FString::JoinBy(Unit->GetActiveSynergySources(),
            TEXT(", "), [](const FName N) { return N.ToString(); }));
    const UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(Unit->GetCardId()) : nullptr;
    if (Unit->GetUnitLevel() >= 3 && !Unit->HasChosenSpecialization())
    {
        Info += TEXT("\nESPECIALIZAÇÃO: pendente");
    }
    else if (Definition && Unit->HasChosenSpecialization())
    {
        const FNSSpecializationDefinition* Specialization = Definition->Specializations.FindByPredicate(
            [Unit](const FNSSpecializationDefinition& Entry)
            { return Entry.SpecializationId == Unit->GetSpecializationId(); });
        Info += FString::Printf(TEXT("\nESPECIALIZAÇÃO: %s%s"),
            Specialization ? *Specialization->DisplayName : *Unit->GetSpecializationId().ToString(),
            Unit->HasActiveCapstone() ? TEXT("  •  CAPSTONE ATIVA") : TEXT(""));
    }
    Info += TEXT("\nEFEITOS:");
    for (const FNSBuffInstance& Buff : Buffs)
        Info += FString::Printf(TEXT("\n• %s [%s]"), *Buff.DisplayName,
            Buff.Persistence == ENSBuffPersistence::PermanentMatch ? TEXT("PERMANENTE") : TEXT("TEMPORÁRIO"));
    if (Buffs.IsEmpty()) Info += TEXT(" nenhum");
    Details->SetText(FText::FromString(Info));
    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UNSEntityInspectionPanel::ShowField(const ANSBoardField* Field)
{
    if (!Field) { ClearEntity(); return; }
    InspectedInstanceId = Field->GetSourceCardInstanceId();
    const FNSResolvedFieldStats S = Field->GetResolvedStats();
    Title->SetText(FText::FromString(FString::Printf(TEXT("%s  •  NV %d"),
        *NameFor(GetWorld(), Field->GetCardId()), S.Level)));
    Stats->SetText(FText::FromString(FString::Printf(
        TEXT("VIDA %.0f/%.0f   DEFESA %.1f\nDANO %.1f   ÁREA %.2f   INTERVALO %.2fs\nINTENSIDADE x%.2f   ALVOS %d"),
        S.CurrentHealth, S.MaxHealth, S.Defense, S.Damage, S.Area,
        S.ActivationInterval, S.EffectIntensity, S.AffectedTargets)));
    FString Info = Field->IsOffensiveMagic() ? TEXT("TIPO: magia de campo") : TEXT("TIPO: estrutura");
    Info += TEXT("\nEFEITOS PERMANENTES:");
    for (const FNSBuffInstance& Buff : Field->GetPermanentBuffs())
        Info += FString::Printf(TEXT("\n• %s"), *Buff.DisplayName);
    if (Field->GetPermanentBuffs().IsEmpty()) Info += TEXT(" nenhum");
    Details->SetText(FText::FromString(Info));
    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UNSEntityInspectionPanel::ClearEntity()
{
    InspectedInstanceId.Invalidate();
    if (Title) Title->SetText(FText::GetEmpty());
    if (Stats) Stats->SetText(FText::GetEmpty());
    if (Details) Details->SetText(FText::GetEmpty());
    SetVisibility(ESlateVisibility::Collapsed);
}
