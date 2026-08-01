#include "Visual/NSBoardFieldVisualComponent.h"

#include "Board/NSBoardField.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Visual/NSFieldVisualWidget.h"
#include "Visual/NSVisualCatalogSubsystem.h"
#include "Engine/GameInstance.h"
#include "Visual/NSBoardArenaActor.h"

UNSBoardFieldVisualComponent::UNSBoardFieldVisualComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    SetWidgetSpace(EWidgetSpace::Screen);
    SetInitialSharedLayerName(TEXT("BoardFields"));
    SetInitialLayerZOrder(15);
    SetDrawSize(FIntPoint(160, 170));
    SetPivot(FVector2D(0.5f, 0.82f));
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetGenerateOverlapEvents(false);
}

void UNSBoardFieldVisualComponent::BeginPlay()
{
    Super::BeginPlay();
    FieldOwner = Cast<ANSBoardField>(GetOwner());
    FieldWidget = CreateWidget<UNSFieldVisualWidget>(GetWorld(), UNSFieldVisualWidget::StaticClass());
    if (FieldWidget)
    {
        SetWidget(FieldWidget);
        RefreshDefinition();
    }
}

void UNSBoardFieldVisualComponent::TickComponent(const float DeltaTime, const ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    ANSBoardField* Field = FieldOwner.Get();
    if (!Field || !FieldWidget) return;

    Field->SetActorLocation(ANSBoardArenaActor::BoardToWorld(
        Field->GetGridColumn(), Field->GetGridRow(), -2.0f));

    if (LastVisualId != Field->GetVisualId() || LastLevel != Field->GetFieldLevel())
        RefreshDefinition();
    if (LastHealth >= 0.0f && Field->GetHealth() < LastHealth)
        FieldWidget->TriggerPulse();
    FieldWidget->SetHealth(Field->GetMaxHealth() > 0.0f
        ? Field->GetHealth() / Field->GetMaxHealth() : 0.0f);
    FieldWidget->SetStructural(!Field->IsOffensiveMagic());
    FieldWidget->SetAuraRadius(Field->GetEffectRadius());
    const int32 Activations = Field->GetActivationCount();
    if (Activations > LastActivationCount) FieldWidget->TriggerPulse();
    FieldWidget->SetActive(Activations > 0, DeltaTime);
    LastActivationCount = Activations;
    LastHealth = Field->GetHealth();
}

void UNSBoardFieldVisualComponent::RefreshDefinition()
{
    ANSBoardField* Field = FieldOwner.Get();
    if (!Field || !FieldWidget || !GetWorld() || !GetWorld()->GetGameInstance()) return;
    if (Field->GetVisualId().IsNone()) return;
    const UNSVisualCatalogSubsystem* VisualCatalog =
        GetWorld()->GetGameInstance()->GetSubsystem<UNSVisualCatalogSubsystem>();
    const UNSCardCatalogSubsystem* CardCatalog =
        GetWorld()->GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>();
    if (!VisualCatalog) return;
    const FNSCardDefinition* Definition = CardCatalog ? CardCatalog->FindCard(Field->GetCardId()) : nullptr;
    FieldWidget->Configure(VisualCatalog->GetFieldVisual(Field->GetVisualId()),
        Definition ? FText::FromString(Definition->DisplayName)
            : NSLOCTEXT("NSVisual", "UnknownField", "CAMPO"),
        Field->GetFieldLevel());
    LastVisualId = Field->GetVisualId();
    LastLevel = Field->GetFieldLevel();
}

UNSFieldVisualWidget* UNSBoardFieldVisualComponent::TakePresentationWidget()
{
    if (FieldWidget && !bPresentationDetached)
    {
        SetWidget(nullptr);
        bPresentationDetached = true;
    }
    return FieldWidget;
}

void UNSBoardFieldVisualComponent::LogSpriteArtifactDiagnostics(const TCHAR* Stage) const
{
    UE_LOG(LogTemp, Display, TEXT("SPRITE_ARTIFACT_FIELD: Stage=%s %s"),
        Stage, *BuildSpriteArtifactDiagnostic());
}

FString UNSBoardFieldVisualComponent::BuildSpriteArtifactDiagnostic() const
{
    const ANSBoardField* Field = FieldOwner.Get();
    if (!Field || !FieldWidget) return TEXT("Owner=None Visual=Unavailable");
    TArray<UNSBoardFieldVisualComponent*> Components;
    Field->GetComponents<UNSBoardFieldVisualComponent>(Components);
    int32 VisibleComponents = 0;
    for (const UNSBoardFieldVisualComponent* Component : Components)
        VisibleComponents += Component && Component->IsVisible();
    return FString::Printf(
        TEXT("Owner=%s VisualId=%s CardId=%s Level=%d Grid=(%d,%d) VisualComponents=%d VisibleVisualComponents=%d ActorChildren=%d %s"),
        *Field->GetName(), *Field->GetVisualId().ToString(), *Field->GetCardId().ToString(),
        Field->GetFieldLevel(), Field->GetGridRow(), Field->GetGridColumn(),
        Components.Num(), VisibleComponents, Field->Children.Num(),
        *FieldWidget->BuildSpriteArtifactDiagnostic());
}
