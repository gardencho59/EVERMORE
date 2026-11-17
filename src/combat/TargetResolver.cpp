#include <evermore/combat/TargetResolver.h>

TargetValidationResult TargetResolver::Validate(
    const CombatState& state,
    CombatUnitId actorId,
    const TargetRule& rule,
    std::span<const CombatUnitId> requestedTargets) const
{
    TargetValidationResult result;

    const CombatUnit* actor = state.FindUnit(actorId);
    if (!actor)
    {
        result.error = ActionError::InvalidActor;
        return result;
    }

    if (actor->IsIncapacitated())
    {
        result.error = ActionError::ActorIncapcitated;
        return result;
    }

    if (!actor->CanAct())
    {
        result.error = ActionError::ActorCannotAct;
        return result;
    }

    const std::size_t targetCount = requestedTargets.size();
    switch (rule.selection)
    {
    case TargetSelection::Single:
        if (targetCount != 1)
        {
            result.error = ActionError::InvalidTargetCount;
            return result;
        }
        break;

    case TargetSelection::Multiple:
        if (rule.minTargets <= 0 || rule.maxTargets <= 0 || rule.minTargets > rule.maxTargets
            || targetCount < rule.minTargets || targetCount > rule.maxTargets)
        {
            result.error = ActionError::InvalidTargetCount;
            return result;
        }
        break;

    case TargetSelection::All:
        result.resolvedTargets = GetValidTargets(state, actorId, rule);

        if (result.resolvedTargets.empty())
        {
            result.error = ActionError::InvalidTarget;
        }

        return result;
    }

    for (const auto& targetId : requestedTargets)
    {
        const CombatUnit* target = state.FindUnit(targetId);

        if (!target)
        {
            result.error = ActionError::InvalidTarget;
            return result;
        }

        const auto error = ValidateTarget(*actor, *target, rule);
        if (error != ActionError::None)
        {
            result.error = error;
            return result;
        }
    }

    for (std::size_t i = 0; i < targetCount; ++i)
    {
        for (std::size_t j = i + 1; j < targetCount; ++j)
        {
            if (requestedTargets[i] == requestedTargets[j])
            {
                result.error = ActionError::InvalidTarget;
                return result;
            }
        }
    }

    result.resolvedTargets.assign(requestedTargets.begin(), requestedTargets.end());
    return result;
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
