#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "Cards/NSCardTypes.h"
#include "Visual/NSVisualTypes.h"
#include "NSBoardUnitVisualComponent.generated.h"

class ANSBoardUnit;
class UNSUnitVisualWidget;

UCLASS(ClassGroup=(Visual), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSBoardUnitVisualComponent : public UWidgetComponent
{
    GENERATED_BODY()

public:
    UNSBoardUnitVisualComponent();
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

    void RefreshDefinition();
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
};
