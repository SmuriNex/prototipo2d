#include "Visual/NSPrototypePrimitiveProfiles.h"

#include "Cards/NSCardCatalogSubsystem.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "HAL/FileManager.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace NSPrototypeProfiles
{
    bool ReadColor(const TSharedPtr<FJsonObject>& Object, const TCHAR* Field,
        FLinearColor& OutColor)
    {
        const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
        if (!Object.IsValid() || !Object->TryGetArrayField(Field, Values) ||
            !Values || Values->Num() < 3)
        {
            return false;
        }
        OutColor = FLinearColor(
            static_cast<float>((*Values)[0]->AsNumber()),
            static_cast<float>((*Values)[1]->AsNumber()),
            static_cast<float>((*Values)[2]->AsNumber()),
            Values->Num() >= 4 ? static_cast<float>((*Values)[3]->AsNumber()) : 1.0f);
        return FMath::IsFinite(OutColor.R) && FMath::IsFinite(OutColor.G) &&
            FMath::IsFinite(OutColor.B) && FMath::IsFinite(OutColor.A);
    }

    bool ParseTheme(const FString& Value, ENSDeckTheme& OutTheme)
    {
        if (Value.Equals(TEXT("LandsOfPharaoh"), ESearchCase::IgnoreCase))
            OutTheme = ENSDeckTheme::LandsOfPharaoh;
        else if (Value.Equals(TEXT("SteamAge"), ESearchCase::IgnoreCase))
            OutTheme = ENSDeckTheme::SteamAge;
        else if (Value.Equals(TEXT("RoundTable"), ESearchCase::IgnoreCase))
            OutTheme = ENSDeckTheme::RoundTable;
        else if (Value.Equals(TEXT("PowerfulFamily"), ESearchCase::IgnoreCase))
            OutTheme = ENSDeckTheme::PowerfulFamily;
        else
            return false;
        return true;
    }

    bool ParseRole(const FString& Value, ENSPrototypePrimitiveRole& OutRole)
    {
        if (Value.Equals(TEXT("Soldier"), ESearchCase::IgnoreCase))
            OutRole = ENSPrototypePrimitiveRole::Soldier;
        else if (Value.Equals(TEXT("Tank"), ESearchCase::IgnoreCase))
            OutRole = ENSPrototypePrimitiveRole::Tank;
        else if (Value.Equals(TEXT("Duelist"), ESearchCase::IgnoreCase))
            OutRole = ENSPrototypePrimitiveRole::Duelist;
        else if (Value.Equals(TEXT("Assassin"), ESearchCase::IgnoreCase))
            OutRole = ENSPrototypePrimitiveRole::Assassin;
        else if (Value.Equals(TEXT("Support"), ESearchCase::IgnoreCase))
            OutRole = ENSPrototypePrimitiveRole::Support;
        else if (Value.Equals(TEXT("Marksman"), ESearchCase::IgnoreCase))
            OutRole = ENSPrototypePrimitiveRole::Marksman;
        else
            return false;
        return true;
    }

    bool ParseAccessory(const FString& Value, ENSPrototypeRoleAccessory& OutAccessory)
    {
        if (Value.Equals(TEXT("SoldierSpear"), ESearchCase::IgnoreCase))
            OutAccessory = ENSPrototypeRoleAccessory::SoldierSpear;
        else if (Value.Equals(TEXT("Shield"), ESearchCase::IgnoreCase))
            OutAccessory = ENSPrototypeRoleAccessory::Shield;
        else if (Value.Equals(TEXT("ShortBlade"), ESearchCase::IgnoreCase))
            OutAccessory = ENSPrototypeRoleAccessory::ShortBlade;
        else if (Value.Equals(TEXT("TwinBlades"), ESearchCase::IgnoreCase))
            OutAccessory = ENSPrototypeRoleAccessory::TwinBlades;
        else if (Value.Equals(TEXT("StaffOrb"), ESearchCase::IgnoreCase))
            OutAccessory = ENSPrototypeRoleAccessory::StaffOrb;
        else if (Value.Equals(TEXT("LongWeapon"), ESearchCase::IgnoreCase))
            OutAccessory = ENSPrototypeRoleAccessory::LongWeapon;
        else
            return false;
        return true;
    }
}

