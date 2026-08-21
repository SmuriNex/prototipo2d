#include "Visual/NSBoardUnitVisualComponent.h"

#include "Core/NSMatchGameState.h"
#include "Units/NSBoardUnit.h"
#include "Visual/NSUnitVisualWidget.h"
#include "Visual/NSVisualCatalogSubsystem.h"
#include "Visual/NSBoardArenaActor.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Visual/NSVisualEffectSubsystem.h"
#include "Board/NSBoardPlayerController.h"
#include "Components/SceneComponent.h"

UNSBoardUnitVisualComponent::UNSBoardUnitVisualComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    SetWidgetSpace(EWidgetSpace::Screen);
    SetInitialSharedLayerName(TEXT("BoardUnits"));
    SetInitialLayerZOrder(20);
    SetDrawSize(FIntPoint(160, 190));
    SetPivot(FVector2D(0.5f, 0.78f));
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetGenerateOverlapEvents(false);
    SetVisibility(true);
}

void UNSBoardUnitVisualComponent::BeginPlay()
{
    Super::BeginPlay();
    UnitOwner = Cast<ANSBoardUnit>(GetOwner());
    UnitWidget = CreateWidget<UNSUnitVisualWidget>(GetWorld(), UNSUnitVisualWidget::StaticClass());
    if (UnitWidget)
    {
        SetWidget(UnitWidget);
        RefreshDefinition();
    }
    if (UnitOwner.IsValid())
    {
        LastLogicalPosition = FVector2D(UnitOwner->GetVisualColumn(), UnitOwner->GetVisualRow());
    }
    UpdateWorldAnchor();
}

void UNSBoardUnitVisualComponent::TickComponent(const float DeltaTime, const ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    ANSBoardUnit* Unit = UnitOwner.Get();
    if (!Unit || !UnitWidget) return;

    UpdateWorldAnchor();
    if (LastVisualId != Unit->GetVisualId() || LastLevel != Unit->GetUnitLevel())
    {
        RefreshDefinition();
    }

    const float HealthRatio = Unit->GetMaxHealth() > 0.0f
        ? Unit->GetHealth() / Unit->GetMaxHealth() : 0.0f;
    const float ShieldRatio = Unit->GetMaxHealth() > 0.0f
        ? Unit->GetShield() / Unit->GetMaxHealth() : 0.0f;
    UnitWidget->SetVitals(HealthRatio, ShieldRatio);
    UnitWidget->SetStatuses(Unit->IsRooted(), Unit->IsSlowed(),
        Unit->GetTemporaryBuffRemaining() > 0.0f, Unit->GetActiveSynergyCount());

    const ANSMatchGameState* MatchState = GetWorld()->GetGameState<ANSMatchGameState>();
    const bool bCombatPhase = MatchState &&
        MatchState->GetMatchPhase() == ENSMatchPhase::Combat;
    if (bWasCombatPhase && !bCombatPhase &&
        Unit->GetUnitTeam() == ENSBoardUnitTeam::Player)
    {
        bFacingRight = true;
        UnitWidget->SetFacingRight(true);
        if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
        {
            FNSVisualGameplayEvent Event;
            Event.Type = ENSVisualGameplayEventType::FacingChanged;
            Event.EntityInstanceId = Unit->GetSourceCardInstanceId();
            Event.VisualId = Unit->GetVisualId();
            Event.BoardPosition = FVector2D(Unit->GetVisualColumn(), Unit->GetVisualRow());
            Event.Value = 1.0f;
            Event.Context = TEXT("CombatEndedFacingReset");
            Effects->EmitGameplayEvent(Event);
        }
    }
    bWasCombatPhase = bCombatPhase;

    const FVector2D Current(Unit->GetVisualColumn(), Unit->GetVisualRow());
    const FVector2D Movement = Current - LastLogicalPosition;
    const bool bHasForcedAnimation = ForcedAnimationRemaining > 0.0f;
    const ENSVisualAnimation Animation = ResolveAnimationState(Unit->IsUnitAlive(),
        Movement.SizeSquared(), ForcedAnimationRemaining, ForcedAnimation);
    if (bHasForcedAnimation)
    {
        ForcedAnimationRemaining = FMath::Max(0.0f, ForcedAnimationRemaining - DeltaTime);
    }
    if (Unit->IsUnitAlive() && !bHasForcedAnimation)
    {
        const bool bMoving = Movement.SizeSquared() > FMath::Square(0.002f);
        const float TargetColumn = Unit->GetFacingTargetColumn();
        const bool bNewFacingRight = ResolveFacingRightForPhase(bCombatPhase,
            Unit->GetUnitTeam() == ENSBoardUnitTeam::Player,
            Current.X, TargetColumn, Movement.X, bFacingRight);
        if (bNewFacingRight != bFacingRight)
        {
            bFacingRight = bNewFacingRight;
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
            {
                FNSVisualGameplayEvent Event;
                Event.Type = ENSVisualGameplayEventType::FacingChanged;
                Event.EntityInstanceId = Unit->GetSourceCardInstanceId();
                Event.VisualId = Unit->GetVisualId();
                Event.BoardPosition = Current;
                Event.Value = bFacingRight ? 1.0f : -1.0f;
                Effects->EmitGameplayEvent(Event);
            }
        }
        UnitWidget->SetFacingRight(bFacingRight);
        if (bMoving && !bWasMoving)
        {
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
            {
                FNSVisualGameplayEvent Event;
                Event.Type = ENSVisualGameplayEventType::WalkStarted;
                Event.EntityInstanceId = Unit->GetSourceCardInstanceId();
                Event.VisualId = Unit->GetVisualId();
                Event.BoardPosition = Current;
                Effects->EmitGameplayEvent(Event);
            }
        }
        bWasMoving = bMoving;
        LastLogicalPosition = Current;
    }
    UnitWidget->SetAnimation(Animation, DeltaTime);
    if (const ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(
        GetWorld()->GetFirstPlayerController()); Controller && Controller->IsSpriteArtifactDebugEnabled())
    {
        UnitWidget->SetSpriteArtifactDebugVisibility(Controller->DebugShowsBody(),
            Controller->DebugShowsBars(), Controller->DebugShowsIcons());
    }
}

