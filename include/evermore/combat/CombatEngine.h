#pragma once

#include <vector>

#include <evermore/combat/ActionResolver.h>
#include <evermore/combat/CombatAction.h>
#include <evermore/combat/CombatState.h>
#include <evermore/combat/CombatUnit.h>
#include <evermore/combat/TurnScheduler.h>
#include <evermore/core/Random.h>
#include <evermore/core/StrongId.h>
#include <evermore/data/GameDatabase.h>

struct ResolvedAction
{
    ActionExecutionId executionId;
    CombatUnitId actorId;
    ActionData action;
    std::vector<CombatUnitId> targets;

    int apCost = 0;
};

enum class CombatOutcome
{
    Ongoing,
    Victory,
    Defeat,
    Draw
};

class CombatEngine
{
public:
    explicit CombatEngine(std::vector<CombatUnit> units,
                          const GameDatabase& database,
                          const Random& random,
                          TeamId playerTeam);

    void InitializeCombat();

    void BeginNextTurn();

    ActionError SubmitAction(const CombatAction& action);

    CombatPhase GetPhase() const;
    CombatOutcome GetCombatOutcome() const;
    int GetUnitAp(const CombatUnitId id) const;
    std::optional<CombatUnitId> GetActiveUnitId() const;

private:
    void CommitAction(ResolvedAction& resolvedAction);
    CombatOutcome CheckCombatOutcome() const;

    void ExecuteResolvedAction(const ResolvedAction& resolvedAction);

    void ExecuteAction(const ResolvedAction& resolvedAction, const BasicAttackAction& action);
    void ExecuteAction(const ResolvedAction& resolvedAction, const SkillAction& action);
    void ExecuteAction(const ResolvedAction& resolvedAction, const ItemAction& action);
    void ExecuteAction(const ResolvedAction& resolvedAction, const FleeAction& action);

    CombatState state_;
    TurnScheduler turnScheduler_;
    ActionResolver actionResolver_;
    GameDatabase database_;
    Random random_;

    ActionExecutionId::value_type nextActionExecutionId_ = 1;
    TeamId playerTeam_;

    CombatOutcome outcome_ = CombatOutcome::Ongoing;

    // EffectResolver effectResolver_;
    // StatusSystem statusSystem_;
    // EventQueue eventQueue_;
};