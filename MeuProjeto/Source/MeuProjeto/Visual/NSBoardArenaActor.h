#pragma once

#include "CoreMinimal.h"
#include "Board/NSBoardGrid.h"
#include "GameFramework/Actor.h"
#include "Visual/NSBoardSpaceMapper.h"
#include "NSBoardArenaActor.generated.h"

class UCameraComponent;
class UDirectionalLightComponent;
class UMaterialInterface;
class USceneComponent;
class USkyLightComponent;
class UStaticMeshComponent;
enum class ENSVisualEffectType : uint8;

UENUM(BlueprintType)
enum class ENSBoard25DCameraMode : uint8
{
    PerspectiveFixed UMETA(DisplayName = "Fixed Perspective"),
    OrthographicComparison UMETA(DisplayName = "Orthographic Comparison")
};

/** Central tuning surface for the fixed Phase 2 camera. */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSBoard25DCameraConfig
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2.5D Camera")
    ENSBoard25DCameraMode Mode = ENSBoard25DCameraMode::PerspectiveFixed;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2.5D Camera")
    FVector CameraLocation = FVector(0.0f, 1900.0f, 1750.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2.5D Camera")
    FVector BoardCenter = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2.5D Camera",
        meta = (ClampMin = "20.0", ClampMax = "90.0"))
    float FieldOfView = 50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2.5D Camera",
        meta = (ClampMin = "100.0"))
    float OrthographicWidth = 2050.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "2.5D Camera")
    float CameraDistance = 2583.0f;
};

/** Cheap, editable Phase 5 combat-presentation offsets; gameplay never reads it. */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSPrototypeCombatPresentationConfig
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2.5D Combat")
    float ProjectileForwardOffset = 34.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2.5D Combat")
    float ProjectileSourceHeight = 72.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2.5D Combat")
    float ProjectileTargetHeight = 58.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2.5D Combat")
    float ProjectileRadiusScale = 0.075f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2.5D Combat")
    float ProjectileLengthScale = 0.38f;
};

UCLASS()
class MEUPROJETO_API ANSBoardArenaActor : public AActor
{
    GENERATED_BODY()

public:
    ANSBoardArenaActor();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    void ConfigurePresentation(bool bUseFullscreen25D);
    void ActivateForController(APlayerController* Controller);
    void ToggleDebugGrid();
    void ToggleCombatDebug();

    bool IsFullscreen25D() const { return bFullscreen25D; }
    bool IsDebugGridVisible() const { return bDebugGridVisible; }
    bool IsGridPresentationVisible() const { return bGridPresentationVisible; }
    bool IsCombatDebugVisible() const { return bCombatDebugVisible; }
    int32 GetCombatEffectPoolCapacity() const { return CombatEffectPrimitives.Num(); }
    int32 GetVisibleCombatEffectPrimitiveCount() const
        { return VisibleCombatEffectPrimitiveCount; }
    bool HasVisibleProjectilePlaceholder() const
        { return bHasVisibleProjectilePlaceholder; }
    bool HasFunctionalBlockout() const
    { return WorldFloor != nullptr && BoardSurface != nullptr &&
        PlayerBaseBlock != nullptr && OpponentBaseBlock != nullptr &&
        BoundaryRails.Num() == 4; }
    int32 GetBoundaryRailCount() const { return BoundaryRails.Num(); }
    int32 GetDebugGridLineCount() const { return DebugGridLines.Num(); }
    int32 GetGridCellSurfaceCount() const { return GridCellSurfaces.Num(); }
    FVector2D GetBoardWorldSize() const
    {
        const FNSBoardSpaceMappingConfig& Config = GetActiveMappingConfig();
        return FVector2D(Config.CellSize.X * static_cast<float>(NSBoardGrid::TotalColumns),
            Config.CellSize.Y * static_cast<float>(NSBoardGrid::Rows));
    }
    UCameraComponent* GetBoardCamera() const { return BoardCamera; }
    const FNSBoard25DCameraConfig& GetCameraConfig() const { return CameraConfig; }
    const FNSBoardSpaceMappingConfig& GetActiveMappingConfig() const;

    FVector MapBoardToWorld(const FVector2D& BoardPosition, float Depth = 0.0f) const;
    FVector2D MapWorldToBoard(const FVector& WorldPosition, float* OutDepth = nullptr) const;
    bool ProjectBoardPositionToScreen(APlayerController* Controller,
        const FVector2D& BoardPosition, FVector2D& OutScreenPosition) const;
    bool ProjectBoardCellBounds(APlayerController* Controller, int32 Row, int32 Column,
        FBox2D& OutScreenBounds) const;
    bool ProjectPlayerBaseBounds(APlayerController* Controller,
        FBox2D& OutScreenBounds) const;
    bool ScreenToBoardCell(APlayerController* Controller, const FVector2D& ScreenPosition,
        int32& OutRow, int32& OutColumn, FVector* OutWorldPosition = nullptr) const;
    bool GetBoardCellWorldBounds(int32 Row, int32 Column, FBox& OutBounds) const;

    static FVector BoardToWorld(float Column, float Row, float Depth = 0.0f);
    static FVector BoardToWorld(const FVector2D& BoardPosition, float Depth = 0.0f);
    static FVector2D WorldToBoard(const FVector& WorldPosition, float* OutDepth = nullptr);

private:
    void ApplyCameraConfiguration();
    void ApplyBlockoutVisibility();
    void UpdateGridPresentation();
    void SetGridCellColor(UStaticMeshComponent* Cell, const FLinearColor& Color) const;
    void DrawGridDebugLabels() const;
    void UpdateCombatPresentation();
    void DrawCombatDebug() const;
    void HideCombatEffectPrimitives();

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCameraComponent> BoardCamera;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> WorldFloor;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> BoardSurface;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> PlayerBaseBlock;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> OpponentBaseBlock;

    UPROPERTY(VisibleAnywhere)
    TArray<TObjectPtr<UStaticMeshComponent>> BoundaryRails;

    UPROPERTY(VisibleAnywhere)
    TArray<TObjectPtr<UStaticMeshComponent>> DebugGridLines;

    // Forty thin, non-colliding world-space cells. They deliberately do not
    // participate in picking: the canonical plane/intersection math remains
    // the only Screen -> World -> Board path.
    UPROPERTY(VisibleAnywhere)
    TArray<TObjectPtr<UStaticMeshComponent>> GridCellSurfaces;

    // Fixed world-space pool. These meshes consume visual events only; they
    // never collide, apply damage or feed positions back into gameplay.
    UPROPERTY(VisibleAnywhere)
    TArray<TObjectPtr<UStaticMeshComponent>> CombatEffectPrimitives;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> CombatProjectileMesh;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> CombatImpactMesh;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UDirectionalLightComponent> KeyLight;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USkyLightComponent> FillLight;

    UPROPERTY(EditAnywhere, Category = "2.5D Camera")
    FNSBoard25DCameraConfig CameraConfig;

    UPROPERTY(EditAnywhere, Category = "2.5D Combat")
    FNSPrototypeCombatPresentationConfig CombatPresentationConfig;

    bool bFullscreen25D = false;
    bool bDebugGridVisible = false;
    bool bGridPresentationVisible = false;
    bool bCombatDebugVisible = false;
    int32 VisibleCombatEffectPrimitiveCount = 0;
    bool bHasVisibleProjectilePlaceholder = false;
    bool bCameraLogWritten = false;
};
