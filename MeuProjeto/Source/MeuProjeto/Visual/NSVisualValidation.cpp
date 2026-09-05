#include "Visual/NSVisualValidation.h"

#include "Cards/NSCardCatalogSubsystem.h"
#include "Cards/NSCardTypes.h"
#include "Dom/JsonObject.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Visual/NSVisualCatalogSubsystem.h"
#include "UI/Debug/NSVisualGalleryWidget.h"

namespace NSVisualValidation
{
    constexpr int32 GalleryWidth = 1920;
    constexpr int32 GalleryHeight = 1080;
    // A prova de runtime e deliberadamente dividida em quatro telas por
    // faccao. Quatro fichas grandes por tela deixam CardId, VisualId,
    // canônico e alias legiveis em 1920x1080, sem esconder duplicacoes.
    constexpr int32 GalleryColumns = 2;
    constexpr int32 GalleryRows = 2;
    constexpr int32 GalleryCardsPerPage = GalleryColumns * GalleryRows;
    constexpr int32 GalleryMaxPagesPerFaction = 3;
    const TCHAR* const GalleryActiveRuntimeDirectory = TEXT("ActiveRuntime_V2_40");
    constexpr int32 RequiredFactionCount = 4;
    // O contrato Part2 de sprites permanece como registro historico 15/15/15/15.
    // Ele nao define os rosters ativos já migrados na 6D.
    constexpr int32 HistoricalPart2WarriorsPerFaction = 15;
    constexpr int32 HistoricalPart2IdentitiesPerFaction =
        HistoricalPart2WarriorsPerFaction + 1;
    constexpr int32 HistoricalPart2VisualIdentityCount =
        RequiredFactionCount * HistoricalPart2IdentitiesPerFaction;
    constexpr int32 RequiredPart2ReworkRowCount = HistoricalPart2WarriorsPerFaction + 8 + 9;

    // Contrato ativo fechado: quatro faccoes com dez guerreiros V2 e uma base.
    constexpr int32 ActiveV2WarriorsPerFaction = 10;
    constexpr int32 ActiveVisualIdentityCount =
        RequiredFactionCount * (ActiveV2WarriorsPerFaction + 1);

    const ENSDeckTheme RequiredVisualThemes[] = {
        ENSDeckTheme::LandsOfPharaoh,
        ENSDeckTheme::SteamAge,
        ENSDeckTheme::RoundTable,
        ENSDeckTheme::PowerfulFamily
    };

    int32 GetExpectedActiveWarriorCount(const ENSDeckTheme Theme)
    {
        return Theme == ENSDeckTheme::None ? 0 : ActiveV2WarriorsPerFaction;
    }

    int32 GetExpectedActiveIdentityCount(const ENSDeckTheme Theme)
    {
        return GetExpectedActiveWarriorCount(Theme) + 1;
    }

    int32 GetExpectedActiveGalleryPageCount(const ENSDeckTheme Theme)
    {
        return FMath::DivideAndRoundUp(GetExpectedActiveWarriorCount(Theme),
            GalleryCardsPerPage);
    }

    bool IsMigratedV2PrototypeIdentity(const ENSDeckTheme Theme)
    {
        return Theme != ENSDeckTheme::None;
    }

    FName GetBaseSoldierVisualId(const ENSDeckTheme Theme)
    {
        switch (Theme)
        {
        case ENSDeckTheme::SteamAge: return TEXT("unit_steam_base_soldier");
        case ENSDeckTheme::RoundTable: return TEXT("unit_round_table_base_soldier");
        case ENSDeckTheme::PowerfulFamily: return TEXT("unit_powerful_family_base_soldier");
        case ENSDeckTheme::LandsOfPharaoh:
        default: return TEXT("unit_pharaoh_base_soldier");
        }
    }

    bool IsFiniteRegion(const FNSVisualRegion& Region)
    {
        return Region.IsValid() && !Region.bFallback &&
            FMath::IsFinite(Region.UVMin.X) && FMath::IsFinite(Region.UVMin.Y) &&
            FMath::IsFinite(Region.UVMax.X) && FMath::IsFinite(Region.UVMax.Y) &&
            Region.UVMin.X >= 0.0f && Region.UVMin.Y >= 0.0f &&
            Region.UVMax.X <= 1.0f && Region.UVMax.Y <= 1.0f &&
            Region.UVMax.X > Region.UVMin.X && Region.UVMax.Y > Region.UVMin.Y;
    }

    bool SameRegion(const FNSVisualRegion& A, const FNSVisualRegion& B)
    {
        return A.Texture == B.Texture &&
            A.UVMin.Equals(B.UVMin, KINDA_SMALL_NUMBER) &&
            A.UVMax.Equals(B.UVMax, KINDA_SMALL_NUMBER);
    }

    void CollectWarriorVisualIds(const UNSCardCatalogSubsystem* CardCatalog,
        TArray<TPair<ENSDeckTheme, FName>>& OutIds, const bool bIncludeBaseSoldiers)
    {
        OutIds.Reset();
        if (!CardCatalog) return;

        TArray<ENSDeckTheme> Themes;
        CardCatalog->GetAvailableDeckThemes(Themes);
        for (const ENSDeckTheme Theme : Themes)
        {
            if (bIncludeBaseSoldiers)
                OutIds.Emplace(Theme, GetBaseSoldierVisualId(Theme));

            TArray<const FNSCardDefinition*> Cards;
            CardCatalog->GetCardsForDeck(Theme, Cards, true);
            for (const FNSCardDefinition* Card : Cards)
            {
                if (Card && Card->Type == ENSCardType::Warrior && !Card->VisualId.IsNone())
                    OutIds.Emplace(Theme, Card->VisualId);
            }
        }
    }

    FNSVisualValidationResult FailUnavailable(const TCHAR* TestName)
    {
        FNSVisualValidationResult Result;
        Result.Details = FString::Printf(TEXT("%s: catalogo de cartas ou visual indisponivel"), TestName);
        return Result;
    }

    void AddFinding(FNSVisualValidationResult& Result, const FString& Finding)
    {
        ++Result.Findings;
        UE_LOG(LogTemp, Error, TEXT("VISUAL_VALIDATION_FINDING: %s"), *Finding);
    }

    struct FPart2ReworkRuntimeRow
    {
        FName VisualId;
        FName TextureName;
        FString RuntimeSourcePath;
        bool bRequiresPart2ReworkPath = false;
    };

    struct FPart2ReworkFactionContract
    {
        FName FactionId;
        ENSDeckTheme Theme = ENSDeckTheme::LandsOfPharaoh;
        FName BaseSoldierVisualId;
        int32 RequiredIdentityCount = 0;
        int32 RequiredPromotedCount = 0;
        int32 RequiredTemporaryAliasCount = 0;
        TSet<FName> PromotedIds;
        TArray<FPart2ReworkRuntimeRow> RuntimeRows;
    };

    struct FPart2ReworkPromotionContract
    {
        int32 RequiredFactionCount = 0;
        int32 RequiredIdentitiesPerFaction = 0;
        int32 RequiredWarriorsPerFaction = 0;
        int32 RequiredTemporaryAliasCount = 0;
        TArray<FPart2ReworkFactionContract> Factions;
    };

    bool TryResolveFactionTheme(const FString& FactionId, ENSDeckTheme& OutTheme)
    {
        if (FactionId == TEXT("pharaoh"))
        {
            OutTheme = ENSDeckTheme::LandsOfPharaoh;
            return true;
        }
        if (FactionId == TEXT("steam"))
        {
            OutTheme = ENSDeckTheme::SteamAge;
            return true;
        }
        if (FactionId == TEXT("round_table"))
        {
            OutTheme = ENSDeckTheme::RoundTable;
            return true;
        }
        if (FactionId == TEXT("powerful_family"))
        {
            OutTheme = ENSDeckTheme::PowerfulFamily;
            return true;
        }
        return false;
    }

    int32 ExpectedPart2ReworkRowCount(const FName FactionId)
    {
        if (FactionId == TEXT("pharaoh")) return HistoricalPart2WarriorsPerFaction;
        if (FactionId == TEXT("steam")) return 8;
        if (FactionId == TEXT("round_table")) return 9;
        return 0;
    }

