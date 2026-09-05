#include "Visual/NSPrototypePrimitiveUnitComponent.h"

#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardPlayerController.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSStatusEffectComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Core/NSMatchGameState.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "Units/NSBoardUnit.h"
#include "UObject/ConstructorHelpers.h"
#include "Visual/NSBoardArenaActor.h"
#include "Visual/NSBoardSpaceMapper.h"
#include "Visual/NSPrototypePrimitiveWorldWidget.h"
#include "Visual/NSVisualRepresentationSubsystem.h"

namespace NSPrimitiveUnit
{
    constexpr float BasicShapeSize = 100.0f;

    FVector ScaleForDimensions(const float X, const float Y, const float Z)
    {
        return FVector(X / BasicShapeSize, Y / BasicShapeSize,
            Z / BasicShapeSize);
    }
}

UNSPrototypePrimitiveUnitComponent::UNSPrototypePrimitiveUnitComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PostPhysics;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(
        TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(
        TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(
        TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    CylinderMesh = CylinderFinder.Succeeded() ? CylinderFinder.Object : nullptr;
    CubeMesh = CubeFinder.Succeeded() ? CubeFinder.Object : nullptr;
    SphereMesh = SphereFinder.Succeeded() ? SphereFinder.Object : nullptr;
    ConeMesh = ConeFinder.Succeeded() ? ConeFinder.Object : nullptr;
    PrototypeMaterial = MaterialFinder.Succeeded() ? MaterialFinder.Object : nullptr;
}

void UNSPrototypePrimitiveUnitComponent::BeginPlay()
{
    Super::BeginPlay();
    UnitOwner = Cast<ANSBoardUnit>(GetOwner());
    const UNSVisualRepresentationSubsystem* Representation = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualRepresentationSubsystem>() : nullptr;
    bBackendEnabled = Representation &&
        Representation->GetEffectiveRepresentationMode() ==
            ENSVisualRepresentationMode::PrototypePrimitive3D;
    if (!bBackendEnabled)
    {
        SetComponentTickEnabled(false);
        return;
    }

    CreatePresentationHierarchy();
    RefreshPresentation();
    UpdateWorldAnchor();
    SyncPresentationContext();
    UE_LOG(LogTemp, Display,
        TEXT("PROTOTYPE_PRIMITIVE_COMPONENT_READY: Owner=%s Hierarchy=%s"),
        GetOwner() ? *GetOwner()->GetName() : TEXT("None"),
        bHierarchyCreated ? TEXT("true") : TEXT("false"));
}

void UNSPrototypePrimitiveUnitComponent::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    if (GetWorld())
    {
        GetWorld()->GetTimerManager().ClearTimer(FlashTimer);
        GetWorld()->GetTimerManager().ClearTimer(FeedbackTimer);
        if (bPresentationRegistered)
        {
            if (UNSVisualRepresentationSubsystem* Representation =
                GetWorld()->GetSubsystem<UNSVisualRepresentationSubsystem>())
            {
                Representation->UnregisterPresentation(this);
            }
        }
    }
    bPresentationRegistered = false;
    bDummyVisible = false;
    Super::EndPlay(EndPlayReason);
}

void UNSPrototypePrimitiveUnitComponent::TickComponent(const float DeltaTime,
    const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (!bBackendEnabled || !UnitOwner.IsValid()) return;

    if (LastVisualId != UnitOwner->GetVisualId() ||
        LastLevel != UnitOwner->GetUnitLevel())
    {
        RefreshPresentation();
    }
    UpdateWorldAnchor();
    UpdateObservedState();
    UpdateFacing();
    SyncPresentationContext();
}

UStaticMeshComponent* UNSPrototypePrimitiveUnitComponent::CreateMeshPiece(
    const FName Name, UStaticMesh* Mesh, const bool bPickProxy)
{
    AActor* Owner = GetOwner();
    if (!Owner || !Mesh) return nullptr;
    UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(Owner, Name);
    Owner->AddInstanceComponent(Piece);
    Piece->SetupAttachment(this);
    Piece->SetStaticMesh(Mesh);
    if (PrototypeMaterial) Piece->SetMaterial(0, PrototypeMaterial);
    Piece->SetMobility(EComponentMobility::Movable);
    Piece->SetGenerateOverlapEvents(false);
    Piece->SetCanEverAffectNavigation(false);
    Piece->SetCastShadow(true);
    Piece->bReceivesDecals = false;
    Piece->SetCollisionEnabled(bPickProxy
        ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
    Piece->SetCollisionResponseToAllChannels(ECR_Ignore);
    if (bPickProxy)
    {
        Piece->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
        Piece->ComponentTags.Add(TEXT("PrototypePrimitiveUnitPickProxy"));
    }
    Piece->RegisterComponent();
    return Piece;
}

void UNSPrototypePrimitiveUnitComponent::CreatePresentationHierarchy()
{
    if (bHierarchyCreated || !GetOwner()) return;

    SelectionIndicator = CreateMeshPiece(TEXT("PrimitiveSelectionIndicator"), CylinderMesh);
    HoverIndicator = CreateMeshPiece(TEXT("PrimitiveHoverIndicator"), CylinderMesh);
    GroundBase = CreateMeshPiece(TEXT("PrimitiveGroundBase"), CylinderMesh);
    Body = CreateMeshPiece(TEXT("PrimitiveBodyPickProxy"), CylinderMesh, true);
    FactionBand = CreateMeshPiece(TEXT("PrimitiveFactionBand"), CylinderMesh);
    RoleAccessoryA = CreateMeshPiece(TEXT("PrimitiveRoleAccessoryA"), CubeMesh);
    RoleAccessoryB = CreateMeshPiece(TEXT("PrimitiveRoleAccessoryB"), CubeMesh);
    RoleOrb = CreateMeshPiece(TEXT("PrimitiveRoleOrb"), SphereMesh);
    IdentityAccessoryA = CreateMeshPiece(TEXT("PrimitiveIdentityAccessoryA"), CylinderMesh);
    IdentityAccessoryB = CreateMeshPiece(TEXT("PrimitiveIdentityAccessoryB"), SphereMesh);
    StatusMarker = CreateMeshPiece(TEXT("PrimitiveStatusMarker"), SphereMesh);
    ShieldMarker = CreateMeshPiece(TEXT("PrimitiveShieldMarker"), CylinderMesh);

    WorldUI = NewObject<UWidgetComponent>(GetOwner(), TEXT("PrimitiveWorldUI"));
    GetOwner()->AddInstanceComponent(WorldUI);
    WorldUI->SetupAttachment(this);
    WorldUI->SetWidgetSpace(EWidgetSpace::Screen);
    WorldUI->SetDrawSize(FIntPoint(180, 58));
    WorldUI->SetPivot(FVector2D(0.5f, 0.5f));
    WorldUI->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    WorldUI->SetGenerateOverlapEvents(false);
    WorldUI->SetDrawAtDesiredSize(false);
    WorldUI->RegisterComponent();
    WorldUIWidget = CreateWidget<UNSPrototypePrimitiveWorldWidget>(
        GetWorld(), UNSPrototypePrimitiveWorldWidget::StaticClass());
    WorldUI->SetWidget(WorldUIWidget);

    if (Body)
    {
        Body->OnBeginCursorOver.AddDynamic(this,
            &UNSPrototypePrimitiveUnitComponent::HandleBodyCursorBegin);
        Body->OnEndCursorOver.AddDynamic(this,
            &UNSPrototypePrimitiveUnitComponent::HandleBodyCursorEnd);
    }

    bHierarchyCreated = SelectionIndicator && HoverIndicator && GroundBase && Body &&
        FactionBand && RoleAccessoryA && RoleAccessoryB && RoleOrb &&
        IdentityAccessoryA && IdentityAccessoryB && StatusMarker && ShieldMarker &&
        WorldUI && WorldUIWidget;
    UpdateVisibilityState();
}

bool UNSPrototypePrimitiveUnitComponent::ResolveProfileFromUnit()
{
    const ANSBoardUnit* Unit = UnitOwner.Get();
    UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    UNSPrototypePrimitiveProfileSubsystem* Profiles = GameInstance
        ? GameInstance->GetSubsystem<UNSPrototypePrimitiveProfileSubsystem>() : nullptr;
    const UNSCardCatalogSubsystem* Cards = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Unit || !Profiles || Unit->GetVisualId().IsNone()) return false;

    if (Unit->GetUnitKind() == ENSBoardUnitKind::Soldier)
    {
        FName FactionId = UNSPrototypePrimitiveProfileSubsystem::InferFactionIdFromVisualId(
            Unit->GetVisualId());
        ENSDeckTheme Theme = UNSPrototypePrimitiveProfileSubsystem::ResolveTheme(FactionId);
        if (Theme == ENSDeckTheme::None)
        {
            if (const ANSMatchGameState* State = GetWorld()->GetGameState<ANSMatchGameState>())
                Theme = State->GetSelectedDeck();
        }
        return Profiles->ResolveSoldierProfile(Unit->GetVisualId(), Theme,
            ResolvedProfile);
    }

    if (Cards)
    {
        if (const FNSCardDefinition* Definition = Cards->FindCard(Unit->GetCardId()))
            return Profiles->ResolveWarriorProfile(*Definition, ResolvedProfile);
    }

    const FName FactionId = UNSPrototypePrimitiveProfileSubsystem::InferFactionIdFromVisualId(
        Unit->GetVisualId());
    const ENSPrototypePrimitiveRole Role =
        UNSPrototypePrimitiveProfileSubsystem::ResolveWarriorRole(
            Unit->GetPrimaryRoleV2(), Unit->GetCombatRole());
    const bool bResolved = Profiles->ResolveProfile(Unit->GetVisualId(),
        FactionId, Role, false, ResolvedProfile);
    if (bResolved && Unit->IsTransientCombatEntity())
    {
        // Generic summon presentation: keep the faction palette and role
        // language, but make the combat body visibly smaller and mechanical.
        // This is category-driven, so future summons do not require roster IDs
        // or a chain of gameplay exceptions.
        ResolvedProfile.ProfileId = FName(*FString::Printf(
            TEXT("%s.NonRosterSummon.%s"), *FactionId.ToString(),
            *Unit->GetVisualId().ToString()));
        ResolvedProfile.BodyScale.X *= 0.72f;
        ResolvedProfile.BodyScale.Y *= 0.72f;
        ResolvedProfile.BodyScale.Z *= 0.62f;
        ResolvedProfile.AccessoryScale *= 0.68f;
        ResolvedProfile.IdentityAccessory =
            ENSPrototypeIdentityAccessory::FrontCube;
        ResolvedProfile.VariantIndex = 3;
    }
    return bResolved;
}

void UNSPrototypePrimitiveUnitComponent::RefreshPresentation()
{
    ANSBoardUnit* Unit = UnitOwner.Get();
    if (!bBackendEnabled || !bHierarchyCreated || !Unit ||
        Unit->GetVisualId().IsNone())
    {
        return;
    }

    ResolveProfileFromUnit();
    ApplyProfileGeometry();
    if (WorldUIWidget)
    {
        WorldUIWidget->Configure(Unit->GetUnitLevel(),
            UNSPrototypePrimitiveProfileSubsystem::GetRoleName(ResolvedProfile.Role),
            Unit->GetVisualId(), ResolvedProfile.AccentColor,
            Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy,
            Unit->GetUnitKind() == ENSBoardUnitKind::Soldier);
    }
    LastVisualId = Unit->GetVisualId();
    LastLevel = Unit->GetUnitLevel();
    UpdateObservedState();
    SyncPresentationContext();
    UE_LOG(LogTemp, Display,
        TEXT("PROTOTYPE_PRIMITIVE_PROFILE_APPLIED: VisualId=%s Profile=%s Faction=%s Role=%s Accessory=%s Variant=%d Fallback=%s"),
        *ResolvedProfile.VisualId.ToString(), *ResolvedProfile.ProfileId.ToString(),
        *ResolvedProfile.FactionId.ToString(),
        UNSPrototypePrimitiveProfileSubsystem::GetRoleName(ResolvedProfile.Role),
        UNSPrototypePrimitiveProfileSubsystem::GetAccessoryName(
            ResolvedProfile.RoleAccessory), ResolvedProfile.VariantIndex,
        ResolvedProfile.bFallback ? TEXT("true") : TEXT("false"));
}

void UNSPrototypePrimitiveUnitComponent::ApplyProfileGeometry()
{
    const ANSBoardUnit* Unit = UnitOwner.Get();
    UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSPrototypePrimitiveProfileSubsystem* Profiles = GameInstance
        ? GameInstance->GetSubsystem<UNSPrototypePrimitiveProfileSubsystem>() : nullptr;
    if (!Unit || !Profiles) return;
    const FNSPrototypePrimitiveTuning& Tuning = Profiles->GetTuning();
    const float BaseHeight = ResolvedProfile.bSoldier
        ? Tuning.SoldierHeight : Tuning.WarriorHeight;
    const float BodyHeight = BaseHeight * ResolvedProfile.BodyScale.Z;
    const float BodyRadius = Tuning.BodyRadius * ResolvedProfile.BodyScale.X;
    const float VisualBaseRadius = ResolvedProfile.bSoldier
        ? BodyRadius + 3.0f : Tuning.BaseRadius;

    if (SelectionIndicator)
    {
        SelectionIndicator->SetRelativeLocation(FVector(0.0f, 0.0f, 0.7f));
        SelectionIndicator->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            (VisualBaseRadius + 12.0f) * 2.0f,
            (VisualBaseRadius + 12.0f) * 2.0f, 2.0f));
        SetPieceColor(SelectionIndicator, FLinearColor(0.08f, 0.96f, 0.82f));
    }
    if (HoverIndicator)
    {
        HoverIndicator->SetRelativeLocation(FVector(0.0f, 0.0f, 1.0f));
        HoverIndicator->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            (VisualBaseRadius + 7.0f) * 2.0f,
            (VisualBaseRadius + 7.0f) * 2.0f, 2.5f));
        SetPieceColor(HoverIndicator, FLinearColor(0.94f, 0.90f, 0.42f));
    }
    if (GroundBase)
    {
        GroundBase->SetRelativeLocation(FVector(0.0f, 0.0f, 2.0f));
        GroundBase->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            VisualBaseRadius * 2.0f, VisualBaseRadius * 2.0f, 5.0f));
        SetPieceColor(GroundBase, Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy
            ? FLinearColor(0.62f, 0.035f, 0.025f)
            : FLinearColor(0.025f, 0.48f, 0.37f));
    }
    if (Body)
    {
        Body->SetRelativeLocation(FVector(0.0f, 0.0f, 4.0f + BodyHeight * 0.5f));
        Body->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            BodyRadius * 2.0f, BodyRadius * 2.0f, BodyHeight));
        SetPieceColor(Body, ResolvedProfile.PrimaryColor);
    }
    if (FactionBand)
    {
        FactionBand->SetRelativeLocation(FVector(0.0f, 0.0f,
            4.0f + BodyHeight * 0.62f));
        FactionBand->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            BodyRadius * 2.08f, BodyRadius * 2.08f, 7.0f));
        SetPieceColor(FactionBand, ResolvedProfile.SecondaryColor);
    }

    ApplyRoleGeometry(BodyHeight, BodyRadius);
    ApplyIdentityGeometry(BodyHeight, BodyRadius);
    RoleABaseScale = RoleAccessoryA
        ? RoleAccessoryA->GetRelativeScale3D() : FVector::OneVector;
    if (StatusMarker)
    {
        StatusMarker->SetRelativeLocation(FVector(0.0f, 0.0f, BodyHeight + 43.0f));
        StatusMarker->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            13.0f, 13.0f, 13.0f));
        SetPieceColor(StatusMarker, FLinearColor(0.72f, 0.34f, 1.0f));
    }
    if (ShieldMarker)
    {
        ShieldMarker->SetRelativeLocation(FVector(0.0f, 0.0f, 4.0f));
        ShieldMarker->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            BodyRadius * 2.55f, BodyRadius * 2.55f, 2.4f));
        SetPieceColor(ShieldMarker, FLinearColor(0.16f, 0.78f, 1.0f));
    }
    if (WorldUI)
    {
        WorldUI->SetDrawSize(ResolvedProfile.bSoldier
            ? FIntPoint(46, 27) : FIntPoint(180, 58));
        WorldUI->SetRelativeLocation(FVector(0.0f, 0.0f,
            ResolvedProfile.bSoldier
                ? BodyHeight + 22.0f
                : FMath::Max(Tuning.WorldUIHeight, BodyHeight + 30.0f)));
    }
    ApplyPersistentStatusAppearance();
    UpdateVisibilityState();
}

