#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NSEntityInspectionPanel.generated.h"

class ANSBoardUnit;
class ANSBoardField;
class UBorder;
class UImage;
class UProgressBar;
class UScrollBox;
class UTextBlock;

UCLASS()
class MEUPROJETO_API UNSEntityInspectionPanel : public UUserWidget
{
    GENERATED_BODY()
public:
    void ShowUnit(const ANSBoardUnit* Unit);
    void ShowField(const ANSBoardField* Field);
    void ClearEntity();
    bool HasEntity() const { return InspectedInstanceId.IsValid(); }
    const FGuid& GetInspectedInstanceId() const { return InspectedInstanceId; }
    // Pequenos acessores para o teste visual e para garantir que a inspecao
    // continue sendo uma leitura completa, nao apenas um identificador da entidade.
    FString GetRenderedTitle() const;
    FString GetRenderedIdentity() const;
    FString GetRenderedStats() const;
    FString GetRenderedDetails() const;
    bool HasRichLayout() const;
protected:
    virtual void NativeOnInitialized() override;
private:
    UPROPERTY(Transient) TObjectPtr<UBorder> Background;
    UPROPERTY(Transient) TObjectPtr<UBorder> HeaderBackground;
    UPROPERTY(Transient) TObjectPtr<UBorder> PortraitFrame;
    UPROPERTY(Transient) TObjectPtr<UImage> Portrait;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Title;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Identity;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> HealthLabel;
    UPROPERTY(Transient) TObjectPtr<UProgressBar> HealthBar;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ShieldLabel;
    UPROPERTY(Transient) TObjectPtr<UProgressBar> ShieldBar;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Stats;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> TempoStats;
    UPROPERTY(Transient) TObjectPtr<UScrollBox> DetailsScroll;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Details;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Footer;
    FGuid InspectedInstanceId;
};
