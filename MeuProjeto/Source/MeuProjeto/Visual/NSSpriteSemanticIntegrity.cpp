#include "Visual/NSSpriteSemanticIntegrity.h"

#include "Cards/NSCardCatalogSubsystem.h"
#include "Cards/NSCardTypes.h"
#include "Engine/Texture2D.h"
#include "TextureResource.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Visual/NSVisualCatalogSubsystem.h"

namespace NSSpriteSemantic
{
    constexpr uint8 AlphaThreshold = 16;
    constexpr float BroadAreaRatio = 0.65f;
    constexpr float SameAnimationEquipmentRatio = 0.80f;
    constexpr float IsolatedComponentRatio = 0.010f;

    struct FSourcePixels
    {
        int32 Width = 0;
        int32 Height = 0;
        int64 BytesPerPixel = 0;
        TArray64<uint8> Bytes;

        bool IsValid() const
        {
            return Width > 0 && Height > 0 && BytesPerPixel >= 4 &&
                Bytes.Num() >= static_cast<int64>(Width) * Height * BytesPerPixel;
        }

        const uint8* Pixel(const int32 X, const int32 Y) const
        {
            return Bytes.GetData() +
                (static_cast<int64>(Y) * Width + X) * BytesPerPixel;
        }
    };

    struct FFrameMetrics
    {
        int32 AlphaPixels = 0;
        FVector2D Centroid = FVector2D::ZeroVector;
        TArray<int32> Components;
        TStaticArray<float, 64> Silhouette{};
        TStaticArray<float, 16> Histogram{};
    };

    FName BaseSoldierId(const ENSDeckTheme Theme)
    {
        switch (Theme)
        {
        case ENSDeckTheme::SteamAge: return TEXT("unit_steam_base_soldier");
        case ENSDeckTheme::RoundTable: return TEXT("unit_round_table_base_soldier");
        case ENSDeckTheme::PowerfulFamily: return TEXT("unit_powerful_family_base_soldier");
        default: return TEXT("unit_pharaoh_base_soldier");
        }
    }

    bool LoadSource(UTexture2D* Texture, FSourcePixels& Out)
    {
#if WITH_EDITORONLY_DATA
        if (Texture && Texture->Source.GetSizeX() > 0 && Texture->Source.GetSizeY() > 0)
        {
            Out.Width = Texture->Source.GetSizeX();
            Out.Height = Texture->Source.GetSizeY();
            Out.BytesPerPixel = Texture->Source.GetBytesPerPixel();
            if (Texture->Source.GetMipData(Out.Bytes, 0) && Out.IsValid()) return true;
        }
#endif
        // FImageUtils::ImportFileAsTexture2D cria UTexture2D transient. Esses
        // objetos não possuem FTextureSource, mas preservam o PNG decodificado
        // no primeiro mip de PlatformData; esse é exatamente o pixel consumido
        // pelo UMG no jogo e, portanto, é uma fonte válida para a auditoria.
        if (!Texture || !Texture->GetPlatformData() ||
            Texture->GetPlatformData()->Mips.IsEmpty() ||
            Texture->GetPlatformData()->PixelFormat != PF_B8G8R8A8)
            return false;
        FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
        const void* Data = Mip.BulkData.LockReadOnly();
        if (!Data) return false;
        Out.Width = Mip.SizeX;
        Out.Height = Mip.SizeY;
        Out.BytesPerPixel = 4;
        const int64 ByteCount = static_cast<int64>(Out.Width) * Out.Height * 4;
        Out.Bytes.SetNumUninitialized(ByteCount);
        FMemory::Memcpy(Out.Bytes.GetData(), Data, ByteCount);
        Mip.BulkData.Unlock();
        return Out.IsValid();
    }

