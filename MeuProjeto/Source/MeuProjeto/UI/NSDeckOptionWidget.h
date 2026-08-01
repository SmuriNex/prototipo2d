#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Cards/NSCardTypes.h"
#include "NSDeckOptionWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UImage;
class UTextBlock;
class UTexture2D;

UCLASS()
class MEUPROJETO_API UNSDeckOptionWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Configure(ENSDeckTheme Theme, UTexture2D* ArenaTexture, bool bHovered);

protected:
    virtual void NativeOnInitialized() override;

private:
    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UBorder> Frame;
    UPROPERTY(Transient) TObjectPtr<UImage> Preview;
    UPROPERTY(Transient) TObjectPtr<UBorder> Shade;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Title;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Style;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> BaseName;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Contents;
    UPROPERTY(Transient) TObjectPtr<UBorder> ChooseButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ChooseText;
};

