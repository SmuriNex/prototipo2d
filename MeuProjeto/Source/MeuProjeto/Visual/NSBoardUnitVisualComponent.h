#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "Cards/NSCardTypes.h"
#include "Visual/NSUnitPresentationBackend.h"
#include "Visual/NSVisualTypes.h"
#include "NSBoardUnitVisualComponent.generated.h"

class ANSBoardUnit;
class UNSUnitVisualWidget;

UCLASS(ClassGroup=(Visual), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSBoardUnitVisualComponent : public UWidgetComponent,
    public INSUnitPresentationBackend
{
    GENERATED_BODY()

public:
    UNSBoardUnitVisualComponent();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

    void RefreshDefinition();
    // Entrada generica do backend Legacy2D. Chamadores nao precisam conhecer
    // Widget/Paper2D; eventos chegam pela fachada de representacao.
    virtual ENSVisualRepresentationMode GetRepresentationMode() const override
    {
        return ENSVisualRepresentationMode::Legacy2D;
    }
    virtual void HandlePresentationEvent(const FNSVisualGameplayEvent& Event) override;
    virtual FNSUnitPresentationContext GetPresentationContext() const override;
    const FGuid& GetPresentationEntityInstanceId() const
    {
        return PresentationEntityInstanceId;
    }
    uint64 GetReceivedPresentationEventCount() const
    {
        return ReceivedPresentationEvents;
    }
    bool IsBackendEnabled() const { return bBackendEnabled; }
    void NotifyDamage(float Amount, bool bCritical = false);
    void NotifyHeal(float Amount);
    void NotifyAttack();
    void NotifyDeath();
    void NotifyBaseUpgrade();
    UNSUnitVisualWidget* TakePresentationWidget();
    void LogSpriteArtifactDiagnostics(const TCHAR* Stage) const;
    FString BuildSpriteArtifactDiagnostic() const;
    void ForceFacingForArtifactTest(bool bRight);
    static bool ResolveFacingRight(float CurrentColumn, float TargetColumn,
        float MovementDeltaX, bool bLastFacingRight);
    static bool ResolveFacingRightForPhase(bool bCombatPhase, bool bPlayerUnit,
        float CurrentColumn, float TargetColumn, float MovementDeltaX,
        bool bLastFacingRight);
    static ENSVisualAnimation ResolveAnimationState(bool bAlive,
        float MovementDistanceSquared, float ForcedAnimationRemaining,
        ENSVisualAnimation ForcedAnimation);
    static float ResolveDeterministicPhaseOffset(uint32 StableSeed);

private:
    ENSDeckTheme ResolveTheme() const;
    static FText RoleToText(ENSCombatRole Role);
    void UpdateWorldAnchor();
    void SyncPresentationContext();

    UPROPERTY(Transient)
    TObjectPtr<UNSUnitVisualWidget> UnitWidget;

    TWeakObjectPtr<ANSBoardUnit> UnitOwner;
    ENSVisualAnimation ForcedAnimation = ENSVisualAnimation::Idle;
    float ForcedAnimationRemaining = 0.0f;
    FVector2D LastLogicalPosition = FVector2D::ZeroVector;
    FName LastVisualId = NAME_None;
    int32 LastLevel = INDEX_NONE;
    bool bPresentationDetached = false;
    bool bFacingRight = true;
    bool bWasMoving = false;
    bool bWasCombatPhase = false;
    FGuid PresentationEntityInstanceId;
    FNSUnitPresentationContext LastPresentationContext;
    uint64 ReceivedPresentationEvents = 0;
    bool bPresentationRegistrationAttempted = false;
    bool bPresentationRegistered = false;
    bool bHasLastPresentationContext = false;
    bool bBackendEnabled = false;
};