void UNSPrototypePrimitiveUnitComponent::ApplyRoleGeometry(const float BodyHeight,
    const float BodyRadius)
{
    bRoleAUsed = bRoleBUsed = bRoleOrbUsed = false;
    if (!RoleAccessoryA || !RoleAccessoryB || !RoleOrb) return;
    RoleAccessoryA->SetStaticMesh(CubeMesh);
    RoleAccessoryB->SetStaticMesh(CubeMesh);
    RoleOrb->SetStaticMesh(SphereMesh);
    const float Scale = ResolvedProfile.AccessoryScale;
    const float MidZ = 4.0f + BodyHeight * 0.55f;

    switch (ResolvedProfile.RoleAccessory)
    {
    case ENSPrototypeRoleAccessory::SoldierSpear:
        bRoleAUsed = true;
        RoleAccessoryA->SetRelativeLocation(FVector(6.0f, -BodyRadius - 12.0f,
            4.0f + BodyHeight * 0.54f));
        RoleAccessoryA->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            5.0f * Scale, 5.0f * Scale, BodyHeight * 0.86f));
        break;
    case ENSPrototypeRoleAccessory::Shield:
        bRoleAUsed = true;
        RoleAccessoryA->SetRelativeLocation(FVector(BodyRadius + 16.0f, 0.0f, MidZ));
        RoleAccessoryA->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            BodyRadius * 1.55f, 10.0f * Scale, BodyHeight * 0.64f));
        break;
    case ENSPrototypeRoleAccessory::ShortBlade:
        bRoleAUsed = true;
        RoleAccessoryA->SetRelativeLocation(FVector(BodyRadius + 18.0f,
            -BodyRadius * 0.72f, MidZ));
        RoleAccessoryA->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            42.0f * Scale, 6.0f * Scale, 6.0f * Scale));
        break;
    case ENSPrototypeRoleAccessory::TwinBlades:
        bRoleAUsed = bRoleBUsed = true;
        RoleAccessoryA->SetRelativeLocation(FVector(BodyRadius + 13.0f,
            -BodyRadius * 0.82f, MidZ));
        RoleAccessoryB->SetRelativeLocation(FVector(BodyRadius + 13.0f,
            BodyRadius * 0.82f, MidZ));
        RoleAccessoryA->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            34.0f * Scale, 5.0f * Scale, 5.0f * Scale));
        RoleAccessoryB->SetRelativeScale3D(RoleAccessoryA->GetRelativeScale3D());
        break;
    case ENSPrototypeRoleAccessory::StaffOrb:
        bRoleAUsed = bRoleOrbUsed = true;
        RoleAccessoryA->SetRelativeLocation(FVector(4.0f, -BodyRadius - 14.0f,
            4.0f + BodyHeight * 0.60f));
        RoleAccessoryA->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            5.0f * Scale, 5.0f * Scale, BodyHeight * 1.02f));
        RoleOrb->SetRelativeLocation(FVector(4.0f, -BodyRadius - 14.0f,
            8.0f + BodyHeight * 1.08f));
        RoleOrb->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            18.0f * Scale, 18.0f * Scale, 18.0f * Scale));
        break;
    case ENSPrototypeRoleAccessory::LongWeapon:
        bRoleAUsed = bRoleBUsed = true;
        RoleAccessoryA->SetRelativeLocation(FVector(BodyRadius + 20.0f,
            -BodyRadius * 0.72f, MidZ));
        RoleAccessoryA->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            72.0f * Scale, 7.0f * Scale, 7.0f * Scale));
        RoleAccessoryB->SetRelativeLocation(FVector(BodyRadius + 55.0f,
            -BodyRadius * 0.72f, MidZ + 5.0f));
        RoleAccessoryB->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            14.0f * Scale, 12.0f * Scale, 16.0f * Scale));
        break;
    default:
        break;
    }
    SetPieceColor(RoleAccessoryA, ResolvedProfile.SecondaryColor);
    SetPieceColor(RoleAccessoryB, ResolvedProfile.SecondaryColor);
    SetPieceColor(RoleOrb, ResolvedProfile.AccentColor);
}

