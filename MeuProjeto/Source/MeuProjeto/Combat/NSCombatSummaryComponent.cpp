#include "Combat/NSCombatSummaryComponent.h"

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
        if (!IsValid(Unit) || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player ||
            Unit->GetUnitKind() != ENSBoardUnitKind::Warrior ||
            !Unit->IsRosterSystemParticipant()) continue;
        if (Unit->IsUnitAlive() && Unit->GetHealth() > 0.0f)
            ++LastSummary.SurvivingWarriors;
        FNSCombatantPerformance& Performance = LastSummary.Units.AddDefaulted_GetRef();
        Performance.InstanceId = Unit->GetSourceCardInstanceId();
        Performance.CardId = Unit->GetCardId();
        // Campo mantido no schema de resumo por compatibilidade de leitura de
        // telemetria antiga, mas a progressao NV3 nao existe mais.
        Performance.DamageDealt = Unit->GetCombatDamageDealt();
        Performance.DamageReceived = Unit->GetCombatDamageReceived();
        Performance.HealingDone = Unit->GetCombatHealingDone();
        Performance.Eliminations = Unit->GetCombatEliminations();
        if (Performance.DamageDealt > BestDamage)
        { BestDamage = Performance.DamageDealt; LastSummary.TopDamageCardId = Performance.CardId; }
        if (Performance.DamageReceived > BestAbsorption)
        { BestAbsorption = Performance.DamageReceived; LastSummary.TopAbsorptionCardId = Performance.CardId; }
        if (Performance.Eliminations > BestEliminations)
        { BestEliminations = Performance.Eliminations; LastSummary.TopEliminationsCardId = Performance.CardId; }
    }

    for (const FNSOwnedDirective& Directive : StrategicState.Directives)
        LastSummary.RelevantDirectives.AddUnique(Directive.DirectiveId);
    if (!LastSummary.RelevantDirectives.IsEmpty())
        LastSummary.TopDirectiveId = LastSummary.RelevantDirectives[0];
    LastSummary.RelevantSynergies = Coordinator->GetActiveSynergies();
}
