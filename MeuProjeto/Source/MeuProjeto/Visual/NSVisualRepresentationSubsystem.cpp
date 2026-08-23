#include "Visual/NSVisualRepresentationSubsystem.h"

#include "Engine/World.h"
#include "Visual/NSUnitPresentationBackend.h"
#include "Visual/NSVisualEffectSubsystem.h"

void UNSVisualRepresentationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Collection.InitializeDependency<UNSVisualEffectSubsystem>();

    RequestedRepresentationMode = ConfiguredRepresentationMode;
    EffectiveRepresentationMode = ResolveEffectiveMode(RequestedRepresentationMode);

    if (UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
    {
        GameplayEventHandle = Effects->OnGameplayVisualEvent().AddUObject(
            this, &UNSVisualRepresentationSubsystem::HandleGameplayVisualEvent);
    }
}

void UNSVisualRepresentationSubsystem::Deinitialize()
{
    if (UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
    {
        if (GameplayEventHandle.IsValid())
        {
            Effects->OnGameplayVisualEvent().Remove(GameplayEventHandle);
        }
    }
    GameplayEventHandle.Reset();
    Presentations.Reset();
    TotalDeliveredEvents = 0;
    Super::Deinitialize();
}

bool UNSVisualRepresentationSubsystem::IsGameplayEventObserverRegisteredForTest() const
{
    UWorld* World = GetWorld();
    UNSVisualEffectSubsystem* Effects = World
        ? World->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr;
    return GameplayEventHandle.IsValid() && Effects &&
        Effects->OnGameplayVisualEvent().IsBoundToObject(this);
}

void UNSVisualRepresentationSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    SetRequestedRepresentationMode(ResolveRepresentationModeForMap(
        InWorld.GetMapName()));
    if (!bBackendLogWritten)
    {
        UE_LOG(LogTemp, Display, TEXT("NS Visual Representation Backend: %s"),
            GetRepresentationModeName(EffectiveRepresentationMode));
        bBackendLogWritten = true;
    }
}

ENSVisualRepresentationMode UNSVisualRepresentationSubsystem::GetDefaultRepresentationMode()
{
    return ENSVisualRepresentationMode::Legacy2D;
}

bool UNSVisualRepresentationSubsystem::IsModeImplemented(
    const ENSVisualRepresentationMode Mode)
{
    return Mode == ENSVisualRepresentationMode::Legacy2D ||
        Mode == ENSVisualRepresentationMode::PrototypePrimitive3D;
}

ENSVisualRepresentationMode
UNSVisualRepresentationSubsystem::ResolveRepresentationModeForMap(
    const FString& MapName)
{
    if (MapName.Contains(TEXT("L_Board25D_Prototype"), ESearchCase::IgnoreCase))
        return ENSVisualRepresentationMode::PrototypePrimitive3D;
    return ENSVisualRepresentationMode::Legacy2D;
}

const TCHAR* UNSVisualRepresentationSubsystem::GetRepresentationModeName(
    const ENSVisualRepresentationMode Mode)
{
    switch (Mode)
    {
    case ENSVisualRepresentationMode::Legacy2D:
        return TEXT("Legacy2D");
    case ENSVisualRepresentationMode::PrototypePrimitive3D:
        return TEXT("PrototypePrimitive3D");
    case ENSVisualRepresentationMode::FinalCharacter3D:
        return TEXT("FinalCharacter3D");
    default:
        return TEXT("Unknown");
    }
}

void UNSVisualRepresentationSubsystem::SetRequestedRepresentationMode(
    const ENSVisualRepresentationMode Mode)
{
    if (Presentations.Num() > 0 && Mode != EffectiveRepresentationMode)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("NS Visual Representation mode change rejected after registration: Current=%s Requested=%s"),
            GetRepresentationModeName(EffectiveRepresentationMode),
            GetRepresentationModeName(Mode));
        return;
    }
    RequestedRepresentationMode = Mode;
    EffectiveRepresentationMode = ResolveEffectiveMode(Mode);
}