ENSVisualAnimation UNSBoardUnitVisualComponent::ResolveAnimationState(const bool bAlive,
    const float MovementDistanceSquared, const float InForcedAnimationRemaining,
    const ENSVisualAnimation InForcedAnimation)
{
    if (!bAlive) return ENSVisualAnimation::Death;
    if (InForcedAnimationRemaining > 0.0f) return InForcedAnimation;
    return MovementDistanceSquared > FMath::Square(0.002f)
        ? ENSVisualAnimation::Walk : ENSVisualAnimation::Idle;
}

float UNSBoardUnitVisualComponent::ResolveDeterministicPhaseOffset(const uint32 StableSeed)
{
    return static_cast<float>(GetTypeHash(StableSeed) % 997) / 997.0f;
}

bool UNSBoardUnitVisualComponent::ResolveFacingRight(const float CurrentColumn,
    const float TargetColumn, const float MovementDeltaX, const bool bLastFacingRight)
{
    constexpr float Tolerance = 0.015f;
    if (FMath::IsFinite(TargetColumn) && FMath::Abs(TargetColumn - CurrentColumn) > Tolerance)
        return TargetColumn > CurrentColumn;
    if (FMath::Abs(MovementDeltaX) > Tolerance) return MovementDeltaX > 0.0f;
    return bLastFacingRight;
}

bool UNSBoardUnitVisualComponent::ResolveFacingRightForPhase(const bool bCombatPhase,
    const bool bPlayerUnit, const float CurrentColumn, const float TargetColumn,
    const float MovementDeltaX, const bool bLastFacingRight)
{
    if (!bCombatPhase && bPlayerUnit) return true;
    return ResolveFacingRight(CurrentColumn, TargetColumn, MovementDeltaX, bLastFacingRight);
}

