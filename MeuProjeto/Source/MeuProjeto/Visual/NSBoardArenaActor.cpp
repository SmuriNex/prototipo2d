#include "Visual/NSBoardArenaActor.h"

#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardGrid.h"
#include "Board/NSBoardPlayerController.h"
#include "Board/NSBoardStateComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/NSMatchGameState.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetMathLibrary.h"
#include "Misc/CommandLine.h"
#include "UObject/ConstructorHelpers.h"
#include "Visual/NSBoardSpaceMapper.h"
#include "Visual/NSVisualEffectSubsystem.h"
#include "Visual/NSVisualRepresentationSubsystem.h"
#include "Units/NSBoardUnit.h"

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
    // The spatial grid is presentation-only but reacts to hover, occupancy and
    // phase changes. A lightweight tick keeps that snapshot current without
    // making gameplay depend on actor transforms.
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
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
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(
        TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    UStaticMesh* Cube = CubeFinder.Succeeded() ? CubeFinder.Object : nullptr;
    CombatProjectileMesh = CylinderFinder.Succeeded() ? CylinderFinder.Object : nullptr;
    CombatImpactMesh = SphereFinder.Succeeded() ? SphereFinder.Object : nullptr;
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

    const FNSBoardSpaceMappingConfig& PrototypeMapping =
        FNSBoardSpaceMapper::GetPrototype25DConfig();
    const FVector2D BoardWorldSize(
        PrototypeMapping.CellSize.X * static_cast<float>(NSBoardGrid::TotalColumns),
        PrototypeMapping.CellSize.Y * static_cast<float>(NSBoardGrid::Rows));
    const FVector2D BoardLogicalCenter(
        (static_cast<float>(NSBoardGrid::TotalColumns) - 1.0f) * 0.5f,
        (static_cast<float>(NSBoardGrid::Rows) - 1.0f) * 0.5f);

    // Nine column edges and six row edges. They are development geometry,
    // hidden by default and enabled with -BoardDebugGrid. Every coordinate is
    // derived from the same mapper configuration used by picking and snapping.
    for (int32 Edge = 0; Edge <= NSBoardGrid::TotalColumns; ++Edge)
    {
        UStaticMeshComponent* Line = CreateDefaultSubobject<UStaticMeshComponent>(
            *FString::Printf(TEXT("DebugColumn_%d"), Edge));
        const FVector Location = FNSBoardSpaceMapper::BoardToWorld(
            FVector2D(static_cast<float>(Edge) - NSBoardGrid::CellHalfExtent,
                BoardLogicalCenter.Y), PrototypeMapping, 0.55f);
        NSBoardArenaPrivate::ConfigureBlock(Line, Cube, BlockMaterial, SceneRoot,
            Location, FVector(0.025f, BoardWorldSize.Y / 100.0f, 0.025f));
        Line->SetCastShadow(false);
        DebugGridLines.Add(Line);
    }
    for (int32 Edge = 0; Edge <= NSBoardGrid::Rows; ++Edge)
    {
        UStaticMeshComponent* Line = CreateDefaultSubobject<UStaticMeshComponent>(
            *FString::Printf(TEXT("DebugRow_%d"), Edge));
        const FVector Location = FNSBoardSpaceMapper::BoardToWorld(
            FVector2D(BoardLogicalCenter.X,
                static_cast<float>(Edge) - NSBoardGrid::CellHalfExtent),
            PrototypeMapping, 0.55f);
        NSBoardArenaPrivate::ConfigureBlock(Line, Cube, BlockMaterial, SceneRoot,
            Location, FVector(BoardWorldSize.X / 100.0f, 0.025f, 0.025f));
        Line->SetCastShadow(false);
        DebugGridLines.Add(Line);
    }

    // World-space cells provide the primary spatial reading in 2.5D. Small
    // gaps expose the underlying board surface as outlines, avoiding an always
    // neon overlay while still making ownership, occupancy and hover legible.
    constexpr float CellGapScale = 0.045f;
    constexpr float CellSurfaceThicknessScale = 0.012f;
    for (int32 Row = 0; Row < NSBoardGrid::Rows; ++Row)
    {
        for (int32 Column = 0; Column < NSBoardGrid::TotalColumns; ++Column)
        {
            UStaticMeshComponent* Cell = CreateDefaultSubobject<UStaticMeshComponent>(
                *FString::Printf(TEXT("SpatialGridCell_%d_%d"), Row, Column));
            const FVector Location = FNSBoardSpaceMapper::BoardToWorld(
                NSBoardGrid::ToBoardPosition(Row, Column), PrototypeMapping, -0.55f);
            const FVector Scale(
                PrototypeMapping.CellSize.X / 100.0f * (1.0f - CellGapScale),
                PrototypeMapping.CellSize.Y / 100.0f * (1.0f - CellGapScale),
                CellSurfaceThicknessScale);
            NSBoardArenaPrivate::ConfigureBlock(Cell, Cube, BlockMaterial, SceneRoot,
                Location, Scale);
            Cell->SetCastShadow(false);
            Cell->SetReceivesDecals(false);
            Cell->ComponentTags.Add(TEXT("PrototypeSpatialGridCell"));
            GridCellSurfaces.Add(Cell);
        }
    }

    // Pool fixo: nenhuma alocacao ou Actor temporario ocorre durante ataques.
    constexpr int32 CombatEffectPoolSize = 32;
    for (int32 Index = 0; Index < CombatEffectPoolSize; ++Index)
    {
        UStaticMeshComponent* Primitive = CreateDefaultSubobject<UStaticMeshComponent>(
            *FString::Printf(TEXT("CombatEffectPrimitive_%02d"), Index));
        NSBoardArenaPrivate::ConfigureBlock(Primitive, CombatImpactMesh,
            BlockMaterial, SceneRoot, FVector::ZeroVector, FVector(0.1f));
        Primitive->SetMobility(EComponentMobility::Movable);
        Primitive->SetCastShadow(false);
        Primitive->SetVisibility(false);
        Primitive->ComponentTags.Add(TEXT("PrototypeCombatPresentationOnly"));
        CombatEffectPrimitives.Add(Primitive);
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
        BoardLogicalCenter, PrototypeMapping);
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
    for (UStaticMeshComponent* Cell : GridCellSurfaces)
        SetGridCellColor(Cell, FLinearColor(0.025f, 0.085f, 0.095f));
    ApplyBlockoutVisibility();
}

