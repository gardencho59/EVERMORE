#pragma once

#include <variant>
#include <vector>

#include <evermore/core/StrongId.h>

struct BasicAttackAction
{
    CombatUnitId targetId;
};

struct SkillAction
{
    SkillId skillId;

    std::vector<CombatUnitId> targetIds;
};

struct ItemAction
{
    ItemInstanceId itemId;

    std::vector<CombatUnitId> targetIds;
};

struct FleeAction {};

using ActionData = std::variant<BasicAttackAction, SkillAction, ItemAction, FleeAction>;

struct CombatAction
{
    CombatUnitId actorId;
    ActionData data;
};