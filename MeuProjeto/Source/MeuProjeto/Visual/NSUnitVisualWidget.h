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
    // Compatibilidade para fixtures e widgets de diagnostico anteriores ao
    // perfil de apresentacao. O caminho principal do tabuleiro fornece o
    // perfil explicito logo abaixo.
    void Configure(const FNSVisualRegion& Region, const FNSUnitAnimationSet& AnimationSet,
        bool bEnemy, const FText& RoleLabel, int32 Level, bool bSoldier,
        float PhaseOffset = 0.0f);
    void Configure(const FNSVisualRegion& Region, const FNSUnitAnimationSet& AnimationSet,
        bool bEnemy, const FText& RoleLabel, int32 Level, bool bSoldier,
        float PhaseOffset, const FNSVisualPresentationProfile& Presentation);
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
    // A progressao de nivel do tabuleiro usa apenas apresentacao (sem trocar
    // sprite, arma ou silhueta). Estes helpers sao deterministicos para que
    // uma promocao real NV1->NV5 tenha sempre a mesma leitura visual.
    static float ResolveEvolutionScaleMultiplier(int32 Level);
    static FLinearColor ResolveEvolutionAccent(int32 Level, bool bEnemy);
    static FText BuildEvolutionBadgeText(int32 Level);
    int32 GetPresentedUnitLevel() const { return CurrentUnitLevel; }
    bool IsEvolutionPresentationActive() const;

protected:
    virtual void NativeOnInitialized() override;

private:
    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UScaleBox> RootScaleBox;
    UPROPERTY(Transient) TObjectPtr<UImage> CharacterImage;
    UPROPERTY(Transient) TObjectPtr<UProgressBar> HealthBar;
    UPROPERTY(Transient) TObjectPtr<UProgressBar> ShieldBar;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> LevelRoleText;
    UPROPERTY(Transient) TObjectPtr<UBorder> EvolutionBadge;
    UPROPERTY(Transient) TObjectPtr<UBorder> EvolutionBadgeAccent;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> EvolutionBadgeText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> StatusText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> FloatingText;
    UPROPERTY(Transient) TObjectPtr<UBorder> TargetRing;
    // Criados somente em builds nao-Shipping com -VisualBoundsDebug. Mantemos
    // referencias UPROPERTY para que o overlay temporario nao seja coletado
    // enquanto o widget da unidade estiver vivo.
    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> BoundsDebugOverlay;
    UPROPERTY(Transient) TObjectPtr<UBorder> BoundsDebugPivotHorizontal;
    UPROPERTY(Transient) TObjectPtr<UBorder> BoundsDebugPivotVertical;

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
    FNSVisualPresentationProfile PresentationProfile;
    int32 CurrentFrame = INDEX_NONE;
    int32 CurrentUnitLevel = 1;
    float EvolutionScaleMultiplier = 1.0f;
    float EvolutionPulseRemaining = 0.0f;
    bool bHasConfiguredUnitLevel = false;
    // Garante que o primeiro frame renderizavel do tabuleiro Ã© o retrato
    // canonico/Idle_0, antes do offset de fase da animacao entrar em vigor.
    bool bAwaitingInitialIdlePresentation = false;

    void RefreshOverlayVisibility();
    void RefreshBoundsDebugOverlay(const FWidgetTransform& SpriteTransform);
    void RefreshEvolutionPresentation();
};
