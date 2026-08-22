#include "Visual/NSBoardArenaActor.h"

#include "Board/NSBoardGrid.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetMathLibrary.h"
#include "Misc/CommandLine.h"
#include "UObject/ConstructorHelpers.h"
#include "Visual/NSBoardSpaceMapper.h"

namespace NSBoardArenaPrivate
{
    void ConfigureBlock(UStaticMeshComponent* Component, UStaticMesh* Mesh,
        UMaterialInterface* Material, USceneComponent* Parent,
        const FVector& Location, const FVector& Scale)
    {
        if (!Component) return;
        Component->SetupAttachment(Parent);
        Component->SetStaticMesh(Mesh);
        if (Material) Component->SetMaterial(0, Material);
        Component->SetRelativeLocation(Location);
        Component->SetRelativeScale3D(Scale);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetGenerateOverlapEvents(false);
        Component->SetCastShadow(true);
    }
}

ANSBoardArenaActor::ANSBoardArenaActor()
{
    PrimaryActorTick.bCanEverTick = false;
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);
    BoardCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Board25DCamera"));
    BoardCamera->SetupAttachment(SceneRoot);
    BoardCamera->ProjectionMode = ECameraProjectionMode::Orthographic;
    BoardCamera->SetOrthoWidth(1600.0f);
    BoardCamera->bConstrainAspectRatio = false;
    BoardCamera->SetRelativeLocation(FVector(0.0f, -1000.0f, 0.0f));
    BoardCamera->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(
        TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    UStaticMesh* Cube = CubeFinder.Succeeded() ? CubeFinder.Object : nullptr;
    UMaterialInterface* BlockMaterial = MaterialFinder.Succeeded()
        ? MaterialFinder.Object : nullptr;

    WorldFloor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WorldFloor"));
    NSBoardArenaPrivate::ConfigureBlock(WorldFloor, Cube, BlockMaterial, SceneRoot,
        FVector(0.0f, 500.0f, -31.0f), FVector(50.0f, 60.0f, 0.45f));
    BoardSurface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoardSurface"));
    NSBoardArenaPrivate::ConfigureBlock(BoardSurface, Cube, BlockMaterial, SceneRoot,
        FVector(0.0f, 0.0f, 3.0f), FVector(14.8f, 9.4f, 0.18f));
    PlayerBaseBlock = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlayerBaseBlock"));
    NSBoardArenaPrivate::ConfigureBlock(PlayerBaseBlock, Cube, BlockMaterial, SceneRoot,
        FVector(-815.0f, 0.0f, 42.0f), FVector(0.72f, 1.70f, 0.82f));
    OpponentBaseBlock = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OpponentBaseBlock"));
    NSBoardArenaPrivate::ConfigureBlock(OpponentBaseBlock, Cube, BlockMaterial, SceneRoot,
        FVector(815.0f, 0.0f, 42.0f), FVector(0.72f, 1.70f, 0.82f));

    const FVector RailLocations[] = {
        FVector(-760.0f, 0.0f, 35.0f), FVector(760.0f, 0.0f, 35.0f),
        FVector(0.0f, -490.0f, 35.0f), FVector(0.0f, 490.0f, 35.0f) };
    const FVector RailScales[] = {
        FVector(0.16f, 10.0f, 0.58f), FVector(0.16f, 10.0f, 0.58f),
        FVector(15.36f, 0.16f, 0.58f), FVector(15.36f, 0.16f, 0.58f) };
    for (int32 Index = 0; Index < 4; ++Index)
    {
        UStaticMeshComponent* Rail = CreateDefaultSubobject<UStaticMeshComponent>(
            *FString::Printf(TEXT("BoundaryRail_%d"), Index));
        NSBoardArenaPrivate::ConfigureBlock(Rail, Cube, BlockMaterial, SceneRoot,
            RailLocations[Index], RailScales[Index]);
        BoundaryRails.Add(Rail);
    }

    // Nine column edges and six row edges. They are development geometry,
    // hidden by default and enabled with -BoardDebugGrid.
    for (int32 Edge = 0; Edge <= NSBoardGrid::TotalColumns; ++Edge)
    {
        UStaticMeshComponent* Line = CreateDefaultSubobject<UStaticMeshComponent>(
            *FString::Printf(TEXT("DebugColumn_%d"), Edge));
        NSBoardArenaPrivate::ConfigureBlock(Line, Cube, BlockMaterial, SceneRoot,
            FVector(-720.0f + Edge * 180.0f, 0.0f, 14.5f),
            FVector(0.025f, 9.0f, 0.025f));
        DebugGridLines.Add(Line);
    }
    for (int32 Edge = 0; Edge <= NSBoardGrid::Rows; ++Edge)
    {
        UStaticMeshComponent* Line = CreateDefaultSubobject<UStaticMeshComponent>(
            *FString::Printf(TEXT("DebugRow_%d"), Edge));
        NSBoardArenaPrivate::ConfigureBlock(Line, Cube, BlockMaterial, SceneRoot,
            FVector(0.0f, -450.0f + Edge * 180.0f, 14.5f),
            FVector(14.4f, 0.025f, 0.025f));
        DebugGridLines.Add(Line);
    }

    KeyLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("BlockoutKeyLight"));
    KeyLight->SetupAttachment(SceneRoot);
    KeyLight->SetRelativeRotation(FRotator(-58.0f, -32.0f, 0.0f));
    KeyLight->SetIntensity(2.0f);
    KeyLight->SetLightColor(FLinearColor(1.0f, 0.91f, 0.78f));
    FillLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("BlockoutFillLight"));
    FillLight->SetupAttachment(SceneRoot);
    FillLight->SetIntensity(0.48f);
    FillLight->bRealTimeCapture = false;

    CameraConfig.BoardCenter = FNSBoardSpaceMapper::BoardToWorld(
        FVector2D(3.5f, 2.0f), FNSBoardSpaceMapper::GetPrototype25DConfig());
    CameraConfig.CameraDistance = FVector::Distance(
        CameraConfig.CameraLocation, CameraConfig.BoardCenter);
}