void UNSBoardUnitVisualComponent::RefreshDefinition()
{
    ANSBoardUnit* Unit = UnitOwner.Get();
    if (!Unit || !UnitWidget || !GetWorld() || !GetWorld()->GetGameInstance()) return;
    // SpawnActor chama BeginPlay antes de InitializeUnit; aguarde o VisualId definitivo
    // para não piscar o fallback magenta no primeiro frame.
    if (Unit->GetVisualId().IsNone()) return;
    const UNSVisualCatalogSubsystem* Catalog =
        GetWorld()->GetGameInstance()->GetSubsystem<UNSVisualCatalogSubsystem>();
    if (!Catalog) return;
    // A carta, o fantasma e a inspecao nascem do retrato canÃ´nico, que por
    // contrato Ã© a pose Idle_0 da identidade resolvida. O tabuleiro tambÃ©m
    // precisa iniciar dessa mesma regiÃ£o: GetUnitVisual pode apontar para um
    // atlas estÃ¡tico legado durante um frame antes da animaÃ§Ã£o assumir.
    // Isso era visÃ­vel como uma troca de personagem no deploy.
    const FNSVisualRegion& SpawnRegion = Catalog->GetPortraitVisual(Unit->GetVisualId(),
        ResolveTheme(), Unit->GetVariant());
    const FNSUnitAnimationSet& AnimationSet = Catalog->GetUnitAnimation(Unit->GetVisualId(),
        ResolveTheme(), Unit->GetVariant());
    const FNSVisualPresentationProfile& Presentation = Catalog->GetPresentationProfile(
        Unit->GetVisualId(), ResolveTheme(), Unit->GetVariant());
    UnitWidget->Configure(SpawnRegion, AnimationSet,
        Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy,
        RoleToText(Unit->GetCombatRole()), Unit->GetUnitLevel(),
        Unit->GetUnitKind() == ENSBoardUnitKind::Soldier,
        ResolveDeterministicPhaseOffset(static_cast<uint32>(Unit->GetUniqueID())),
        Presentation);
    if (LastLevel == INDEX_NONE)
    {
        bFacingRight = Unit->GetUnitTeam() == ENSBoardUnitTeam::Player;
        UnitWidget->SetFacingRight(bFacingRight);
    }
    LastVisualId = Unit->GetVisualId();
    LastLevel = Unit->GetUnitLevel();
}

void UNSBoardUnitVisualComponent::NotifyDamage(const float Amount, const bool bCritical)
{
    if (UnitWidget)
    {
        const FString DamageLabel = bCritical
            ? FString::Printf(TEXT("CRÍTICO -%.0f"), Amount)
            : FString::Printf(TEXT("-%.0f"), Amount);
        UnitWidget->ShowFloatingText(FText::FromString(DamageLabel),
            bCritical ? FLinearColor(1.0f, 0.72f, 0.10f) : FLinearColor(1.0f, 0.22f, 0.16f),
            bCritical);
    }
    ForcedAnimation = ENSVisualAnimation::Hit;
    ForcedAnimationRemaining = 0.22f;
}

void UNSBoardUnitVisualComponent::NotifyHeal(const float Amount)
{
    if (UnitWidget)
    {
        UnitWidget->ShowFloatingText(FText::FromString(FString::Printf(TEXT("+%.0f"), Amount)),
            FLinearColor(0.24f, 1.0f, 0.42f));
    }
}

void UNSBoardUnitVisualComponent::NotifyAttack()
{
    ForcedAnimation = ENSVisualAnimation::Attack;
    ForcedAnimationRemaining = 0.28f;
}

void UNSBoardUnitVisualComponent::NotifyDeath()
{
    ForcedAnimation = ENSVisualAnimation::Death;
    ForcedAnimationRemaining = 5.0f;
}

void UNSBoardUnitVisualComponent::NotifyBaseUpgrade()
{
    if (UnitWidget)
    {
        UnitWidget->ShowFloatingText(NSLOCTEXT("NSVisual", "BaseUpgrade", "BASE ▲"),
            FLinearColor(1.0f, 0.78f, 0.18f));
    }
}

