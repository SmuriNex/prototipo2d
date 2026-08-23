#include "Visual/NSBoardSpaceMapper.h"

#include "Board/NSBoardGrid.h"

namespace
{
    constexpr float MinimumCellSize = UE_SMALL_NUMBER;

    float SafeCellSize(const float Value)
    {
        return FMath::Max(FMath::Abs(Value), MinimumCellSize);
    }

    FVector RotateBoardOffset(const FRotator& Rotation, const FVector& Offset)
    {
        // Besides avoiding unnecessary work, this keeps the Legacy2D formula
        // numerically identical to the pre-mapper implementation.
        return Rotation.IsNearlyZero() ? Offset : Rotation.RotateVector(Offset);
    }

    FVector UnrotateBoardOffset(const FRotator& Rotation, const FVector& Offset)
    {
        return Rotation.IsNearlyZero() ? Offset : Rotation.UnrotateVector(Offset);
    }
}

const FNSBoardSpaceMappingConfig& FNSBoardSpaceMapper::GetLegacy2DConfig()
{
    static const FNSBoardSpaceMappingConfig Legacy2DConfig;
    return Legacy2DConfig;
}

const FNSBoardSpaceMappingConfig& FNSBoardSpaceMapper::GetPrototype25DConfig()
{
    static const FNSBoardSpaceMappingConfig Prototype25DConfig = []
    {
        FNSBoardSpaceMappingConfig Config;
        // Cell centres span X=-630..630 and Y=-360..360. The resulting board
        // footprint, including half-cell margins, is 1440 x 900 Unreal units.
        Config.Origin = FVector(-630.0f, 360.0f, 0.0f);
        Config.CellSize = FVector2D(180.0f, 180.0f);
        Config.BoardRotation = FRotator(0.0f, 0.0f, 90.0f);
        Config.GroundZ = 14.0f;
        Config.DefaultDepth = 0.0f;
        Config.RowOrientation = ENSBoardRowOrientation::TopToBottom;
        Config.MirrorColumnSum = 7.0f;
        return Config;
    }();
    return Prototype25DConfig;
}

FVector2D FNSBoardSpaceMapper::ApplyColumnOrientation(
    const FVector2D& BoardPosition,
    const ENSBoardColumnOrientation Orientation,
    const FNSBoardSpaceMappingConfig& Config)
{
    if (Orientation != ENSBoardColumnOrientation::Mirrored)
        return BoardPosition;

    return FVector2D(Config.MirrorColumnSum - BoardPosition.X, BoardPosition.Y);
}

FVector FNSBoardSpaceMapper::BoardToWorld(
    const FVector2D& BoardPosition,
    const FNSBoardSpaceMappingConfig& Config,
    const float Depth,
    const ENSBoardColumnOrientation Orientation)
{
    const FVector2D OrientedPosition = ApplyColumnOrientation(
        BoardPosition, Orientation, Config);
    const float RowDirection = Config.RowOrientation == ENSBoardRowOrientation::TopToBottom
        ? -1.0f : 1.0f;
    const FVector LocalOffset(
        OrientedPosition.X * Config.CellSize.X,
        Config.DefaultDepth + Depth,
        OrientedPosition.Y * Config.CellSize.Y * RowDirection);

    FVector WorldPosition = Config.Origin;
    WorldPosition.Z += Config.GroundZ;
    WorldPosition += RotateBoardOffset(Config.BoardRotation, LocalOffset);
    return WorldPosition;
}

FVector2D FNSBoardSpaceMapper::WorldToBoard(
    const FVector& WorldPosition,
    const FNSBoardSpaceMappingConfig& Config,
    const ENSBoardColumnOrientation Orientation,
    float* OutDepth)
{
    FVector RelativePosition = WorldPosition - Config.Origin;
    RelativePosition.Z -= Config.GroundZ;
    const FVector LocalPosition = UnrotateBoardOffset(
        Config.BoardRotation, RelativePosition);

    if (OutDepth)
        *OutDepth = LocalPosition.Y - Config.DefaultDepth;

    const float RowDirection = Config.RowOrientation == ENSBoardRowOrientation::TopToBottom
        ? -1.0f : 1.0f;
    const FVector2D OrientedPosition(
        LocalPosition.X / SafeCellSize(Config.CellSize.X),
        LocalPosition.Z / (SafeCellSize(Config.CellSize.Y) * RowDirection));

    // Mirroring is its own inverse.
    return ApplyColumnOrientation(OrientedPosition, Orientation, Config);
}

bool FNSBoardSpaceMapper::TryBoardPositionToCell(const FVector2D& BoardPosition,
    int32& OutRow, int32& OutColumn)
{
    OutRow = INDEX_NONE;
    OutColumn = INDEX_NONE;
    if (!FMath::IsFinite(BoardPosition.X) || !FMath::IsFinite(BoardPosition.Y) ||
        BoardPosition.X < -NSBoardGrid::CellHalfExtent ||
        BoardPosition.X >= static_cast<float>(NSBoardGrid::TotalColumns) -
            NSBoardGrid::CellHalfExtent ||
        BoardPosition.Y < -NSBoardGrid::CellHalfExtent ||
        BoardPosition.Y >= static_cast<float>(NSBoardGrid::Rows) -
            NSBoardGrid::CellHalfExtent)
    {
        return false;
    }

    OutColumn = FMath::FloorToInt(BoardPosition.X + NSBoardGrid::CellHalfExtent);
    OutRow = FMath::FloorToInt(BoardPosition.Y + NSBoardGrid::CellHalfExtent);
    return NSBoardGrid::IsValidCell(OutRow, OutColumn);
}

FVector2D FNSBoardSpaceMapper::GetCellCenter(const int32 Row, const int32 Column)
{
    return NSBoardGrid::ToBoardPosition(Row, Column);
}

FBox2D FNSBoardSpaceMapper::GetCellBoardBounds(const int32 Row, const int32 Column)
{
    if (!NSBoardGrid::IsValidCell(Row, Column))
    {
        return FBox2D(ForceInit);
    }
    const FVector2D Center = GetCellCenter(Row, Column);
    const FVector2D HalfExtent(NSBoardGrid::CellHalfExtent);
    return FBox2D(Center - HalfExtent, Center + HalfExtent);
}

float FNSBoardSpaceMapper::GameplayDistanceToWorld(
    const float LogicalDistance, const FNSBoardSpaceMappingConfig& Config)
{
    // Prototype25D is square (180 x 180), so a logical circle stays circular.
    // The mean keeps legacy presentation diagnostics deterministic without
    // leaking a magic world-space multiplier into combat gameplay.
    const float WorldUnitsPerLogicalUnit =
        (FMath::Abs(Config.CellSize.X) + FMath::Abs(Config.CellSize.Y)) * 0.5f;
    return FMath::Max(0.0f, LogicalDistance) * WorldUnitsPerLogicalUnit;
}
