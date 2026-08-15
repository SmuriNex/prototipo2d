#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NSMainMenuGameMode.generated.h"

class UNSMainMenuWidget;

UCLASS()
class MEUPROJETO_API ANSMainMenuGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ANSMainMenuGameMode();
    virtual void BeginPlay() override;

private:
    void StartAutomatedPlayTransition();
    void FinishAutomatedMenuTest();

    UPROPERTY(Transient) TObjectPtr<UNSMainMenuWidget> MenuWidget;
};
