#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Visual/NSVisualTypes.h"
#include "NSUnitVisualWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UImage;
class UProgressBar;
class UTextBlock;
class UScaleBox;

UCLASS()
class MEUPROJETO_API UNSUnitVisualWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Configure(const FNSVisualRegion& Region, const FNSUnitAnimationSet& AnimationSet,
        bool bEnemy, const FText& RoleLabel, int32 Level, bool bSoldier,
        float PhaseOffset = 0.0f);
    void SetVitals(float HealthRatio, float ShieldRatio);
    void SetStatuses(bool bRooted, bool bSlowed, bool bBuffed,
        int32 SynergyCount);
    // Adaptador temporário para fixtures visuais legados. O último argumento
    // já não tem qualquer efeito de gameplay ou apresentação.
    void SetStatuses(bool bRooted, bool bSlowed, bool bBuffed,
        int32 SynergyCount, bool /* bLegacyMomentum */)
    {
        SetStatuses(bRooted, bSlowed, bBuffed, SynergyCount);
    }
    void SetFacingRight(bool bFacingRight);
    void SetSelected(bool bNewSelected);
    void SetAnimation(ENSVisualAnimation Animation, float DeltaSeconds);
    void ShowFloatingText(const FText& Text, const FLinearColor& Color, bool bCritical = false);
    ENSVisualAnimation GetCurrentAnimation() const { return CurrentAnimation; }
    int32 GetCurrentFrameIndex() const { return CurrentFrame; }
    float GetAnimationPhaseOffset() const { return AnimationPhaseOffset; }
    bool IsUsingSafeStaticFallback() const;
    bool AreOverlayTransformsUnmirrored() const;
    bool AreDeathOverlaysHidden() const;
    bool IsDeathSpriteFullyFaded() const;
    bool AreLivingCoreOverlaysVisible() const;
    FString BuildSpriteArtifactDiagnostic() const;
    void SetSpriteArtifactDebugVisibility(bool bBody, bool bBars, bool bIcons);

protected:
    virtual void NativeOnInitialized() override;

private:
    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UScaleBox> RootScaleBox;
    UPROPERTY(Transient) TObjectPtr<UImage> CharacterImage;
    UPROPERTY(Transient) TObjectPtr<UProgressBar> HealthBar;
    UPROPERTY(Transient) TObjectPtr<UProgressBar> ShieldBar;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> LevelRoleText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> StatusText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> FloatingText;
    UPROPERTY(Transient) TObjectPtr<UBorder> TargetRing;

    ENSVisualAnimation CurrentAnimation = ENSVisualAnimation::Idle;
    float AnimationTime = 0.0f;
    float AnimationPhaseOffset = 0.0f;
    float FloatingTime = 0.0f;
    bool bIsEnemy = false;
    bool bIsSoldier = false;
    bool bStatusVisible = false;
    bool bSelected = false;
    bool bFacingRight = true;
    float LastShieldRatio = 0.0f;
    FNSVisualRegion StaticRegion;
    FNSVisualRegion CurrentRegion;
    FNSUnitAnimationSet Frames;
    int32 CurrentFrame = INDEX_NONE;

    void RefreshOverlayVisibility();
};
