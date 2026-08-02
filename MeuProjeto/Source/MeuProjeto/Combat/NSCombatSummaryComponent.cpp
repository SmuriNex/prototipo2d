#include "Combat/NSCombatSummaryComponent.h"

#include "Board/NSBoardField.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Units/NSBoardUnit.h"

void UNSCombatSummaryComponent::BuildSummary(
    const UNSCombatCoordinatorComponent* Coordinator,
    const FNSPlayerStrategicState& StrategicState, const int32 Round,
    const bool bPlayerWon, const int32 HealthDamage)
{
    LastSummary = FNSCombatSummary();
    LastSummary.Round = Round;
    LastSummary.bPlayerWon = bPlayerWon;
    LastSummary.HealthDamage = HealthDamage;
    if (!Coordinator) return;

    float BestDamage = -1.0f;
    float BestAbsorption = -1.0f;
    int32 BestEliminations = -1;
    TArray<ANSBoardUnit*> Units;
    Coordinator->GetUnits(Units);
    for (const ANSBoardUnit* Unit : Units)
    {
        if (!Unit || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player ||
            Unit->GetUnitKind() != ENSBoardUnitKind::Warrior) continue;
        FNSCombatantPerformance& Performance = LastSummary.Units.AddDefaulted_GetRef();
        Performance.InstanceId = Unit->GetSourceCardInstanceId();
        Performance.CardId = Unit->GetCardId();
        Performance.SpecializationId = Unit->GetSpecializationId();
        Performance.DamageDealt = Unit->GetCombatDamageDealt();
        Performance.DamageReceived = Unit->GetCombatDamageReceived();
        Performance.HealingDone = Unit->GetCombatHealingDone();
        Performance.Eliminations = Unit->GetCombatEliminations();
        Performance.bChampion = Unit->IsChampion();
        if (Performance.DamageDealt > BestDamage)
        { BestDamage = Performance.DamageDealt; LastSummary.TopDamageCardId = Performance.CardId; }
        if (Performance.DamageReceived > BestAbsorption)
        { BestAbsorption = Performance.DamageReceived; LastSummary.TopAbsorptionCardId = Performance.CardId; }
        if (Performance.Eliminations > BestEliminations)
        { BestEliminations = Performance.Eliminations; LastSummary.TopEliminationsCardId = Performance.CardId; }
        if (Performance.bChampion) LastSummary.ChampionCardId = Performance.CardId;
    }

    float BestFieldDamage = -1.0f;
    TArray<ANSBoardField*> Fields;
    Coordinator->GetFields(Fields);
    for (const ANSBoardField* Field : Fields)
    {
        if (!Field || Field->GetOwningTeam() != ENSBoardUnitTeam::Player) continue;
        LastSummary.FieldDamage += Field->GetCombatDamageDealt();
        if (Field->GetCombatDamageDealt() > BestFieldDamage)
        { BestFieldDamage = Field->GetCombatDamageDealt(); LastSummary.BestFieldCardId = Field->GetCardId(); }
    }
    for (const FNSOwnedDirective& Directive : StrategicState.Directives)
        LastSummary.RelevantDirectives.AddUnique(Directive.DirectiveId);
    if (!LastSummary.RelevantDirectives.IsEmpty())
        LastSummary.TopDirectiveId = LastSummary.RelevantDirectives[0];
    LastSummary.RelevantSynergies = Coordinator->GetActiveSynergies();
}