void UNSPrototypePrimitiveUnitComponent::ApplyIdentityGeometry(const float BodyHeight,
    const float BodyRadius)
{
    bIdentityAUsed = bIdentityBUsed = false;
    if (!IdentityAccessoryA || !IdentityAccessoryB) return;
    IdentityAccessoryA->SetStaticMesh(CylinderMesh);
    IdentityAccessoryB->SetStaticMesh(SphereMesh);
    const float TopZ = 6.0f + BodyHeight;
    switch (ResolvedProfile.IdentityAccessory)
    {
    case ENSPrototypeIdentityAccessory::TopDisc:
        bIdentityAUsed = true;
        IdentityAccessoryA->SetRelativeLocation(FVector(0.0f, 0.0f, TopZ + 3.0f));
        IdentityAccessoryA->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            BodyRadius * 0.72f, BodyRadius * 0.72f, 6.0f));
        break;
    case ENSPrototypeIdentityAccessory::TopSphere:
        bIdentityBUsed = true;
        IdentityAccessoryB->SetRelativeLocation(FVector(0.0f, 0.0f, TopZ + 8.0f));
        IdentityAccessoryB->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            18.0f, 18.0f, 18.0f));
        break;
    case ENSPrototypeIdentityAccessory::TopCone:
        bIdentityAUsed = true;
        IdentityAccessoryA->SetStaticMesh(ConeMesh);
        IdentityAccessoryA->SetRelativeLocation(FVector(0.0f, 0.0f, TopZ + 12.0f));
        IdentityAccessoryA->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            22.0f, 22.0f, 28.0f));
        break;
    case ENSPrototypeIdentityAccessory::FrontCube:
        bIdentityAUsed = true;
        IdentityAccessoryA->SetStaticMesh(CubeMesh);
        IdentityAccessoryA->SetRelativeLocation(FVector(BodyRadius + 2.0f, 0.0f,
            4.0f + BodyHeight * 0.78f));
        IdentityAccessoryA->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            9.0f, 24.0f, 12.0f));
        break;
    case ENSPrototypeIdentityAccessory::TwinPins:
        bIdentityAUsed = bIdentityBUsed = true;
        IdentityAccessoryA->SetStaticMesh(SphereMesh);
        IdentityAccessoryA->SetRelativeLocation(FVector(0.0f, -12.0f, TopZ + 5.0f));
        IdentityAccessoryB->SetRelativeLocation(FVector(0.0f, 12.0f, TopZ + 5.0f));
        IdentityAccessoryA->SetRelativeScale3D(NSPrimitiveUnit::ScaleForDimensions(
            10.0f, 10.0f, 10.0f));
        IdentityAccessoryB->SetRelativeScale3D(IdentityAccessoryA->GetRelativeScale3D());
        break;
    default:
        break;
    }
    SetPieceColor(IdentityAccessoryA, ResolvedProfile.AccentColor);
    SetPieceColor(IdentityAccessoryB, ResolvedProfile.AccentColor);
}

