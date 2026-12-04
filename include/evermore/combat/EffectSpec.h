#pragma once

#include <cstdint>
#include <variant>
#include <vector>

#include <evermore/combat/DamageResolver.h>
#include <evermore/combat/TargetRule.h>
#include <evermore/core/StrongId.h>

struct DamageEffect
{
    std::vector<DamageComponent> components;
};

struct HealEffect
{
    int baseAmount = 0;
    double healMultiplier = 1.0;
};

struct ShieldEffect
{
    int baseAmount = 0;
    double shieldMultiplier = 1.0;
};

struct ApplyStatusEffect
{
    StatusId statusId;
};

struct RemoveStatusEffect
{
    StatusId statusId;
};

struct ModifyApEffect
{
    int amount = 0;
};

using EffectNodeId = std::uint32_t;

struct MultiHitEffect
{
    int hitCount = 1;

    std::vector<EffectNodeId> childEffects;
};

struct ConditionSpec {};

enum class ConditionType
{
    TargetHPBelowRatio,
    SourceHPBelowRatio,

    TargetHasStatus,
    SourceHasStatus,

    PreviousHitCritical,
    PreviousHitDealtDamage,
    PreviousHitIncapacitatedTarget,
};

struct ConditionalEffect
{
    ConditionSpec condition;

    std::vector<EffectNodeId> onTrue;
    std::vector<EffectNodeId> onFalse;
};

struct LifeStealEffect
{
    float ratio = 0.0f;
};

struct CounterEffect {};

enum class EffectTargetMode
{
    Self,
    Targeted,
    Random,
    All
};

struct EffectTarget
{
    TargetTeam team;
    EffectTargetMode targetMode;
    int targetCount = 0;
};

using EffectData = std::variant<DamageEffect, HealEffect, ShieldEffect>;

/*
ApplyStatusEffect,
RemoveStatusEffect,
ModifyApEffect,
MultiHitEffect,
MultiHitEffect,
ConditionalEffect,
LifeStealEffect,
CounterEffect>;
*/

struct EffectSpec
{
    EffectTarget target;
    EffectData data;
};

struct EffectGraph
{
    std::vector<EffectSpec> nodes;
    std::vector<EffectNodeId> roots;
};