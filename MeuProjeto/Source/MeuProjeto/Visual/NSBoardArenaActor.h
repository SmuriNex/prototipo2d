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

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCameraComponent> BoardCamera;
};

