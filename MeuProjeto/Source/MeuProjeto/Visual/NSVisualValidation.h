#pragma once

#include "CoreMinimal.h"

class UNSCardCatalogSubsystem;
class UNSVisualCatalogSubsystem;
class UWorld;

// A galeria usa este callback para manter o runner de testes vivo at\u00e9 a captura
// real das telas terminar. N\u00e3o \u00e9 uma regra de gameplay nem uma depend\u00eancia da HUD.
DECLARE_DELEGATE_TwoParams(FNSVisualGalleryRuntimeComplete, bool /* bSuccess */,
    const FString& /* Details */);

/**
 * Valida o contrato de apresentacao sem criar atores, alterar dados de jogo ou
 * depender da UI V2. Os testes podem ser executados pelo NSPrototypeTestRunner
 * em um build de desenvolvimento e escrevem somente marcadores de auditoria.
 */
struct FNSVisualValidationResult
{
    bool bPassed = false;
    int32 CheckedIdentities = 0;
    int32 Findings = 0;
    FString Details;
};

class MEUPROJETO_API FNSVisualValidation
{
public:
    /** -VisualBoundsDebug; sempre false em Shipping. */
    static bool IsBoundsDebugEnabled();

    static FNSVisualValidationResult RunCharacterVisualIdentityTest(
        const UNSCardCatalogSubsystem* CardCatalog,
        const UNSVisualCatalogSubsystem* VisualCatalog);
    static FNSVisualValidationResult RunCardVisualIdentityTest(
        const UNSCardCatalogSubsystem* CardCatalog,
        const UNSVisualCatalogSubsystem* VisualCatalog);
    static FNSVisualValidationResult RunSpriteBoundsValidationTest(
        const UNSCardCatalogSubsystem* CardCatalog,
        const UNSVisualCatalogSubsystem* VisualCatalog);
    static FNSVisualValidationResult RunVisualAliasAuditTest(
        const UNSCardCatalogSubsystem* CardCatalog,
        const UNSVisualCatalogSubsystem* VisualCatalog);
    /**
     * Gate final da Parte Visual 2: 4 facções, 64 identidades lógicas,
     * 60 guerreiros canônicos e nenhuma identidade TemporaryPlaceholder.
     * Ele valida fiação/runtime; revisão artística humana continua explícita.
     */
    static FNSVisualValidationResult RunPart2ReworkPromotionTest(
        const UNSCardCatalogSubsystem* CardCatalog,
        const UNSVisualCatalogSubsystem* VisualCatalog);

    /** Compatibilidade para automações antigas; agora executa o gate completo. */
    static FNSVisualValidationResult RunPharaohPart2PromotionTest(
        const UNSCardCatalogSubsystem* CardCatalog,
        const UNSVisualCatalogSubsystem* VisualCatalog);
    static FNSVisualValidationResult RunVisualGalleryTest(
        const UNSCardCatalogSubsystem* CardCatalog,
        const UNSVisualCatalogSubsystem* VisualCatalog);

    /**
     * Cria a galeria UMG de auditoria e captura 4 p\u00e1ginas por fac\u00e7\u00e3o em
     * Saved/TestLogs/VisualValidation/Part2_Rework. Requer viewport 1920x1080 para
     * que a prova produzida pelo teste tenha dimens\u00e3o determin\u00edstica.
     */
    static bool StartVisualGalleryRuntime(UWorld* World,
        FNSVisualGalleryRuntimeComplete Completion);
};