    bool LoadPart2ReworkPromotionContract(FPart2ReworkPromotionContract& OutContract,
        FString& OutError)
    {
        OutContract = FPart2ReworkPromotionContract();
        OutError.Reset();

        const FString ContractPath = FPaths::Combine(FPaths::ProjectContentDir(),
            TEXT("Data/Validation/visual_identity_contract.json"));
        FString ContractText;
        if (!FFileHelper::LoadFileToString(ContractText, *ContractPath))
        {
            OutError = TEXT("part2-rework-contract-not-found");
            return false;
        }

        TSharedPtr<FJsonObject> Root;
        TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ContractText);
        if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
        {
            OutError = TEXT("part2-rework-contract-invalid-json");
            return false;
        }

        const TSharedPtr<FJsonObject>* Registry = nullptr;
        if (!Root->TryGetObjectField(TEXT("runtime_promotion_registry"), Registry) ||
            !Registry || !(*Registry).IsValid())
        {
            OutError = TEXT("part2-rework-contract-registry-missing");
            return false;
        }

        FString ContractStatus, ManualReviewStatus;
        double RequiredFactions = 0.0, RequiredIdentities = 0.0;
        double RequiredWarriors = 0.0, RequiredTemporaryAliases = 0.0;
        if (!(*Registry)->TryGetStringField(TEXT("contract_status"), ContractStatus) ||
            !(*Registry)->TryGetStringField(TEXT("manual_art_review_status"), ManualReviewStatus) ||
            !(*Registry)->TryGetNumberField(TEXT("required_faction_count"), RequiredFactions) ||
            !(*Registry)->TryGetNumberField(TEXT("required_identities_per_faction"), RequiredIdentities) ||
            !(*Registry)->TryGetNumberField(TEXT("required_warriors_per_faction"), RequiredWarriors) ||
            !(*Registry)->TryGetNumberField(TEXT("required_temporary_alias_count"), RequiredTemporaryAliases) ||
            ContractStatus != TEXT("PART2_REWORK_FINAL_TARGET") ||
            ManualReviewStatus != TEXT("REVIEW_REQUIRED"))
        {
            OutError = TEXT("part2-rework-contract-global-status-invalid");
            return false;
        }

        OutContract.RequiredFactionCount = FMath::RoundToInt(RequiredFactions);
        OutContract.RequiredIdentitiesPerFaction = FMath::RoundToInt(RequiredIdentities);
        OutContract.RequiredWarriorsPerFaction = FMath::RoundToInt(RequiredWarriors);
        OutContract.RequiredTemporaryAliasCount = FMath::RoundToInt(RequiredTemporaryAliases);
        if (OutContract.RequiredFactionCount != RequiredFactionCount ||
            OutContract.RequiredIdentitiesPerFaction != HistoricalPart2IdentitiesPerFaction ||
            OutContract.RequiredWarriorsPerFaction != HistoricalPart2WarriorsPerFaction ||
            OutContract.RequiredTemporaryAliasCount != 0)
        {
            OutError = TEXT("part2-rework-contract-global-counts-invalid");
            return false;
        }

        const TCHAR* const FactionKeys[] = {
            TEXT("pharaoh"), TEXT("steam"), TEXT("round_table"), TEXT("powerful_family") };
        for (const TCHAR* FactionKey : FactionKeys)
        {
            const TSharedPtr<FJsonObject>* FactionObject = nullptr;
            if (!(*Registry)->TryGetObjectField(FactionKey, FactionObject) ||
                !FactionObject || !(*FactionObject).IsValid())
            {
                OutError = FString::Printf(TEXT("part2-rework-contract-faction-missing:%s"),
                    FactionKey);
                return false;
            }

            FPart2ReworkFactionContract Faction;
            FString FactionIdText, FactionStatus, FactionReviewStatus, BaseSoldierText;
            double FactionIdentities = 0.0, FactionPromoted = 0.0, FactionTemporary = 0.0;
            if (!(*FactionObject)->TryGetStringField(TEXT("faction_id"), FactionIdText) ||
                !(*FactionObject)->TryGetStringField(TEXT("status"), FactionStatus) ||
                !(*FactionObject)->TryGetStringField(TEXT("manual_review_status"), FactionReviewStatus) ||
                !(*FactionObject)->TryGetStringField(TEXT("base_soldier_visual_id"), BaseSoldierText) ||
                !(*FactionObject)->TryGetNumberField(TEXT("required_identity_count"), FactionIdentities) ||
                !(*FactionObject)->TryGetNumberField(TEXT("required_promoted_count"), FactionPromoted) ||
                !(*FactionObject)->TryGetNumberField(TEXT("required_temporary_alias_count"), FactionTemporary) ||
                FactionIdText != FactionKey ||
                FactionStatus != TEXT("PART2_REWORK_FINAL_TARGET") ||
                FactionReviewStatus != TEXT("REVIEW_REQUIRED") ||
                !TryResolveFactionTheme(FactionIdText, Faction.Theme))
            {
                OutError = FString::Printf(TEXT("part2-rework-contract-faction-status-invalid:%s"),
                    FactionKey);
                return false;
            }

            Faction.FactionId = FName(*FactionIdText);
            Faction.BaseSoldierVisualId = FName(*BaseSoldierText);
            Faction.RequiredIdentityCount = FMath::RoundToInt(FactionIdentities);
            Faction.RequiredPromotedCount = FMath::RoundToInt(FactionPromoted);
            Faction.RequiredTemporaryAliasCount = FMath::RoundToInt(FactionTemporary);
            if (Faction.BaseSoldierVisualId.IsNone() ||
                Faction.BaseSoldierVisualId != GetBaseSoldierVisualId(Faction.Theme) ||
                Faction.RequiredIdentityCount != HistoricalPart2IdentitiesPerFaction ||
                Faction.RequiredPromotedCount != HistoricalPart2WarriorsPerFaction ||
                Faction.RequiredTemporaryAliasCount != 0)
            {
                OutError = FString::Printf(TEXT("part2-rework-contract-faction-counts-invalid:%s"),
                    FactionKey);
                return false;
            }

            const TArray<TSharedPtr<FJsonValue>>* Pending = nullptr;
            const TArray<TSharedPtr<FJsonValue>>* AliasTargets = nullptr;
            if (!(*FactionObject)->TryGetArrayField(TEXT("pending_with_temporary_alias"), Pending) ||
                !Pending || Pending->Num() != 0 ||
                !(*FactionObject)->TryGetArrayField(TEXT("temporary_alias_targets"), AliasTargets) ||
                !AliasTargets || AliasTargets->Num() != 0)
            {
                OutError = FString::Printf(TEXT("part2-rework-contract-temporary-alias-debt:%s"),
                    FactionKey);
                return false;
            }

            const TArray<TSharedPtr<FJsonValue>>* RuntimeRows = nullptr;
            if (!(*FactionObject)->TryGetArrayField(TEXT("required_runtime_rows"), RuntimeRows) ||
                !RuntimeRows || RuntimeRows->Num() != HistoricalPart2WarriorsPerFaction)
            {
                OutError = FString::Printf(TEXT("part2-rework-contract-runtime-rows-invalid:%s"),
                    FactionKey);
                return false;
            }

            int32 Part2ReworkRows = 0;
            for (const TSharedPtr<FJsonValue>& Value : *RuntimeRows)
            {
                const TSharedPtr<FJsonObject> RowObject = Value.IsValid() ? Value->AsObject() : nullptr;
                FString VisualIdText, TextureNameText, RuntimePath, RuntimeStatus, RowReviewStatus;
                bool bRequiresPart2ReworkPath = false;
                if (!RowObject.IsValid() ||
                    !RowObject->TryGetStringField(TEXT("visual_id"), VisualIdText) ||
                    !RowObject->TryGetStringField(TEXT("runtime_texture_name"), TextureNameText) ||
                    !RowObject->TryGetStringField(TEXT("runtime_source_path"), RuntimePath) ||
                    !RowObject->TryGetStringField(TEXT("runtime_status"), RuntimeStatus) ||
                    !RowObject->TryGetStringField(TEXT("manual_review_status"), RowReviewStatus) ||
                    !RowObject->TryGetBoolField(TEXT("requires_part2_rework_path"),
                        bRequiresPart2ReworkPath))
                {
                    OutError = FString::Printf(TEXT("part2-rework-contract-runtime-row-fields-invalid:%s"),
                        FactionKey);
                    return false;
                }

                const FString ExpectedRuntimeStatus = bRequiresPart2ReworkPath
                    ? TEXT("PART2_REWORK_RUNTIME_REQUIRED")
                    : TEXT("CANONICAL_RUNTIME_SOURCE_REQUIRED");
                const FName VisualId(*VisualIdText);
                if (VisualId.IsNone() || TextureNameText.IsEmpty() || RuntimePath.IsEmpty() ||
                    RuntimeStatus != ExpectedRuntimeStatus ||
                    RowReviewStatus != TEXT("REVIEW_REQUIRED") ||
                    !RuntimePath.StartsWith(TEXT("Art/Units/")) ||
                    RuntimePath.Contains(TEXT("Batch_A")) ||
                    (bRequiresPart2ReworkPath && !RuntimePath.Contains(TEXT("/Part2_Rework/"))) ||
                    Faction.PromotedIds.Contains(VisualId))
                {
                    OutError = FString::Printf(TEXT("part2-rework-contract-runtime-row-invalid:%s"),
                        FactionKey);
                    return false;
                }

                Faction.PromotedIds.Add(VisualId);
                FPart2ReworkRuntimeRow& Row = Faction.RuntimeRows.AddDefaulted_GetRef();
                Row.VisualId = VisualId;
                Row.TextureName = FName(*TextureNameText);
                Row.RuntimeSourcePath = RuntimePath;
                Row.bRequiresPart2ReworkPath = bRequiresPart2ReworkPath;
                Part2ReworkRows += bRequiresPart2ReworkPath ? 1 : 0;
            }

            if (Faction.PromotedIds.Num() != HistoricalPart2WarriorsPerFaction ||
                Part2ReworkRows != ExpectedPart2ReworkRowCount(Faction.FactionId))
            {
                OutError = FString::Printf(TEXT("part2-rework-contract-runtime-row-coverage-invalid:%s"),
                    FactionKey);
                return false;
            }
            OutContract.Factions.Add(MoveTemp(Faction));
        }

