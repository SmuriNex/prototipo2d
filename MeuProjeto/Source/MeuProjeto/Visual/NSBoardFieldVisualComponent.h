#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "NSBoardFieldVisualComponent.generated.h"

class ANSBoardField;
class UNSFieldVisualWidget;

UCLASS(ClassGroup=(Visual), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSBoardFieldVisualComponent : public UWidgetComponent
{
    GENERATED_BODY()

public:
    UNSBoardFieldVisualComponent();
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;
    void RefreshDefinition();
    UNSFieldVisualWidget* TakePresentationWidget();
    FString BuildSpriteArtifactDiagnostic() const;
    void LogSpriteArtifactDiagnostics(const TCHAR* Stage) const;

private:
    UPROPERTY(Transient) TObjectPtr<UNSFieldVisualWidget> FieldWidget;
    TWeakObjectPtr<ANSBoardField> FieldOwner;
    int32 LastActivationCount = 0;
    float LastHealth = -1.0f;
    int32 LastLevel = INDEX_NONE;
    FName LastVisualId = NAME_None;
    bool bPresentationDetached = false;
};
