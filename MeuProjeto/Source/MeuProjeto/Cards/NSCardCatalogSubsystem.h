#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NSCardCatalogSubsystem.generated.h"

class FJsonObject;

UCLASS()
class MEUPROJETO_API UNSCardCatalogSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    bool ReloadCatalog();
    bool IsCatalogValid() const { return bCatalogValid; }
    int32 GetCardCount() const { return CardsById.Num(); }
    const FNSCardDefinition* FindCard(FName CardId) const;
    const FNSDeckDefinition* FindDeck(ENSDeckTheme Theme) const;
    const FNSGameplayBalance& GetBalance() const { return Balance; }
    // Ordem canônica de apresentação. A interface e os bots consultam o catálogo,
    // em vez de assumir que existem somente duas facções.
    void GetAvailableDeckThemes(TArray<ENSDeckTheme>& OutThemes) const;
    void GetCardsForDeck(ENSDeckTheme Theme, TArray<const FNSCardDefinition*>& OutCards,
        bool bActiveOnly = false) const;
    bool IsCardActive(FName CardId) const;
    const TArray<FString>& GetValidationErrors() const { return ValidationErrors; }

private:
    bool LoadCardsFile(const FString& RelativePath, ENSDeckTheme ExpectedDeck);
    bool LoadDeckFile(const FString& RelativePath, ENSDeckTheme ExpectedDeck);
    bool LoadBalanceFile(const FString& RelativePath);
    bool LoadJsonObject(const FString& RelativePath, TSharedPtr<FJsonObject>& OutObject);
    bool ValidateCatalog();
    void BuildSafeFallback();

    TMap<FName, FNSCardDefinition> CardsById;
    TMap<ENSDeckTheme, FNSDeckDefinition> DecksByTheme;
    FNSGameplayBalance Balance;
    TArray<FString> ValidationErrors;
    bool bCatalogValid = false;
};