void ANSBoardArenaActor::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UpdateGridPresentation();
    UpdateCombatPresentation();
    if (bCombatDebugVisible) DrawCombatDebug();
}

void ANSBoardArenaActor::ConfigurePresentation(const bool bUseFullscreen25D)
{
    bFullscreen25D = bUseFullscreen25D;
    SetActorTickEnabled(bFullscreen25D);
    bDebugGridVisible = bFullscreen25D &&
        FParse::Param(FCommandLine::Get(), TEXT("BoardDebugGrid"));
    bCombatDebugVisible = bFullscreen25D &&
        (FParse::Param(FCommandLine::Get(), TEXT("Combat25DDebug")) ||
            FParse::Param(FCommandLine::Get(), TEXT("CombatDebug")));
    ApplyCameraConfiguration();
    ApplyBlockoutVisibility();
}

void ANSBoardArenaActor::ToggleCombatDebug()
{
    if (!bFullscreen25D) return;
    bCombatDebugVisible = !bCombatDebugVisible;
    UE_LOG(LogTemp, Display, TEXT("COMBAT_25D_DEBUG: Visible=%s"),
        bCombatDebugVisible ? TEXT("true") : TEXT("false"));
}

void ANSBoardArenaActor::ToggleDebugGrid()
{
    if (!bFullscreen25D) return;
    bDebugGridVisible = !bDebugGridVisible;
    ApplyBlockoutVisibility();
    UE_LOG(LogTemp, Display, TEXT("BOARD_SPATIAL_DEBUG_GRID: Visible=%s"),
        bDebugGridVisible ? TEXT("true") : TEXT("false"));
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
    CameraConfig.BoardCenter = MapBoardToWorld(FVector2D(
        (static_cast<float>(NSBoardGrid::TotalColumns) - 1.0f) * 0.5f,
        (static_cast<float>(NSBoardGrid::Rows) - 1.0f) * 0.5f));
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
    for (UStaticMeshComponent* Cell : GridCellSurfaces)
        SetVisible(Cell, bFullscreen25D && bGridPresentationVisible);
    if (!bFullscreen25D) HideCombatEffectPrimitives();
}

