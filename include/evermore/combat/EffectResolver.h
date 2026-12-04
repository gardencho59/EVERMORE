#pragma once

#include <vector>

#include <evermore/combat/DamageResolver.h>
#include <evermore/combat/HealResolver.h>
#include <evermore/core/StrongId.h>

class CombatState;
class Random;
struct EffectGraph;
struct EffectContext;
struct EffectSpec;

struct EffectContext
{
    ActionExecutionId executionId;
    CombatUnitId sourceId;
    std::vector<CombatUnitId> targets;

    int hitIndex = 0;
    bool isCounterAttack = false;
};

struct HitResult
{
    CombatUnitId targetId;

    int requestedDamage = 0;
    int actualHpDamage = 0;

    HitOutcome outcome;
};

struct ShieldResult
{
    CombatUnitId targetId;

    int actualShield = 0;
};

struct EffectExecutionResult
{
    std::vector<HitResult> hits;
    std::vector<HealResult> heals;
    std::vector<ShieldResult> shields;

    bool completed = true;
};

class EffectResolver
{
public:
    EffectExecutionResult Execute(CombatState& state,
                                  const EffectGraph& graph,
                                  const EffectContext& context,
                                  Random& random);

private:
    std::vector<CombatUnitId> GetEffectTarget(CombatState& state,
                                              const EffectSpec& spec,
                                              const EffectContext& context,
                                              Random& random);
};