void UNSPrototypePrimitiveProfileSubsystem::Initialize(
    FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    ReloadProfiles();
}

bool UNSPrototypePrimitiveProfileSubsystem::ReloadProfiles()
{
    Palettes.Reset();
    RoleStyles.Reset();
    WarnedFallbackVisualIds.Reset();
    bConfigValid = false;

    const FString Path = FPaths::Combine(FPaths::ProjectContentDir(),
        TEXT("Data/Visual/prototype_primitive_profiles.json"));
    FString JsonText;
    TSharedPtr<FJsonObject> Root;
    if (!FFileHelper::LoadFileToString(JsonText, *Path) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(JsonText), Root) ||
        !Root.IsValid())
    {
        UE_LOG(LogTemp, Error,
            TEXT("PROTOTYPE_PRIMITIVE_PROFILE_CONFIG_FAILED: Path=%s"), *Path);
        return false;
    }

    const TSharedPtr<FJsonObject>* Global = nullptr;
    bool bValid = Root->TryGetObjectField(TEXT("global"), Global) && Global &&
        Global->IsValid();
    if (bValid)
    {
        double WarriorHeight = 0.0, SoldierHeight = 0.0, BodyRadius = 0.0,
            BaseRadius = 0.0, AccessoryScale = 0.0, WorldUIHeight = 0.0;
        bValid &= (*Global)->TryGetNumberField(TEXT("warrior_height"), WarriorHeight) &&
            (*Global)->TryGetNumberField(TEXT("soldier_height"), SoldierHeight) &&
            (*Global)->TryGetNumberField(TEXT("body_radius"), BodyRadius) &&
            (*Global)->TryGetNumberField(TEXT("base_radius"), BaseRadius) &&
            (*Global)->TryGetNumberField(TEXT("accessory_scale"), AccessoryScale) &&
            (*Global)->TryGetNumberField(TEXT("world_ui_height"), WorldUIHeight);
        Tuning.WarriorHeight = static_cast<float>(WarriorHeight);
        Tuning.SoldierHeight = static_cast<float>(SoldierHeight);
        Tuning.BodyRadius = static_cast<float>(BodyRadius);
        Tuning.BaseRadius = static_cast<float>(BaseRadius);
        Tuning.AccessoryScale = static_cast<float>(AccessoryScale);
        Tuning.WorldUIHeight = static_cast<float>(WorldUIHeight);
        bValid &= Tuning.IsValid();
    }

    const TArray<TSharedPtr<FJsonValue>>* Factions = nullptr;
    bValid &= Root->TryGetArrayField(TEXT("factions"), Factions) && Factions;
    if (Factions)
    {
        for (const TSharedPtr<FJsonValue>& Value : *Factions)
        {
            const TSharedPtr<FJsonObject> Object = Value.IsValid()
                ? Value->AsObject() : nullptr;
            FString FactionIdText, ThemeText;
            FNSPrototypeFactionPalette Palette;
            const bool bRowValid = Object.IsValid() &&
                Object->TryGetStringField(TEXT("faction_id"), FactionIdText) &&
                Object->TryGetStringField(TEXT("theme"), ThemeText) &&
                NSPrototypeProfiles::ParseTheme(ThemeText, Palette.Theme) &&
                NSPrototypeProfiles::ReadColor(Object, TEXT("primary"), Palette.Primary) &&
                NSPrototypeProfiles::ReadColor(Object, TEXT("secondary"), Palette.Secondary) &&
                NSPrototypeProfiles::ReadColor(Object, TEXT("accent"), Palette.Accent);
            Palette.FactionId = FName(*FactionIdText);
            if (!bRowValid || !Palette.IsValid() || Palettes.Contains(Palette.FactionId))
            {
                bValid = false;
                continue;
            }
            Palettes.Add(Palette.FactionId, Palette);
        }
    }

    const TArray<TSharedPtr<FJsonValue>>* Roles = nullptr;
    bValid &= Root->TryGetArrayField(TEXT("roles"), Roles) && Roles;
    if (Roles)
    {
        for (const TSharedPtr<FJsonValue>& Value : *Roles)
        {
            const TSharedPtr<FJsonObject> Object = Value.IsValid()
                ? Value->AsObject() : nullptr;
            FString RoleText, AccessoryText;
            FNSPrototypeRoleStyle Style;
            double BodyRadiusScale = 0.0, BodyHeightScale = 0.0,
                AccessoryScale = 0.0;
            const bool bRowValid = Object.IsValid() &&
                Object->TryGetStringField(TEXT("role"), RoleText) &&
                Object->TryGetStringField(TEXT("accessory"), AccessoryText) &&
                NSPrototypeProfiles::ParseRole(RoleText, Style.Role) &&
                NSPrototypeProfiles::ParseAccessory(AccessoryText, Style.Accessory) &&
                Object->TryGetNumberField(TEXT("body_radius_scale"), BodyRadiusScale) &&
                Object->TryGetNumberField(TEXT("body_height_scale"), BodyHeightScale) &&
                Object->TryGetNumberField(TEXT("accessory_scale"), AccessoryScale);
            Style.BodyRadiusScale = static_cast<float>(BodyRadiusScale);
            Style.BodyHeightScale = static_cast<float>(BodyHeightScale);
            Style.AccessoryScale = static_cast<float>(AccessoryScale);
            if (!bRowValid || !Style.IsValid() || RoleStyles.Contains(Style.Role))
            {
                bValid = false;
                continue;
            }
            RoleStyles.Add(Style.Role, Style);
        }
    }

    bConfigValid = bValid && Palettes.Num() == 4 && RoleStyles.Num() == 6;
    if (bConfigValid)
    {
        UE_LOG(LogTemp, Display,
            TEXT("PROTOTYPE_PRIMITIVE_PROFILE_CONFIG_READY: Factions=%d Roles=%d WarriorHeight=%.1f SoldierHeight=%.1f"),
            Palettes.Num(), RoleStyles.Num(), Tuning.WarriorHeight,
            Tuning.SoldierHeight);
    }
    else
    {
        UE_LOG(LogTemp, Error,
            TEXT("PROTOTYPE_PRIMITIVE_PROFILE_CONFIG_FAILED: Factions=%d Roles=%d"),
            Palettes.Num(), RoleStyles.Num());
    }
    return bConfigValid;
}

