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
    void PrepareAutomatedSettings();
    void FinishAutomatedMenuTest();
    void FinishPhase7MenuArrival();

    UPROPERTY(Transient) TObjectPtr<UNSMainMenuWidget> MenuWidget;
    FString VisualStage;
    FString Phase7FullE2EMode;
    bool bPhase7MenuArrival = false;
};