UNSUnitVisualWidget* UNSBoardUnitVisualComponent::TakePresentationWidget()
{
    if (UnitWidget && !bPresentationDetached)
    {
        SetWidget(nullptr);
        bPresentationDetached = true;
    }
    return UnitWidget;
}

ENSDeckTheme UNSBoardUnitVisualComponent::ResolveTheme() const
{
    if (const UWorld* World = GetWorld())
    {
        if (const ANSMatchGameState* State = World->GetGameState<ANSMatchGameState>())
        {
            return State->GetSelectedDeck();
        }
    }
    return ENSDeckTheme::LandsOfPharaoh;
}

FText UNSBoardUnitVisualComponent::RoleToText(const ENSCombatRole Role)
{
    switch (Role)
    {
    case ENSCombatRole::Tank: return NSLOCTEXT("NSVisual", "RoleTank", "TANQUE");
    case ENSCombatRole::Assassin: return NSLOCTEXT("NSVisual", "RoleAssassin", "ASSASSINO");
    case ENSCombatRole::Ranged: return NSLOCTEXT("NSVisual", "RoleRanged", "DISTÂNCIA");
    case ENSCombatRole::Bruiser: return NSLOCTEXT("NSVisual", "RoleBruiser", "LUTADOR");
    case ENSCombatRole::Support: return NSLOCTEXT("NSVisual", "RoleSupport", "SUPORTE");
    case ENSCombatRole::Disruptor: return NSLOCTEXT("NSVisual", "RoleDisruptor", "CONTROLE");
    case ENSCombatRole::AntiTank: return NSLOCTEXT("NSVisual", "RoleAntiTank", "ANTI-TANQUE");
    default: return NSLOCTEXT("NSVisual", "RoleSoldier", "SOLDADO");
    }
}

void UNSBoardUnitVisualComponent::UpdateWorldAnchor()
{
    ANSBoardUnit* Unit = UnitOwner.Get();
    if (!Unit) return;
    Unit->SetActorLocation(ANSBoardArenaActor::BoardToWorld(
        Unit->GetVisualColumn(), Unit->GetVisualRow()));
}

void UNSBoardUnitVisualComponent::LogSpriteArtifactDiagnostics(const TCHAR* Stage) const
{
    UE_LOG(LogTemp, Display, TEXT("SPRITE_ARTIFACT_ENTITY: Stage=%s %s"),
        Stage, *BuildSpriteArtifactDiagnostic());
}

void UNSBoardUnitVisualComponent::ForceFacingForArtifactTest(const bool bRight)
{
    bFacingRight = bRight;
    if (UnitWidget) UnitWidget->SetFacingRight(bRight);
    UE_LOG(LogTemp, Display, TEXT("SPRITE_ARTIFACT_FACING_FORCED: Owner=%s Direction=%s"),
        GetOwner() ? *GetOwner()->GetName() : TEXT("None"),
        bRight ? TEXT("Right") : TEXT("Left"));
}

FString UNSBoardUnitVisualComponent::BuildSpriteArtifactDiagnostic() const
{
    const ANSBoardUnit* Unit = UnitOwner.Get();
    if (!Unit || !UnitWidget) return TEXT("Owner=None Visual=Unavailable");
    TArray<UNSBoardUnitVisualComponent*> VisualComponents;
    Unit->GetComponents<UNSBoardUnitVisualComponent>(VisualComponents);
    int32 VisibleComponents = 0;
    for (const UNSBoardUnitVisualComponent* Component : VisualComponents)
        VisibleComponents += Component && Component->IsVisible();
    const UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr;
    return FString::Printf(
        TEXT("Owner=%s VisualId=%s VisualComponents=%d VisibleVisualComponents=%d ActorChildren=%d EffectsActive=%d %s"),
        *Unit->GetName(), *Unit->GetVisualId().ToString(), VisualComponents.Num(),
        VisibleComponents, Unit->Children.Num(), Effects
            ? const_cast<UNSVisualEffectSubsystem*>(Effects)->GetActiveEffectCount() : 0,
        *UnitWidget->BuildSpriteArtifactDiagnostic());
}