const FNSPrototypeFactionPalette*
UNSPrototypePrimitiveProfileSubsystem::FindPalette(const FName FactionId) const
{
    return Palettes.Find(FactionId);
}

const FNSPrototypeRoleStyle*
UNSPrototypePrimitiveProfileSubsystem::FindRoleStyle(
    const ENSPrototypePrimitiveRole Role) const
{
    return RoleStyles.Find(Role);
}

bool UNSPrototypePrimitiveProfileSubsystem::ResolveProfile(const FName VisualId,
    const FName FactionId, const ENSPrototypePrimitiveRole Role, const bool bSoldier,
    FNSPrototypePrimitiveVisualProfile& OutProfile) const
{
    const FNSPrototypeFactionPalette* Palette = FindPalette(FactionId);
    const FNSPrototypeRoleStyle* Style = FindRoleStyle(Role);
    if (!bConfigValid || VisualId.IsNone() || !Palette || !Style || !Style->IsValid())
    {
        OutProfile = MakeFallback(VisualId, FactionId, Role, bSoldier);
        WarnFallbackOnce(OutProfile);
        return false;
    }

    const FString StableToken = VisualId.ToString().ToLower();
    const int32 Variant = static_cast<int32>(FCrc::StrCrc32(*StableToken) % 5u);
    OutProfile.VisualId = VisualId;
    OutProfile.FactionId = FactionId;
    OutProfile.Role = Role;
    OutProfile.RoleAccessory = Style->Accessory;
    OutProfile.IdentityAccessory = static_cast<ENSPrototypeIdentityAccessory>(Variant);
    OutProfile.PrimaryColor = Palette->Primary;
    OutProfile.SecondaryColor = Palette->Secondary;
    OutProfile.AccentColor = FLinearColor::LerpUsingHSV(Palette->Accent,
        Palette->Secondary, static_cast<float>(Variant) * 0.075f);
    OutProfile.BodyScale = FVector(Style->BodyRadiusScale,
        Style->BodyRadiusScale, Style->BodyHeightScale);
    OutProfile.AccessoryScale = Style->AccessoryScale * Tuning.AccessoryScale;
    OutProfile.VariantIndex = Variant;
    OutProfile.bSoldier = bSoldier;
    OutProfile.bFallback = false;
    OutProfile.ProfileId = FName(*FString::Printf(TEXT("%s.%s.V%d"),
        *FactionId.ToString(), GetRoleName(Role), Variant));
    return true;
}

