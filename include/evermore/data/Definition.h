#pragma once

#include <string>

#include <evermore/core/StrongId.h>
#include <evermore/combat/TargetRule.h>
#include <evermore/data/UnitStats.h>

struct UnitDefinition
{
    UnitDefinitionId id;
    std::string name;
    UnitStats stats;
};

struct SkillDefinition
{
    SkillId id;
    int apCost;
    TargetRule rule;
};