void ANSBoardArenaActor::HideCombatEffectPrimitives()
{
    for (UStaticMeshComponent* Primitive : CombatEffectPrimitives)
        if (Primitive) Primitive->SetVisibility(false);
    VisibleCombatEffectPrimitiveCount = 0;
    bHasVisibleProjectilePlaceholder = false;
}

void ANSBoardArenaActor::UpdateCombatPresentation()
{
    HideCombatEffectPrimitives();
    if (!bFullscreen25D || !GetWorld()) return;
    const UNSVisualRepresentationSubsystem* Representation =
        GetWorld()->GetSubsystem<UNSVisualRepresentationSubsystem>();
    if (!Representation ||
        Representation->GetEffectiveRepresentationMode() !=
            ENSVisualRepresentationMode::PrototypePrimitive3D)
    {
        return;
    }
    UNSVisualEffectSubsystem* Effects =
        GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>();
    if (!Effects) return;

    TArray<FNSVisualEffectEvent> ActiveEffects;
    Effects->GetActiveEffects(ActiveEffects);
    ActiveEffects.Sort([](const FNSVisualEffectEvent& Left,
        const FNSVisualEffectEvent& Right)
    {
        return Left.Serial > Right.Serial;
    });
    const float Now = GetWorld()->GetTimeSeconds();
    for (const FNSVisualEffectEvent& Effect : ActiveEffects)
    {
        if (!CombatEffectPrimitives.IsValidIndex(VisibleCombatEffectPrimitiveCount)) break;
        const bool bProjectile = Effect.Type == ENSVisualEffectType::Arrow ||
            Effect.Type == ENSVisualEffectType::FireArrow ||
            Effect.Type == ENSVisualEffectType::Mortar ||
            Effect.Type == ENSVisualEffectType::Lightning ||
            Effect.Type == ENSVisualEffectType::RailBeam;
        const bool bWorldFeedback = Effect.Type == ENSVisualEffectType::Impact ||
            Effect.Type == ENSVisualEffectType::MeleeSlash ||
            Effect.Type == ENSVisualEffectType::Critical ||
            Effect.Type == ENSVisualEffectType::Shield ||
            Effect.Type == ENSVisualEffectType::Heal ||
            Effect.Type == ENSVisualEffectType::Buff ||
            Effect.Type == ENSVisualEffectType::Death;
        if (!bProjectile && !bWorldFeedback) continue;

        UStaticMeshComponent* Primitive =
            CombatEffectPrimitives[VisibleCombatEffectPrimitiveCount++];
        if (!Primitive) continue;
        const float Progress = FMath::Clamp(
            (Now - Effect.StartTime) / FMath::Max(0.01f, Effect.Duration), 0.0f, 1.0f);
        const FLinearColor Tint = Effect.Tint.Equals(FLinearColor::White)
            ? (bProjectile ? FLinearColor(1.0f, 0.72f, 0.16f)
                : FLinearColor(1.0f, 0.30f, 0.12f))
            : Effect.Tint;
        Primitive->SetVectorParameterValueOnMaterials(TEXT("Color"),
            FVector(Tint.R, Tint.G, Tint.B));

        if (bProjectile)
        {
            Primitive->SetStaticMesh(CombatProjectileMesh);
            const FVector GroundStart = MapBoardToWorld(Effect.Start);
            const FVector GroundEnd = MapBoardToWorld(Effect.End);
            FVector TravelDirection = (GroundEnd - GroundStart).GetSafeNormal();
            if (TravelDirection.IsNearlyZero()) TravelDirection = FVector::ForwardVector;
            const FVector Start = GroundStart + TravelDirection *
                CombatPresentationConfig.ProjectileForwardOffset + FVector(0, 0,
                    CombatPresentationConfig.ProjectileSourceHeight);
            const FVector End = GroundEnd + FVector(0, 0,
                CombatPresentationConfig.ProjectileTargetHeight);
            FVector Position = FMath::Lerp(Start, End, Progress);
            const float ArcWorld = Effect.Type == ENSVisualEffectType::Mortar
                ? FMath::Max(90.0f, Effect.ArcHeight * 180.0f)
                : Effect.ArcHeight * 180.0f;
            Position.Z += FMath::Sin(Progress * PI) * ArcWorld;
            const FVector NextPosition = FMath::Lerp(Start, End,
                FMath::Min(1.0f, Progress + 0.03f)) +
                FVector(0, 0, FMath::Sin(FMath::Min(1.0f, Progress + 0.03f) * PI) * ArcWorld);
            const FVector Forward = (NextPosition - Position).GetSafeNormal();
            Primitive->SetWorldLocation(Position);
            Primitive->SetWorldRotation(FRotationMatrix::MakeFromZ(
                Forward.IsNearlyZero() ? TravelDirection : Forward).Rotator());
            const float RadiusScale = Effect.Type == ENSVisualEffectType::Mortar
                ? CombatPresentationConfig.ProjectileRadiusScale * 1.85f
                : CombatPresentationConfig.ProjectileRadiusScale;
            const float LengthScale = Effect.Type == ENSVisualEffectType::RailBeam
                ? CombatPresentationConfig.ProjectileLengthScale * 1.90f
                : CombatPresentationConfig.ProjectileLengthScale;
            Primitive->SetWorldScale3D(FVector(RadiusScale, RadiusScale, LengthScale));
            bHasVisibleProjectilePlaceholder = true;
        }
        else
        {
            Primitive->SetStaticMesh(CombatImpactMesh);
            Primitive->SetWorldLocation(MapBoardToWorld(Effect.End) + FVector(0, 0,
                Effect.Type == ENSVisualEffectType::Death ? 42.0f : 58.0f));
            const float Pulse = FMath::Sin(Progress * PI);
            const float BaseScale = Effect.Type == ENSVisualEffectType::Critical ? 0.26f : 0.16f;
            Primitive->SetWorldScale3D(FVector(BaseScale + Pulse * 0.16f));
            Primitive->SetWorldRotation(FRotator::ZeroRotator);
        }
        Primitive->SetVisibility(true);
    }
}

