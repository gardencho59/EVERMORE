#pragma once

#include <string>

#include <evermore/combat/EffectSpec.h>
#include <evermore/combat/TargetRule.h>
#include <evermore/core/StrongId.h>
#include <evermore/data/UnitStats.h>

struct UnitDefinition
{
    UnitDefinitionId id;
    std::string name;
    UnitStats stats;

    EffectGraph basicAttack;
};

struct SkillDefinition
{
    SkillId id;
    int apCost;
    TargetRule rule;

    // std::vector<EffectSpec> effects;
    EffectGraph effects;
};