bool UNSPrototypePrimitiveProfileSubsystem::ResolveWarriorProfile(
    const FNSCardDefinition& Definition,
    FNSPrototypePrimitiveVisualProfile& OutProfile) const
{
    const ENSPrototypePrimitiveRole Role = ResolveWarriorRole(
        Definition.PrimaryRole, Definition.CombatRole);
    const bool bResolved = ResolveProfile(Definition.VisualId,
        Definition.FactionId, Role, false, OutProfile);
    if (!bResolved) return false;

    // CRC alone can collide among the three warriors sharing faction + role.
    // Assign their secondary identity from a stable catalog order instead:
    // no UnitId switch, no randomness, and the same roster always resolves to
    // the same distinct TopDisc/TopSphere/TopCone/etc. silhouette.
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (Catalog && Catalog->IsCatalogValid())
    {
        TArray<const FNSCardDefinition*> ThemeCards;
        Catalog->GetCardsForDeck(ResolveTheme(Definition.FactionId), ThemeCards, true);
        TArray<FName> SameRoleVisualIds;
        for (const FNSCardDefinition* Card : ThemeCards)
        {
            if (Card && Card->Type == ENSCardType::Warrior &&
                ResolveWarriorRole(Card->PrimaryRole, Card->CombatRole) == Role)
            {
                SameRoleVisualIds.AddUnique(Card->VisualId);
            }
        }
        SameRoleVisualIds.Sort([](const FName A, const FName B)
        {
            return A.LexicalLess(B);
        });
        const int32 StableRoleIndex = SameRoleVisualIds.IndexOfByKey(
            Definition.VisualId);
        if (StableRoleIndex != INDEX_NONE)
        {
            const int32 Variant = StableRoleIndex % 5;
            OutProfile.VariantIndex = Variant;
            OutProfile.IdentityAccessory =
                static_cast<ENSPrototypeIdentityAccessory>(Variant);
            if (const FNSPrototypeFactionPalette* Palette =
                FindPalette(Definition.FactionId))
            {
                OutProfile.AccentColor = FLinearColor::LerpUsingHSV(
                    Palette->Accent, Palette->Secondary,
                    static_cast<float>(Variant) * 0.075f);
            }
            OutProfile.ProfileId = FName(*FString::Printf(TEXT("%s.%s.V%d"),
                *Definition.FactionId.ToString(), GetRoleName(Role), Variant));
        }
    }
    return true;
}

bool UNSPrototypePrimitiveProfileSubsystem::ResolveSoldierProfile(
    const FName VisualId, const ENSDeckTheme Theme,
    FNSPrototypePrimitiveVisualProfile& OutProfile) const
{
    return ResolveProfile(VisualId, ResolveFactionId(Theme),
        ENSPrototypePrimitiveRole::Soldier, true, OutProfile);
}

