#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "GameFramework/HUD.h"
#include "NSBoardHUD.generated.h"

class ANSMatchGameState;
class UNSBoardHUDWidget;

UCLASS()
class MEUPROJETO_API ANSBoardHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

    bool HitTestHandCard(const FVector2D& ScreenPosition, int32& OutHandIndex) const;
    bool HitTestPlayerCell(const FVector2D& ScreenPosition, int32& OutRow, int32& OutColumn) const;
    bool HitTestBoardCell(const FVector2D& ScreenPosition, int32& OutRow, int32& OutColumn) const;
    bool GetHandCardCenter(int32 HandIndex, FVector2D& OutCenter) const;
    bool GetPlayerCellCenter(int32 Row, int32 Column, FVector2D& OutCenter) const;
    bool GetBoardCellCenter(int32 Row, int32 Column, FVector2D& OutCenter) const;
    bool HitTestDeckOption(const FVector2D& ScreenPosition, ENSDeckTheme& OutDeckTheme) const;
    bool GetDeckOptionCenter(ENSDeckTheme DeckTheme, FVector2D& OutCenter) const;
    bool HitTestBase(const FVector2D& ScreenPosition) const;
    bool GetBaseCenter(FVector2D& OutCenter) const;
    bool HitTestStandingRow(const FVector2D& ScreenPosition, int32& OutPlayerIndex) const;
    bool HitTestRichInspection(const FVector2D& ScreenPosition) const;
    // Only genuinely interactive HUD islands block world routing. Decorative
    // transparent containers remain pass-through so the full-screen arena is
    // still usable around the hand, standings and synergy panels.
    bool BlocksWorldInputAt(const FVector2D& ScreenPosition) const;
    bool AreDeckOptionsReady() const { return bDeckOptionsReady; }
    bool IsMatchHudFactionPanelRemoved() const;
    bool IsRichInspectionVisible() const;
    UNSBoardHUDWidget* GetVerticalSliceWidgetForTest() const { return VerticalSliceWidget; }

private:
    bool EnsureVerticalSliceWidget();
    void GetSelectableDeckThemes(TArray<ENSDeckTheme>& OutThemes) const;
    void UpdateInteractionLayout(float ViewWidth, float ViewHeight, bool bDeckSelection);
    void DrawPanel(const FLinearColor& FillColor, const FLinearColor& BorderColor,
        float X, float Y, float Width, float Height, float BorderThickness = 4.0f);
    void DrawCenteredLabel(const FString& Label, float X, float Y, float Width, float Height,
        const FLinearColor& Color, float Scale = 1.0f, UFont* Font = nullptr);
    void DrawTerrainDetails(float X, float Y, float Width, float Height, float PixelScale);
    void DrawMatchStatus(const ANSMatchGameState* MatchState, float X, float Y,
        float Width, float Height, float PixelScale);
    void DrawPlayerStandings(const ANSMatchGameState* MatchState, float X, float Y,
        float Width, float Height, float PixelScale);
    void DrawBoardUnits(float GridX, float GridY, float CellWidth, float CellHeight, float PixelScale);
    void DrawUnitFigure(float CenterX, float CenterY, float Size, const FLinearColor& BodyColor,
        int32 Variant, bool bEnemy, bool bGhost, float PixelScale);
    void DrawDeckSelectionScreen(float ViewWidth, float ViewHeight, float PixelScale);

    TArray<FBox2D> HandCardHitBoxes;
    FVector2D CachedGridOrigin = FVector2D::ZeroVector;
    FVector2D CachedGridCellSize = FVector2D::ZeroVector;
    bool bLayoutReady = false;
    TMap<ENSDeckTheme, FBox2D> DeckOptionHitBoxes;
    bool bDeckOptionsReady = false;
    FBox2D BaseHitBox;
    FBox2D InspectionHitBox;
    TArray<FBox2D> StandingHitBoxes;
    TArray<int32> StandingPlayerIndices;

    UPROPERTY(Transient)
    TObjectPtr<UNSBoardHUDWidget> VerticalSliceWidget;

    bool bLegacyHudRequested = false;
};
