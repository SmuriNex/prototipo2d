#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Visual/NSVisualTypes.h"
#include "NSFieldVisualWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UImage;
class UProgressBar;
class UTextBlock;
class UScaleBox;

UCLASS()
class MEUPROJETO_API UNSFieldVisualWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Configure(const FNSVisualRegion& Region, const FText& Name, int32 Level);
    void SetHealth(float Ratio);
    void SetStructural(bool bStructural);
    void SetActive(bool bActive, float DeltaSeconds);
    void SetAuraRadius(float Radius);
    void TriggerPulse();
    void SetSelected(bool bNewSelected);
    FString BuildSpriteArtifactDiagnostic() const;

protected:
    virtual void NativeOnInitialized() override;

private:
    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UScaleBox> RootScaleBox;
    UPROPERTY(Transient) TObjectPtr<UBorder> GlowBorder;
    UPROPERTY(Transient) TObjectPtr<UImage> StructureImage;
    UPROPERTY(Transient) TObjectPtr<UProgressBar> HealthBar;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> NameLevelText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ActiveText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> AuraText;
    FLinearColor Accent = FLinearColor::White;
    float PulseTime = 0.0f;
    float Elapsed = 0.0f;
    bool bSelected = false;
    FNSVisualRegion CurrentRegion;
};
