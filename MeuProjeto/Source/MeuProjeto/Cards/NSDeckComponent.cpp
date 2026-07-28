#include "Cards/NSDeckComponent.h"

#include "Algo/RandomShuffle.h"

UNSDeckComponent::UNSDeckComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UNSDeckComponent::InitializeTestDeck()
{
    InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
}

void UNSDeckComponent::InitializeDeck(const ENSDeckTheme DeckTheme)
{
    DrawPile.Reset();
    Hand.Reset();
    DiscardPile.Reset();
    DeployedCards.Reset();
    InitialWarriorCount = 0;
    InitialSupportCount = 0;
    InitialFieldCount = 0;
    SelectedDeckTheme = DeckTheme;

    if (DeckTheme == ENSDeckTheme::SteamAge)
    {
        BuildSteamAgeDeck();
    }
    else
    {
        SelectedDeckTheme = ENSDeckTheme::LandsOfPharaoh;
        BuildLandsOfPharaohDeck();
    }

    ShuffleDrawPile();
    EnsureOpeningHandComposition();
    DrawToHand(5);

    UE_LOG(LogTemp, Display,
        TEXT("SELECTED_DECK_READY: Deck=%s Total=102 Warriors=%d Support=%d Field=%d Hand=%d DrawPile=%d"),
        *GetSelectedDeckName().ToString(), InitialWarriorCount, InitialSupportCount,
        InitialFieldCount, Hand.Num(), DrawPile.Num());
}

void UNSDeckComponent::BuildLandsOfPharaohDeck()
{
    AddCopies(TEXT("pharaoh_bastet_assassin"), TEXT("Assassina de Bastet"), TEXT("BASTET"),
        TEXT("Muito rápida; alta chance de crítico e vocação para flanquear."),
        ENSCardType::Warrior, 16, 3, ENSCardAbility::BastetCritical, 2);
    AddCopies(TEXT("pharaoh_medjay_guard"), TEXT("Guarda Medjay"), TEXT("MEDJAY"),
        TEXT("Linha de frente barata; recebe defesa adicional perto da Base."),
        ENSCardType::Warrior, 16, 2, ENSCardAbility::MedjayBaseGuard, 3);
    AddCopies(TEXT("pharaoh_ra_priest"), TEXT("Sacerdote de Rá"), TEXT("SACERDOTE RÁ"),
        TEXT("Suporte mágico; dano em área e cura leve de aliados próximos."),
        ENSCardType::Warrior, 16, 4, ENSCardAbility::RaAreaHeal, 1);
    AddCopies(TEXT("pharaoh_desert_chariot"), TEXT("Carruagem do Deserto"), TEXT("CARRUAGEM"),
        TEXT("Investe em linha reta e empurra a formação inimiga."),
        ENSCardType::Warrior, 16, 5, ENSCardAbility::DesertChariotPush, 4);
    AddCopies(TEXT("pharaoh_nile_archer"), TEXT("Arqueiro do Nilo"), TEXT("ARQUEIRO NILO"),
        TEXT("Atirador de retaguarda; flechas de fogo causam dano ao longo do tempo."),
        ENSCardType::Warrior, 16, 3, ENSCardAbility::NileFireArrow, 5);

    AddCopies(TEXT("pharaoh_desert_wind"), TEXT("Vento do Deserto"), TEXT("VENTO DESERTO"),
        TEXT("Aumenta temporariamente movimento e esquiva de todos os aliados."),
        ENSCardType::Support, 2, 3, ENSCardAbility::DesertWind);
    AddCopies(TEXT("pharaoh_embalming_ritual"), TEXT("Ritual de Embalsamamento"), TEXT("EMBALSAMAMENTO"),
        TEXT("Concede um escudo de absorção ao Guerreiro escolhido."),
        ENSCardType::Support, 2, 2, ENSCardAbility::EmbalmingShield);
    AddCopies(TEXT("pharaoh_nile_riches"), TEXT("Riquezas do Nilo"), TEXT("RIQUEZAS NILO"),
        TEXT("Acelera temporariamente a geração de Ouro."),
        ENSCardType::Support, 2, 3, ENSCardAbility::NileRiches);

    AddCopies(TEXT("pharaoh_locust_plague"), TEXT("Praga de Gafanhotos"), TEXT("GAFANHOTOS"),
        TEXT("Zona defensiva que reduz movimento e ataque dos invasores."),
        ENSCardType::Field, 4, 3, ENSCardAbility::LocustPlague);
    AddCopies(TEXT("pharaoh_quicksand"), TEXT("Areia Movediça"), TEXT("AREIA MOVEDIÇA"),
        TEXT("Prende inimigos em um pequeno raio por três segundos."),
        ENSCardType::Field, 4, 3, ENSCardAbility::Quicksand);
    AddCopies(TEXT("pharaoh_hieroglyph_pillar"), TEXT("Pilar de Hieróglifos"), TEXT("PILAR"),
        TEXT("Pulso periódico que afasta invasores da Base."),
        ENSCardType::Field, 4, 4, ENSCardAbility::HieroglyphPillar);
    AddCopies(TEXT("pharaoh_guardian_statue"), TEXT("Estátua Guardiã"), TEXT("ESTÁTUA"),
        TEXT("Estrutura que aumenta a armadura dos aliados próximos."),
        ENSCardType::Field, 4, 4, ENSCardAbility::GuardianStatue);
}