void UNSPrototypePrimitiveUnitComponent::UpdateWorldAnchor()
{
    ANSBoardUnit* Unit = UnitOwner.Get();
    if (!Unit) return;
    const FVector2D BoardPosition = GetResolvedBoardPosition();
    ANSBoardArenaActor* Arena = CachedArena.Get();
    if (!Arena && GetWorld())
    {
        const ANSBoardGameMode* Mode =
            GetWorld()->GetAuthGameMode<ANSBoardGameMode>();
        Arena = Mode ? Mode->GetVisualArena() : nullptr;
        if (!Arena)
        {
            for (TActorIterator<ANSBoardArenaActor> It(GetWorld()); It; ++It)
            {
                Arena = *It;
                break;
            }
        }
        CachedArena = Arena;
    }
    const bool bUsesArena = Arena != nullptr;
    if (LastBoardPosition.Equals(BoardPosition, 0.0005f) &&
        bLastAnchorUsedArena == bUsesArena)
    {
        return;
    }
    Unit->SetActorLocation(Arena
        ? Arena->MapBoardToWorld(BoardPosition)
        : FNSBoardSpaceMapper::BoardToWorld(BoardPosition,
            FNSBoardSpaceMapper::GetPrototype25DConfig()));
    LastBoardPosition = BoardPosition;
    bLastAnchorUsedArena = bUsesArena;
}

