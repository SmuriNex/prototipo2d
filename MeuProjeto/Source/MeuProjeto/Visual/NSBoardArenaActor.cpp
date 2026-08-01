#include "Visual/NSBoardArenaActor.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"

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
    constexpr float BoardLeft = -535.0f;
    constexpr float BoardTop = 198.0f;
    constexpr float ColumnStep = 152.8f;
    constexpr float RowStep = 95.0f;
    return FVector(BoardLeft + Column * ColumnStep, Depth, BoardTop - Row * RowStep);
}