void ANSBoardArenaActor::BeginPlay()
{
    Super::BeginPlay();
    if (WorldFloor) WorldFloor->SetVectorParameterValueOnMaterials(
        TEXT("Color"), FVector(0.016f, 0.021f, 0.024f));
    if (BoardSurface) BoardSurface->SetVectorParameterValueOnMaterials(
        TEXT("Color"), FVector(0.045f, 0.065f, 0.070f));
    if (PlayerBaseBlock) PlayerBaseBlock->SetVectorParameterValueOnMaterials(
        TEXT("Color"), FVector(0.025f, 0.28f, 0.22f));
    if (OpponentBaseBlock) OpponentBaseBlock->SetVectorParameterValueOnMaterials(
        TEXT("Color"), FVector(0.30f, 0.035f, 0.030f));
    for (UStaticMeshComponent* Rail : BoundaryRails)
        if (Rail) Rail->SetVectorParameterValueOnMaterials(
            TEXT("Color"), FVector(0.035f, 0.055f, 0.060f));
    for (UStaticMeshComponent* Line : DebugGridLines)
        if (Line) Line->SetVectorParameterValueOnMaterials(
            TEXT("Color"), FVector(0.02f, 0.60f, 0.78f));
    ApplyBlockoutVisibility();
}

void ANSBoardArenaActor::ConfigurePresentation(const bool bUseFullscreen25D)
{
    bFullscreen25D = bUseFullscreen25D;
    bDebugGridVisible = bFullscreen25D &&
        FParse::Param(FCommandLine::Get(), TEXT("BoardDebugGrid"));
    ApplyCameraConfiguration();
    ApplyBlockoutVisibility();
}

void ANSBoardArenaActor::ApplyCameraConfiguration()
{
    if (!BoardCamera) return;
    if (!bFullscreen25D)
    {
        BoardCamera->ProjectionMode = ECameraProjectionMode::Orthographic;
        BoardCamera->SetOrthoWidth(1600.0f);
        BoardCamera->SetRelativeLocation(FVector(0.0f, -1000.0f, 0.0f));
        BoardCamera->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
        return;
    }

    if (FParse::Param(FCommandLine::Get(), TEXT("Board25DOrthographic")))
        CameraConfig.Mode = ENSBoard25DCameraMode::OrthographicComparison;
    CameraConfig.BoardCenter = MapBoardToWorld(FVector2D(3.5f, 2.0f));
    CameraConfig.CameraDistance = FVector::Distance(
        CameraConfig.CameraLocation, CameraConfig.BoardCenter);
    BoardCamera->ProjectionMode = CameraConfig.Mode == ENSBoard25DCameraMode::PerspectiveFixed
        ? ECameraProjectionMode::Perspective : ECameraProjectionMode::Orthographic;
    BoardCamera->SetFieldOfView(CameraConfig.FieldOfView);
    BoardCamera->SetOrthoWidth(CameraConfig.OrthographicWidth);
    BoardCamera->bConstrainAspectRatio = false;
    BoardCamera->SetRelativeLocation(CameraConfig.CameraLocation);
    BoardCamera->SetRelativeRotation(UKismetMathLibrary::FindLookAtRotation(
        CameraConfig.CameraLocation, CameraConfig.BoardCenter));
}