bool UNSPrototypePrimitiveProfileSubsystem::RunCatalogAudit(
    const UNSCardCatalogSubsystem* Catalog,
    TArray<FNSPrimitiveProfileAuditRow>& OutRows, FString& OutSummary) const
{
    OutRows.Reset();
    if (!Catalog || !Catalog->IsCatalogValid())
    {
        OutSummary = TEXT("CatalogUnavailable");
        return false;
    }

    TArray<ENSDeckTheme> Themes;
    Catalog->GetAvailableDeckThemes(Themes);
    int32 Warriors = 0;
    int32 Soldiers = 0;
    int32 Ok = 0;
    int32 Missing = 0;
    for (const ENSDeckTheme Theme : Themes)
    {
        TArray<const FNSCardDefinition*> Cards;
        Catalog->GetCardsForDeck(Theme, Cards, true);
        for (const FNSCardDefinition* Card : Cards)
        {
            if (!Card || Card->Type != ENSCardType::Warrior) continue;
            ++Warriors;
            FNSPrimitiveProfileAuditRow& Row = OutRows.Emplace_GetRef();
            Row.UnitId = Card->CardId;
            Row.VisualId = Card->VisualId;
            Row.FactionId = Card->FactionId;
            const ENSPrototypePrimitiveRole Role = ResolveWarriorRole(
                Card->PrimaryRole, Card->CombatRole);
            Row.Role = GetRoleName(Role);
            FNSPrototypePrimitiveVisualProfile Profile;
            const bool bFactionValid = ResolveTheme(Card->FactionId) != ENSDeckTheme::None;
            const bool bRoleValid = Role != ENSPrototypePrimitiveRole::Fallback;
            const bool bResolved = ResolveWarriorProfile(*Card, Profile);
            Row.ProfileId = Profile.ProfileId;
            if (!bFactionValid) Row.Status = TEXT("INVALID_FACTION");
            else if (!bRoleValid) Row.Status = TEXT("INVALID_ROLE");
            else if (!bResolved || Profile.bFallback) Row.Status = TEXT("MISSING_PROFILE");
            else Row.Status = TEXT("OK");
            if (Row.Status == TEXT("OK")) ++Ok; else ++Missing;
        }

        FNSPrimitiveProfileAuditRow& Soldier = OutRows.Emplace_GetRef();
        Soldier.UnitId = FName(*FString::Printf(TEXT("base_soldier_%s"),
            *ResolveFactionId(Theme).ToString()));
        Soldier.VisualId = GetBaseSoldierVisualId(Theme);
        Soldier.FactionId = ResolveFactionId(Theme);
        Soldier.Role = TEXT("Soldier");
        FNSPrototypePrimitiveVisualProfile SoldierProfile;
        const bool bSoldierResolved = ResolveSoldierProfile(
            Soldier.VisualId, Theme, SoldierProfile);
        Soldier.ProfileId = SoldierProfile.ProfileId;
        Soldier.Status = bSoldierResolved && !SoldierProfile.bFallback
            ? TEXT("OK") : TEXT("MISSING_PROFILE");
        ++Soldiers;
        if (Soldier.Status == TEXT("OK")) ++Ok; else ++Missing;
    }

    OutSummary = FString::Printf(
        TEXT("Factions=%d Warriors=%d Soldiers=%d ProfilesOK=%d Missing=%d"),
        Themes.Num(), Warriors, Soldiers, Ok, Missing);
    // Contrato fechado da Fase 6D: quatro faccoes com dez guerreiros V2.
    constexpr int32 ExpectedActiveWarriors = 40;
    return Themes.Num() == 4 && Warriors == ExpectedActiveWarriors &&
        Soldiers == 4 && Missing == 0;
}

bool UNSPrototypePrimitiveProfileSubsystem::WriteCatalogAudit(
    const UNSCardCatalogSubsystem* Catalog, FString& OutPath, FString& OutSummary) const
{
    TArray<FNSPrimitiveProfileAuditRow> Rows;
    const bool bAuditPassed = RunCatalogAudit(Catalog, Rows, OutSummary);
    FString Markdown = TEXT("# Phase 3 Primitive Profile Audit\n\n");
    Markdown += FString::Printf(TEXT("- Result: **%s**\n- %s\n\n"),
        bAuditPassed ? TEXT("PASS") : TEXT("FAIL"), *OutSummary);
    Markdown += TEXT("| UnitId | VisualId | Faction | Role | PrototypeProfile | Status |\n");
    Markdown += TEXT("|---|---|---|---|---|---|\n");
    for (const FNSPrimitiveProfileAuditRow& Row : Rows)
    {
        Markdown += FString::Printf(TEXT("| %s | %s | %s | %s | %s | %s |\n"),
            *Row.UnitId.ToString(), *Row.VisualId.ToString(),
            *Row.FactionId.ToString(), *Row.Role, *Row.ProfileId.ToString(),
            *Row.Status);
    }

    OutPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(
        FPaths::ProjectDir(), TEXT("../TestLogs/Rework25D/Phase3/PrimitiveProfileAudit.md")));
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(OutPath), true);
    return FFileHelper::SaveStringToFile(Markdown, *OutPath,
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) && bAuditPassed;
}

