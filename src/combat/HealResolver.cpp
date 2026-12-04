#include <evermore/combat/CombatUnit.h>
#include <evermore/combat/HealResolver.h>

HealResult HealResolver::Apply(CombatUnit& target, int requestedHeal) const
{
    if (target.IsIncapacitated())
    {
        return {.targetId = target.GetId(), .requestedHeal = 0, .actualHeal = 0};
    }

    const int actualHeal = target.ApplyHpDelta(requestedHeal);

    return {.targetId = target.GetId(), .requestedHeal = requestedHeal, .actualHeal = actualHeal};
}