void UNSDeckComponent::BuildSteamAgeDeck()
{
    AddCopies(TEXT("steam_boiler_worker"), TEXT("Operário das Caldeiras"), TEXT("OPERÁRIO"),
        TEXT("Combatente barato, resistente e armado com uma chave inglesa gigante."),
        ENSCardType::Warrior, 16, 2, ENSCardAbility::BoilerWorker, 1);
    AddCopies(TEXT("steam_pressure_rifleman"), TEXT("Fuzileiro de Pressão"), TEXT("FUZILEIRO"),
        TEXT("Atirador de longo alcance cujos tiros perfuram armadura."),
        ENSCardType::Warrior, 16, 3, ENSCardAbility::PressureRifle, 5);
    AddCopies(TEXT("steam_armored_welder"), TEXT("Soldador Blindado"), TEXT("SOLDADOR"),
        TEXT("Maçarico de dano contínuo a curta distância; forte contra tanques."),
        ENSCardType::Warrior, 16, 3, ENSCardAbility::ArmoredWelder, 2);
    AddCopies(TEXT("steam_key_guard"), TEXT("Guarda-Chaves"), TEXT("GUARDA-CHAVES"),
        TEXT("Escudo pesado que protege aliados posicionados atrás dele."),
        ENSCardType::Warrior, 16, 3, ENSCardAbility::KeyGuard, 3);
    AddCopies(TEXT("steam_coal_colossus"), TEXT("Colosso a Carvão"), TEXT("COLOSSO"),
        TEXT("Mecha caro e pesado que causa dano de contato com vapor quente."),
        ENSCardType::Warrior, 16, 6, ENSCardAbility::CoalColossus, 4);

    AddCopies(TEXT("steam_pressure_overload"), TEXT("Sobrecarga de Pressão"), TEXT("SOBRECARGA"),
        TEXT("Acelera muito um Guerreiro, mas drena sua Vida com o tempo."),
        ENSCardType::Support, 2, 3, ENSCardAbility::PressureOverload);
    AddCopies(TEXT("steam_lubricated_gears"), TEXT("Engrenagens Lubrificadas"), TEXT("ENGRENAGENS"),
        TEXT("Todas as unidades ganham movimento extra por cinco segundos."),
        ENSCardType::Support, 2, 3, ENSCardAbility::LubricatedGears);
    AddCopies(TEXT("steam_factory_whistle"), TEXT("Apito da Fábrica"), TEXT("APITO FÁBRICA"),
        TEXT("Novos Guerreiros recebem um bônus temporário de ataque."),
        ENSCardType::Support, 2, 3, ENSCardAbility::FactoryWhistle);

    AddCopies(TEXT("steam_tesla_tower"), TEXT("Torre de Tesla"), TEXT("TORRE TESLA"),
        TEXT("Arcos elétricos saltam entre até três inimigos."),
        ENSCardType::Field, 4, 4, ENSCardAbility::TeslaTower);
    AddCopies(TEXT("steam_mortar"), TEXT("Morteiro a Vapor"), TEXT("MORTEIRO"),
        TEXT("Artilharia de longo alcance voltada contra a retaguarda inimiga."),
        ENSCardType::Field, 4, 4, ENSCardAbility::SteamMortar);
    AddCopies(TEXT("steam_giant_electromagnet"), TEXT("Eletroímã Gigante"), TEXT("ELETROÍMÃ"),
        TEXT("Atrai invasores e desorganiza sua formação."),
        ENSCardType::Field, 4, 4, ENSCardAbility::GiantElectromagnet);
    AddCopies(TEXT("steam_rail_cannon"), TEXT("Canhão Ferroviário"), TEXT("CANHÃO FERRO"),
        TEXT("Disparo lento e devastador que atravessa inimigos em linha reta."),
        ENSCardType::Field, 4, 6, ENSCardAbility::RailCannon);
}