ENSPrototypePrimitiveRole UNSPrototypePrimitiveProfileSubsystem::ResolveWarriorRole(
    const ENSWarriorRole PrimaryRole, const ENSCombatRole LegacyRole)
{
    switch (PrimaryRole)
    {
    case ENSWarriorRole::Tank: return ENSPrototypePrimitiveRole::Tank;
    case ENSWarriorRole::Duelist: return ENSPrototypePrimitiveRole::Duelist;
    case ENSWarriorRole::Assassin: return ENSPrototypePrimitiveRole::Assassin;
    case ENSWarriorRole::Support: return ENSPrototypePrimitiveRole::Support;
    case ENSWarriorRole::Marksman: return ENSPrototypePrimitiveRole::Marksman;
    default: break;
    }
    switch (LegacyRole)
    {
    case ENSCombatRole::Tank: return ENSPrototypePrimitiveRole::Tank;
    case ENSCombatRole::Assassin: return ENSPrototypePrimitiveRole::Assassin;
    case ENSCombatRole::Ranged: return ENSPrototypePrimitiveRole::Marksman;
    case ENSCombatRole::Support:
    case ENSCombatRole::Disruptor: return ENSPrototypePrimitiveRole::Support;
    case ENSCombatRole::Bruiser:
    case ENSCombatRole::AntiTank: return ENSPrototypePrimitiveRole::Duelist;
    default: return ENSPrototypePrimitiveRole::Fallback;
    }
}

FName UNSPrototypePrimitiveProfileSubsystem::ResolveFactionId(
    const ENSDeckTheme Theme)
{
    switch (Theme)
    {
    case ENSDeckTheme::LandsOfPharaoh: return TEXT("pharaoh");
    case ENSDeckTheme::SteamAge: return TEXT("steam");
    case ENSDeckTheme::RoundTable: return TEXT("round_table");
    case ENSDeckTheme::PowerfulFamily: return TEXT("powerful_family");
    default: return NAME_None;
    }
}

ENSDeckTheme UNSPrototypePrimitiveProfileSubsystem::ResolveTheme(
    const FName FactionId)
{
    if (FactionId == TEXT("pharaoh")) return ENSDeckTheme::LandsOfPharaoh;
    if (FactionId == TEXT("steam")) return ENSDeckTheme::SteamAge;
    if (FactionId == TEXT("round_table")) return ENSDeckTheme::RoundTable;
    if (FactionId == TEXT("powerful_family")) return ENSDeckTheme::PowerfulFamily;
    return ENSDeckTheme::None;
}

FName UNSPrototypePrimitiveProfileSubsystem::InferFactionIdFromVisualId(
    const FName VisualId)
{
    const FString Token = VisualId.ToString();
    if (Token.Contains(TEXT("pharaoh"), ESearchCase::IgnoreCase)) return TEXT("pharaoh");
    if (Token.Contains(TEXT("steam"), ESearchCase::IgnoreCase)) return TEXT("steam");
    if (Token.Contains(TEXT("round_table"), ESearchCase::IgnoreCase)) return TEXT("round_table");
    if (Token.Contains(TEXT("powerful_family"), ESearchCase::IgnoreCase)) return TEXT("powerful_family");
    return NAME_None;
}

