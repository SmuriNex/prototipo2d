#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "Visual/NSVisualTypes.h"
#include "NSVisualRepresentationSubsystem.generated.h"

// Fachada mundial entre o contrato visual de gameplay e o backend de
// apresentacao. Na Fase 1 somente o adaptador Legacy2D e funcional.
UCLASS(Config=Game)
class MEUPROJETO_API UNSVisualRepresentationSubsystem final : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;

    static ENSVisualRepresentationMode GetDefaultRepresentationMode();
    static bool IsModeImplemented(ENSVisualRepresentationMode Mode);
    static const TCHAR* GetRepresentationModeName(ENSVisualRepresentationMode Mode);
    static ENSVisualRepresentationMode ResolveRepresentationModeForMap(
        const FString& MapName);

    void SetRequestedRepresentationMode(ENSVisualRepresentationMode Mode);
    ENSVisualRepresentationMode GetRequestedRepresentationMode() const
    {
        return RequestedRepresentationMode;
    }
    ENSVisualRepresentationMode GetEffectiveRepresentationMode() const
    {
        return EffectiveRepresentationMode;
    }

    // Registrar duas vezes o mesmo componente apenas atualiza seu contexto.
    // Uma segunda representacao para a mesma identidade valida e rejeitada.
    bool RegisterPresentation(UActorComponent* Backend,
        const FNSUnitPresentationContext& Context);
    bool UpdatePresentation(UActorComponent* Backend,
        const FNSUnitPresentationContext& Context);
    void UnregisterPresentation(UActorComponent* Backend);

    int32 GetActivePresentationCount() const;
    // O contador ativo ignora weak pointers invalidos. O contador bruto torna
    // vazamentos/orfaos observaveis pela automacao sem permitir mutacao.
    int32 GetTrackedPresentationSlotCountForTest() const
        { return Presentations.Num(); }
    bool IsGameplayEventObserverRegisteredForTest() const;
    int32 GetPresentationCountForEntity(const FGuid& EntityInstanceId) const;
    uint64 GetDeliveredEventCount(const FGuid& EntityInstanceId) const;
    uint64 GetDeliveredEventCountForPresentation(
        const UActorComponent* Backend) const;
    uint64 GetTotalDeliveredEventCount() const { return TotalDeliveredEvents; }
    bool FindPresentationContext(const FGuid& EntityInstanceId,
        FNSUnitPresentationContext& OutContext) const;
    bool FindPresentationContextForBackend(const UActorComponent* Backend,
        FNSUnitPresentationContext& OutContext) const;

protected:
    virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
    struct FRegisteredPresentation
    {
        TWeakObjectPtr<UActorComponent> Backend;
        FNSUnitPresentationContext Context;
        uint64 DeliveredEvents = 0;
    };

    FRegisteredPresentation* FindByBackend(const UActorComponent* Backend);
    const FRegisteredPresentation* FindByBackend(
        const UActorComponent* Backend) const;
    FRegisteredPresentation* FindEventTarget(const FNSVisualGameplayEvent& Event);
    void HandleGameplayVisualEvent(const FNSVisualGameplayEvent& Event);
    void PruneInvalidPresentations();
    ENSVisualRepresentationMode ResolveEffectiveMode(ENSVisualRepresentationMode Requested);

    UPROPERTY(Config)
    ENSVisualRepresentationMode ConfiguredRepresentationMode =
        ENSVisualRepresentationMode::Legacy2D;

    ENSVisualRepresentationMode RequestedRepresentationMode =
        ENSVisualRepresentationMode::Legacy2D;
    ENSVisualRepresentationMode EffectiveRepresentationMode =
        ENSVisualRepresentationMode::Legacy2D;
    TArray<FRegisteredPresentation> Presentations;
    FDelegateHandle GameplayEventHandle;
    uint64 TotalDeliveredEvents = 0;
    bool bUnsupportedModeWarningWritten = false;
    bool bBackendLogWritten = false;
};
