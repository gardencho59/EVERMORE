#include <variant>
#include <vector>

#include <evermore/combat/CombatState.h>
#include <evermore/combat/DamageResolver.h>
#include <evermore/combat/EffectResolver.h>
#include <evermore/combat/EffectSpec.h>

namespace
{
const HitResult ApplyEffect(CombatUnit& actor,
                            CombatUnit& target,
                            const DamageEffect& effect,
                            Random& random)
{
    DamageResolver resolver;

    DamageRequest request = {.components = effect.components, .canCritical = true};

    DamageRoll roll =
        resolver.Calculate(actor.GetCombatStats(), target.GetCombatStats(), request, random);
    DamageApplied applied = resolver.Apply(target, roll);

    return {.targetId = target.GetId(),
            .requestedDamage = roll.calculatedDamage,
            .actualHpDamage = applied.actualHpDamage,
            .outcome = roll.outcome};
}
}; // namespace

EffectExecutionResult EffectResolver::Execute(CombatState& state,
                                              const EffectGraph& graph,
                                              const EffectContext& context,
                                              Random& random)
{
    EffectExecutionResult executionResult;

    for (const auto rootId : graph.roots)
    {
        const EffectSpec& node = graph.nodes.at(rootId);

        std::vector<CombatUnitId> targets = GetEffectTarget(state, node, context, random);

        EffectContext effectContext{
            .executionId = context.executionId,
            .sourceId = context.sourceId,
            .targets = targets,
            .isCounterAttack = false,
        };

        for (const auto targetId : targets)
        {
            CombatUnit* target = state.FindUnit(targetId);

            if (target->IsIncapacitated())
            {
                continue;
            }

            const HitResult result = std::visit(
                [&](const auto& effect) -> HitResult
                {
                    return ApplyEffect(*state.FindUnit(effectContext.sourceId), *target, effect, random);
                },
                node.data);

            executionResult.hits.push_back(result);
        }
    }

    executionResult.completed = true;
    return executionResult;
}

std::vector<CombatUnitId> EffectResolver::GetEffectTarget(CombatState& state,
                                                          const EffectSpec& spec,
                                                          const EffectContext& context,
                                                          Random& random)
{
    switch (spec.target.targetMode)
    {
    case EffectTargetMode::Targeted:
        return context.targets;
    }
    return {};
}