        if (OutContract.Factions.Num() != RequiredFactionCount)
        {
            OutError = TEXT("part2-rework-contract-faction-coverage-invalid");
            return false;
        }
        return true;
    }

    FString ThemeName(const ENSDeckTheme Theme)
    {
        switch (Theme)
        {
        case ENSDeckTheme::LandsOfPharaoh: return TEXT("Pharaoh");
        case ENSDeckTheme::SteamAge: return TEXT("Steam");
        case ENSDeckTheme::RoundTable: return TEXT("RoundTable");
        case ENSDeckTheme::PowerfulFamily: return TEXT("PowerfulFamily");
        default: return TEXT("None");
        }
    }

    int32 CountEntriesForTheme(const TArray<TPair<ENSDeckTheme, FName>>& Ids,
        const ENSDeckTheme Theme, int32& OutUniqueCount)
    {
        TSet<FName> UniqueIds;
        int32 Count = 0;
        for (const TPair<ENSDeckTheme, FName>& Entry : Ids)
        {
            if (Entry.Key != Theme) continue;
            ++Count;
            UniqueIds.Add(Entry.Value);
        }
        OutUniqueCount = UniqueIds.Num();
        return Count;
    }

    FString DescribeFactionCoverage(const TArray<TPair<ENSDeckTheme, FName>>& Ids)
    {
        TSet<FName> GlobalUniqueIds;
        for (const TPair<ENSDeckTheme, FName>& Entry : Ids)
            GlobalUniqueIds.Add(Entry.Value);

        int32 CoveredFactions = 0;
        FString ThemeCounts;
        for (const ENSDeckTheme Theme : RequiredVisualThemes)
        {
            int32 UniqueCount = 0;
            const int32 Count = CountEntriesForTheme(Ids, Theme, UniqueCount);
            const int32 ExpectedCount = GetExpectedActiveIdentityCount(Theme);
            if (Count > 0) ++CoveredFactions;
            if (!ThemeCounts.IsEmpty()) ThemeCounts += TEXT(" ");
            ThemeCounts += FString::Printf(TEXT("%s:%d/%d(unique:%d)"),
                *ThemeName(Theme), Count, ExpectedCount, UniqueCount);
        }
        return FString::Printf(
            TEXT("Factions=%d/%d Coverage=%s Total=%d/%d GlobalUnique=%d/%d"),
            CoveredFactions, RequiredFactionCount, *ThemeCounts, Ids.Num(),
            ActiveVisualIdentityCount, GlobalUniqueIds.Num(), ActiveVisualIdentityCount);
    }

    bool HasCompleteFactionCoverage(const TArray<TPair<ENSDeckTheme, FName>>& Ids)
    {
        if (Ids.Num() != ActiveVisualIdentityCount) return false;

        TSet<FName> GlobalUniqueIds;
        for (const ENSDeckTheme Theme : RequiredVisualThemes)
        {
            int32 UniqueCount = 0;
            const int32 ExpectedCount = GetExpectedActiveIdentityCount(Theme);
            if (CountEntriesForTheme(Ids, Theme, UniqueCount) != ExpectedCount ||
                UniqueCount != ExpectedCount)
            {
                return false;
            }
        }
        for (const TPair<ENSDeckTheme, FName>& Entry : Ids)
            GlobalUniqueIds.Add(Entry.Value);
        return GlobalUniqueIds.Num() == ActiveVisualIdentityCount;
    }

    bool IsValidPresentationTransform(const FNSVisualPresentationProfile& Profile)
    {
        const FVector2D Scale = Profile.BoardScale;
        const FVector2D Pivot = Profile.BoardPivot;
        return FMath::IsFinite(Scale.X) && FMath::IsFinite(Scale.Y) &&
            FMath::IsFinite(Pivot.X) && FMath::IsFinite(Pivot.Y) &&
            Scale.X > 0.10f && Scale.X <= 2.50f &&
            Scale.Y > 0.10f && Scale.Y <= 2.50f &&
            Pivot.X >= 0.0f && Pivot.X <= 1.0f &&
            Pivot.Y >= 0.0f && Pivot.Y <= 1.0f;
    }
}

bool FNSVisualValidation::IsBoundsDebugEnabled()
{
#if UE_BUILD_SHIPPING
    return false;
#else
    static const bool bEnabled = FParse::Param(FCommandLine::Get(), TEXT("VisualBoundsDebug"));
    static bool bLogged = false;
    if (bEnabled && !bLogged)
    {
        bLogged = true;
        UE_LOG(LogTemp, Display,
            TEXT("VISUAL_BOUNDS_DEBUG_ENABLED: Overlay=SpriteBounds,Pivot Shipping=false"));
    }
    return bEnabled;
#endif
}

FNSVisualValidationResult FNSVisualValidation::RunCharacterVisualIdentityTest(
    const UNSCardCatalogSubsystem* CardCatalog, const UNSVisualCatalogSubsystem* VisualCatalog)
{
    using namespace NSVisualValidation;
    if (!CardCatalog || !VisualCatalog) return FailUnavailable(TEXT("CharacterVisualIdentityTest"));

    FNSVisualValidationResult Result;
    TArray<TPair<ENSDeckTheme, FName>> Ids;
    CollectWarriorVisualIds(CardCatalog, Ids, true);
    const FString Coverage = DescribeFactionCoverage(Ids);
    if (!HasCompleteFactionCoverage(Ids))
        AddFinding(Result, FString::Printf(TEXT("FactionCoverage %s"), *Coverage));
    for (const TPair<ENSDeckTheme, FName>& Entry : Ids)
    {
        ++Result.CheckedIdentities;
        const FNSVisualRegion& Unit = VisualCatalog->GetUnitVisual(Entry.Value, Entry.Key, 1);
        const FNSUnitAnimationSet& Animation = VisualCatalog->GetUnitAnimation(Entry.Value, Entry.Key, 1);
        const FNSVisualPresentationProfile& Profile = VisualCatalog->GetPresentationProfile(
            Entry.Value, Entry.Key, 1);
        const FName Canonical = VisualCatalog->GetCanonicalVisualId(Entry.Value, Entry.Key, 1);
        if (!IsFiniteRegion(Unit) || !Animation.HasRealIdle() || !Animation.HasRealWalk() ||
            Profile.VisualId != Entry.Value || Canonical.IsNone() ||
            Profile.CanonicalVisualId != Canonical)
        {
            AddFinding(Result, FString::Printf(
                TEXT("CharacterIdentity VisualId=%s Theme=%s Unit=%s Idle=%d Walk=%d Profile=%s Canonical=%s"),
                *Entry.Value.ToString(), *ThemeName(Entry.Key),
                IsFiniteRegion(Unit) ? TEXT("valid") : TEXT("invalid"),
                Animation.IdleFrames.Num(), Animation.WalkFrames.Num(),
                *Profile.VisualId.ToString(), *Canonical.ToString()));
        }
    }
    Result.bPassed = Result.CheckedIdentities > 0 && Result.Findings == 0;
    Result.Details = FString::Printf(
        TEXT("Identities=%d Findings=%d SharedRuntimeCatalog=true %s"),
        Result.CheckedIdentities, Result.Findings, *Coverage);
    return Result;
}

