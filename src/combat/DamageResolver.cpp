#include <algorithm>
#include <cmath>
#include <stdexcept>

#include <evermore/combat/CombatStats.h>
#include <evermore/combat/CombatUnit.h>
#include <evermore/combat/DamageResolver.h>
#include <evermore/core/Random.h>
#include <evermore/data/Element.h>

namespace
{
HitOutcome RollHitOutcome(const CombatStats& attacker,
                          const CombatStats& target,
                          bool canCritical,
                          Random& random)
{
    const double difference = target.evasionScore - attacker.accuracyScore;
    const double evasionRate = difference >= 0.0
                                   ? 15.0 + 50.0 * difference / (25.0 + difference)
                                   : 15.0 + 15.0 * difference / (25.0 + std::abs(difference));

    const double evasionChance = std::clamp(evasionRate, 0.0, 100.0) / 100.0;
    if (random.NextInt(0, 9999) / 10000.0 < evasionChance)
    {
        return HitOutcome::PartialEvade;
    }

    if (canCritical && random.NextInt(0, 9999) / 10000.0 < attacker.criticalChance)
    {
        return HitOutcome::Critical;
    }

    return HitOutcome::Normal;
}

const double GetHitMultiplier(HitOutcome outcome, double cirticalMultiplier)
{
    switch (outcome)
    {
    case HitOutcome::Normal:
        return 1.0;
    case HitOutcome::Critical:
        return cirticalMultiplier;
    case HitOutcome::PartialEvade:
        return 0.65;
    }

    throw std::logic_error("Invalid hit outcome");
}
} // namespace

DamageRoll DamageResolver::Calculate(const CombatStats& attacker,
                                     const CombatStats& target,
                                     const DamageRequest& request,
                                     Random& random) const
{
    double damageAfterDefense = 0.0;
    for (const DamageComponent& component : request.components)
    {
        const bool isPhysical = component.type == DamageType::Physical;
        const double attack = isPhysical ? attacker.physicalAttack : attacker.magicAttack;
        const double defense = isPhysical ? target.physicalDefense : target.magicDefense;

        const double baseDamage = attack * component.powerMultiplier;
        const double defenseMultiplier = 100.0 / (100.0 + defense);

        const int resistanceScore = component.element == Element::None
                                        ? 0
                                        : target.resistance.at(ToElementIndex(component.element));

        const double resistanceRate =
            resistanceScore > 0
                ? 0.75 * resistanceScore / (50 + resistanceScore)
                : -0.5 * std::abs(resistanceScore) / (50 + std::abs(resistanceScore));

        const double elementDamageMultiplier = 1.0 - resistanceRate;

        damageAfterDefense += baseDamage * defenseMultiplier * elementDamageMultiplier;
    }

    const HitOutcome outcome = RollHitOutcome(attacker, target, request.canCritical, random);
    const double hitMultiplier = GetHitMultiplier(outcome, attacker.criticalMultiplier);
    const double finalDamage = damageAfterDefense * hitMultiplier;

    return {.outcome = outcome, .calculatedDamage = static_cast<int>(std::round(finalDamage))};
}

DamageApplied DamageResolver::Apply(CombatUnit& target, const DamageRoll& roll) const
{
    const int damage = roll.calculatedDamage;
    const int shieldAbsorbed = -target.ApplyShieldDelta(-damage);
    const int remainingDamage = damage - shieldAbsorbed;
    const int actualHpDamage = -target.ApplyHpDelta(-remainingDamage);

    return {
        .shieldAbsorbed = shieldAbsorbed,
        .actualHpDamage = actualHpDamage,
        .targetIncapacitated = target.IsIncapacitated(),
    };
}