void ANSBoardArenaActor::ApplyBlockoutVisibility()
{
    const auto SetVisible = [](USceneComponent* Component, const bool bVisible)
    {
        if (UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Component))
            Primitive->SetVisibility(bVisible, true);
    };
    SetVisible(WorldFloor, bFullscreen25D);
    SetVisible(BoardSurface, bFullscreen25D);
    SetVisible(PlayerBaseBlock, bFullscreen25D);
    SetVisible(OpponentBaseBlock, bFullscreen25D);
    SetVisible(KeyLight, bFullscreen25D);
    SetVisible(FillLight, bFullscreen25D);
    for (UStaticMeshComponent* Rail : BoundaryRails) SetVisible(Rail, bFullscreen25D);
    for (UStaticMeshComponent* Line : DebugGridLines)
        SetVisible(Line, bFullscreen25D && bDebugGridVisible);
}

void ANSBoardArenaActor::ActivateForController(APlayerController* Controller)
{
    if (!Controller) return;
    Controller->SetViewTarget(this);
    if (bFullscreen25D && !bCameraLogWritten)
    {
        bCameraLogWritten = true;
        UE_LOG(LogTemp, Display,
            TEXT("NS 2.5D Camera: Mode=%s Location=%s Rotation=%s FOV=%.1f BoardCenter=%s"),
            CameraConfig.Mode == ENSBoard25DCameraMode::PerspectiveFixed
                ? TEXT("PerspectiveFixed") : TEXT("OrthographicComparison"),
            *BoardCamera->GetComponentLocation().ToCompactString(),
            *BoardCamera->GetComponentRotation().ToCompactString(),
            CameraConfig.FieldOfView, *CameraConfig.BoardCenter.ToCompactString());
        UE_LOG(LogTemp, Display,
        TEXT("NS 2.5D Arena: CellSize=180x180 BoardWorld=1440x900 GroundZ=14 DebugGrid=%s"),
            bDebugGridVisible ? TEXT("true") : TEXT("false"));
    }
    else if (!bFullscreen25D)
    {
        UE_LOG(LogTemp, Display, TEXT("ORTHOGRAPHIC_ARENA_CAMERA_READY: OrthoWidth=1600 Legacy2D=true"));
    }
}

const FNSBoardSpaceMappingConfig& ANSBoardArenaActor::GetActiveMappingConfig() const
{
    return bFullscreen25D ? FNSBoardSpaceMapper::GetPrototype25DConfig()
        : FNSBoardSpaceMapper::GetLegacy2DConfig();
}

FVector ANSBoardArenaActor::MapBoardToWorld(
    const FVector2D& BoardPosition, const float Depth) const
{
    return FNSBoardSpaceMapper::BoardToWorld(BoardPosition,
        GetActiveMappingConfig(), Depth);
}

FVector2D ANSBoardArenaActor::MapWorldToBoard(
    const FVector& WorldPosition, float* OutDepth) const
{
    return FNSBoardSpaceMapper::WorldToBoard(WorldPosition,
        GetActiveMappingConfig(), ENSBoardColumnOrientation::Native, OutDepth);
}

bool ANSBoardArenaActor::ProjectBoardPositionToScreen(APlayerController* Controller,
    const FVector2D& BoardPosition, FVector2D& OutScreenPosition) const
{
    return Controller && Controller->ProjectWorldLocationToScreen(
        MapBoardToWorld(BoardPosition, 2.0f), OutScreenPosition, false);
}