bool UNSDeckComponent::MoveWarriorFromHandToBoard(const int32 HandIndex, FNSCardInstance& OutCard)
{
    if (!Hand.IsValidIndex(HandIndex) || Hand[HandIndex].Type != ENSCardType::Warrior)
    {
        return false;
    }
    OutCard = Hand[HandIndex];
    DeployedCards.Add(OutCard);
    Hand.RemoveAt(HandIndex);
    return true;
}

int32 UNSDeckComponent::GetMaximumLevel(const ENSCardType CardType)
{
    switch (CardType)
    {
    case ENSCardType::Warrior: return 5;
    case ENSCardType::Field: return 3;
    case ENSCardType::Support: return 1;
    default: return 1;
    }
}

bool UNSDeckComponent::CanMergeHandCards(const int32 SourceIndex, const int32 TargetIndex) const
{
    if (SourceIndex == TargetIndex || !Hand.IsValidIndex(SourceIndex) || !Hand.IsValidIndex(TargetIndex))
    {
        return false;
    }
    const FNSCardInstance& Source = Hand[SourceIndex];
    const FNSCardInstance& Target = Hand[TargetIndex];
    return Source.Type != ENSCardType::Support && Source.Type == Target.Type &&
        Source.CardId == Target.CardId && Source.Level == Target.Level &&
        Target.Level < GetMaximumLevel(Target.Type);
}

bool UNSDeckComponent::MergeHandCards(const int32 SourceIndex, const int32 TargetIndex,
    FNSCardInstance& OutUpgradedCard)
{
    if (!CanMergeHandCards(SourceIndex, TargetIndex))
    {
        return false;
    }

    FNSCardInstance Upgraded = Hand[TargetIndex];
    Upgraded.Level++;
    Upgraded.CopiesRepresented += Hand[SourceIndex].CopiesRepresented;
    const int32 AdjustedTarget = SourceIndex < TargetIndex ? TargetIndex - 1 : TargetIndex;
    Hand.RemoveAt(SourceIndex);
    Hand[AdjustedTarget] = Upgraded;
    OutUpgradedCard = Upgraded;
    UE_LOG(LogTemp, Display, TEXT("CARD_HAND_EVOLUTION_SUCCESS: Card=%s Level=%d Copies=%d"),
        *Upgraded.DisplayName.ToString(), Upgraded.Level, Upgraded.CopiesRepresented);
    return true;
}

const FNSCardInstance* UNSDeckComponent::FindDeployedCard(const FGuid& InstanceId) const
{
    return DeployedCards.FindByPredicate([&InstanceId](const FNSCardInstance& Card)
    {
        return Card.InstanceId == InstanceId;
    });
}