    FFrameMetrics Analyze(const FSourcePixels& Source, const FNSVisualRegion& Region)
    {
        FFrameMetrics Result;
        const int32 Left = FMath::Clamp(FMath::RoundToInt(Region.UVMin.X * Source.Width), 0, Source.Width);
        const int32 Top = FMath::Clamp(FMath::RoundToInt(Region.UVMin.Y * Source.Height), 0, Source.Height);
        const int32 Right = FMath::Clamp(FMath::RoundToInt(Region.UVMax.X * Source.Width), Left, Source.Width);
        const int32 Bottom = FMath::Clamp(FMath::RoundToInt(Region.UVMax.Y * Source.Height), Top, Source.Height);
        const int32 Width = Right - Left;
        const int32 Height = Bottom - Top;
        if (Width <= 0 || Height <= 0) return Result;

        TArray<uint8> Occupied;
        Occupied.SetNumZeroed(Width * Height);
        double SumX = 0.0;
        double SumY = 0.0;
        for (int32 Y = 0; Y < Height; ++Y)
        for (int32 X = 0; X < Width; ++X)
        {
            const uint8* Pixel = Source.Pixel(Left + X, Top + Y);
            if (Pixel[3] < AlphaThreshold) continue;
            Occupied[Y * Width + X] = 1;
            ++Result.AlphaPixels;
            SumX += X;
            SumY += Y;
            const int32 GridX = FMath::Min(7, X * 8 / Width);
            const int32 GridY = FMath::Min(7, Y * 8 / Height);
            Result.Silhouette[GridY * 8 + GridX] += 1.0f;
            const int32 Luma = (static_cast<int32>(Pixel[2]) * 3 +
                static_cast<int32>(Pixel[1]) * 6 + Pixel[0]) / 10;
            Result.Histogram[FMath::Min(15, Luma / 16)] += 1.0f;
        }
        if (Result.AlphaPixels > 0)
        {
            Result.Centroid = FVector2D(SumX / Result.AlphaPixels / Width,
                SumY / Result.AlphaPixels / Height);
            for (float& Value : Result.Silhouette) Value /= Result.AlphaPixels;
            for (float& Value : Result.Histogram) Value /= Result.AlphaPixels;
        }

        TArray<uint8> Visited;
        Visited.SetNumZeroed(Occupied.Num());
        TArray<int32> Queue;
        Queue.Reserve(Occupied.Num());
        for (int32 Start = 0; Start < Occupied.Num(); ++Start)
        {
            if (!Occupied[Start] || Visited[Start]) continue;
            Queue.Reset();
            Queue.Add(Start);
            Visited[Start] = 1;
            int32 Area = 0;
            for (int32 Head = 0; Head < Queue.Num(); ++Head)
            {
                const int32 Index = Queue[Head];
                ++Area;
                const int32 X = Index % Width;
                const int32 Y = Index / Width;
                const int32 Neighbors[] = { Index - 1, Index + 1, Index - Width, Index + Width };
                for (int32 N = 0; N < 4; ++N)
                {
                    const int32 Candidate = Neighbors[N];
                    const bool bHorizontalWrap = N < 2 && Candidate >= 0 && Candidate < Occupied.Num() &&
                        FMath::Abs(Candidate % Width - X) != 1;
                    if (Candidate < 0 || Candidate >= Occupied.Num() || bHorizontalWrap ||
                        !Occupied[Candidate] || Visited[Candidate]) continue;
                    Visited[Candidate] = 1;
                    Queue.Add(Candidate);
                }
            }
            if (Area >= 4) Result.Components.Add(Area);
        }
        Result.Components.Sort([](const int32 A, const int32 B) { return A > B; });
        return Result;
    }

    float Cosine(const TStaticArray<float, 64>& A, const TStaticArray<float, 64>& B)
    {
        double Dot = 0.0, A2 = 0.0, B2 = 0.0;
        for (int32 Index = 0; Index < 64; ++Index)
        { Dot += A[Index] * B[Index]; A2 += A[Index] * A[Index]; B2 += B[Index] * B[Index]; }
        return A2 > 0.0 && B2 > 0.0 ? Dot / FMath::Sqrt(A2 * B2) : 0.0f;
    }

    float Cosine(const TStaticArray<float, 16>& A, const TStaticArray<float, 16>& B)
    {
        double Dot = 0.0, A2 = 0.0, B2 = 0.0;
        for (int32 Index = 0; Index < 16; ++Index)
        { Dot += A[Index] * B[Index]; A2 += A[Index] * A[Index]; B2 += B[Index] * B[Index]; }
        return A2 > 0.0 && B2 > 0.0 ? Dot / FMath::Sqrt(A2 * B2) : 0.0f;
    }

