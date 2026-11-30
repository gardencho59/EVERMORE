#include <vector>

#include <evermore/combat/ActionResolver.h>
#include <evermore/combat/CombatAction.h>
#include <evermore/combat/CombatState.h>
#include <evermore/combat/TargetResolver.h>
#include <evermore/data/GameDatabase.h>

namespace
{
ActionPrepareResult ValidateAction(const CombatState& state,
                                   const GameDatabase&,
                                   const CombatUnit& actor,
                                   const BasicAttackAction& action)
{
    const TargetRule rule{
        .team = TargetTeam::Enemy,
        .selection = TargetSelection::Single,
        .lifeState = TargetLifeState::Alive,
    };
    const std::vector<CombatUnitId> targets{action.targetId};

    const TargetResolver resolver;
    auto targetResult = resolver.Validate(state, actor.GetId(), rule, targets);

    if (!targetResult.IsValid())
    {
        return {.error = targetResult.error};
    }

    return {
        .resolvedTargets = std::move(targetResult.resolvedTargets),
        .apCost = 0,
    };
}

ActionPrepareResult ValidateAction(const CombatState& state,
                                   const GameDatabase& database,
                                   const CombatUnit& actor,
                                   const SkillAction& action)
{
    const auto* definition = database.FindSkillDefinition(action.skillId);
    if (definition == nullptr)
    {
        return {.error = ActionError::InvalidSkill};
    }

    if (!actor.HasEquippedSkill(action.skillId))
    {
        return {.error = ActionError::SkillNotEquipped};
    }

    if (actor.GetAp() < definition->apCost)
    {
        return {.error = ActionError::InsufficientAP};
    }

    const TargetResolver resolver;
    auto targetResult = resolver.Validate(state, actor.GetId(), definition->rule, action.targetIds);

    if (!targetResult.IsValid())
    {
        return {.error = targetResult.error};
    }

    return {
        .resolvedTargets = std::move(targetResult.resolvedTargets),
        .apCost = definition->apCost,
    };
}

ActionPrepareResult ValidateAction(const CombatState& state,
                                   const GameDatabase& database,
                                   const CombatUnit& actor,
                                   const ItemAction& action)
{
    return {.error = ActionError::ItemUnavailable};
}

ActionPrepareResult ValidateAction(const CombatState& state,
                                   const GameDatabase& database,
                                   const CombatUnit& actor,
                                   const FleeAction& action)
{
    return {.error = ActionError::UnsupportedAction};
}
} // namespace

ActionValidationResult ActionResolver::Validate(const CombatState& state,
                                                const GameDatabase& database,
                                                const CombatAction& action) const
{
    return {.error = Prepare(state, database, action).error};
}

ActionPrepareResult ActionResolver::Prepare(const CombatState& state,
                                            const GameDatabase& database,
                                            const CombatAction& action) const
{
    CombatPhase phase = state.GetPhase();
    if (phase == CombatPhase::Initializing || phase == CombatPhase::WaitForTurn
        || phase == CombatPhase::ResolvingAction || phase == CombatPhase::Finished)
    {
        return {.error = ActionError::CombatNotReady};
    }

    const CombatUnitId actorId = action.actorId;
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

    return std::visit(
        [&](const auto& command) -> ActionPrepareResult
        {
            return ValidateAction(state, database, *actor, command);
        },
        action.data);
}