bool UNSVisualRepresentationSubsystem::RegisterPresentation(
    UActorComponent* Backend, const FNSUnitPresentationContext& Context)
{
    const INSUnitPresentationBackend* BackendContract =
        Cast<INSUnitPresentationBackend>(Backend);
    if (!IsValid(Backend) || !BackendContract || !Context.HasStableIdentity() ||
        BackendContract->GetRepresentationMode() != EffectiveRepresentationMode)
    {
        return false;
    }

    PruneInvalidPresentations();
    if (FRegisteredPresentation* Existing = FindByBackend(Backend))
    {
        return UpdatePresentation(Backend, Context);
    }

    for (const FRegisteredPresentation& Existing : Presentations)
    {
        if (Existing.Context.EntityInstanceId == Context.EntityInstanceId)
        {
            UE_LOG(LogTemp, Warning,
                TEXT("NS Visual Presentation duplicate rejected: EntityInstanceId=%s"),
                *Context.EntityInstanceId.ToString(EGuidFormats::DigitsWithHyphens));
            return false;
        }
    }

    FRegisteredPresentation& Entry = Presentations.AddDefaulted_GetRef();
    Entry.Backend = Backend;
    Entry.Context = Context;
    return true;
}

bool UNSVisualRepresentationSubsystem::UpdatePresentation(
    UActorComponent* Backend, const FNSUnitPresentationContext& Context)
{
    const INSUnitPresentationBackend* BackendContract =
        Cast<INSUnitPresentationBackend>(Backend);
    if (!IsValid(Backend) || !BackendContract || !Context.HasStableIdentity() ||
        BackendContract->GetRepresentationMode() != EffectiveRepresentationMode)
    {
        return false;
    }

    if (FRegisteredPresentation* Existing = FindByBackend(Backend))
    {
        // A identidade da apresentacao e imutavel durante o seu lifecycle.
        if (Existing->Context.EntityInstanceId != Context.EntityInstanceId)
        {
            UE_LOG(LogTemp, Warning,
                TEXT("NS Visual Presentation identity change ignored: Old=%s New=%s"),
                *Existing->Context.EntityInstanceId.ToString(EGuidFormats::DigitsWithHyphens),
                *Context.EntityInstanceId.ToString(EGuidFormats::DigitsWithHyphens));
            FNSUnitPresentationContext StableContext = Context;
            StableContext.EntityInstanceId = Existing->Context.EntityInstanceId;
            Existing->Context = MoveTemp(StableContext);
        }
        else
        {
            Existing->Context = Context;
        }
        return true;
    }
    return RegisterPresentation(Backend, Context);
}

void UNSVisualRepresentationSubsystem::UnregisterPresentation(
    UActorComponent* Backend)
{
    if (!Backend)
    {
        return;
    }
    Presentations.RemoveAll([Backend](const FRegisteredPresentation& Entry)
    {
        return !Entry.Backend.IsValid() || Entry.Backend.Get() == Backend;
    });
}

int32 UNSVisualRepresentationSubsystem::GetActivePresentationCount() const
{
    int32 Count = 0;
    for (const FRegisteredPresentation& Entry : Presentations)
    {
        Count += Entry.Backend.IsValid() ? 1 : 0;
    }
    return Count;
}

int32 UNSVisualRepresentationSubsystem::GetPresentationCountForEntity(
    const FGuid& EntityInstanceId) const
{
    if (!EntityInstanceId.IsValid())
    {
        return 0;
    }
    int32 Count = 0;
    for (const FRegisteredPresentation& Entry : Presentations)
    {
        Count += Entry.Backend.IsValid() &&
            Entry.Context.EntityInstanceId == EntityInstanceId ? 1 : 0;
    }
    return Count;
}

uint64 UNSVisualRepresentationSubsystem::GetDeliveredEventCount(
    const FGuid& EntityInstanceId) const
{
    for (const FRegisteredPresentation& Entry : Presentations)
    {
        if (Entry.Backend.IsValid() && Entry.Context.EntityInstanceId == EntityInstanceId)
        {
            return Entry.DeliveredEvents;
        }
    }
    return 0;
}

uint64 UNSVisualRepresentationSubsystem::GetDeliveredEventCountForPresentation(
    const UActorComponent* Backend) const
{
    if (const FRegisteredPresentation* Entry = FindByBackend(Backend))
    {
        return Entry->DeliveredEvents;
    }
    return 0;
}