bool UNSDeckComponent::CanMergeHandCardWithDeployed(const int32 SourceIndex,
    const FGuid& TargetInstanceId) const
{
    if (!Hand.IsValidIndex(SourceIndex))
    {
        return false;
    }
    const FNSCardInstance* Target = FindDeployedCard(TargetInstanceId);
    const FNSCardInstance& Source = Hand[SourceIndex];
    return Target && Source.Type == ENSCardType::Warrior && Target->Type == ENSCardType::Warrior &&
        Source.CardId == Target->CardId && Source.Level == Target->Level && Target->Level < 5;
}

bool UNSDeckComponent::MergeHandCardIntoDeployed(const int32 SourceIndex,
    const FGuid& TargetInstanceId, FNSCardInstance& OutUpgradedCard)
{
    if (!CanMergeHandCardWithDeployed(SourceIndex, TargetInstanceId))
    {
        return false;
    }
    FNSCardInstance* Target = DeployedCards.FindByPredicate([&TargetInstanceId](FNSCardInstance& Card)
    {
        return Card.InstanceId == TargetInstanceId;
    });
    if (!Target)
    {
        return false;
    }
    Target->Level++;
    Target->CopiesRepresented += Hand[SourceIndex].CopiesRepresented;
    OutUpgradedCard = *Target;
    Hand.RemoveAt(SourceIndex);
    UE_LOG(LogTemp, Display, TEXT("CARD_FIELD_EVOLUTION_SUCCESS: Card=%s Level=%d Copies=%d"),
        *Target->DisplayName.ToString(), Target->Level, Target->CopiesRepresented);
    return true;
}

bool UNSDeckComponent::RunAutomatedEvolutionRulesTest()
{
    const TArray<FNSCardInstance> SavedHand = Hand;
    auto FindTemplate = [this](const ENSCardType Type) -> const FNSCardInstance*
    {
        const FNSCardInstance* Found = DrawPile.FindByPredicate([Type](const FNSCardInstance& Card)
        {
            return Card.Type == Type;
        });
        return Found ? Found : Hand.FindByPredicate([Type](const FNSCardInstance& Card)
        {
            return Card.Type == Type;
        });
    };
    const FNSCardInstance* WarriorTemplate = FindTemplate(ENSCardType::Warrior);
    const FNSCardInstance* FieldTemplate = FindTemplate(ENSCardType::Field);
    const FNSCardInstance* SupportTemplate = FindTemplate(ENSCardType::Support);
    if (!WarriorTemplate || !FieldTemplate || !SupportTemplate)
    {
        return false;
    }
    const FNSCardInstance WarriorCopy = *WarriorTemplate;
    const FNSCardInstance FieldCopy = *FieldTemplate;
    const FNSCardInstance SupportCopy = *SupportTemplate;

    auto BuildCopies = [this](const FNSCardInstance& Template, const int32 Count)
    {
        Hand.Reset();
        for (int32 Index = 0; Index < Count; ++Index)
        {
            FNSCardInstance Copy = Template;
            Copy.InstanceId = FGuid::NewGuid();
            Copy.Level = 1;
            Copy.CopiesRepresented = 1;
            Hand.Add(Copy);
        }
    };
    auto MergeAllAtLevel = [this](const int32 Level)
    {
        while (true)
        {
            int32 First = INDEX_NONE;
            int32 Second = INDEX_NONE;
            for (int32 Index = 0; Index < Hand.Num(); ++Index)
            {
                if (Hand[Index].Level == Level)
                {
                    if (First == INDEX_NONE) First = Index;
                    else { Second = Index; break; }
                }
            }
            if (Second == INDEX_NONE)
            {
                break;
            }
            FNSCardInstance Result;
            if (!MergeHandCards(First, Second, Result))
            {
                return false;
            }
        }
        return true;
    };

    BuildCopies(WarriorCopy, 16);
    bool bWarriorReachedFive = true;
    for (int32 Level = 1; Level <= 4; ++Level)
    {
        bWarriorReachedFive &= MergeAllAtLevel(Level);
    }
    bWarriorReachedFive &= Hand.Num() == 1 && Hand[0].Level == 5 &&
        Hand[0].CopiesRepresented == 16;

    BuildCopies(FieldCopy, 4);
    bool bFieldReachedThree = MergeAllAtLevel(1) && MergeAllAtLevel(2) &&
        Hand.Num() == 1 && Hand[0].Level == 3 && Hand[0].CopiesRepresented == 4;
    const FNSCardInstance ExtraLevelThreeField = Hand[0];
    Hand.Add(ExtraLevelThreeField);
    bFieldReachedThree &= !CanMergeHandCards(0, 1);

    BuildCopies(SupportCopy, 2);
    const bool bSupportBlocked = !CanMergeHandCards(0, 1);
    Hand = SavedHand;
    const bool bResult = bWarriorReachedFive && bFieldReachedThree && bSupportBlocked;
    if (bResult)
    {
        UE_LOG(LogTemp, Display,
            TEXT("CARD_EVOLUTION_LIMITS_SUCCESS: WarriorMax=5 WarriorCopies=16 FieldMax=3 FieldCopies=4 SupportEvolution=false"));
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_EVOLUTION_LIMITS_FAILED"));
    }
    return bResult;
}