FName UNSPrototypePrimitiveProfileSubsystem::GetBaseSoldierVisualId(
    const ENSDeckTheme Theme)
{
    switch (Theme)
    {
    case ENSDeckTheme::LandsOfPharaoh: return TEXT("unit_pharaoh_base_soldier");
    case ENSDeckTheme::SteamAge: return TEXT("unit_steam_base_soldier");
    case ENSDeckTheme::RoundTable: return TEXT("unit_round_table_base_soldier");
    case ENSDeckTheme::PowerfulFamily: return TEXT("unit_powerful_family_base_soldier");
    default: return TEXT("unit_base_soldier_missing_profile");
    }
}

const TCHAR* UNSPrototypePrimitiveProfileSubsystem::GetRoleName(
    const ENSPrototypePrimitiveRole Role)
{
    switch (Role)
    {
    case ENSPrototypePrimitiveRole::Soldier: return TEXT("Soldier");
    case ENSPrototypePrimitiveRole::Tank: return TEXT("Tank");
    case ENSPrototypePrimitiveRole::Duelist: return TEXT("Duelist");
    case ENSPrototypePrimitiveRole::Assassin: return TEXT("Assassin");
    case ENSPrototypePrimitiveRole::Support: return TEXT("Support");
    case ENSPrototypePrimitiveRole::Marksman: return TEXT("Marksman");
    default: return TEXT("Fallback");
    }
}

const TCHAR* UNSPrototypePrimitiveProfileSubsystem::GetAccessoryName(
    const ENSPrototypeRoleAccessory Accessory)
{
    switch (Accessory)
    {
    case ENSPrototypeRoleAccessory::SoldierSpear: return TEXT("SoldierSpear");
    case ENSPrototypeRoleAccessory::Shield: return TEXT("Shield");
    case ENSPrototypeRoleAccessory::ShortBlade: return TEXT("ShortBlade");
    case ENSPrototypeRoleAccessory::TwinBlades: return TEXT("TwinBlades");
    case ENSPrototypeRoleAccessory::StaffOrb: return TEXT("StaffOrb");
    case ENSPrototypeRoleAccessory::LongWeapon: return TEXT("LongWeapon");
    default: return TEXT("None");
    }
}

FNSPrototypePrimitiveVisualProfile
UNSPrototypePrimitiveProfileSubsystem::MakeFallback(const FName VisualId,
    const FName FactionId, const ENSPrototypePrimitiveRole Role,
    const bool bSoldier) const
{
    FNSPrototypePrimitiveVisualProfile Profile;
    Profile.VisualId = VisualId;
    Profile.ProfileId = TEXT("MISSING_PROFILE");
    Profile.FactionId = FactionId;
    Profile.Role = Role;
    Profile.RoleAccessory = ENSPrototypeRoleAccessory::ShortBlade;
    Profile.IdentityAccessory = ENSPrototypeIdentityAccessory::TopSphere;
    Profile.PrimaryColor = FLinearColor(0.32f, 0.32f, 0.34f, 1.0f);
    Profile.SecondaryColor = FLinearColor(0.08f, 0.08f, 0.09f, 1.0f);
    Profile.AccentColor = FLinearColor(1.0f, 0.0f, 1.0f, 1.0f);
    Profile.BodyScale = FVector::OneVector;
    Profile.bSoldier = bSoldier;
    Profile.bFallback = true;
    return Profile;
}

void UNSPrototypePrimitiveProfileSubsystem::WarnFallbackOnce(
    const FNSPrototypePrimitiveVisualProfile& Profile) const
{
    const FName WarningKey = Profile.VisualId.IsNone()
        ? FName(TEXT("None")) : Profile.VisualId;
    if (WarnedFallbackVisualIds.Contains(WarningKey)) return;
    WarnedFallbackVisualIds.Add(WarningKey);
    UE_LOG(LogTemp, Warning,
        TEXT("PROTOTYPE_PRIMITIVE_MISSING_PROFILE: VisualId=%s Faction=%s Role=%s Fallback=GrayMagenta"),
        *Profile.VisualId.ToString(), *Profile.FactionId.ToString(),
        GetRoleName(Profile.Role));
}