bool UNSVisualRepresentationSubsystem::FindPresentationContext(
    const FGuid& EntityInstanceId, FNSUnitPresentationContext& OutContext) const
{
    for (const FRegisteredPresentation& Entry : Presentations)
    {
        if (Entry.Backend.IsValid() && Entry.Context.EntityInstanceId == EntityInstanceId)
        {
            OutContext = Entry.Context;
            return true;
        }
    }
    return false;
}

bool UNSVisualRepresentationSubsystem::FindPresentationContextForBackend(
    const UActorComponent* Backend, FNSUnitPresentationContext& OutContext) const
{
    if (const FRegisteredPresentation* Entry = FindByBackend(Backend))
    {
        OutContext = Entry->Context;
        return true;
    }
    return false;
}

bool UNSVisualRepresentationSubsystem::DoesSupportWorldType(
    const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE ||
        WorldType == EWorldType::GamePreview;
}

UNSVisualRepresentationSubsystem::FRegisteredPresentation*
UNSVisualRepresentationSubsystem::FindByBackend(const UActorComponent* Backend)
{
    return Presentations.FindByPredicate([Backend](const FRegisteredPresentation& Entry)
    {
        return Entry.Backend.Get() == Backend;
    });
}

const UNSVisualRepresentationSubsystem::FRegisteredPresentation*
UNSVisualRepresentationSubsystem::FindByBackend(
    const UActorComponent* Backend) const
{
    return Presentations.FindByPredicate([Backend](const FRegisteredPresentation& Entry)
    {
        return Entry.Backend.Get() == Backend;
    });
}

UNSVisualRepresentationSubsystem::FRegisteredPresentation*
UNSVisualRepresentationSubsystem::FindEventTarget(const FNSVisualGameplayEvent& Event)
{
    if (Event.EntityInstanceId.IsValid())
    {
        if (FRegisteredPresentation* Exact = Presentations.FindByPredicate(
            [&Event](const FRegisteredPresentation& Entry)
            {
                return Entry.Backend.IsValid() &&
                    Entry.Context.EntityInstanceId == Event.EntityInstanceId;
            }))
        {
            return Exact;
        }
    }

    // Compatibilidade defensiva para eventos antigos sem EntityInstanceId:
    // escolha exatamente uma representacao pela identidade e posicao logicas.
    if (!Event.EntityInstanceId.IsValid() && !Event.VisualId.IsNone())
    {
        constexpr float PositionTolerance = 0.05f;
        return Presentations.FindByPredicate([&Event](const FRegisteredPresentation& Entry)
        {
            return Entry.Backend.IsValid() && Entry.Context.VisualId == Event.VisualId &&
                FVector2D::DistSquared(Entry.Context.BoardPosition, Event.BoardPosition) <=
                    FMath::Square(PositionTolerance);
        });
    }
    return nullptr;
}

void UNSVisualRepresentationSubsystem::HandleGameplayVisualEvent(
    const FNSVisualGameplayEvent& Event)
{
    PruneInvalidPresentations();
    FRegisteredPresentation* Target = FindEventTarget(Event);
    if (!Target)
    {
        return;
    }

    if (UActorComponent* Backend = Target->Backend.Get())
    {
        if (INSUnitPresentationBackend* BackendContract =
            Cast<INSUnitPresentationBackend>(Backend))
        {
            ++Target->DeliveredEvents;
            ++TotalDeliveredEvents;
            BackendContract->HandlePresentationEvent(Event);
        }
    }
}

void UNSVisualRepresentationSubsystem::PruneInvalidPresentations()
{
    Presentations.RemoveAll([](const FRegisteredPresentation& Entry)
    {
        return !Entry.Backend.IsValid();
    });
}

ENSVisualRepresentationMode UNSVisualRepresentationSubsystem::ResolveEffectiveMode(
    const ENSVisualRepresentationMode Requested)
{
    if (IsModeImplemented(Requested))
    {
        return Requested;
    }

    if (!bUnsupportedModeWarningWritten)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("NS Visual Representation Backend '%s' is not implemented; falling back to Legacy2D"),
            GetRepresentationModeName(Requested));
        bUnsupportedModeWarningWritten = true;
    }
    return ENSVisualRepresentationMode::Legacy2D;
}