void ANSBoardArenaActor::DrawCombatDebug() const
{
    if (!GetWorld() || !bFullscreen25D) return;
    for (TActorIterator<ANSBoardUnit> It(GetWorld()); It; ++It)
    {
        const ANSBoardUnit* Unit = *It;
        if (!Unit || Unit->IsHidden() || !Unit->IsUnitAlive() || !Unit->IsInCombat()) continue;
        const FVector2D LogicalPosition(Unit->GetVisualColumn(), Unit->GetVisualRow());
        const FVector Ground = MapBoardToWorld(LogicalPosition);
        const float LogicalRange = Unit->GetEffectiveCombatRangeForPresentation();
        const float WorldRange = FNSBoardSpaceMapper::GameplayDistanceToWorld(
            LogicalRange, GetActiveMappingConfig());
        const FColor TeamColor = Unit->GetUnitTeam() == ENSBoardUnitTeam::Player
            ? FColor(45, 235, 210) : FColor(255, 92, 74);
        DrawDebugCircle(GetWorld(), Ground + FVector(0, 0, 4), WorldRange, 32,
            TeamColor, false, 0.0f, 0, 2.0f, FVector::XAxisVector,
            FVector::YAxisVector, false);

        const ANSBoardUnit* Target = Unit->GetCurrentTargetForPresentation();
        float Distance = -1.0f;
        FString TargetId = TEXT("NONE");
        if (Target && Target->IsUnitAlive())
        {
            const FVector2D TargetLogical(Target->GetVisualColumn(), Target->GetVisualRow());
            Distance = FVector2D::Distance(LogicalPosition, TargetLogical);
            TargetId = Target->GetSourceCardInstanceId().ToString(EGuidFormats::Digits).Left(6);
            DrawDebugDirectionalArrow(GetWorld(), Ground + FVector(0, 0, 92),
                MapBoardToWorld(TargetLogical) + FVector(0, 0, 92), 34.0f,
                TeamColor, false, 0.0f, 0, 4.0f);
        }
        const TCHAR* State = !Target ? TEXT("NO_TARGET")
            : Unit->IsUnderForcedMovement() ? TEXT("DISPLACE")
            : Distance > LogicalRange ? TEXT("MOVE")
            : Unit->GetAttackCooldownForPresentation() > 0.0f
                ? TEXT("COOLDOWN") : TEXT("READY");
        const FString EntityId = Unit->GetSourceCardInstanceId()
            .ToString(EGuidFormats::Digits).Left(6);
        DrawDebugString(GetWorld(), Ground + FVector(0, 0, 145),
            FString::Printf(TEXT("E:%s T:%s\nR:%.2f D:%.2f\n%s CD:%.2f"),
                *EntityId, *TargetId, LogicalRange, FMath::Max(0.0f, Distance),
                State, Unit->GetAttackCooldownForPresentation()),
            nullptr, TeamColor, 0.0f, true, 0.82f);
    }

    UNSVisualEffectSubsystem* Effects =
        GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>();
    if (!Effects) return;
    TArray<FNSVisualEffectEvent> ActiveEffects;
    Effects->GetActiveEffects(ActiveEffects);
    for (const FNSVisualEffectEvent& Effect : ActiveEffects)
    {
        if (Effect.Type != ENSVisualEffectType::Area) continue;
        DrawDebugCircle(GetWorld(), MapBoardToWorld(Effect.End) + FVector(0, 0, 7),
            FNSBoardSpaceMapper::GameplayDistanceToWorld(Effect.Intensity,
                GetActiveMappingConfig()), 36, FColor::Purple, false, 0.0f,
            0, 3.0f, FVector::XAxisVector, FVector::YAxisVector, false);
    }
}

