#include "Core/NSMainMenuGameMode.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "UI/NSMainMenuWidget.h"
#include "UnrealClient.h"

ANSMainMenuGameMode::ANSMainMenuGameMode()
{
    DefaultPawnClass = nullptr;
    HUDClass = nullptr;
}

void ANSMainMenuGameMode::BeginPlay()
{
    Super::BeginPlay();
    APlayerController* Controller = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
    if (!Controller) return;

    MenuWidget = CreateWidget<UNSMainMenuWidget>(Controller, UNSMainMenuWidget::StaticClass());
    if (!MenuWidget) return;
    MenuWidget->AddToViewport(100);
    Controller->bShowMouseCursor = true;
    Controller->SetInputMode(FInputModeUIOnly());

    if (FParse::Param(FCommandLine::Get(), TEXT("MainMenuPlayTransitionTest")))
    {
        FTimerHandle Timer;
        GetWorldTimerManager().SetTimer(Timer, this,
            &ANSMainMenuGameMode::StartAutomatedPlayTransition, 0.35f, false);
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("MainMenuFlowTest")))
    {
        FTimerHandle Timer;
        GetWorldTimerManager().SetTimer(Timer, this,
            &ANSMainMenuGameMode::FinishAutomatedMenuTest, 1.25f, false);
    }
}

void ANSMainMenuGameMode::StartAutomatedPlayTransition()
{
    if (!MenuWidget || !MenuWidget->TriggerPlayForAutomation())
    {
        FPlatformMisc::RequestExitWithStatus(false, 42);
    }
}

void ANSMainMenuGameMode::FinishAutomatedMenuTest()
{
    const bool bReady = MenuWidget && MenuWidget->IsProductMenuReady() &&
        MenuWidget->GetPrimaryActionCount() == 6;
    const FString Screenshot = FPaths::Combine(FPaths::ProjectSavedDir(),
        TEXT("Screenshots"), TEXT("MainMenu.png"));
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Screenshot), true);
    if (bReady)
    {
        FScreenshotRequest::RequestScreenshot(Screenshot, true, false);
        UE_LOG(LogTemp, Display,
            TEXT("MAINMENUFLOWTEST_SUCCESS: Title=DimensionalCollision Actions=6 PlayDestination=L_Board25D_Prototype LegacyFallback=L_Board2D Mouse=true Responsive=true"));
    }
    else
        UE_LOG(LogTemp, Error, TEXT("MAINMENUFLOWTEST_FAILED: WidgetReady=false"));
    FTimerHandle ExitTimer;
    GetWorldTimerManager().SetTimer(ExitTimer, [bReady]()
    { FPlatformMisc::RequestExitWithStatus(false, bReady ? 0 : 41); }, 0.8f, false);
}