FNSVisualValidationResult FNSVisualValidation::RunCardVisualIdentityTest(
    const UNSCardCatalogSubsystem* CardCatalog, const UNSVisualCatalogSubsystem* VisualCatalog)
{
    using namespace NSVisualValidation;
    if (!CardCatalog || !VisualCatalog) return FailUnavailable(TEXT("CardVisualIdentityTest"));

    FNSVisualValidationResult Result;
    TArray<TPair<ENSDeckTheme, FName>> Ids;
    CollectWarriorVisualIds(CardCatalog, Ids, true);
    const FString Coverage = DescribeFactionCoverage(Ids);
    if (!HasCompleteFactionCoverage(Ids))
        AddFinding(Result, FString::Printf(TEXT("FactionCoverage %s"), *Coverage));
    for (const TPair<ENSDeckTheme, FName>& Entry : Ids)
    {
        ++Result.CheckedIdentities;
        const FNSVisualRegion& CardPortrait = VisualCatalog->GetCardVisual(
            Entry.Value, ENSCardType::Warrior, Entry.Key, 1);
        const FNSVisualRegion& InspectionPortrait = VisualCatalog->GetPortraitVisual(
            Entry.Value, Entry.Key, 1);
        const FNSVisualPresentationProfile& Profile = VisualCatalog->GetPresentationProfile(
            Entry.Value, Entry.Key, 1);
        const FName Canonical = VisualCatalog->GetCanonicalVisualId(
            Entry.Value, Entry.Key, 1);
        if (!IsFiniteRegion(CardPortrait) || !SameRegion(CardPortrait, InspectionPortrait) ||
            Profile.VisualId != Entry.Value || Profile.CanonicalVisualId != Canonical)
        {
            AddFinding(Result, FString::Printf(
                TEXT("CardIdentity VisualId=%s Theme=%s CardPortrait=%s Inspection=%s Canonical=%s"),
                *Entry.Value.ToString(), *ThemeName(Entry.Key),
                IsFiniteRegion(CardPortrait) ? TEXT("valid") : TEXT("invalid"),
                SameRegion(CardPortrait, InspectionPortrait) ? TEXT("same") : TEXT("different"),
                *Canonical.ToString()));
        }
    }
    Result.bPassed = Result.CheckedIdentities > 0 && Result.Findings == 0;
    Result.Details = FString::Printf(
        TEXT("WarriorCardsAndBaseSoldiers=%d Findings=%d CardAndInspectionPortraitsUnified=true %s"),
        Result.CheckedIdentities, Result.Findings, *Coverage);
    return Result;
}

FNSVisualValidationResult FNSVisualValidation::RunSpriteBoundsValidationTest(
    const UNSCardCatalogSubsystem* CardCatalog, const UNSVisualCatalogSubsystem* VisualCatalog)
{
    using namespace NSVisualValidation;
    if (!CardCatalog || !VisualCatalog) return FailUnavailable(TEXT("SpriteBoundsValidationTest"));

    FNSVisualValidationResult Result;
    TArray<TPair<ENSDeckTheme, FName>> Ids;
    CollectWarriorVisualIds(CardCatalog, Ids, true);
    const FString Coverage = DescribeFactionCoverage(Ids);
    if (!HasCompleteFactionCoverage(Ids))
        AddFinding(Result, FString::Printf(TEXT("FactionCoverage %s"), *Coverage));
    for (const TPair<ENSDeckTheme, FName>& Entry : Ids)
    {
        ++Result.CheckedIdentities;
        const FNSVisualRegion& Unit = VisualCatalog->GetUnitVisual(Entry.Value, Entry.Key, 1);
        const FNSVisualRegion& Portrait = VisualCatalog->GetPortraitVisual(Entry.Value, Entry.Key, 1);
        const FNSUnitAnimationSet& Animation = VisualCatalog->GetUnitAnimation(Entry.Value, Entry.Key, 1);
        const FNSVisualPresentationProfile& Profile = VisualCatalog->GetPresentationProfile(
            Entry.Value, Entry.Key, 1);
        bool bFramesValid = Animation.IdleFrames.Num() >= 2 && Animation.WalkFrames.Num() >= 2;
        for (const FNSVisualRegion& Frame : Animation.IdleFrames) bFramesValid &= IsFiniteRegion(Frame);
        for (const FNSVisualRegion& Frame : Animation.WalkFrames) bFramesValid &= IsFiniteRegion(Frame);
        if (!IsFiniteRegion(Unit) || !IsFiniteRegion(Portrait) || !bFramesValid ||
            !IsValidPresentationTransform(Profile))
        {
            AddFinding(Result, FString::Printf(
                TEXT("SpriteBounds VisualId=%s Theme=%s Unit=%s Portrait=%s Frames=%s Scale=(%.2f,%.2f) Pivot=(%.2f,%.2f)"),
                *Entry.Value.ToString(), *ThemeName(Entry.Key),
                IsFiniteRegion(Unit) ? TEXT("valid") : TEXT("invalid"),
                IsFiniteRegion(Portrait) ? TEXT("valid") : TEXT("invalid"),
                bFramesValid ? TEXT("valid") : TEXT("invalid"),
                Profile.BoardScale.X, Profile.BoardScale.Y,
                Profile.BoardPivot.X, Profile.BoardPivot.Y));
        }
    }
    Result.bPassed = Result.CheckedIdentities > 0 && Result.Findings == 0;
    Result.Details = FString::Printf(
        TEXT("Sprites=%d Findings=%d UVBounds=0..1 Pivot=0..1 %s"),
        Result.CheckedIdentities, Result.Findings, *Coverage);
    return Result;
}

FNSVisualValidationResult FNSVisualValidation::RunVisualAliasAuditTest(
    const UNSCardCatalogSubsystem* CardCatalog, const UNSVisualCatalogSubsystem* VisualCatalog)
{
    using namespace NSVisualValidation;
    if (!CardCatalog || !VisualCatalog) return FailUnavailable(TEXT("VisualAliasAuditTest"));

    FNSVisualValidationResult Result;
    int32 AliasCount = 0;
    int32 TemporaryAliasCount = 0;
    int32 ApprovedSharedCount = 0;
    // O roster ativo nunca aceita aliases temporarios. Este gate e independente
    // do contrato historico Part2 e nao o usa como fonte da Family V2.
    const bool bStrict = true;
    const TMap<FName, FName>& RegisteredAliases = VisualCatalog->GetRegisteredVisualAliases();
    TArray<TPair<ENSDeckTheme, FName>> Ids;
    CollectWarriorVisualIds(CardCatalog, Ids, true);
    const FString Coverage = DescribeFactionCoverage(Ids);
    if (!HasCompleteFactionCoverage(Ids))
        AddFinding(Result, FString::Printf(TEXT("FactionCoverage %s"), *Coverage));
    for (const TPair<ENSDeckTheme, FName>& Entry : Ids)
    {
        ++Result.CheckedIdentities;
        const FNSVisualPresentationProfile& Profile = VisualCatalog->GetPresentationProfile(
            Entry.Value, Entry.Key, 1);
        const FName Canonical = VisualCatalog->GetCanonicalVisualId(Entry.Value, Entry.Key, 1);
        const bool bDeclaredAlias = RegisteredAliases.Contains(Entry.Value);
        if (Profile.IdentityMode == ENSVisualIdentityMode::RuntimeFallback ||
            Profile.VisualId != Entry.Value || Canonical.IsNone() ||
            (Profile.IsAlias() && !bDeclaredAlias))
        {
            AddFinding(Result, FString::Printf(
                TEXT("AliasContract VisualId=%s Theme=%s Mode=%d ProfileCanonical=%s Resolved=%s Declared=%s"),
                *Entry.Value.ToString(), *ThemeName(Entry.Key),
                static_cast<int32>(Profile.IdentityMode), *Profile.CanonicalVisualId.ToString(),
                *Canonical.ToString(), bDeclaredAlias ? TEXT("true") : TEXT("false")));
            continue;
        }
        if (Profile.IsAlias())
        {
            ++AliasCount;
            if (Profile.IdentityMode == ENSVisualIdentityMode::TemporaryPlaceholder)
                ++TemporaryAliasCount;
            else if (Profile.IdentityMode == ENSVisualIdentityMode::ApprovedShared)
                ++ApprovedSharedCount;
            else
                AddFinding(Result, FString::Printf(TEXT("AliasMode VisualId=%s Mode=%d"),
                    *Entry.Value.ToString(), static_cast<int32>(Profile.IdentityMode)));
        }
    }
    if (bStrict && TemporaryAliasCount > 0)
    {
        Result.Findings += TemporaryAliasCount;
        UE_LOG(LogTemp, Error, TEXT("VISUAL_ALIAS_STRICT_FINDING: TemporaryAliases=%d"),
            TemporaryAliasCount);
    }
    Result.bPassed = Result.CheckedIdentities > 0 && Result.Findings == 0;
    Result.Details = FString::Printf(
        TEXT("Identities=%d Aliases=%d Temporary=%d ApprovedShared=%d Strict=%s HistoricalPart2SourceForFamilyV2=false Findings=%d %s"),
        Result.CheckedIdentities, AliasCount, TemporaryAliasCount, ApprovedSharedCount,
        bStrict ? TEXT("true") : TEXT("false"), Result.Findings, *Coverage);
    return Result;
}

