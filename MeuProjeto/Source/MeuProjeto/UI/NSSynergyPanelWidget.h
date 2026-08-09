#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NSSynergyPanelWidget.generated.h"

class UNSCombatCoordinatorComponent;
class UBorder;
class UTextBlock;

UCLASS()
class MEUPROJETO_API UNSSynergyPanelWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void RefreshFrom(const UNSCombatCoordinatorComponent* Coordinator);
    FString GetRenderedText() const;
protected:
    virtual void NativeOnInitialized() override;
private:
    UPROPERTY(Transient) TObjectPtr<UBorder> Background;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Title;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Text;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Footer;
};