void UNSPrototypePrimitiveUnitComponent::UpdateObservedState()
{
    const ANSBoardUnit* Unit = UnitOwner.Get();
    if (!Unit) return;
    const float HealthRatio = Unit->GetMaxHealth() > 0.0f
        ? Unit->GetHealth() / Unit->GetMaxHealth() : 0.0f;
    const float ShieldRatio = Unit->GetMaxHealth() > 0.0f
        ? Unit->GetShield() / Unit->GetMaxHealth() : 0.0f;
    const UNSStatusEffectComponent* Status = Unit->GetStatusEffectComponent();
    const int32 ActiveStatusCount = Status ? Status->GetActiveStatuses().Num() : 0;
    const bool bNewInvisible = Status && Status->IsInvisible();
    if (!FMath::IsNearlyEqual(HealthRatio, LastHealthRatio, 0.001f) ||
        !FMath::IsNearlyEqual(ShieldRatio, LastShieldRatio, 0.001f))
    {
        if (WorldUIWidget) WorldUIWidget->SetVitals(HealthRatio, ShieldRatio);
        LastHealthRatio = HealthRatio;
        LastShieldRatio = ShieldRatio;
    }
    const bool bNewHasShieldMarker = Unit->GetShield() > KINDA_SMALL_NUMBER;
    if (LastActiveStatusCount != ActiveStatusCount ||
        bHasShieldMarker != bNewHasShieldMarker)
    {
        LastActiveStatusCount = ActiveStatusCount;
        bHasActiveStatus = ActiveStatusCount > 0;
        bHasShieldMarker = bNewHasShieldMarker;
        UpdateVisibilityState();
    }
    if (bLastInvisible != bNewInvisible)
    {
        bLastInvisible = bNewInvisible;
        RestoreProfileAppearance();
    }

    bool bSelected = false;
    if (const ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr)
    {
        bSelected = Controller->GetSelectedUnit() == Unit;
    }
    if (bLastAlive != Unit->IsUnitAlive() || bLastSelected != bSelected)
    {
        bLastAlive = Unit->IsUnitAlive();
        bLastSelected = bSelected;
        UpdateVisibilityState();
    }
}

