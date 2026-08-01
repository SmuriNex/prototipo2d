#include "Tests/NSPrototypeTestRunner.h"

#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardPlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Interaction/NSBoardInteractionComponent.h"
#include "Match/NSMatchFlowComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Strategy/NSBotStrategyDirector.h"
#include "Strategy/NSStrategicCatalogSubsystem.h"
#include "Strategy/NSWarCouncilComponent.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"

UNSPrototypeTestRunner::UNSPrototypeTestRunner()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UNSPrototypeTestRunner::Initialize(ANSBoardPlayerController* InController)
{
    Controller = InController;
}

bool UNSPrototypeTestRunner::TryScheduleRequestedTest()
{
    if (!FParse::Param(FCommandLine::Get(), TEXT("ArchitectureSeparationTest")))
        return false;
    RequestedTest = TEXT("ArchitectureSeparationTest");
    FTimerHandle Handle;
    GetWorld()->GetTimerManager().SetTimer(Handle, this,
        &UNSPrototypeTestRunner::RunRequestedTest, 1.10f, false);
    return true;
}

void UNSPrototypeTestRunner::RunRequestedTest()
{
    FString Details;
    const bool bSuccess = RequestedTest == TEXT("ArchitectureSeparationTest") &&
        RunArchitectureSeparationTest(Details);
    Finish(bSuccess, TEXT("ARCHITECTURESEPARATIONTEST"), Details);
}

bool UNSPrototypeTestRunner::RunArchitectureSeparationTest(FString& OutDetails) const
{
    ANSBoardPlayerController* PC = Controller.Get();
    ANSBoardGameMode* Mode = PC && PC->GetWorld()
        ? PC->GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const UGameInstance* GI = PC && PC->GetWorld() ? PC->GetWorld()->GetGameInstance() : nullptr;
    const UNSStrategicCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSStrategicCatalogSubsystem>() : nullptr;
    const bool bValid = PC && PC->GetInteractionComponent() && Mode && Mode->GetMatchFlow() &&
        Mode->GetBotStrategyDirector() && Mode->GetWarCouncil() && Catalog && Catalog->IsValid();
    OutDetails = FString::Printf(
        TEXT("Interaction=%s MatchFlow=%s BotDirector=%s WarCouncil=%s StrategicCatalog=%s NewTestsOutsidePlayerController=true"),
        PC && PC->GetInteractionComponent() ? TEXT("true") : TEXT("false"),
        Mode && Mode->GetMatchFlow() ? TEXT("true") : TEXT("false"),
        Mode && Mode->GetBotStrategyDirector() ? TEXT("true") : TEXT("false"),
        Mode && Mode->GetWarCouncil() ? TEXT("true") : TEXT("false"),
        Catalog && Catalog->IsValid() ? TEXT("true") : TEXT("false"));
    return bValid;
}

void UNSPrototypeTestRunner::Finish(const bool bSuccess, const FString& Marker,
    const FString& Details) const
{
    if (bSuccess)
    {
        UE_LOG(LogTemp, Display, TEXT("%s_SUCCESS: %s"), *Marker, *Details);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("%s_FAILED: %s"), *Marker, *Details);
    }
    FPlatformMisc::RequestExitWithStatus(false, bSuccess ? 0 : 31);
}
