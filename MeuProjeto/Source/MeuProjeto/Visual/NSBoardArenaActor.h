#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NSBoardArenaActor.generated.h"

class UCameraComponent;
class USceneComponent;

UCLASS()
class MEUPROJETO_API ANSBoardArenaActor : public AActor
{
    GENERATED_BODY()

public:
    ANSBoardArenaActor();
    void ActivateForController(APlayerController* Controller);
    static FVector BoardToWorld(float Column, float Row, float Depth = 0.0f);
    static FVector BoardToWorld(const FVector2D& BoardPosition, float Depth = 0.0f);
    static FVector2D WorldToBoard(const FVector& WorldPosition, float* OutDepth = nullptr);

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCameraComponent> BoardCamera;
};