void UNSDeckComponent::DrawToHand(const int32 TargetHandSize)
{
    const int32 ClampedTarget = FMath::Clamp(TargetHandSize, 0, 5);
    while (Hand.Num() < ClampedTarget && !DrawPile.IsEmpty())
    {
        Hand.Add(DrawPile.Pop(EAllowShrinking::No));
    }
}

int32 UNSDeckComponent::GetDeployedGoldCost() const
{
    int32 TotalCost = 0;
    for (const FNSCardInstance& Card : DeployedCards)
    {
        TotalCost += Card.GoldCost;
    }
    return TotalCost;
}

bool UNSDeckComponent::IsTestDeckValid() const
{
    return IsSelectedDeckValid();
}

bool UNSDeckComponent::IsSelectedDeckValid() const
{
    if (SelectedDeckTheme == ENSDeckTheme::None || InitialWarriorCount != 80 ||
        InitialSupportCount != 6 || InitialFieldCount != 16 || Hand.Num() > 5)
    {
        return false;
    }

    TMap<FName, int32> WarriorCopies;
    TMap<FName, int32> SupportCopies;
    TMap<FName, int32> FieldCopies;
    bool bInvalidMetadata = false;
    auto CountCards = [&WarriorCopies, &SupportCopies, &FieldCopies, &bInvalidMetadata](
        const TArray<FNSCardInstance>& Cards)
    {
        for (const FNSCardInstance& Card : Cards)
        {
            bInvalidMetadata |= Card.CardId.IsNone() || Card.VisualId.IsNone() ||
                Card.DisplayName.IsEmpty() || Card.HudLabel.IsEmpty() ||
                Card.Description.IsEmpty() || Card.Ability == ENSCardAbility::None;
            TMap<FName, int32>* TargetMap = Card.Type == ENSCardType::Warrior
                ? &WarriorCopies
                : (Card.Type == ENSCardType::Support ? &SupportCopies : &FieldCopies);
            TargetMap->FindOrAdd(Card.CardId) += Card.CopiesRepresented;
        }
    };
    CountCards(Hand);
    CountCards(DrawPile);
    CountCards(DiscardPile);
    CountCards(DeployedCards);

    if (bInvalidMetadata || WarriorCopies.Num() != 5 ||
        SupportCopies.Num() != 3 || FieldCopies.Num() != 4)
    {
        return false;
    }
    for (const TPair<FName, int32>& Entry : WarriorCopies)
    {
        if (Entry.Value != 16) return false;
    }
    for (const TPair<FName, int32>& Entry : SupportCopies)
    {
        if (Entry.Value != 2) return false;
    }
    for (const TPair<FName, int32>& Entry : FieldCopies)
    {
        if (Entry.Value != 4) return false;
    }
    return true;
}