#if 0 // Superseded by RunPart2ReworkPromotionTest below; retained only as migration context.
FNSVisualValidationResult FNSVisualValidation::RunPharaohPart2PromotionTest(
    const UNSCardCatalogSubsystem* CardCatalog, const UNSVisualCatalogSubsystem* VisualCatalog)
{
    using namespace NSVisualValidation;
    if (!CardCatalog || !VisualCatalog)
        return FailUnavailable(TEXT("PharaohPart2PromotionTest"));

    FNSVisualValidationResult Result;
    FPharaohPart2PromotionContract Contract;
    FString ContractError;
    if (!LoadPharaohPart2PromotionContract(Contract, ContractError))
    {
        AddFinding(Result, FString::Printf(TEXT("PharaohPart2 Contract=%s"), *ContractError));
        Result.Details = FString::Printf(TEXT("Contract=false Error=%s"), *ContractError);
        return Result;
    }

    TArray<const FNSCardDefinition*> PharaohCards;
    CardCatalog->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh, PharaohCards, true);
    TSet<FName> PharaohWarriorIds;
    for (const FNSCardDefinition* Card : PharaohCards)
    {
        if (Card && Card->Type == ENSCardType::Warrior && !Card->VisualId.IsNone())
            PharaohWarriorIds.Add(Card->VisualId);
    }

    TSet<FName> ContractRoster = Contract.PromotedIds;
    for (const FName PendingId : Contract.TemporaryAliasIds)
        ContractRoster.Add(PendingId);
    bool bRosterMatchesContract =
        PharaohWarriorIds.Num() == HistoricalPart2WarriorsPerFaction &&
        ContractRoster.Num() == HistoricalPart2WarriorsPerFaction;
    for (const FName VisualId : PharaohWarriorIds)
        bRosterMatchesContract &= ContractRoster.Contains(VisualId);
    for (const FName VisualId : ContractRoster)
        bRosterMatchesContract &= PharaohWarriorIds.Contains(VisualId);
    if (!bRosterMatchesContract)
    {
        AddFinding(Result, FString::Printf(
            TEXT("PharaohPart2 RosterMismatch Runtime=%d Contract=%d Required=%d"),
            PharaohWarriorIds.Num(), ContractRoster.Num(),
            HistoricalPart2WarriorsPerFaction));
    }

    const TMap<FName, FName>& RegisteredAliases = VisualCatalog->GetRegisteredVisualAliases();
    int32 CanonicalPromoted = 0;
    int32 ValidPromotedRows = 0;
    int32 TemporaryAliases = 0;
    int32 UnexpectedPharaohAliases = 0;

    for (const FName VisualId : Contract.PromotedIds)
    {
        ++Result.CheckedIdentities;
        const FNSVisualPresentationProfile& Profile = VisualCatalog->GetPresentationProfile(
            VisualId, ENSDeckTheme::LandsOfPharaoh, 1);
        const FName Canonical = VisualCatalog->GetCanonicalVisualId(
            VisualId, ENSDeckTheme::LandsOfPharaoh, 1);
        const FNSVisualRegion& Unit = VisualCatalog->GetUnitVisual(
            VisualId, ENSDeckTheme::LandsOfPharaoh, 1);
        const FNSVisualRegion& Card = VisualCatalog->GetCardVisual(VisualId,
            ENSCardType::Warrior, ENSDeckTheme::LandsOfPharaoh, 1);
        const FNSUnitAnimationSet& Animation = VisualCatalog->GetUnitAnimation(
            VisualId, ENSDeckTheme::LandsOfPharaoh, 1);
        const FName* ExpectedTextureName = Contract.PromotedTextureNames.Find(VisualId);
        const FString* ExpectedSourcePath = Contract.PromotedRuntimeSourcePaths.Find(VisualId);
        const UTexture2D* Texture = Unit.Texture.Get();
        const bool bCanonical = Profile.VisualId == VisualId &&
            Profile.CanonicalVisualId == VisualId && Canonical == VisualId &&
            Profile.IdentityMode == ENSVisualIdentityMode::Canonical && !Profile.IsAlias() &&
            !RegisteredAliases.Contains(VisualId);
        const bool bTexture = Texture && ExpectedTextureName &&
            Texture->GetFName() == *ExpectedTextureName &&
            !Texture->GetName().Contains(TEXT("Batch_A"));
        const bool bSourceExists = ExpectedSourcePath && IFileManager::Get().FileExists(
            *FPaths::Combine(FPaths::ProjectContentDir(), *ExpectedSourcePath));
        const bool bFourFrameRow = Texture && Texture->GetSizeX() == 1280 &&
            Texture->GetSizeY() == 320 && Animation.IdleFrames.Num() == 2 &&
            Animation.WalkFrames.Num() == 2 &&
            IsFiniteRegion(Animation.IdleFrames[0]) && IsFiniteRegion(Animation.IdleFrames[1]) &&
            IsFiniteRegion(Animation.WalkFrames[0]) && IsFiniteRegion(Animation.WalkFrames[1]) &&
            SameRegion(Unit, Animation.IdleFrames[0]) && SameRegion(Card, Animation.IdleFrames[0]);
        if (bCanonical) ++CanonicalPromoted;
        if (bCanonical && bTexture && bSourceExists && bFourFrameRow) ++ValidPromotedRows;
        if (!(bCanonical && bTexture && bSourceExists && bFourFrameRow))
        {
            AddFinding(Result, FString::Printf(
                TEXT("PharaohPart2 Promoted=%s Canonical=%s Texture=%s Source=%s Grid4x1=%s"),
                *VisualId.ToString(), bCanonical ? TEXT("true") : TEXT("false"),
                bTexture ? TEXT("true") : TEXT("false"),
                bSourceExists ? TEXT("true") : TEXT("false"),
                bFourFrameRow ? TEXT("true") : TEXT("false")));
        }
    }

    for (const FName VisualId : Contract.TemporaryAliasIds)
    {
        ++Result.CheckedIdentities;
        const FName* ExpectedTarget = Contract.TemporaryAliasTargets.Find(VisualId);
        const FName* RegisteredTarget = RegisteredAliases.Find(VisualId);
        const FNSVisualPresentationProfile& Profile = VisualCatalog->GetPresentationProfile(
            VisualId, ENSDeckTheme::LandsOfPharaoh, 1);
        const FName Canonical = VisualCatalog->GetCanonicalVisualId(
            VisualId, ENSDeckTheme::LandsOfPharaoh, 1);
        const FNSVisualRegion& Unit = VisualCatalog->GetUnitVisual(
            VisualId, ENSDeckTheme::LandsOfPharaoh, 1);
        const FNSVisualRegion& Card = VisualCatalog->GetCardVisual(VisualId,
            ENSCardType::Warrior, ENSDeckTheme::LandsOfPharaoh, 1);
        const FNSUnitAnimationSet& Animation = VisualCatalog->GetUnitAnimation(
            VisualId, ENSDeckTheme::LandsOfPharaoh, 1);
        const bool bDeclaredTemporary = ExpectedTarget && RegisteredTarget &&
            *ExpectedTarget == *RegisteredTarget && Canonical == *ExpectedTarget &&
            Profile.VisualId == VisualId && Profile.CanonicalVisualId == *ExpectedTarget &&
            Profile.IdentityMode == ENSVisualIdentityMode::TemporaryPlaceholder &&
            Profile.IsAlias() && !Profile.bSharedAppearanceAllowed;
        const bool bPresentationStillUsable = IsFiniteRegion(Unit) &&
            Animation.IdleFrames.IsValidIndex(0) && SameRegion(Card, Animation.IdleFrames[0]);
        if (bDeclaredTemporary) ++TemporaryAliases;
        if (!(bDeclaredTemporary && bPresentationStillUsable))
        {
            AddFinding(Result, FString::Printf(
                TEXT("PharaohPart2 Temporary=%s Declared=%s Presentation=%s"),
                *VisualId.ToString(), bDeclaredTemporary ? TEXT("true") : TEXT("false"),
                bPresentationStillUsable ? TEXT("true") : TEXT("false")));
        }
    }

    for (const FName VisualId : PharaohWarriorIds)
    {
        const FNSVisualPresentationProfile& Profile = VisualCatalog->GetPresentationProfile(
            VisualId, ENSDeckTheme::LandsOfPharaoh, 1);
        if (Profile.IsAlias() && !Contract.TemporaryAliasIds.Contains(VisualId))
            ++UnexpectedPharaohAliases;
    }
    if (UnexpectedPharaohAliases > 0)
    {
        AddFinding(Result, FString::Printf(TEXT("PharaohPart2 UnexpectedAliases=%d"),
            UnexpectedPharaohAliases));
    }

    const bool bPassed = bRosterMatchesContract &&
        CanonicalPromoted == Contract.RequiredPromotedCount &&
        ValidPromotedRows == Contract.RequiredPromotedCount &&
        TemporaryAliases == Contract.RequiredTemporaryAliasCount &&
        UnexpectedPharaohAliases == 0 && Result.Findings == 0;
    if (bPassed)
    {
        UE_LOG(LogTemp, Display,
            TEXT("PHARAOH_PART2_PROMOTION_TEST_SUCCESS: Promoted=%d Canonical=%d FourFrameRows=%d TemporaryAliases=%d RejectedBatchA=Excluded"),
            Contract.RequiredPromotedCount, CanonicalPromoted, ValidPromotedRows,
            TemporaryAliases);
    }
    Result.bPassed = bPassed;
    Result.Details = FString::Printf(
        TEXT("Promoted=%d/%d Canonical=%d Rows4x1=%d TemporaryAliases=%d/%d UnexpectedAliases=%d RejectedBatchA=Excluded ContractRoster=%d RuntimeRoster=%d"),
        Contract.PromotedIds.Num(), Contract.RequiredPromotedCount, CanonicalPromoted,
        ValidPromotedRows, TemporaryAliases, Contract.RequiredTemporaryAliasCount,
        UnexpectedPharaohAliases, ContractRoster.Num(), PharaohWarriorIds.Num());
    return Result;
}
#endif