bool ANSBoardArenaActor::ProjectBoardCellBounds(APlayerController* Controller,
    const int32 Row, const int32 Column, FBox2D& OutScreenBounds) const
{
    OutScreenBounds = FBox2D(ForceInit);
    if (!Controller || Row < 0 || Row >= NSBoardGrid::Rows ||
        Column < 0 || Column >= NSBoardGrid::TotalColumns)
        return false;
    const FVector2D Corners[] = {
        FVector2D(Column - 0.48f, Row - 0.48f),
        FVector2D(Column + 0.48f, Row - 0.48f),
        FVector2D(Column + 0.48f, Row + 0.48f),
        FVector2D(Column - 0.48f, Row + 0.48f) };
    for (const FVector2D& Corner : Corners)
    {
        FVector2D Screen;
        if (!ProjectBoardPositionToScreen(Controller, Corner, Screen)) return false;
        OutScreenBounds += Screen;
    }
    return OutScreenBounds.bIsValid;
}

bool ANSBoardArenaActor::ProjectPlayerBaseBounds(APlayerController* Controller,
    FBox2D& OutScreenBounds) const
{
    OutScreenBounds = FBox2D(ForceInit);
    if (!Controller || !bFullscreen25D || !PlayerBaseBlock) return false;
    const FBox Bounds = PlayerBaseBlock->Bounds.GetBox();
    for (int32 X = 0; X < 2; ++X)
    for (int32 Y = 0; Y < 2; ++Y)
    for (int32 Z = 0; Z < 2; ++Z)
    {
        const FVector Corner(
            X ? Bounds.Max.X : Bounds.Min.X,
            Y ? Bounds.Max.Y : Bounds.Min.Y,
            Z ? Bounds.Max.Z : Bounds.Min.Z);
        FVector2D Screen;
        if (!Controller->ProjectWorldLocationToScreen(Corner, Screen, false)) return false;
        OutScreenBounds += Screen;
    }
    return OutScreenBounds.bIsValid;
}

bool ANSBoardArenaActor::ScreenToBoardCell(APlayerController* Controller,
    const FVector2D& ScreenPosition, int32& OutRow, int32& OutColumn,
    FVector* OutWorldPosition) const
{
    OutRow = INDEX_NONE;
    OutColumn = INDEX_NONE;
    if (!Controller || !bFullscreen25D) return false;

    FVector RayOrigin;
    FVector RayDirection;
    if (!Controller->DeprojectScreenPositionToWorld(
        ScreenPosition.X, ScreenPosition.Y, RayOrigin, RayDirection))
        return false;

    const FNSBoardSpaceMappingConfig& Mapping = GetActiveMappingConfig();
    const FVector PlanePoint = MapBoardToWorld(FVector2D::ZeroVector);
    const FVector PlaneNormal = Mapping.BoardRotation.RotateVector(FVector::YAxisVector).GetSafeNormal();
    const float Denominator = FVector::DotProduct(RayDirection, PlaneNormal);
    if (FMath::IsNearlyZero(Denominator)) return false;
    const float Distance = FVector::DotProduct(PlanePoint - RayOrigin, PlaneNormal) / Denominator;
    if (Distance < 0.0f) return false;

    const FVector Hit = RayOrigin + RayDirection * Distance;
    const FVector2D BoardPosition = MapWorldToBoard(Hit);
    if (BoardPosition.X < -0.5f ||
        BoardPosition.X >= static_cast<float>(NSBoardGrid::TotalColumns) - 0.5f ||
        BoardPosition.Y < -0.5f ||
        BoardPosition.Y >= static_cast<float>(NSBoardGrid::Rows) - 0.5f)
        return false;
    OutColumn = FMath::RoundToInt(BoardPosition.X);
    OutRow = FMath::RoundToInt(BoardPosition.Y);
    if (OutWorldPosition) *OutWorldPosition = Hit;
    return OutColumn >= 0 && OutColumn < NSBoardGrid::TotalColumns &&
        OutRow >= 0 && OutRow < NSBoardGrid::Rows;
}

FVector ANSBoardArenaActor::BoardToWorld(const float Column, const float Row, const float Depth)
{
    return BoardToWorld(FVector2D(Column, Row), Depth);
}

FVector ANSBoardArenaActor::BoardToWorld(
    const FVector2D& BoardPosition, const float Depth)
{
    return FNSBoardSpaceMapper::BoardToWorld(BoardPosition,
        FNSBoardSpaceMapper::GetLegacy2DConfig(), Depth);
}

FVector2D ANSBoardArenaActor::WorldToBoard(
    const FVector& WorldPosition, float* OutDepth)
{
    return FNSBoardSpaceMapper::WorldToBoard(WorldPosition,
        FNSBoardSpaceMapper::GetLegacy2DConfig(),
        ENSBoardColumnOrientation::Native, OutDepth);
}
