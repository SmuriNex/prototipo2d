#include "Strategy/NSDoctrineComponent.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Match/NSMatchRandomComponent.h"
#include "MeuProjeto.h"
#include "Strategy/NSDoctrineCatalogSubsystem.h"

const TArray<FNSDoctrineDefinition> UNSDoctrineComponent::EmptyOptions;
const FNSDoctrinePlayerState UNSDoctrineComponent::EmptyState;

UNSDoctrineComponent::UNSDoctrineComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

bool UNSDoctrineComponent::BeginSelection(const TArray<int32>& PlayerIndices,
    const int32 MatchSeed)
{
    ResetMatch();
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSDoctrineCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSDoctrineCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsValid() || PlayerIndices.IsEmpty()) return false;
    TArray<FName> Categories;
    Catalog->GetCategories(Categories);
    if (Categories.Num() != 7) return false;
    for (const int32 PlayerIndex : PlayerIndices)
    {
        FRandomStream Stream(UNSMatchRandomComponent::DeriveSeed(MatchSeed,
            TEXT("doctrine_roll"), PlayerIndex));
        const FName Category = Categories[Stream.RandRange(0, Categories.Num() - 1)];
        TArray<FNSDoctrineDefinition> Options;
        Catalog->GetVariants(Category, Options);
        if (Options.Num() != 2) { ResetMatch(); return false; }
        FNSDoctrinePlayerState& State = PlayerStates.FindOrAdd(PlayerIndex);
        State.CategoryId = Category;
        for (const FNSDoctrineDefinition& Option : Options)
            State.PendingDoctrineIds.Add(Option.DoctrineId);
        PendingOptions.Add(PlayerIndex, MoveTemp(Options));
        UE_LOG(LogNSDoctrine, Display,
            TEXT("[Doctrine] Player=%d Category=%s Options=%s,%s Seed=%d"), PlayerIndex + 1,
            *Category.ToString(), *State.PendingDoctrineIds[0].ToString(),
            *State.PendingDoctrineIds[1].ToString(), MatchSeed);
    }
    return true;
}

bool UNSDoctrineComponent::ChooseDoctrine(const int32 PlayerIndex, const FName DoctrineId,
    const bool bAutomatic, FString& OutMessage)
{
    FNSDoctrinePlayerState* State = PlayerStates.Find(PlayerIndex);
    TArray<FNSDoctrineDefinition>* Options = PendingOptions.Find(PlayerIndex);
    if (!State || !Options || State->bSelected)
    {
        OutMessage = TEXT("A escolha de Doutrina não está disponível.");
        return false;
    }
    const FNSDoctrineDefinition* Selected = Options->FindByPredicate([DoctrineId]
        (const FNSDoctrineDefinition& Entry) { return Entry.DoctrineId == DoctrineId; });
    if (!Selected)
    {
        OutMessage = TEXT("A Doutrina não pertence às duas opções desta partida.");
        return false;
    }
    // PendingOptions e removido abaixo. Copie a definicao antes para que a
    // mensagem e o log nunca leiam um ponteiro invalido depois da remocao.
    const FNSDoctrineDefinition SelectedDoctrine = *Selected;
    State->SelectedDoctrineId = SelectedDoctrine.DoctrineId;
    State->bSelected = true;
    State->PendingDoctrineIds.Reset();
    PendingOptions.Remove(PlayerIndex);
    OutMessage = FString::Printf(TEXT("Doutrina selecionada: %s"), *SelectedDoctrine.DisplayName);
    UE_LOG(LogNSDoctrine, Display,
        TEXT("[Doctrine] Selected Player=%d Doctrine=%s Category=%s Automatic=%s"),
        PlayerIndex + 1, *SelectedDoctrine.DoctrineId.ToString(),
        *SelectedDoctrine.CategoryId.ToString(),
        bAutomatic ? TEXT("true") : TEXT("false"));
    return true;
}

void UNSDoctrineComponent::ResetMatch()
{
    PlayerStates.Reset();
    PendingOptions.Reset();
}

bool UNSDoctrineComponent::HasPendingChoice(const int32 PlayerIndex) const
{
    const TArray<FNSDoctrineDefinition>* Options = PendingOptions.Find(PlayerIndex);
    return Options && Options->Num() == 2;
}

bool UNSDoctrineComponent::HasAnyPendingChoice() const
{
    for (const TPair<int32, TArray<FNSDoctrineDefinition>>& Pair : PendingOptions)
        if (Pair.Value.Num() == 2) return true;
    return false;
}

const TArray<FNSDoctrineDefinition>& UNSDoctrineComponent::GetPendingOptions(
    const int32 PlayerIndex) const
{
    const TArray<FNSDoctrineDefinition>* Options = PendingOptions.Find(PlayerIndex);
    return Options ? *Options : EmptyOptions;
}

const FNSDoctrinePlayerState& UNSDoctrineComponent::GetPlayerState(const int32 PlayerIndex) const
{
    const FNSDoctrinePlayerState* State = PlayerStates.Find(PlayerIndex);
    return State ? *State : EmptyState;
}

const FNSDoctrineDefinition* UNSDoctrineComponent::GetSelectedDoctrine(const int32 PlayerIndex) const
{
    const FNSDoctrinePlayerState* State = PlayerStates.Find(PlayerIndex);
    if (!State || !State->bSelected) return nullptr;
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSDoctrineCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSDoctrineCatalogSubsystem>() : nullptr;
    return Catalog ? Catalog->FindDoctrine(State->SelectedDoctrineId) : nullptr;
}

FName UNSDoctrineComponent::GetSelectedDoctrineId(const int32 PlayerIndex) const
{
    return GetPlayerState(PlayerIndex).SelectedDoctrineId;
}

FName UNSDoctrineComponent::GetSelectedCategoryId(const int32 PlayerIndex) const
{
    return GetPlayerState(PlayerIndex).CategoryId;
}
