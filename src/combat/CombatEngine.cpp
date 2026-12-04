#include <cassert>
#include <vector>

#include <evermore/combat/ActionError.h>
#include <evermore/combat/CombatEngine.h>
#include <evermore/combat/EffectResolver.h>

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
    unit->ClearShield();
    unit->ApplyApDelta(1);

    state_.SetPhase(CombatPhase::WaitingForAction);
}

ActionError CombatEngine::SubmitAction(const CombatAction& action)
{
    if (state_.GetPhase() != CombatPhase::WaitingForAction)
    {
        return ActionError::CombatNotReady;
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

    ExecuteResolvedAction(resolvedAction);

    if (state_.FindUnit(resolvedAction.actorId)->IsIncapacitated())
    {
        turnScheduler_.SetActive(resolvedAction.actorId, false);
    }

    turnScheduler_.CompleteTurn(resolvedAction.actorId);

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

void CombatEngine::ExecuteResolvedAction(const ResolvedAction& resolvedAction)
{
    std::visit(
        [this, &resolvedAction](const auto& action)
        {
            ExecuteAction(resolvedAction, action);
        },
        resolvedAction.action);
};

void CombatEngine::ExecuteAction(const ResolvedAction& resolvedAction,
                                 const BasicAttackAction& action)
{
    const auto actorId = resolvedAction.actorId;
    CombatUnit* actor = state_.FindUnit(actorId);

    const EffectGraph& basicAttack = actor->GetBasicAttack();
    EffectContext context = {.executionId = resolvedAction.executionId,
                             .sourceId = actorId,
                             .targets = resolvedAction.targets};

    EffectResolver resolver;
    EffectExecutionResult result = resolver.Execute(state_, basicAttack, context, random_);

    if (!result.hits.empty())
    {
        const HitResult& hit = result.hits.front();

        if (state_.FindUnit(hit.targetId)->IsIncapacitated())
        {
            turnScheduler_.SetActive(hit.targetId, false);
        }

        if (hit.outcome != HitOutcome::PartialEvade)
        {
            actor->ApplyApDelta(1);
        }
    }
}

void CombatEngine::ExecuteAction(const ResolvedAction& resolvedAction, const SkillAction& action)
{
    const auto actorId = resolvedAction.actorId;
    CombatUnit* actor = state_.FindUnit(actorId);

    const SkillDefinition* skill = database_.FindSkillDefinition(action.skillId);
    assert(skill != nullptr);

    const EffectGraph& graph = skill->effects;
    EffectContext context = {.executionId = resolvedAction.executionId,
                             .sourceId = actorId,
                             .targets = resolvedAction.targets};

    assert(actor->GetAp() >= resolvedAction.apCost);
    actor->ApplyApDelta(-resolvedAction.apCost);

    EffectResolver resolver;
    EffectExecutionResult result = resolver.Execute(state_, graph, context, random_);

    for (const HitResult& hit : result.hits)
    {
        if (state_.FindUnit(hit.targetId)->IsIncapacitated())
        {
            turnScheduler_.SetActive(hit.targetId, false);
        }
    }
}

void CombatEngine::ExecuteAction(const ResolvedAction& resolvedAction, const ItemAction& action) {}

void CombatEngine::ExecuteAction(const ResolvedAction& resolvedAction, const FleeAction& action) {}
