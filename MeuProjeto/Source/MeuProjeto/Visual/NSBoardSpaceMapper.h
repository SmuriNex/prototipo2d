#pragma once

#include "CoreMinimal.h"
#include "NSBoardSpaceMapper.generated.h"

// Orientation is presentation-only. Logical board coordinates remain FVector2D.
UENUM(BlueprintType)
enum class ENSBoardColumnOrientation : uint8
{
    Native UMETA(DisplayName = "Native"),
    Mirrored UMETA(DisplayName = "Mirrored")
};

UENUM(BlueprintType)
enum class ENSBoardRowOrientation : uint8
{
    TopToBottom UMETA(DisplayName = "Top To Bottom"),
    BottomToTop UMETA(DisplayName = "Bottom To Top")
};

/**
 * Presentation-space description of the logical board.
 *
 * The legacy defaults deliberately describe the current X/Z board plane:
 * columns advance on local +X, rows advance on local -Z and depth uses local +Y.
 */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSBoardSpaceMappingConfig
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board Space")
    FVector Origin = FVector(-535.0f, 0.0f, 0.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board Space",
        meta = (ClampMin = "0.001"))
    FVector2D CellSize = FVector2D(152.8f, 95.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board Space")
    FRotator BoardRotation = FRotator::ZeroRotator;

    // Height of the board plane before a future backend adds visual elevation.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board Space")
    float GroundZ = 198.0f;

    // Base presentation layer on local +Y. It is not gameplay height.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board Space")
    float DefaultDepth = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board Space")
    ENSBoardRowOrientation RowOrientation = ENSBoardRowOrientation::TopToBottom;

    // Current combat board columns are 0..7, therefore mirroring is 7 - Column.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board Space")
    float MirrorColumnSum = 7.0f;
};

/**
 * Single BoardPosition <-> WorldPosition conversion authority.
 *
 * Team/attacker decisions stay outside this class. Call ApplyColumnOrientation
 * only when converting an un-oriented logical formation; positions already
 * transformed by NSFormationTransform must use Native to avoid a double mirror.
 */
class MEUPROJETO_API FNSBoardSpaceMapper final
{
public:
    static const FNSBoardSpaceMappingConfig& GetLegacy2DConfig();
    /**
     * Horizontal world-space board used by the 2.5D prototype. Logical cells
     * are still FVector2D; the 90 degree roll only turns the mapper's legacy
     * X/Z presentation plane into an X/Y ground plane.
     */
    static const FNSBoardSpaceMappingConfig& GetPrototype25DConfig();

    static FVector2D ApplyColumnOrientation(
        const FVector2D& BoardPosition,
        ENSBoardColumnOrientation Orientation,
        const FNSBoardSpaceMappingConfig& Config = GetLegacy2DConfig());

    static FVector BoardToWorld(
        const FVector2D& BoardPosition,
        const FNSBoardSpaceMappingConfig& Config = GetLegacy2DConfig(),
        float Depth = 0.0f,
        ENSBoardColumnOrientation Orientation = ENSBoardColumnOrientation::Native);

    static FVector2D WorldToBoard(
        const FVector& WorldPosition,
        const FNSBoardSpaceMappingConfig& Config = GetLegacy2DConfig(),
        ENSBoardColumnOrientation Orientation = ENSBoardColumnOrientation::Native,
        float* OutDepth = nullptr);

    /**
     * Converts a continuous logical BoardPosition into the one authoritative
     * discrete board cell. Cell centres are integers, so each valid cell owns
     * the half-open range [centre - 0.5, centre + 0.5). This deliberately
     * keeps the right/bottom outside edge rejected instead of rounding it into
     * the last cell.
     */
    static bool TryBoardPositionToCell(const FVector2D& BoardPosition,
        int32& OutRow, int32& OutColumn);

    static FVector2D GetCellCenter(int32 Row, int32 Column);
    static FBox2D GetCellBoardBounds(int32 Row, int32 Column);

    /** Presentation-only conversion used by range/debug geometry. */
    static float GameplayDistanceToWorld(
        float LogicalDistance,
        const FNSBoardSpaceMappingConfig& Config = GetLegacy2DConfig());
};