void UNSPrototypePrimitiveUnitComponent::UpdateVisibilityState()
{
    const bool bShow = bBackendEnabled && bHierarchyCreated && UnitOwner.IsValid() &&
        UnitOwner->IsUnitAlive() && !UnitOwner->GetVisualId().IsNone() &&
        (!bPresentationRegistrationAttempted || bPresentationRegistered);
    bDummyVisible = bShow;
    if (GroundBase) GroundBase->SetVisibility(bShow);
    if (Body)
    {
        Body->SetVisibility(bShow);
        Body->SetCollisionEnabled(bShow
            ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
    }
    if (FactionBand) FactionBand->SetVisibility(bShow);
    if (RoleAccessoryA) RoleAccessoryA->SetVisibility(bShow && bRoleAUsed);
    if (RoleAccessoryB) RoleAccessoryB->SetVisibility(bShow && bRoleBUsed);
    if (RoleOrb) RoleOrb->SetVisibility(bShow && bRoleOrbUsed);
    if (IdentityAccessoryA) IdentityAccessoryA->SetVisibility(bShow && bIdentityAUsed);
    if (IdentityAccessoryB) IdentityAccessoryB->SetVisibility(bShow && bIdentityBUsed);
    if (StatusMarker) StatusMarker->SetVisibility(bShow && bHasActiveStatus);
    if (ShieldMarker) ShieldMarker->SetVisibility(bShow && bHasShieldMarker);
    if (SelectionIndicator)
        SelectionIndicator->SetVisibility(bShow && bLastSelected);
    if (HoverIndicator)
        HoverIndicator->SetVisibility(bShow && bHovered && !bLastSelected);
    if (WorldUI) WorldUI->SetVisibility(bShow);
}

void UNSPrototypePrimitiveUnitComponent::UpdateFacing()
{
    const ANSBoardUnit* Unit = UnitOwner.Get();
    if (!Unit) return;
    bool bNewFacingRight = Unit->GetUnitTeam() == ENSBoardUnitTeam::Player;
    float DesiredYaw = bNewFacingRight ? 0.0f : 180.0f;
    const ANSBoardUnit* Target = Unit->GetCurrentTargetForPresentation();
    if (Target && Target->IsUnitAlive())
    {
        const FVector2D SourceBoard(Unit->GetVisualColumn(), Unit->GetVisualRow());
        const FVector2D TargetBoard(Target->GetVisualColumn(), Target->GetVisualRow());
        const FGuid TargetId = Target->GetSourceCardInstanceId();
        if (bHasFacingYaw && LastFacingTargetId == TargetId &&
            LastFacingSourcePosition.Equals(SourceBoard, 0.0005f) &&
            LastFacingTargetPosition.Equals(TargetBoard, 0.0005f))
        {
            return;
        }
        LastFacingTargetId = TargetId;
        LastFacingSourcePosition = SourceBoard;
        LastFacingTargetPosition = TargetBoard;
        bNewFacingRight = TargetBoard.X > SourceBoard.X ||
            (FMath::IsNearlyEqual(TargetBoard.X, SourceBoard.X, 0.01f) && bNewFacingRight);
        const ANSBoardArenaActor* Arena = CachedArena.Get();
        const FVector SourceWorld = Arena
            ? Arena->MapBoardToWorld(SourceBoard)
            : FNSBoardSpaceMapper::BoardToWorld(SourceBoard,
                FNSBoardSpaceMapper::GetPrototype25DConfig());
        const FVector TargetWorld = Arena
            ? Arena->MapBoardToWorld(TargetBoard)
            : FNSBoardSpaceMapper::BoardToWorld(TargetBoard,
                FNSBoardSpaceMapper::GetPrototype25DConfig());
        const FVector Direction = (TargetWorld - SourceWorld).GetSafeNormal2D();
        if (!Direction.IsNearlyZero()) DesiredYaw = Direction.Rotation().Yaw;
    }
    else
    {
        if (bHasFacingYaw && !LastFacingTargetId.IsValid()) return;
        LastFacingTargetId.Invalidate();
        LastFacingSourcePosition = FVector2D(Unit->GetVisualColumn(), Unit->GetVisualRow());
        LastFacingTargetPosition = FVector2D(TNumericLimits<float>::Max(),
            TNumericLimits<float>::Max());
    }
    if (!bHasFacingYaw ||
        !FMath::IsNearlyEqual(FMath::FindDeltaAngleDegrees(LastFacingYaw, DesiredYaw),
            0.0f, 0.25f))
    {
        bHasFacingYaw = true;
        LastFacingYaw = DesiredYaw;
        bFacingRight = bNewFacingRight;
        SetWorldRotation(FRotator(0.0f, DesiredYaw, 0.0f));
    }
}

FNSUnitPresentationContext
UNSPrototypePrimitiveUnitComponent::GetPresentationContext() const
{
    FNSUnitPresentationContext Context;
    const ANSBoardUnit* Unit = UnitOwner.Get();
    if (!Unit) return Context;
    Context.EntityInstanceId = PresentationEntityInstanceId;
    Context.VisualId = Unit->GetVisualId();
    Context.CardId = Unit->GetCardId();
    Context.BoardPosition = GetResolvedBoardPosition();
    Context.GridPosition = FVector2D(Unit->GetGridColumn(), Unit->GetGridRow());
    Context.TeamOrSide = Unit->GetUnitTeam() == ENSBoardUnitTeam::Player
        ? FName(TEXT("Player")) : FName(TEXT("Enemy"));
    Context.FactionId = ResolvedProfile.FactionId;
    Context.UnitType = Unit->GetUnitKind() == ENSBoardUnitKind::Soldier
        ? FName(TEXT("Soldier")) : FName(TEXT("Warrior"));
    Context.Level = Unit->GetUnitLevel();
    Context.FormationIndex = Unit->GetFormationIndex();
    Context.FormationCount = Unit->GetFormationCount();
    Context.HealthRatio = Unit->GetMaxHealth() > 0.0f
        ? Unit->GetHealth() / Unit->GetMaxHealth() : 0.0f;
    Context.ShieldRatio = Unit->GetMaxHealth() > 0.0f
        ? Unit->GetShield() / Unit->GetMaxHealth() : 0.0f;
    Context.PrimaryRole = FName(
        UNSPrototypePrimitiveProfileSubsystem::GetRoleName(ResolvedProfile.Role));
    Context.bSelected = bLastSelected;
    Context.bAlive = Unit->IsUnitAlive();
    Context.bHovered = bHovered;
    Context.bFacingRight = bFacingRight;
    return Context;
}

void UNSPrototypePrimitiveUnitComponent::SyncPresentationContext()
{
    const ANSBoardUnit* Unit = UnitOwner.Get();
    if (!bBackendEnabled || !Unit || Unit->GetVisualId().IsNone() ||
        !Unit->GetSourceCardInstanceId().IsValid())
    {
        return;
    }
    if (!PresentationEntityInstanceId.IsValid())
        PresentationEntityInstanceId = Unit->GetSourceCardInstanceId();

    UNSVisualRepresentationSubsystem* Representation = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualRepresentationSubsystem>() : nullptr;
    if (!Representation) return;
    const FNSUnitPresentationContext Context = GetPresentationContext();
    if (!bPresentationRegistrationAttempted)
    {
        bPresentationRegistrationAttempted = true;
        bPresentationRegistered = Representation->RegisterPresentation(this, Context);
        if (bPresentationRegistered)
        {
            LastPresentationContext = Context;
            bHasLastPresentationContext = true;
        }
        UpdateVisibilityState();
    }
    else if (bPresentationRegistered && (!bHasLastPresentationContext ||
        !LastPresentationContext.HasSameObservedState(Context)))
    {
        if (Representation->UpdatePresentation(this, Context))
        {
            LastPresentationContext = Context;
            bHasLastPresentationContext = true;
        }
    }
}

void UNSPrototypePrimitiveUnitComponent::HandlePresentationEvent(
    const FNSVisualGameplayEvent& Event)
{
    ++ReceivedPresentationEvents;
    if (!bBackendEnabled) return;
    switch (Event.Type)
    {
    case ENSVisualGameplayEventType::DamageReceived:
        if (Body)
            SetPieceColor(Body, Event.Context == TEXT("Critical")
                ? FLinearColor(1.0f, 0.78f, 0.12f)
                : FLinearColor(1.0f, 0.10f, 0.05f));
        if (WorldUIWidget)
            WorldUIWidget->ShowFeedback(FText::FromString(
                Event.Context == TEXT("Critical")
                    ? FString::Printf(TEXT("CRIT -%.0f"), Event.Value)
                    : FString::Printf(TEXT("-%.0f"), Event.Value)),
                Event.Context == TEXT("Critical")
                    ? FLinearColor(1.0f, 0.82f, 0.16f)
                    : FLinearColor(1.0f, 0.22f, 0.12f));
        break;
    case ENSVisualGameplayEventType::Healed:
    case ENSVisualGameplayEventType::ShieldGained:
        if (Body)
            SetPieceColor(Body, FLinearColor(0.18f, 1.0f, 0.38f));
        if (WorldUIWidget)
            WorldUIWidget->ShowFeedback(FText::FromString(FString::Printf(
                TEXT("+%.0f"), Event.Value)), FLinearColor(0.20f, 1.0f, 0.42f));
        break;
    case ENSVisualGameplayEventType::AttackStarted:
        if (RoleAccessoryA && bRoleAUsed)
            RoleAccessoryA->SetRelativeScale3D(RoleABaseScale * 1.10f);
        break;
    case ENSVisualGameplayEventType::StatusApplied:
    case ENSVisualGameplayEventType::StatusStackChanged:
        if (StatusMarker)
            SetPieceColor(StatusMarker, FLinearColor(0.72f, 0.34f, 1.0f));
        if (WorldUIWidget)
            WorldUIWidget->ShowFeedback(FText::FromString(
                Event.Context.IsEmpty() ? TEXT("STATUS") : Event.Context),
                FLinearColor(0.78f, 0.48f, 1.0f));
        UpdateObservedState();
        break;
    case ENSVisualGameplayEventType::StatusRemoved:
        if (WorldUIWidget && UnitOwner.IsValid() && UnitOwner->IsInCombat())
            WorldUIWidget->ShowFeedback(FText::FromString(TEXT("STATUS FIM")),
                FLinearColor(0.72f, 0.72f, 0.80f));
        UpdateObservedState();
        break;
    case ENSVisualGameplayEventType::DisplacementPush:
    case ENSVisualGameplayEventType::DisplacementPull:
        if (Body) SetPieceColor(Body, FLinearColor(0.20f, 0.72f, 1.0f));
        if (WorldUIWidget)
            WorldUIWidget->ShowFeedback(FText::FromString(
                Event.Type == ENSVisualGameplayEventType::DisplacementPush
                    ? TEXT("PUSH") : TEXT("PULL")),
                FLinearColor(0.28f, 0.82f, 1.0f));
        break;
    case ENSVisualGameplayEventType::ActionMissed:
        if (WorldUIWidget)
            WorldUIWidget->ShowFeedback(FText::FromString(TEXT("ERRO")),
                FLinearColor(0.82f, 0.82f, 0.86f));
        break;
    case ENSVisualGameplayEventType::Died:
        if (GetWorld())
        {
            GetWorld()->GetTimerManager().ClearTimer(FlashTimer);
            GetWorld()->GetTimerManager().ClearTimer(FeedbackTimer);
        }
        ClearFeedback();
        bLastAlive = false;
        UpdateVisibilityState();
        return;
    case ENSVisualGameplayEventType::Evolved:
        RefreshPresentation();
        return;
    case ENSVisualGameplayEventType::FacingChanged:
        bFacingRight = Event.Value >= 0.0f;
        SetRelativeRotation(FRotator(0.0f, bFacingRight ? 0.0f : 180.0f, 0.0f));
        return;
    case ENSVisualGameplayEventType::EntitySelected:
        UpdateObservedState();
        return;
    default:
        return;
    }

    if (GetWorld())
    {
        GetWorld()->GetTimerManager().SetTimer(FlashTimer, this,
            &UNSPrototypePrimitiveUnitComponent::RestoreProfileAppearance,
            0.16f, false);
        GetWorld()->GetTimerManager().SetTimer(FeedbackTimer, this,
            &UNSPrototypePrimitiveUnitComponent::ClearFeedback, 0.62f, false);
    }
}

void UNSPrototypePrimitiveUnitComponent::RestoreProfileAppearance()
{
    ApplyProfileGeometry();
}

void UNSPrototypePrimitiveUnitComponent::ApplyPersistentStatusAppearance()
{
    const ANSBoardUnit* Unit = UnitOwner.Get();
    const UNSStatusEffectComponent* Status = Unit
        ? Unit->GetStatusEffectComponent() : nullptr;
    if (!Status || !Status->IsInvisible()) return;

    // Invisibility is targetability, not death. Keep the complete primitive
    // silhouette readable while giving it one coherent spectral/cyan palette.
    const FLinearColor GhostPrimary(0.16f, 0.92f, 1.0f);
    const FLinearColor GhostSecondary(0.055f, 0.42f, 0.58f);
    const FLinearColor GhostAccent(0.66f, 1.0f, 1.0f);
    SetPieceColor(GroundBase, GhostSecondary);
    SetPieceColor(Body, GhostPrimary);
    SetPieceColor(FactionBand, GhostSecondary);
    SetPieceColor(RoleAccessoryA, GhostAccent);
    SetPieceColor(RoleAccessoryB, GhostAccent);
    SetPieceColor(RoleOrb, GhostAccent);
    SetPieceColor(IdentityAccessoryA, GhostAccent);
    SetPieceColor(IdentityAccessoryB, GhostAccent);
    SetPieceColor(StatusMarker, GhostPrimary);
}

void UNSPrototypePrimitiveUnitComponent::ClearFeedback()
{
    if (WorldUIWidget) WorldUIWidget->ClearFeedback();
}

void UNSPrototypePrimitiveUnitComponent::SetPieceColor(
    UStaticMeshComponent* Piece, const FLinearColor& Color) const
{
    if (Piece)
        Piece->SetVectorParameterValueOnMaterials(TEXT("Color"),
            FVector(Color.R, Color.G, Color.B));
}

void UNSPrototypePrimitiveUnitComponent::SetHovered(const bool bNewHovered)
{
    if (bHovered == bNewHovered) return;
    bHovered = bNewHovered;
    UpdateVisibilityState();
    SyncPresentationContext();
}

void UNSPrototypePrimitiveUnitComponent::HandleBodyCursorBegin(
    UPrimitiveComponent* TouchedComponent)
{
    SetHovered(true);
}

void UNSPrototypePrimitiveUnitComponent::HandleBodyCursorEnd(
    UPrimitiveComponent* TouchedComponent)
{
    SetHovered(false);
}

void UNSPrototypePrimitiveUnitComponent::SyncPresentationNow()
{
    RefreshPresentation();
    UpdateWorldAnchor();
    UpdateObservedState();
    UpdateFacing();
    SyncPresentationContext();
}

void UNSPrototypePrimitiveUnitComponent::ResetTransientCombatPresentation()
{
    if (GetWorld())
    {
        GetWorld()->GetTimerManager().ClearTimer(FlashTimer);
        GetWorld()->GetTimerManager().ClearTimer(FeedbackTimer);
    }
    ClearFeedback();
    RestoreProfileAppearance();
    bHasFacingYaw = false;
    LastFacingTargetId.Invalidate();
    LastActiveStatusCount = INDEX_NONE;
    UpdateObservedState();
    UpdateFacing();
    UpdateVisibilityState();
}

bool UNSPrototypePrimitiveUnitComponent::IsSelectionIndicatorVisible() const
{
    return SelectionIndicator && SelectionIndicator->IsVisible();
}

bool UNSPrototypePrimitiveUnitComponent::IsHoverIndicatorVisible() const
{
    return HoverIndicator && HoverIndicator->IsVisible();
}

bool UNSPrototypePrimitiveUnitComponent::HasCompletePrimitiveHierarchy() const
{
    return bHierarchyCreated;
}

bool UNSPrototypePrimitiveUnitComponent::IsBodyPickable() const
{
    return Body && Body->GetCollisionEnabled() == ECollisionEnabled::QueryOnly &&
        Body->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block;
}

int32 UNSPrototypePrimitiveUnitComponent::GetPresentedLevel() const
{
    return WorldUIWidget ? WorldUIWidget->GetPresentedLevel() : 0;
}

FVector2D UNSPrototypePrimitiveUnitComponent::GetResolvedBoardPosition() const
{
    const ANSBoardUnit* Unit = UnitOwner.Get();
    if (!Unit) return FVector2D::ZeroVector;
    if (Unit->GetUnitKind() != ENSBoardUnitKind::Soldier)
        return FVector2D(Unit->GetVisualColumn(), Unit->GetVisualRow());
    // VisualPosition contains the authoritative combat displacement. Replace
    // only the gameplay's circular formation term, preserving every movement,
    // push and retreat while rendering an organized primitive formation.
    const FNSBoardSpaceMappingConfig& Mapping = CachedArena.IsValid()
        ? CachedArena->GetActiveMappingConfig()
        : FNSBoardSpaceMapper::GetPrototype25DConfig();
    float SoldierRadius = 26.56f;
    if (const UGameInstance* GameInstance = GetWorld()
            ? GetWorld()->GetGameInstance() : nullptr;
        GameInstance)
    {
        if (const UNSPrototypePrimitiveProfileSubsystem* Profiles =
                GameInstance->GetSubsystem<UNSPrototypePrimitiveProfileSubsystem>())
        {
            SoldierRadius = Profiles->GetTuning().BodyRadius *
                ResolvedProfile.BodyScale.X + 3.0f;
        }
    }
    return FVector2D(Unit->GetVisualColumn(), Unit->GetVisualRow()) -
        Unit->GetGameplayFormationOffset() +
        ResolveSoldierFormationOffset(Unit->GetFormationIndex(),
            Unit->GetFormationCount(), Mapping.CellSize, SoldierRadius);
}

FVector2D UNSPrototypePrimitiveUnitComponent::ResolveSoldierFormationOffset(
    const int32 FormationIndex, const int32 FormationCount,
    const FVector2D CellSize, const float SoldierRadius)
{
    // The current balance supports one through nine base Soldiers. Keep the
    // layout deterministic and centred, then derive its physical spacing from
    // the active mapper cell and the rendered Soldier radius.
    const int32 Count = FMath::Clamp(FormationCount, 1, 9);
    const int32 Index = FMath::Clamp(FormationIndex, 0, Count - 1);
    if (Count == 1) return FVector2D::ZeroVector;

    int32 RowCount = 1;
    int32 ItemsPerRow[3] = { Count, 0, 0 };
    if (Count == 3)
    {
        RowCount = 2;
        ItemsPerRow[0] = 1;
        ItemsPerRow[1] = 2;
    }
    else if (Count >= 4 && Count <= 6)
    {
        RowCount = 2;
        ItemsPerRow[0] = Count / 2;
        ItemsPerRow[1] = Count - ItemsPerRow[0];
    }
    else if (Count == 7)
    {
        RowCount = 3;
        ItemsPerRow[0] = 2;
        ItemsPerRow[1] = 3;
        ItemsPerRow[2] = 2;
    }
    else if (Count == 8)
    {
        RowCount = 3;
        ItemsPerRow[0] = 3;
        ItemsPerRow[1] = 2;
        ItemsPerRow[2] = 3;
    }
    else if (Count == 9)
    {
        RowCount = 3;
        ItemsPerRow[0] = ItemsPerRow[1] = ItemsPerRow[2] = 3;
    }

    // Rows with different population (notably formations 3 and 5) do not
    // have their visual centroid on the geometric midpoint between rows.
    // Weight each row by its number of soldiers so every supported formation
    // remains centred on the authoritative board cell.
    float LayoutCentroidY = 0.0f;
    for (int32 CandidateRow = 0; CandidateRow < RowCount; ++CandidateRow)
    {
        const float CandidateY = static_cast<float>(CandidateRow) -
            static_cast<float>(RowCount - 1) * 0.5f;
        LayoutCentroidY += CandidateY *
            static_cast<float>(ItemsPerRow[CandidateRow]);
    }
    LayoutCentroidY /= static_cast<float>(Count);

    int32 Row = 0;
    int32 Column = Index;
    while (Row < RowCount - 1 && Column >= ItemsPerRow[Row])
    {
        Column -= ItemsPerRow[Row];
        ++Row;
    }
    const int32 ItemsInRow = ItemsPerRow[Row];
    const FVector2D LayoutPoint(
        static_cast<float>(Column) - static_cast<float>(ItemsInRow - 1) * 0.5f,
        static_cast<float>(Row) - static_cast<float>(RowCount - 1) * 0.5f -
            LayoutCentroidY);

    const FVector2D SafeCell(FMath::Max(1.0f, FMath::Abs(CellSize.X)),
        FMath::Max(1.0f, FMath::Abs(CellSize.Y)));
    const float SafeRadius = FMath::Max(0.0f, SoldierRadius);
    const float EdgePadding = FMath::Max(2.0f,
        FMath::Min(SafeCell.X, SafeCell.Y) * 0.025f);
    const float PreferredSpacing = SafeRadius * 2.0f +
        FMath::Max(2.0f, FMath::Min(SafeCell.X, SafeCell.Y) * 0.0125f);

    float MaxLayoutX = 0.0f;
    float MaxLayoutY = 0.0f;
    for (int32 CandidateRow = 0; CandidateRow < RowCount; ++CandidateRow)
    {
        MaxLayoutX = FMath::Max(MaxLayoutX,
            static_cast<float>(ItemsPerRow[CandidateRow] - 1) * 0.5f);
        MaxLayoutY = FMath::Max(MaxLayoutY,
            FMath::Abs(static_cast<float>(CandidateRow) -
                static_cast<float>(RowCount - 1) * 0.5f - LayoutCentroidY));
    }
    const float AvailableX = FMath::Max(0.0f,
        SafeCell.X * 0.5f - SafeRadius - EdgePadding);
    const float AvailableY = FMath::Max(0.0f,
        SafeCell.Y * 0.5f - SafeRadius - EdgePadding);
    float Spacing = PreferredSpacing;
    if (MaxLayoutX > UE_SMALL_NUMBER)
        Spacing = FMath::Min(Spacing, AvailableX / MaxLayoutX);
    if (MaxLayoutY > UE_SMALL_NUMBER)
        Spacing = FMath::Min(Spacing, AvailableY / MaxLayoutY);

    return FVector2D(LayoutPoint.X * Spacing / SafeCell.X,
        LayoutPoint.Y * Spacing / SafeCell.Y);
}