void ANSBoardArenaActor::SetGridCellColor(UStaticMeshComponent* Cell,
    const FLinearColor& Color) const
{
    if (!Cell) return;
    Cell->SetVectorParameterValueOnMaterials(TEXT("Color"),
        FVector(Color.R, Color.G, Color.B));
}

void ANSBoardArenaActor::UpdateGridPresentation()
{
    if (!bFullscreen25D || GridCellSurfaces.Num() !=
        NSBoardGrid::Rows * NSBoardGrid::TotalColumns)
    {
        if (bGridPresentationVisible)
        {
            bGridPresentationVisible = false;
            ApplyBlockoutVisibility();
        }
        return;
    }

    ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    const UNSBoardStateComponent* BoardState = Mode ? Mode->GetBoardState() : nullptr;
    const ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    const bool bPreparation = MatchState &&
        MatchState->GetMatchPhase() == ENSMatchPhase::Preparation;
    const bool bReadOnlyScouting = Mode && Mode->IsScoutingBoard();
    const bool bShouldShowCells = bPreparation || bDebugGridVisible;
    if (bGridPresentationVisible != bShouldShowCells)
    {
        bGridPresentationVisible = bShouldShowCells;
        ApplyBlockoutVisibility();
    }
    if (!bGridPresentationVisible) return;

    const bool bHasHover = Controller && Controller->HasBoardCellHover();
    const bool bActivePlacement = Controller && Controller->HasActiveBoardPlacementPreview();
    for (int32 Row = 0; Row < NSBoardGrid::Rows; ++Row)
    {
        for (int32 Column = 0; Column < NSBoardGrid::TotalColumns; ++Column)
        {
            const int32 Index = Row * NSBoardGrid::TotalColumns + Column;
            UStaticMeshComponent* Cell = GridCellSurfaces.IsValidIndex(Index)
                ? GridCellSurfaces[Index] : nullptr;
            if (!Cell) continue;

            const bool bPlayerSide = NSBoardGrid::IsPlayerCell(Row, Column);
            const bool bOccupied = BoardState && BoardState->IsCellOccupied(Row, Column);
            const bool bHovered = bHasHover && Controller->GetBoardHoverRow() == Row &&
                Controller->GetBoardHoverColumn() == Column;
            FLinearColor FractureColor = FLinearColor::Transparent;
            FString FractureLabel;
            const bool bFractureCell = Mode && Mode->TryGetPresentedFractureCell(
                Row, Column, FractureColor, FractureLabel);
            static_cast<void>(FractureLabel);
            FLinearColor Color = bReadOnlyScouting
                ? FLinearColor(0.10f, 0.10f, 0.14f)
                : (bPlayerSide ? FLinearColor(0.025f, 0.16f, 0.18f)
                    : FLinearColor(0.16f, 0.035f, 0.045f));
            if (bOccupied)
            {
                Color = bReadOnlyScouting ? FLinearColor(0.18f, 0.17f, 0.25f)
                    : (bPlayerSide ? FLinearColor(0.045f, 0.27f, 0.26f)
                        : FLinearColor(0.27f, 0.055f, 0.07f));
            }
            if (bFractureCell)
            {
                const float Pulse = 0.68f + 0.12f * FMath::Sin(
                    (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f) * 3.2f);
                const FLinearColor Tint(FractureColor.R, FractureColor.G,
                    FractureColor.B, 1.0f);
                Color = FMath::Lerp(Color, Tint, bOccupied ? Pulse : Pulse * 0.78f);
            }
            if (bHovered)
            {
                if (bActivePlacement)
                {
                    Color = Controller->IsHoveredCellValidForActivePlacement()
                        ? FLinearColor(0.07f, 0.78f, 0.31f)
                        : FLinearColor(0.86f, 0.11f, 0.08f);
                }
                else
                {
                    Color = bReadOnlyScouting ? FLinearColor(0.46f, 0.40f, 0.78f)
                        : FLinearColor(0.12f, 0.72f, 0.86f);
                }
            }
            SetGridCellColor(Cell, Color);
        }
    }
    if (bDebugGridVisible) DrawGridDebugLabels();
}

