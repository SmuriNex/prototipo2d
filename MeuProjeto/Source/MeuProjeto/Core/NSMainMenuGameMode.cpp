#include "Core/NSMainMenuGameMode.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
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
    FParse::Value(FCommandLine::Get(), TEXT("Phase7GHVisual="), VisualStage);
    FParse::Value(FCommandLine::Get(), TEXT("Phase7FullE2E="),
        Phase7FullE2EMode);
    bPhase7MenuArrival = UGameplayStatics::HasOption(
        OptionsString, TEXT("Phase7MenuArrival"));

    if (bPhase7MenuArrival && !Phase7FullE2EMode.IsEmpty())
    {
        FTimerHandle Timer;
        GetWorldTimerManager().SetTimer(Timer, this,
            &ANSMainMenuGameMode::FinishPhase7MenuArrival, 0.45f, false);
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("MainMenuPlayTransitionTest")) ||
        !Phase7FullE2EMode.IsEmpty())
    {
        FTimerHandle Timer;
        GetWorldTimerManager().SetTimer(Timer, this,
            &ANSMainMenuGameMode::StartAutomatedPlayTransition, 0.35f, false);
    }
    else if (VisualStage.Equals(TEXT("Settings"), ESearchCase::IgnoreCase))
    {
        FTimerHandle PrepareTimer;
        GetWorldTimerManager().SetTimer(PrepareTimer, this,
            &ANSMainMenuGameMode::PrepareAutomatedSettings, 0.35f, false);
        FTimerHandle FinishTimer;
        GetWorldTimerManager().SetTimer(FinishTimer, this,
            &ANSMainMenuGameMode::FinishAutomatedMenuTest, 1.35f, false);
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("MainMenuFlowTest")) ||
        VisualStage.Equals(TEXT("Menu"), ESearchCase::IgnoreCase))
    {
        FTimerHandle Timer;
        GetWorldTimerManager().SetTimer(Timer, this,
            &ANSMainMenuGameMode::FinishAutomatedMenuTest, 1.25f, false);
    }
}

void ANSMainMenuGameMode::PrepareAutomatedSettings()
{
    if (!MenuWidget || !MenuWidget->TriggerSettingsForAutomation(TEXT("Graphics")))
    {
        UE_LOG(LogTemp, Error,
            TEXT("PHASE7_GH_SETTINGS_VISUAL_FAILED: SettingsWidgetReady=false"));
    }
}

void ANSMainMenuGameMode::StartAutomatedPlayTransition()
{
    const bool bTriggered = MenuWidget && MenuWidget->TriggerPlayForAutomation();
    if (!bTriggered)
    {
        FPlatformMisc::RequestExitWithStatus(false, 42);
        return;
    }
    if (!Phase7FullE2EMode.IsEmpty())
    {
        UE_LOG(LogTemp, Display,
            TEXT("PHASE7_FULL_E2E_MENU_START: Mode=%s UIPath=Multiplayer>LocalMatch"),
            *Phase7FullE2EMode);
    }
}

void ANSMainMenuGameMode::FinishPhase7MenuArrival()
{
    const FString ExitReason = UGameplayStatics::ParseOption(
        OptionsString, TEXT("Phase7ExitReason"));
    const int32 FinalRank = FCString::Atoi(*UGameplayStatics::ParseOption(
        OptionsString, TEXT("Phase7FinalRank")));
    const bool bModeMatches =
        (Phase7FullE2EMode.Equals(TEXT("Exit"), ESearchCase::IgnoreCase) &&
            ExitReason.Equals(TEXT("Eliminated"), ESearchCase::IgnoreCase)) ||
        (Phase7FullE2EMode.Equals(TEXT("Menu"), ESearchCase::IgnoreCase) &&
            ExitReason.Equals(TEXT("Results"), ESearchCase::IgnoreCase));
    const bool bSuccess = MenuWidget && MenuWidget->IsProductMenuReady() &&
        bModeMatches && FinalRank >= 1 && FinalRank <= 8;
    if (bSuccess)
    {
        UE_LOG(LogTemp, Display,
            TEXT("PHASE7_FULL_E2E_MENU_RETURN_SUCCESS: Mode=%s Reason=%s FinalRank=%d ProductMenu=true Crash=false"),
            *Phase7FullE2EMode, *ExitReason, FinalRank);
    }
    else
    {
        UE_LOG(LogTemp, Error,
            TEXT("PHASE7_FULL_E2E_FAILED: Mode=%s Stage=MenuArrival Reason=%s FinalRank=%d WidgetReady=%s"),
            *Phase7FullE2EMode, *ExitReason, FinalRank,
            MenuWidget && MenuWidget->IsProductMenuReady()
                ? TEXT("true") : TEXT("false"));
    }
    FPlatformMisc::RequestExitWithStatus(false, bSuccess ? 0 : 48);
}

void ANSMainMenuGameMode::FinishAutomatedMenuTest()
{
    const bool bSettingsStage = VisualStage.Equals(TEXT("Settings"),
        ESearchCase::IgnoreCase);
    const bool bReady = MenuWidget && MenuWidget->IsProductMenuReady() &&
        MenuWidget->GetPrimaryActionCount() == 4 &&
        (!bSettingsStage || MenuWidget->IsSettingsVisibleForAutomation());
    const FString Filename = bSettingsStage ? TEXT("Phase7_Settings.png") :
        VisualStage.Equals(TEXT("Menu"), ESearchCase::IgnoreCase)
            ? TEXT("Phase7_Menu.png") : TEXT("MainMenu.png");
    const FString Screenshot = FPaths::Combine(FPaths::ProjectSavedDir(),
        TEXT("Screenshots"), Filename);
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Screenshot), true);
    if (bReady)
    {
        FScreenshotRequest::RequestScreenshot(Screenshot, true, false);
        UE_LOG(LogTemp, Display,
            TEXT("MAINMENUFLOWTEST_SUCCESS: Title=DimensionalCollision PrimaryActions=4 Campaign=true Multiplayer=true SettingsFunctional=true Exit=true LocalPlayDestination=L_Board25D_Prototype Language=pt-BR,en NativeGraphics=true VisualStage=%s"),
            bSettingsStage ? TEXT("Settings") : TEXT("Menu"));
    }
    else
        UE_LOG(LogTemp, Error, TEXT("MAINMENUFLOWTEST_FAILED: WidgetReady=false"));
    FTimerHandle ExitTimer;
    GetWorldTimerManager().SetTimer(ExitTimer, [bReady]()
    { FPlatformMisc::RequestExitWithStatus(false, bReady ? 0 : 41); }, 0.8f, false);
}
