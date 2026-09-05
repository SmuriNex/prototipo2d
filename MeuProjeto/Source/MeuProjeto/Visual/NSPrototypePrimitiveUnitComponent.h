#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Visual/NSPrototypePrimitiveProfiles.h"
#include "Visual/NSUnitPresentationBackend.h"
#include "NSPrototypePrimitiveUnitComponent.generated.h"

class ANSBoardUnit;
class ANSBoardArenaActor;
class UMaterialInterface;
class UPrimitiveComponent;
class UNSPrototypePrimitiveWorldWidget;
class UStaticMesh;
class UStaticMeshComponent;
class UWidgetComponent;

UCLASS(ClassGroup=(Visual), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSPrototypePrimitiveUnitComponent final :
    public USceneComponent, public INSUnitPresentationBackend
{
    GENERATED_BODY()

public:
    UNSPrototypePrimitiveUnitComponent();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

    virtual ENSVisualRepresentationMode GetRepresentationMode() const override
    {
        return ENSVisualRepresentationMode::PrototypePrimitive3D;
    }
    virtual FNSUnitPresentationContext GetPresentationContext() const override;
    virtual void HandlePresentationEvent(const FNSVisualGameplayEvent& Event) override;

    void RefreshPresentation();
    void SetHovered(bool bNewHovered);
    void SyncPresentationNow();
    void ResetTransientCombatPresentation();
    void SyncNowForTest() { SyncPresentationNow(); }

    bool IsBackendEnabled() const { return bBackendEnabled; }
    bool IsPresentationRegistered() const { return bPresentationRegistered; }
    bool IsDummyVisible() const { return bDummyVisible; }
    bool IsSelectionIndicatorVisible() const;
    bool IsHoverIndicatorVisible() const;
    bool HasCompletePrimitiveHierarchy() const;
    bool IsBodyPickable() const;
    bool IsInvisibilityAppearanceActive() const { return bLastInvisible; }
    int32 GetPresentedLevel() const;
    uint64 GetReceivedPresentationEventCount() const
        { return ReceivedPresentationEvents; }
    const FNSPrototypePrimitiveVisualProfile& GetResolvedProfile() const
        { return ResolvedProfile; }
    FVector2D GetResolvedBoardPosition() const;

    static FVector2D ResolveSoldierFormationOffset(int32 FormationIndex,
        int32 FormationCount,
        FVector2D CellSize = FVector2D(180.0f, 180.0f),
        float SoldierRadius = 26.56f);

private:
    UStaticMeshComponent* CreateMeshPiece(const FName Name, UStaticMesh* Mesh,
        bool bPickProxy = false);
    void CreatePresentationHierarchy();
    bool ResolveProfileFromUnit();
    void ApplyProfileGeometry();
    void ApplyRoleGeometry(float BodyHeight, float BodyRadius);
    void ApplyIdentityGeometry(float BodyHeight, float BodyRadius);
    void UpdateWorldAnchor();
    void UpdateObservedState();
    void UpdateVisibilityState();
    void UpdateFacing();
    void SyncPresentationContext();
    void RestoreProfileAppearance();
    void ApplyPersistentStatusAppearance();
    void ClearFeedback();
    void SetPieceColor(UStaticMeshComponent* Piece,
        const FLinearColor& Color) const;

    UFUNCTION()
    void HandleBodyCursorBegin(UPrimitiveComponent* TouchedComponent);
    UFUNCTION()
    void HandleBodyCursorEnd(UPrimitiveComponent* TouchedComponent);

    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> SelectionIndicator;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> HoverIndicator;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> GroundBase;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> FactionBand;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> RoleAccessoryA;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> RoleAccessoryB;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> RoleOrb;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> IdentityAccessoryA;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> IdentityAccessoryB;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> StatusMarker;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> ShieldMarker;
    UPROPERTY(Transient) TObjectPtr<UWidgetComponent> WorldUI;
    UPROPERTY(Transient) TObjectPtr<UNSPrototypePrimitiveWorldWidget> WorldUIWidget;

    UPROPERTY(Transient) TObjectPtr<UStaticMesh> CylinderMesh;
    UPROPERTY(Transient) TObjectPtr<UStaticMesh> CubeMesh;
    UPROPERTY(Transient) TObjectPtr<UStaticMesh> SphereMesh;
    UPROPERTY(Transient) TObjectPtr<UStaticMesh> ConeMesh;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> PrototypeMaterial;

    TWeakObjectPtr<ANSBoardUnit> UnitOwner;
    TWeakObjectPtr<ANSBoardArenaActor> CachedArena;
    FNSPrototypePrimitiveVisualProfile ResolvedProfile;
    FNSUnitPresentationContext LastPresentationContext;
    FGuid PresentationEntityInstanceId;
    FVector2D LastBoardPosition = FVector2D(TNumericLimits<float>::Max(),
        TNumericLimits<float>::Max());
    FName LastVisualId = NAME_None;
    int32 LastLevel = INDEX_NONE;
    float LastHealthRatio = -1.0f;
    float LastShieldRatio = -1.0f;
    bool bLastAlive = false;
    bool bLastSelected = false;
    bool bHovered = false;
    bool bFacingRight = true;
    float LastFacingYaw = 0.0f;
    bool bHasFacingYaw = false;
    FGuid LastFacingTargetId;
    FVector2D LastFacingSourcePosition = FVector2D(TNumericLimits<float>::Max(),
        TNumericLimits<float>::Max());
    FVector2D LastFacingTargetPosition = FVector2D(TNumericLimits<float>::Max(),
        TNumericLimits<float>::Max());
    bool bBackendEnabled = false;
    bool bHierarchyCreated = false;
    bool bPresentationRegistrationAttempted = false;
    bool bPresentationRegistered = false;
    bool bHasLastPresentationContext = false;
    bool bDummyVisible = false;
    bool bLastAnchorUsedArena = false;
    bool bRoleAUsed = false;
    bool bRoleBUsed = false;
    bool bRoleOrbUsed = false;
    bool bIdentityAUsed = false;
    bool bIdentityBUsed = false;
    int32 LastActiveStatusCount = INDEX_NONE;
    bool bHasActiveStatus = false;
    bool bHasShieldMarker = false;
    bool bLastInvisible = false;
    FVector RoleABaseScale = FVector::OneVector;
    uint64 ReceivedPresentationEvents = 0;
    FTimerHandle FlashTimer;
    FTimerHandle FeedbackTimer;
};
