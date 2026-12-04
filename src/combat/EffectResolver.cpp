#include <cmath>
#include <limits>
#include <stdexcept>
#include <type_traits>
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

const HealResult ApplyEffect(CombatUnit& actor, CombatUnit& target, const HealEffect& effect)
{
    HealResolver resolver;

    const double roundedHeal =
        std::round(effect.baseAmount + actor.GetCombatStats().magicAttack * effect.healMultiplier);

    if (!std::isfinite(roundedHeal) || roundedHeal < 0.0
        || roundedHeal > std::numeric_limits<int>::max())
    {
        throw std::invalid_argument("Invalid healing amount");
    }

    const int healAmount = static_cast<int>(roundedHeal);

    return resolver.Apply(target, healAmount);
}

const ShieldResult ApplyEffect(CombatUnit& actor, CombatUnit& target, const ShieldEffect& effect)
{
    const double roundedShield = std::round(
        effect.baseAmount + actor.GetCombatStats().magicAttack * effect.shieldMultiplier);

    if (!std::isfinite(roundedShield) || roundedShield < 0.0
        || roundedShield > std::numeric_limits<int>::max())
    {
        throw std::invalid_argument("Invalid shield amount");
    }

    const int shieldAmount = static_cast<int>(roundedShield);
    const int actualShield = target.ApplyShieldDelta(shieldAmount);

    return {.targetId = target.GetId(), .actualShield = actualShield};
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

        for (const auto targetId : targets)
        {
            CombatUnit* source = state.FindUnit(context.sourceId);
            CombatUnit* target = state.FindUnit(targetId);

            if (target->IsIncapacitated())
            {
                continue;
            }

            std::visit(
                [&](const auto& effect)
                {
                    using Effect = std::decay_t<decltype(effect)>;

                    if constexpr (std::is_same_v<Effect, DamageEffect>)
                    {
                        executionResult.hits.push_back(
                            ApplyEffect(*source, *target, effect, random));
                    }
                    else if constexpr (std::is_same_v<Effect, HealEffect>)
                    {
                        executionResult.heals.push_back(ApplyEffect(*source, *target, effect));
                    }
                    else if constexpr (std::is_same_v<Effect, ShieldEffect>)
                    {
                        executionResult.shields.push_back(ApplyEffect(*source, *target, effect));
                    }
                },
                node.data);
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