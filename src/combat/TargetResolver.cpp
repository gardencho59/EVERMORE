#include <utility>

#include <evermore/combat/CombatState.h>
#include <evermore/combat/TargetResolver.h>
#include <evermore/combat/TargetRule.h>

TargetValidationResult TargetResolver::Validate(
    const CombatState& state,
    CombatUnitId actorId,
    const TargetRule& rule,
    std::span<const CombatUnitId> requestedTargets) const
{
    const CombatUnit* actor = state.FindUnit(actorId);
    if (!actor)
    {
        return {.error = ActionError::InvalidActor};
    }

    if (actor->IsIncapacitated())
    {
        return {.error = ActionError::ActorIncapcitated};
    }

    if (!actor->CanAct())
    {
        return {.error = ActionError::ActorCannotAct};
    }

    const std::size_t targetCount = requestedTargets.size();
    switch (rule.selection)
    {
    case TargetSelection::Single:
        if (targetCount != 1)
        {
            return {.error = ActionError::InvalidTargetCount};
        }
        break;

    case TargetSelection::Multiple:
        if (rule.minTargets <= 0 || rule.maxTargets <= 0 || rule.minTargets > rule.maxTargets
            || targetCount < rule.minTargets || targetCount > rule.maxTargets)
        {
            return {.error = ActionError::InvalidTargetCount};
        }
        break;

    case TargetSelection::All: {
        auto targets = GetValidTargets(state, actorId, rule);

        if (targets.empty())
        {
            return {.error = ActionError::InvalidTarget};
        }

        return {.resolvedTargets = std::move(targets)};
    }
    }

    for (const auto& targetId : requestedTargets)
    {
        const CombatUnit* target = state.FindUnit(targetId);

        if (!target)
        {
            return {.error = ActionError::InvalidTarget};
        }

        const auto error = ValidateTarget(*actor, *target, rule);
        if (error != ActionError::None)
        {
            return {.error = error};
        }
    }

    for (std::size_t i = 0; i < targetCount; ++i)
    {
        for (std::size_t j = i + 1; j < targetCount; ++j)
        {
            if (requestedTargets[i] == requestedTargets[j])
            {
                return {.error = ActionError::InvalidTarget};
            }
        }
    }

    return {.resolvedTargets = {requestedTargets.begin(), requestedTargets.end()}};
}

std::vector<CombatUnitId> TargetResolver::GetValidTargets(const CombatState& state,
                                                          CombatUnitId actorId,
                                                          const TargetRule& rule) const
{
    std::vector<CombatUnitId> validTargets;

    const CombatUnit* actor = state.FindUnit(actorId);
    if (!actor || !actor->CanAct())
    {
        return validTargets;
    }

    for (const auto& target : state.GetAllUnits())
    {
        const auto error = ValidateTarget(*actor, target, rule);
        if (error == ActionError::None)
        {
            validTargets.push_back(target.GetId());
        }
    }

    return validTargets;
}

ActionError TargetResolver::ValidateTarget(const CombatUnit& actor,
                                           const CombatUnit& target,
                                           const TargetRule& rule) const
{
    switch (rule.team)
    {
    case TargetTeam::Self: {
        if (actor.GetId() != target.GetId())
        {
            return ActionError::InvalidTargetTeam;
        }
        break;
    }
    case TargetTeam::Ally: {
        if (actor.GetTeam() != target.GetTeam())
        {
            return ActionError::InvalidTargetTeam;
        }
        break;
    }
    case TargetTeam::Enemy: {
        if (actor.GetTeam() == target.GetTeam())
        {
            return ActionError::InvalidTargetTeam;
        }
        break;
    }
    }

    if (rule.lifeState == TargetLifeState::Incapacitated && !target.IsIncapacitated())
    {
        return ActionError::InvalidTarget;
    }

    if (rule.lifeState == TargetLifeState::Alive && target.IsIncapacitated())
    {
        return ActionError::InvalidTarget;
    }

    return ActionError::None;
}
