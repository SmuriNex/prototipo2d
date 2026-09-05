#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NSEntityInspectionPanel.generated.h"

class ANSBoardUnit;
class UBorder;
class UImage;
class UProgressBar;
class UScrollBox;
class UTextBlock;
class UVerticalBox;

UCLASS()
class MEUPROJETO_API UNSEntityInspectionPanel : public UUserWidget
{
    GENERATED_BODY()
public:
    void ShowUnit(const ANSBoardUnit* Unit);
    void ClearEntity();
    bool HasEntity() const { return bHasInspectedEntity; }
    const FGuid& GetInspectedInstanceId() const { return InspectedInstanceId; }
    // A ficha e somente uma leitura da entidade. Estes acessores existem para
    // os testes de apresentacao e para impedir que uma futura simplificacao
    // reduza a inspecao a apenas um identificador interno.
    FString GetRenderedTitle() const;
    FString GetRenderedIdentity() const;
    FString GetRenderedStats() const;
    FString GetRenderedDetails() const;
    FString GetRenderedManaText() const;
    float GetRenderedManaPercent() const;
    FString GetRenderedSpecialText() const;
    bool HasRichLayout() const;
protected:
    virtual void NativeOnInitialized() override;
private:
    UPROPERTY(Transient) TObjectPtr<UBorder> Background;
    UPROPERTY(Transient) TObjectPtr<UBorder> HeaderBackground;
    UPROPERTY(Transient) TObjectPtr<UBorder> PortraitFrame;
    UPROPERTY(Transient) TObjectPtr<UImage> Portrait;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PortraitGlyph;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Title;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Identity;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> HealthLabel;
    UPROPERTY(Transient) TObjectPtr<UProgressBar> HealthBar;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ShieldLabel;
    UPROPERTY(Transient) TObjectPtr<UProgressBar> ShieldBar;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ManaLabel;
    UPROPERTY(Transient) TObjectPtr<UProgressBar> ManaBar;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Stats;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> TempoStats;
    UPROPERTY(Transient) TObjectPtr<UScrollBox> DetailsScroll;
    UPROPERTY(Transient) TObjectPtr<UVerticalBox> DetailsBox;
    UPROPERTY(Transient) TObjectPtr<UBorder> CombatSection;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> CombatDetails;
    UPROPERTY(Transient) TObjectPtr<UBorder> SynergySection;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> SynergyDetails;
    UPROPERTY(Transient) TObjectPtr<UBorder> EffectsSection;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> EffectsDetails;
    UPROPERTY(Transient) TObjectPtr<UBorder> ActionSection;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ActionDetails;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Footer;
    FGuid InspectedInstanceId;
    bool bHasInspectedEntity = false;
};