FText UNSDeckComponent::GetSelectedDeckName() const
{
    return SelectedDeckTheme == ENSDeckTheme::SteamAge
        ? FText::FromString(TEXT("Era do Vapor"))
        : (SelectedDeckTheme == ENSDeckTheme::LandsOfPharaoh
            ? FText::FromString(TEXT("Terras do Faraó"))
            : FText::FromString(TEXT("Nenhum deck")));
}

FText UNSDeckComponent::GetSelectedBaseName() const
{
    return SelectedDeckTheme == ENSDeckTheme::SteamAge
        ? FText::FromString(TEXT("Casa de Máquinas"))
        : (SelectedDeckTheme == ENSDeckTheme::LandsOfPharaoh
            ? FText::FromString(TEXT("Pirâmide Incompleta"))
            : FText::GetEmpty());
}

FName UNSDeckComponent::GetSelectedBaseVisualId() const
{
    return SelectedDeckTheme == ENSDeckTheme::SteamAge
        ? FName(TEXT("base_steam_machine_house"))
        : (SelectedDeckTheme == ENSDeckTheme::LandsOfPharaoh
            ? FName(TEXT("base_pharaoh_incomplete_pyramid"))
            : NAME_None);
}

void UNSDeckComponent::AddCopies(const TCHAR* CardId, const TCHAR* DisplayName, const TCHAR* HudLabel,
    const TCHAR* Description, const ENSCardType Type, const int32 CopyCount, const int32 GoldCost,
    const ENSCardAbility Ability, const int32 UnitVariant)
{
    for (int32 CopyIndex = 0; CopyIndex < CopyCount; ++CopyIndex)
    {
        FNSCardInstance& Card = DrawPile.Emplace_GetRef();
        Card.InstanceId = FGuid::NewGuid();
        Card.CardId = FName(CardId);
        Card.VisualId = Card.CardId;
        Card.DisplayName = FText::FromString(DisplayName);
        Card.HudLabel = FText::FromString(HudLabel);
        Card.Description = FText::FromString(Description);
        Card.Type = Type;
        Card.GoldCost = GoldCost;
        Card.Level = 1;
        Card.CopiesRepresented = 1;
        Card.UnitVariant = FMath::Clamp(UnitVariant, 1, 5);
        Card.Ability = Ability;
    }

    switch (Type)
    {
    case ENSCardType::Warrior: InitialWarriorCount += CopyCount; break;
    case ENSCardType::Support: InitialSupportCount += CopyCount; break;
    case ENSCardType::Field: InitialFieldCount += CopyCount; break;
    default: break;
    }
}

void UNSDeckComponent::ShuffleDrawPile()
{
    Algo::RandomShuffle(DrawPile);
}

void UNSDeckComponent::EnsureOpeningHandComposition()
{
    TArray<FNSCardInstance> OpeningCards;
    auto Extract = [this, &OpeningCards](const ENSCardType Type, const FName RequiredId)
    {
        const int32 FoundIndex = DrawPile.IndexOfByPredicate([Type, RequiredId](const FNSCardInstance& Card)
        {
            return Card.Type == Type && (RequiredId.IsNone() || Card.CardId == RequiredId);
        });
        if (FoundIndex != INDEX_NONE)
        {
            OpeningCards.Add(DrawPile[FoundIndex]);
            DrawPile.RemoveAt(FoundIndex, 1, EAllowShrinking::No);
            return true;
        }
        return false;
    };

    if (!Extract(ENSCardType::Warrior, NAME_None))
    {
        return;
    }
    const FName PairId = OpeningCards[0].CardId;
    Extract(ENSCardType::Warrior, PairId);
    Extract(ENSCardType::Warrior, NAME_None);
    Extract(ENSCardType::Support, NAME_None);
    Extract(ENSCardType::Field, NAME_None);

    // DrawToHand usa Pop: inserir ao contrario preserva a ordem visual desejada.
    for (int32 Index = OpeningCards.Num() - 1; Index >= 0; --Index)
    {
        DrawPile.Add(OpeningCards[Index]);
    }
    UE_LOG(LogTemp, Display,
        TEXT("OPENING_HAND_COMPOSITION_READY: Warriors=3 MergePair=true Support=1 Field=1"));
}
