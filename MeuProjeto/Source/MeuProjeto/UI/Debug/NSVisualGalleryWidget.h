#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Cards/NSCardTypes.h"
#include "Visual/NSVisualValidation.h"
#include "NSVisualGalleryWidget.generated.h"

class UCanvasPanel;
class UNSCardCatalogSubsystem;
class UNSPrototypePrimitiveProfileSubsystem;
class UNSVisualCatalogSubsystem;
struct FNSCardDefinition;

/**
 * Overlay exclusivamente de desenvolvimento para auditoria visual. Ele n\u00e3o
 * participa do HUD da partida, n\u00e3o altera cartas, nem cria unidades. Cada
 * ficha desenha os tr\u00eas consumidores do mesmo VisualId: carta, idle do
 * tabuleiro e retrato de inspe\u00e7\u00e3o.
 */
UCLASS()
class MEUPROJETO_API UNSVisualGalleryWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    /**
     * Inicia uma sequ\u00eancia ass\u00edncrona de 12 capturas (pol\u00edtica 3/3/3/3). O
     * retorno false significa que a sequ\u00eancia n\u00e3o p\u00f4de ser criada; nesse
     * caso o callback n\u00e3o \u00e9 chamado e o runner pode falhar imediatamente.
     */
    static bool StartVisualGalleryTest(UWorld* World,
        FNSVisualGalleryRuntimeComplete Completion);

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeDestruct() override;

private:
    struct FGalleryPage
    {
        ENSDeckTheme Theme = ENSDeckTheme::None;
        int32 PageNumber = 0;
        TArray<FName> CardIds;
    };

    bool InitializeRuntimeTest(UWorld* World, FNSVisualGalleryRuntimeComplete Completion,
        FString& OutFailure);
    bool BuildPages(FString& OutFailure);
    bool ValidateAllVisualConsumers(FString& OutFailure) const;
    void BuildCurrentPage();
    void CaptureCurrentPage();
    void VerifyCurrentCapture();
    void FinishRuntimeTest(bool bSuccess, const FString& Details);
    FString GetCapturePathForCurrentPage() const;
    FString WriteRuntimeManifest() const;

    UPROPERTY(Transient)
    TObjectPtr<UCanvasPanel> RootCanvas;

    UPROPERTY(Transient)
    TObjectPtr<UNSCardCatalogSubsystem> CardCatalog;

    UPROPERTY(Transient)
    TObjectPtr<UNSVisualCatalogSubsystem> VisualCatalog;

    UPROPERTY(Transient)
    TObjectPtr<UNSPrototypePrimitiveProfileSubsystem> PrimitiveProfiles;

    TArray<FGalleryPage> Pages;
    TArray<FString> CapturedPaths;
    FNSVisualGalleryRuntimeComplete CompletionCallback;
    FTimerHandle CaptureTimer;
    FTimerHandle VerifyTimer;
    FString ActiveCapturePath;
    int32 CurrentPageIndex = 0;
    bool bFinished = false;
};
