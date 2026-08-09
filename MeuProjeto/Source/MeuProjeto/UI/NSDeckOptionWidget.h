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
    // A opcao recebe o manifesto e as cartas ativas do catalogo. Isso evita
    // textos/nomes duplicados na UI sempre que uma faccao nova for adicionada.
    void Configure(const FNSDeckDefinition& Deck, const TArray<const FNSCardDefinition*>& Cards,
        UTexture2D* ArenaTexture, const FLinearColor& Accent, bool bHovered);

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
