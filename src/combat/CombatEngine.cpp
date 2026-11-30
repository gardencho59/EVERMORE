#include <vector>

#include <evermore/combat/ActionError.h>
#include <evermore/combat/CombatEngine.h>
#include <evermore/combat/DamageResolver.h>

CombatEngine::CombatEngine(std::vector<CombatUnit> units,
                           const GameDatabase& database,
                           const Random& random,
                           TeamId playerTeam)
    : state_(std::move(units)), database_(database), random_(random), playerTeam_(playerTeam)
{
}

void CombatEngine::InitializeCombat()
{
    if (state_.GetPhase() != CombatPhase::Initializing)
    {
        return;
    }

    outcome_ = CheckCombatOutcome();

    if (outcome_ != CombatOutcome::Ongoing)
    {
        state_.SetPhase(CombatPhase::Finished);
        return;
    }

    turnScheduler_ = {};

    std::vector<TurnScheduleEntry> entries;
    const auto units = state_.GetAllUnits();
    entries.reserve(units.size());

    for (const auto& unit : units)
    {
        entries.push_back(
            TurnScheduleEntry{.unitId = unit.GetId(),
                              .effectiveSpeed = static_cast<int>(unit.GetCombatStats().speed),
                              .active = !unit.IsIncapacitated()});
    }

    turnScheduler_.Initialize(entries);
    state_.SetPhase(CombatPhase::WaitForTurn);
}

void CombatEngine::BeginNextTurn()
{
    if (state_.GetPhase() != CombatPhase::WaitForTurn)
    {
        return;
    }

    const auto unitId = turnScheduler_.BeginNextTurn();
    if (!unitId.has_value())
    {
        return;
    }

    CombatUnit* unit = state_.FindUnit(*unitId);
    if (!unit)
    {
        return;
    }
    unit->ApplyApDelta(1);

    state_.SetPhase(CombatPhase::WaitingForAction);
}

ActionError CombatEngine::SubmitAction(const CombatAction& action)
{
    if (state_.GetPhase() != CombatPhase::WaitingForAction)
    {
        return ActionError::CombatNotReady;
    }

    // M1 only supports BasicAttackAction
    if (!std::holds_alternative<BasicAttackAction>(action.data))
    {
        return ActionError::UnsupportedAction;
    }

    const auto unitId = turnScheduler_.GetActiveTurn();
    if (!unitId.has_value())
    {
        return ActionError::CombatNotReady;
    }
    if (action.actorId != *unitId)
    {
        return ActionError::NotActorsTurn;
    }

    const auto actionResult = actionResolver_.Prepare(state_, database_, action);
    if (!actionResult.IsValid())
    {
        return actionResult.error;
    }

    ActionExecutionId executionId{nextActionExecutionId_};
    nextActionExecutionId_++;

    ResolvedAction resolvedAction{.executionId = executionId,
                                  .actorId = action.actorId,
                                  .action = action.data,
                                  .targets = actionResult.resolvedTargets,
                                  .apCost = actionResult.apCost};
    CommitAction(resolvedAction);

    return ActionError::None;
}

CombatPhase CombatEngine::GetPhase() const
{
    return state_.GetPhase();
}

CombatOutcome CombatEngine::GetCombatOutcome() const
{
    return outcome_;
}

int CombatEngine::GetUnitAp(const CombatUnitId id) const
{
    return state_.FindUnit(id)->GetAp();
}

std::optional<CombatUnitId> CombatEngine::GetActiveUnitId() const
{
    return turnScheduler_.GetActiveTurn();
}

void CombatEngine::CommitAction(ResolvedAction& resolvedAction)
{
    state_.SetPhase(CombatPhase::ResolvingAction);

    const DamageResolver damageResolver;

    const auto actorId = resolvedAction.actorId;
    CombatUnit* actor = state_.FindUnit(actorId);

    for (CombatUnitId targetId : resolvedAction.targets)
    {
        CombatUnit* target = state_.FindUnit(targetId);

        const std::array components{
            DamageComponent{.type = DamageType::Physical, .powerMultiplier = 1.0},
        };
        const DamageRequest request{.components = components};

        const DamageRoll roll = damageResolver.Calculate(
            actor->GetCombatStats(), target->GetCombatStats(), request, random_);
        const DamageApplied applied = damageResolver.Apply(*target, roll);

        if (applied.targetIncapacitated)
        {
            turnScheduler_.SetActive(targetId, false);
        }

        if (roll.outcome != HitOutcome::PartialEvade)
        {
            actor->ApplyApDelta(1);
        }

        if (actor->IsIncapacitated())
        {
            turnScheduler_.SetActive(actorId, false);
        }
    }

    turnScheduler_.CompleteTurn(actorId);
    outcome_ = CheckCombatOutcome();

    switch (outcome_)
    {
    case CombatOutcome::Ongoing:
        state_.SetPhase(CombatPhase::WaitForTurn);
        return;
    case CombatOutcome::Victory:
        state_.SetPhase(CombatPhase::Finished);
        return;
    case CombatOutcome::Defeat:
        state_.SetPhase(CombatPhase::Finished);
        return;
    case CombatOutcome::Draw:
        state_.SetPhase(CombatPhase::Finished);
        return;
    }

    return;
}

CombatOutcome CombatEngine::CheckCombatOutcome() const
{
    bool playerAlive = false;
    bool enemyAlive = false;

    const auto allUnits = state_.GetAllUnits();

    for (const CombatUnit& unit : allUnits)
    {
        if (unit.IsIncapacitated())
        {
            continue;
        }

        if (unit.GetTeam() == playerTeam_)
        {
            playerAlive = true;
        }
        else
        {
            enemyAlive = true;
        }
    }

    if (playerAlive && enemyAlive)
    {
        return CombatOutcome::Ongoing;
    }
    if (playerAlive)
    {
        return CombatOutcome::Victory;
    }
    if (enemyAlive)
    {
        return CombatOutcome::Defeat;
    }

    return CombatOutcome::Draw;
}