FNSVisualValidationResult FNSVisualValidation::RunPart2ReworkPromotionTest(
    const UNSCardCatalogSubsystem* CardCatalog, const UNSVisualCatalogSubsystem* VisualCatalog)
{
    using namespace NSVisualValidation;
    if (!CardCatalog || !VisualCatalog)
        return FailUnavailable(TEXT("Part2ReworkPromotionTest"));

    FNSVisualValidationResult Result;
    FPart2ReworkPromotionContract Contract;
    FString ContractError;
    if (!LoadPart2ReworkPromotionContract(Contract, ContractError))
    {
        AddFinding(Result, FString::Printf(TEXT("Part2Rework Contract=%s"), *ContractError));
        Result.Details = FString::Printf(TEXT("Contract=false Error=%s"), *ContractError);
        return Result;
    }

    const TMap<FName, FName>& RegisteredAliases = VisualCatalog->GetRegisteredVisualAliases();
    TArray<TPair<ENSDeckTheme, FName>> CollectedIds;
    CollectWarriorVisualIds(CardCatalog, CollectedIds, true);
    const FString Coverage = DescribeFactionCoverage(CollectedIds);
    const bool bCoverageComplete = HasCompleteFactionCoverage(CollectedIds);
    if (!bCoverageComplete)
        AddFinding(Result, FString::Printf(TEXT("Part2Rework FactionCoverage %s"), *Coverage));

    int32 CanonicalPromoted = 0;
    int32 ValidPromotedRows = 0;
    int32 ValidPart2ReworkRows = 0;
    int32 ExpectedPart2ReworkRows = 0;
    int32 CardBoardSpawnInspection = 0;
    int32 ValidBasePresentations = 0;
    int32 TemporaryAliases = 0;
    int32 UnexpectedWarriorAliases = 0;
    bool bRosterMatchesContract = true;

    for (const FPart2ReworkFactionContract& Faction : Contract.Factions)
    {
        TArray<const FNSCardDefinition*> Cards;
        CardCatalog->GetCardsForDeck(Faction.Theme, Cards, true);
        TSet<FName> RuntimeWarriorIds;
        for (const FNSCardDefinition* Card : Cards)
        {
            if (Card && Card->Type == ENSCardType::Warrior && !Card->VisualId.IsNone())
                RuntimeWarriorIds.Add(Card->VisualId);
        }

        TSet<FName> RuntimeIdentityIds = RuntimeWarriorIds;
        RuntimeIdentityIds.Add(Faction.BaseSoldierVisualId);
        const bool bHistoricalMigratedV2Contract =
            Faction.Theme != ENSDeckTheme::None;
        bool bFactionRosterMatches =
            Faction.PromotedIds.Num() == HistoricalPart2WarriorsPerFaction;
        if (!bHistoricalMigratedV2Contract)
        {
            bFactionRosterMatches &=
                RuntimeWarriorIds.Num() == HistoricalPart2WarriorsPerFaction &&
                RuntimeIdentityIds.Num() == HistoricalPart2IdentitiesPerFaction;
            for (const FName VisualId : RuntimeWarriorIds)
                bFactionRosterMatches &= Faction.PromotedIds.Contains(VisualId);
            for (const FName VisualId : Faction.PromotedIds)
                bFactionRosterMatches &= RuntimeWarriorIds.Contains(VisualId);
        }
        // Távola e Poderosa Família são auditadas aqui apenas como wiring
        // histórico de sprites. Seus rosters V2 ativos (10/primitives) não
        // são derivados nem restringidos pelas 15 linhas Part2.
        bRosterMatchesContract &= bFactionRosterMatches;
        if (!bFactionRosterMatches)
        {
            AddFinding(Result, FString::Printf(
                TEXT("Part2Rework RosterMismatch Faction=%s RuntimeWarriors=%d ContractWarriors=%d RuntimeIdentities=%d"),
                *Faction.FactionId.ToString(), RuntimeWarriorIds.Num(), Faction.PromotedIds.Num(),
                RuntimeIdentityIds.Num()));
        }

        ++Result.CheckedIdentities;
        const FNSVisualPresentationProfile& BaseProfile = VisualCatalog->GetPresentationProfile(
            Faction.BaseSoldierVisualId, Faction.Theme, 1);
        const FNSVisualRegion& BaseCard = VisualCatalog->GetCardVisual(Faction.BaseSoldierVisualId,
            ENSCardType::Warrior, Faction.Theme, 1);
        const FNSVisualRegion& BaseInspection = VisualCatalog->GetPortraitVisual(
            Faction.BaseSoldierVisualId, Faction.Theme, 1);
        const FNSVisualRegion& BaseCatalogRegion = VisualCatalog->GetUnitVisual(
            Faction.BaseSoldierVisualId, Faction.Theme, 1);
        const FNSUnitAnimationSet& BaseAnimation = VisualCatalog->GetUnitAnimation(
            Faction.BaseSoldierVisualId, Faction.Theme, 1);
        const bool bBaseSpawnFrame = BaseAnimation.IdleFrames.IsValidIndex(0);
        const bool bBaseUnified = bBaseSpawnFrame && IsFiniteRegion(BaseCatalogRegion) &&
            IsFiniteRegion(BaseCard) && IsFiniteRegion(BaseInspection) &&
            SameRegion(BaseCard, BaseInspection) &&
            SameRegion(BaseCard, BaseAnimation.IdleFrames[0]);
        const bool bBaseIdentity = BaseProfile.VisualId == Faction.BaseSoldierVisualId &&
            BaseProfile.IdentityMode != ENSVisualIdentityMode::RuntimeFallback &&
            BaseProfile.IdentityMode != ENSVisualIdentityMode::TemporaryPlaceholder;
        if (BaseProfile.IdentityMode == ENSVisualIdentityMode::TemporaryPlaceholder)
            ++TemporaryAliases;
        if (bBaseUnified) ++CardBoardSpawnInspection;
        if (bBaseUnified && bBaseIdentity) ++ValidBasePresentations;
        if (!(bBaseUnified && bBaseIdentity))
        {
            AddFinding(Result, FString::Printf(
                TEXT("Part2Rework Base VisualId=%s Faction=%s Unified=%s Identity=%s Mode=%d"),
                *Faction.BaseSoldierVisualId.ToString(), *Faction.FactionId.ToString(),
                bBaseUnified ? TEXT("true") : TEXT("false"),
                bBaseIdentity ? TEXT("true") : TEXT("false"),
                static_cast<int32>(BaseProfile.IdentityMode)));
        }

        for (const FPart2ReworkRuntimeRow& Row : Faction.RuntimeRows)
        {
            ++Result.CheckedIdentities;
            const FName VisualId = Row.VisualId;
            const FNSVisualPresentationProfile& Profile = VisualCatalog->GetPresentationProfile(
                VisualId, Faction.Theme, 1);
            const FName Canonical = VisualCatalog->GetCanonicalVisualId(VisualId, Faction.Theme, 1);
            const FNSVisualRegion& CatalogRegion = VisualCatalog->GetUnitVisual(
                VisualId, Faction.Theme, 1);
            const FNSVisualRegion& Card = VisualCatalog->GetCardVisual(VisualId,
                ENSCardType::Warrior, Faction.Theme, 1);
            const FNSVisualRegion& Inspection = VisualCatalog->GetPortraitVisual(VisualId,
                Faction.Theme, 1);
            const FNSUnitAnimationSet& Animation = VisualCatalog->GetUnitAnimation(
                VisualId, Faction.Theme, 1);
            const bool bSpawnFrame = Animation.IdleFrames.IsValidIndex(0);
            const UTexture2D* Texture = bSpawnFrame ? Animation.IdleFrames[0].Texture.Get() : nullptr;
            const bool bCanonical = Profile.VisualId == VisualId &&
                Profile.CanonicalVisualId == VisualId && Canonical == VisualId &&
                Profile.IdentityMode == ENSVisualIdentityMode::Canonical && !Profile.IsAlias() &&
                !RegisteredAliases.Contains(VisualId);
            const bool bTexture = Texture && Texture->GetFName() == Row.TextureName &&
                !Texture->GetName().Contains(TEXT("Batch_A"));
            const bool bSourceExists = IFileManager::Get().FileExists(*FPaths::Combine(
                FPaths::ProjectContentDir(), Row.RuntimeSourcePath));
            const bool bAnimationFrames = Animation.IdleFrames.Num() == 2 &&
                Animation.WalkFrames.Num() == 2 && bSpawnFrame &&
                IsFiniteRegion(Animation.IdleFrames[0]) && IsFiniteRegion(Animation.IdleFrames[1]) &&
                IsFiniteRegion(Animation.WalkFrames[0]) && IsFiniteRegion(Animation.WalkFrames[1]);
            // NSBoardUnitVisualComponent configura o tabuleiro/spawn a partir de
            // Portrait == Idle_0. Esta igualdade impede uma troca de personagem no deploy.
            const bool bCardBoardSpawnInspection = bAnimationFrames &&
                IsFiniteRegion(CatalogRegion) && IsFiniteRegion(Card) && IsFiniteRegion(Inspection) &&
                SameRegion(Card, Inspection) && SameRegion(Card, Animation.IdleFrames[0]);
            const bool bExpectedPart2ReworkRow = !Row.bRequiresPart2ReworkPath ||
                (Texture && Texture->GetSizeX() == 1280 && Texture->GetSizeY() == 320 &&
                    Row.RuntimeSourcePath.Contains(TEXT("/Part2_Rework/")));

            if (Profile.IdentityMode == ENSVisualIdentityMode::TemporaryPlaceholder)
                ++TemporaryAliases;
            if (Profile.IsAlias())
                ++UnexpectedWarriorAliases;
            if (bCanonical) ++CanonicalPromoted;
            if (bCardBoardSpawnInspection) ++CardBoardSpawnInspection;
            if (bCanonical && bTexture && bSourceExists && bAnimationFrames &&
                bCardBoardSpawnInspection && bExpectedPart2ReworkRow)
            {
                ++ValidPromotedRows;
                if (Row.bRequiresPart2ReworkPath) ++ValidPart2ReworkRows;
            }
            if (Row.bRequiresPart2ReworkPath) ++ExpectedPart2ReworkRows;
            if (!(bCanonical && bTexture && bSourceExists && bAnimationFrames &&
                bCardBoardSpawnInspection && bExpectedPart2ReworkRow))
            {
                AddFinding(Result, FString::Printf(
                    TEXT("Part2Rework Row=%s Faction=%s Canonical=%s Texture=%s Source=%s Frames=%s CardBoardSpawnInspection=%s RequiredPath=%s"),
                    *VisualId.ToString(), *Faction.FactionId.ToString(),
                    bCanonical ? TEXT("true") : TEXT("false"),
                    bTexture ? TEXT("true") : TEXT("false"),
                    bSourceExists ? TEXT("true") : TEXT("false"),
                    bAnimationFrames ? TEXT("true") : TEXT("false"),
                    bCardBoardSpawnInspection ? TEXT("true") : TEXT("false"),
                    bExpectedPart2ReworkRow ? TEXT("true") : TEXT("false")));
            }
        }
    }

    if (TemporaryAliases != Contract.RequiredTemporaryAliasCount)
    {
        AddFinding(Result, FString::Printf(TEXT("Part2Rework TemporaryAliases=%d Expected=%d"),
            TemporaryAliases, Contract.RequiredTemporaryAliasCount));
    }
    if (UnexpectedWarriorAliases > 0)
    {
        AddFinding(Result, FString::Printf(TEXT("Part2Rework WarriorAliases=%d"),
            UnexpectedWarriorAliases));
    }

    const bool bPassed = bCoverageComplete && bRosterMatchesContract &&
        Result.CheckedIdentities == HistoricalPart2VisualIdentityCount &&
        CanonicalPromoted == RequiredFactionCount * HistoricalPart2WarriorsPerFaction &&
        ValidPromotedRows == RequiredFactionCount * HistoricalPart2WarriorsPerFaction &&
        ValidBasePresentations == RequiredFactionCount &&
        CardBoardSpawnInspection == HistoricalPart2VisualIdentityCount &&
        ExpectedPart2ReworkRows == RequiredPart2ReworkRowCount &&
        ValidPart2ReworkRows == ExpectedPart2ReworkRows &&
        TemporaryAliases == 0 && UnexpectedWarriorAliases == 0 && Result.Findings == 0;
    if (bPassed)
    {
        UE_LOG(LogTemp, Display,
            TEXT("PART2_REWORK_PROMOTION_TEST_SUCCESS: HistoricalSpriteContract=true HistoricalIdentities=64/64 HistoricalWarriors=60/60 CanonicalRows=60/60 CardBoardSpawnInspection=64/64 Part2ReworkRows=32/32 ActiveRoster=10/10/10/10 MigratedV2RuntimeSource=false MigratedV2FinalArt=false TemporaryAliases=0 HumanArtReview=Required"));
    }
    Result.bPassed = bPassed;
    Result.Details = FString::Printf(
        TEXT("HistoricalSpriteContract=true Factions=%d/%d HistoricalIdentities=%d/%d HistoricalWarriorsCanonical=%d/%d HistoricalRuntimeRows=%d/%d BasePresentations=%d/%d CardBoardSpawnInspection=%d/%d Part2ReworkRows=%d/%d TemporaryAliases=%d/%d WarriorAliases=%d ActiveRoster=10/10/10/10 MigratedV2RuntimeSource=false MigratedV2FinalArt=false HumanArtReview=Required %s"),
        Contract.Factions.Num(), RequiredFactionCount, Result.CheckedIdentities,
        HistoricalPart2VisualIdentityCount, CanonicalPromoted,
        RequiredFactionCount * HistoricalPart2WarriorsPerFaction, ValidPromotedRows,
        RequiredFactionCount * HistoricalPart2WarriorsPerFaction, ValidBasePresentations,
        RequiredFactionCount, CardBoardSpawnInspection, HistoricalPart2VisualIdentityCount,
        ValidPart2ReworkRows, ExpectedPart2ReworkRows, TemporaryAliases,
        Contract.RequiredTemporaryAliasCount, UnexpectedWarriorAliases, *Coverage);
    return Result;
}

