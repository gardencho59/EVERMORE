#pragma once

#include <evermore/core/StrongId.h>

class CombatUnit;
struct HealEffect;

struct HealResult 
{
    CombatUnitId targetId;

    int requestedHeal = 0;
    int actualHeal = 0;
};

class HealResolver
{
public:
    HealResult Apply(CombatUnit& target, int requestedHeal) const;
};