    void AddFinding(FNSSpriteSemanticIntegrityResult& Result, const FString& Message,
        const bool bBlocking)
    {
        ++Result.Findings;
        Result.BlockingFindings += bBlocking;
        Result.Messages.Add(Message);
        UE_LOG(LogTemp, Warning, TEXT("SPRITE_SEMANTIC_FINDING: Blocking=%s %s"),
            bBlocking ? TEXT("true") : TEXT("false"), *Message);
    }

    TSharedRef<FJsonObject> MetricsJson(const FString& Id, const FString& Type,
        const FFrameMetrics& Metrics)
    {
        TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
        Object->SetStringField(TEXT("visual_id"), Id);
        Object->SetStringField(TEXT("type"), Type);
        Object->SetNumberField(TEXT("alpha_pixels"), Metrics.AlphaPixels);
        Object->SetNumberField(TEXT("component_count"), Metrics.Components.Num());
        return Object;
    }
}

FNSSpriteSemanticIntegrityResult FNSSpriteSemanticIntegrity::Run(
    UNSCardCatalogSubsystem* CardCatalog, UNSVisualCatalogSubsystem* VisualCatalog)
{
    using namespace NSSpriteSemantic;
    FNSSpriteSemanticIntegrityResult Result;
    if (!CardCatalog || !VisualCatalog)
    {
        AddFinding(Result, TEXT("catálogo visual ou de cartas indisponível"), true);
        return Result;
    }

    TMap<UTexture2D*, TUniquePtr<FSourcePixels>> Sources;
    auto SourceFor = [&Sources, &Result](UTexture2D* Texture) -> const FSourcePixels*
    {
        if (!Texture) return nullptr;
        if (const TUniquePtr<FSourcePixels>* Found = Sources.Find(Texture)) return Found->Get();
        TUniquePtr<FSourcePixels> Loaded = MakeUnique<FSourcePixels>();
        if (!LoadSource(Texture, *Loaded))
        {
            AddFinding(Result, FString::Printf(TEXT("SourcePNG indisponível em %s"),
                *Texture->GetPathName()), true);
            Sources.Add(Texture, nullptr);
            return nullptr;
        }
        const FSourcePixels* Raw = Loaded.Get();
        Sources.Add(Texture, MoveTemp(Loaded));
        return Raw;
    };

    TArray<TSharedPtr<FJsonValue>> RuntimeEntries;
    TArray<ENSDeckTheme> Themes;
    CardCatalog->GetAvailableDeckThemes(Themes);
    for (const ENSDeckTheme Theme : Themes)
    {
        struct FUnitIdentity { FName Id; };
        TArray<FUnitIdentity> Units;
        Units.Add({ BaseSoldierId(Theme) });
        TArray<const FNSCardDefinition*> Cards;
        CardCatalog->GetCardsForDeck(Theme, Cards, true);
        for (const FNSCardDefinition* Definition : Cards)
            if (Definition && Definition->Type == ENSCardType::Warrior)
                Units.Add({ Definition->VisualId });

        for (const FUnitIdentity& Unit : Units)
        {
            ++Result.UnitIdentities;
            const FNSUnitAnimationSet& Set = VisualCatalog->GetUnitAnimation(Unit.Id, Theme, 1);
            TArray<FFrameMetrics> Metrics;
            const TArray<FNSVisualRegion> Sequences[] = { Set.IdleFrames, Set.WalkFrames };
            for (const TArray<FNSVisualRegion>& Sequence : Sequences)
            for (const FNSVisualRegion& Region : Sequence)
            {
                ++Result.UnitFrames;
                const FSourcePixels* Source = SourceFor(Region.Texture);
                const FFrameMetrics Frame = Source ? Analyze(*Source, Region) : FFrameMetrics();
                Metrics.Add(Frame);
                RuntimeEntries.Add(MakeShared<FJsonValueObject>(MetricsJson(
                    Unit.Id.ToString(), TEXT("unit_frame"), Frame)));
            }
            if (Metrics.Num() != 4)
            {
                AddFinding(Result, FString::Printf(TEXT("%s possui %d frames; esperado=4"),
                    *Unit.Id.ToString(), Metrics.Num()), true);
                continue;
            }
            for (int32 Pair = 0; Pair < 2; ++Pair)
            {
                const FFrameMetrics& A = Metrics[Pair * 2];
                const FFrameMetrics& B = Metrics[Pair * 2 + 1];
                const int32 High = FMath::Max(A.AlphaPixels, B.AlphaPixels);
                const float Ratio = High > 0 ? static_cast<float>(FMath::Min(A.AlphaPixels,
                    B.AlphaPixels)) / High : 0.0f;
                const float SilhouetteSimilarity = Cosine(A.Silhouette, B.Silhouette);
                const float HistogramSimilarity = Cosine(A.Histogram, B.Histogram);
                UE_LOG(LogTemp, Display,
                    TEXT("SPRITE_SEMANTIC_PAIR: VisualId=%s Animation=%s AreaRatio=%.3f Silhouette=%.3f Histogram=%.3f Components=%d/%d"),
                    *Unit.Id.ToString(), Pair == 0 ? TEXT("Idle") : TEXT("Walk"), Ratio,
                    SilhouetteSimilarity, HistogramSimilarity, A.Components.Num(), B.Components.Num());
                if (Ratio < BroadAreaRatio || Ratio < SameAnimationEquipmentRatio)
                    AddFinding(Result, FString::Printf(
                        TEXT("%s %s continuidade de equipamento: area=%.3f"),
                        *Unit.Id.ToString(), Pair == 0 ? TEXT("Idle") : TEXT("Walk"), Ratio), true);
            }
        }

        for (const FNSCardDefinition* Definition : Cards)
        {
            if (!Definition || Definition->Type != ENSCardType::Field) continue;
            ++Result.Fields;
            const FNSVisualRegion& Region = VisualCatalog->GetFieldVisual(Definition->VisualId);
            const FSourcePixels* Source = SourceFor(Region.Texture);
            const FFrameMetrics Frame = Source ? Analyze(*Source, Region) : FFrameMetrics();
            RuntimeEntries.Add(MakeShared<FJsonValueObject>(MetricsJson(
                Definition->VisualId.ToString(), TEXT("field"), Frame)));
            if (Frame.Components.Num() > 1 && Frame.Components[0] > 0)
            {
                for (int32 Index = 1; Index < Frame.Components.Num(); ++Index)
                {
                    const float Ratio = static_cast<float>(Frame.Components[Index]) /
                        Frame.Components[0];
                    if (Ratio >= IsolatedComponentRatio)
                        AddFinding(Result, FString::Printf(
                            TEXT("%s componente isolado: ratio=%.3f area=%d"),
                            *Definition->VisualId.ToString(), Ratio, Frame.Components[Index]),
                            Definition->VisualId == TEXT("round_table_camelot_banner"));
                }
            }
        }
    }

    TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetNumberField(TEXT("unit_identities"), Result.UnitIdentities);
    Root->SetNumberField(TEXT("unit_frames"), Result.UnitFrames);
    Root->SetNumberField(TEXT("fields"), Result.Fields);
    Root->SetNumberField(TEXT("findings"), Result.Findings);
    Root->SetNumberField(TEXT("blocking_findings"), Result.BlockingFindings);
    Root->SetArrayField(TEXT("runtime_entries"), RuntimeEntries);
    TArray<TSharedPtr<FJsonValue>> Messages;
    for (const FString& Message : Result.Messages)
        Messages.Add(MakeShared<FJsonValueString>(Message));
    Root->SetArrayField(TEXT("messages"), Messages);
    FString Json;
    const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Json);
    FJsonSerializer::Serialize(Root, Writer);
    const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(),
        TEXT("SpriteAudit/Runtime"));
    IFileManager::Get().MakeDirectory(*Directory, true);
    FFileHelper::SaveStringToFile(Json, *FPaths::Combine(Directory,
        TEXT("SpriteSemanticRuntimeReport.json")));
    return Result;
}
