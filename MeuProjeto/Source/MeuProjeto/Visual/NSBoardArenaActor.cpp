#include "Visual/NSBoardArenaActor.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "Visual/NSBoardSpaceMapper.h"

ANSBoardArenaActor::ANSBoardArenaActor()
{
    PrimaryActorTick.bCanEverTick = false;
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);
    BoardCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("OrthographicBoardCamera"));
    BoardCamera->SetupAttachment(SceneRoot);
    BoardCamera->ProjectionMode = ECameraProjectionMode::Orthographic;
    BoardCamera->SetOrthoWidth(1600.0f);
    BoardCamera->bConstrainAspectRatio = false;
    BoardCamera->SetRelativeLocation(FVector(0.0f, -1000.0f, 0.0f));
    BoardCamera->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
}

void ANSBoardArenaActor::ActivateForController(APlayerController* Controller)
{
    if (!Controller) return;
    Controller->SetViewTarget(this);
    UE_LOG(LogTemp, Display, TEXT("ORTHOGRAPHIC_ARENA_CAMERA_READY: OrthoWidth=1600"));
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