FNSVisualValidationResult FNSVisualValidation::RunPharaohPart2PromotionTest(
    const UNSCardCatalogSubsystem* CardCatalog, const UNSVisualCatalogSubsystem* VisualCatalog)
{
    // Compatibility flag: executa apenas o gate historico completo da Parte 2;
    // nao seleciona nem fornece o roster runtime da Powerful Family V2.
    return RunPart2ReworkPromotionTest(CardCatalog, VisualCatalog);
}

FNSVisualValidationResult FNSVisualValidation::RunVisualGalleryTest(
    const UNSCardCatalogSubsystem* CardCatalog, const UNSVisualCatalogSubsystem* VisualCatalog)
{
    using namespace NSVisualValidation;
    if (!CardCatalog || !VisualCatalog) return FailUnavailable(TEXT("VisualGalleryTest"));

    FNSVisualValidationResult Result;
    int32 SpritePortraitsChecked = 0;
    int32 MigratedV2PrototypeIdentities = 0;
    TArray<TPair<ENSDeckTheme, FName>> Ids;
    CollectWarriorVisualIds(CardCatalog, Ids, true);
    const FString Coverage = DescribeFactionCoverage(Ids);
    if (!HasCompleteFactionCoverage(Ids))
        AddFinding(Result, FString::Printf(TEXT("FactionCoverage %s"), *Coverage));
    for (const TPair<ENSDeckTheme, FName>& Entry : Ids)
    {
        ++Result.CheckedIdentities;
        if (IsMigratedV2PrototypeIdentity(Entry.Key))
        {
            // Os rosters V2 migrados usam primitives 3D neste ciclo. A galeria
            // conta suas identidades, mas não promove atlas legado a arte final.
            ++MigratedV2PrototypeIdentities;
            continue;
        }
        ++SpritePortraitsChecked;
        const FNSVisualRegion& Portrait = VisualCatalog->GetCardVisual(
            Entry.Value, ENSCardType::Warrior, Entry.Key, 1);
        if (!IsFiniteRegion(Portrait))
        {
            AddFinding(Result, FString::Printf(
                TEXT("GalleryPortrait Theme=%s VisualId=%s"),
                *ThemeName(Entry.Key), *Entry.Value.ToString()));
        }
    }

    TArray<FString> Pages;
    for (const ENSDeckTheme Theme : RequiredVisualThemes)
    {
        TArray<const FNSCardDefinition*> Cards;
        CardCatalog->GetCardsForDeck(Theme, Cards, true);
        int32 WarriorCount = 0;
        for (const FNSCardDefinition* Card : Cards)
        {
            if (!Card || Card->Type != ENSCardType::Warrior) continue;
            ++WarriorCount;
        }
        const int32 RequiredPages = FMath::DivideAndRoundUp(WarriorCount, GalleryCardsPerPage);
        const int32 ExpectedWarriors = GetExpectedActiveWarriorCount(Theme);
        const int32 ExpectedPages = GetExpectedActiveGalleryPageCount(Theme);
        if (WarriorCount != ExpectedWarriors || RequiredPages != ExpectedPages)
        {
            AddFinding(Result, FString::Printf(
                TEXT("GalleryLayout Theme=%s Warriors=%d ExpectedWarriors=%d Pages=%d ExpectedPages=%d CardsPerPage=%d Canvas=%dx%d"),
                *ThemeName(Theme), WarriorCount, ExpectedWarriors, RequiredPages, ExpectedPages,
                GalleryCardsPerPage, GalleryWidth, GalleryHeight));
        }
        const TCHAR* const Representation = IsMigratedV2PrototypeIdentity(Theme)
            ? TEXT("PrototypePrimitive3D") : TEXT("SpriteAtlas");
        Pages.Add(FString::Printf(
            TEXT("{\"theme\":\"%s\",\"warriors\":%d,\"baseVisualId\":\"%s\",\"identities\":%d,\"pages\":%d,\"cardsPerPage\":%d,\"representation\":\"%s\",\"finalArtDeclared\":false}"),
            *ThemeName(Theme), WarriorCount, *GetBaseSoldierVisualId(Theme).ToString(),
            GetExpectedActiveIdentityCount(Theme), RequiredPages, GalleryCardsPerPage,
            Representation));
    }

    const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("TestLogs"),
        TEXT("VisualValidation"), GalleryActiveRuntimeDirectory);
    IFileManager::Get().MakeDirectory(*Directory, true);
    const FString ManifestPath = FPaths::Combine(Directory, TEXT("VisualGalleryManifest.json"));
    const FString Json = FString::Printf(
        TEXT("{\n  \"auditStage\": \"ActiveRuntimeV2\",\n  \"activeRosterPolicy\": \"10/10/10/10\",\n  \"canvas\": \"%dx%d\",\n  \"gridPerCapture\": \"%dx%d\",\n  \"maxPagesPerFaction\": %d,\n  \"pagePolicy\": \"3/3/3/3\",\n  \"requiredVisualIdentities\": %d,\n  \"pharaohRepresentation\": \"PrototypePrimitive3D\",\n  \"pharaohFinalArtDeclared\": false,\n  \"steamRepresentation\": \"PrototypePrimitive3D\",\n  \"steamFinalArtDeclared\": false,\n  \"roundTableRepresentation\": \"PrototypePrimitive3D\",\n  \"roundTableFinalArtDeclared\": false,\n  \"powerfulFamilyRepresentation\": \"PrototypePrimitive3D\",\n  \"powerfulFamilyFinalArtDeclared\": false,\n  \"historicalPart2PromotionSourceForMigratedV2\": false,\n  \"manualArtReviewStatus\": \"REVIEW_REQUIRED\",\n  \"pages\": [%s]\n}\n"),
        GalleryWidth, GalleryHeight, GalleryColumns, GalleryRows, GalleryMaxPagesPerFaction,
        ActiveVisualIdentityCount,
        *FString::Join(Pages, TEXT(",")));
    const bool bManifestWritten = FFileHelper::SaveStringToFile(Json, *ManifestPath);
    if (!bManifestWritten)
        AddFinding(Result, FString::Printf(TEXT("GalleryManifestWrite Path=%s"), *ManifestPath));

    Result.bPassed = Result.CheckedIdentities > 0 && Result.Findings == 0;
    Result.Details = FString::Printf(
        TEXT("Canvas=%dx%d GridPerCapture=%dx%d PagePolicy=3/3/3/3 Factions=%d Identities=%d/%d SpritePortraitsChecked=%d MigratedV2PrototypeIdentities=%d MigratedV2Representation=PrototypePrimitive3D MigratedV2FinalArt=false HistoricalPart2SourceForMigratedV2=false Manifest=%s Findings=%d %s"),
        GalleryWidth, GalleryHeight, GalleryColumns, GalleryRows, Pages.Num(),
        Result.CheckedIdentities, ActiveVisualIdentityCount, SpritePortraitsChecked,
        MigratedV2PrototypeIdentities,
        bManifestWritten ? TEXT("written") : TEXT("failed"),
        Result.Findings, *Coverage);
    return Result;
}

bool FNSVisualValidation::StartVisualGalleryRuntime(UWorld* World,
    FNSVisualGalleryRuntimeComplete Completion)
{
    return UNSVisualGalleryWidget::StartVisualGalleryTest(World, MoveTemp(Completion));
}
