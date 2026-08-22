#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NSPrototypePrimitiveWorldWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UProgressBar;
class UTextBlock;

/** Sprite-free overlay used above a Phase 3 primitive presentation. */
UCLASS()
class MEUPROJETO_API UNSPrototypePrimitiveWorldWidget final : public UUserWidget
{
    GENERATED_BODY()

public:
    void Configure(int32 Level, const FString& RoleLabel, FName VisualId,
        const FLinearColor& AccentColor, bool bEnemy, bool bSoldier);
    void SetVitals(float HealthRatio, float ShieldRatio);
    void ShowFeedback(const FText& Text, const FLinearColor& Color);
    void ClearFeedback();

    int32 GetPresentedLevel() const { return PresentedLevel; }
    float GetPresentedHealth() const { return PresentedHealth; }

protected:
    virtual void NativeOnInitialized() override;

private:
    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UBorder> HealthBackground;
    UPROPERTY(Transient) TObjectPtr<UProgressBar> HealthBar;
    UPROPERTY(Transient) TObjectPtr<UProgressBar> ShieldBar;
    UPROPERTY(Transient) TObjectPtr<UBorder> LevelBadge;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> LevelText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> RoleText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DebugIdentityText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> FeedbackText;

    int32 PresentedLevel = 1;
    float PresentedHealth = 1.0f;
};