void ANSBoardArenaActor::DrawGridDebugLabels() const
{
    const ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const UNSBoardStateComponent* BoardState = Mode ? Mode->GetBoardState() : nullptr;
    for (int32 Row = 0; Row < NSBoardGrid::Rows; ++Row)
    {
        for (int32 Column = 0; Column < NSBoardGrid::TotalColumns; ++Column)
        {
            const bool bPlayer = NSBoardGrid::IsPlayerCell(Row, Column);
            const bool bOccupied = BoardState && BoardState->IsCellOccupied(Row, Column);
            const FVector Center = MapBoardToWorld(NSBoardGrid::ToBoardPosition(Row, Column),
                2.0f);
            const FString Label = FString::Printf(TEXT("(%d,%d)\n%s %s\nC %.0f,%.0f"),
                Row, Column, bPlayer ? TEXT("ALLY") : TEXT("ENEMY"),
                bOccupied ? TEXT("OCC") : TEXT("FREE"), Center.X, Center.Y);
            DrawDebugString(GetWorld(), Center, Label, nullptr,
                bPlayer ? FColor(90, 226, 245) : FColor(255, 130, 118),
                0.0f, true, 1.05f);
        }
    }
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
        // Ground-space projection is used by hit tests, test centres and cell
        // bounds. Keeping it on the same plane as ScreenToBoardCell removes a
        // perspective offset near cell borders.
        MapBoardToWorld(BoardPosition), OutScreenPosition, false);
}

bool ANSBoardArenaActor::ProjectBoardCellBounds(APlayerController* Controller,
    const int32 Row, const int32 Column, FBox2D& OutScreenBounds) const
{
    OutScreenBounds = FBox2D(ForceInit);
    if (!Controller || Row < 0 || Row >= NSBoardGrid::Rows ||
        Column < 0 || Column >= NSBoardGrid::TotalColumns)
        return false;
    const FBox2D BoardBounds = FNSBoardSpaceMapper::GetCellBoardBounds(Row, Column);
    if (!BoardBounds.bIsValid) return false;
    const FVector2D Corners[] = {
        FVector2D(BoardBounds.Min.X, BoardBounds.Min.Y),
        FVector2D(BoardBounds.Max.X, BoardBounds.Min.Y),
        FVector2D(BoardBounds.Max.X, BoardBounds.Max.Y),
        FVector2D(BoardBounds.Min.X, BoardBounds.Max.Y) };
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
    if (!FNSBoardSpaceMapper::TryBoardPositionToCell(BoardPosition, OutRow, OutColumn))
        return false;
    if (OutWorldPosition) *OutWorldPosition = Hit;
    return true;
}

bool ANSBoardArenaActor::GetBoardCellWorldBounds(const int32 Row, const int32 Column,
    FBox& OutBounds) const
{
    OutBounds = FBox(ForceInit);
    const FBox2D BoardBounds = FNSBoardSpaceMapper::GetCellBoardBounds(Row, Column);
    if (!BoardBounds.bIsValid) return false;
    const FVector2D Corners[] = {
        FVector2D(BoardBounds.Min.X, BoardBounds.Min.Y),
        FVector2D(BoardBounds.Max.X, BoardBounds.Min.Y),
        FVector2D(BoardBounds.Max.X, BoardBounds.Max.Y),
        FVector2D(BoardBounds.Min.X, BoardBounds.Max.Y) };
    for (const FVector2D& Corner : Corners)
    {
        const FVector Ground = MapBoardToWorld(Corner);
        OutBounds += Ground + FVector(0.0f, 0.0f, -1.0f);
        OutBounds += Ground + FVector(0.0f, 0.0f, 1.0f);
    }
    return OutBounds.IsValid != 0;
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
