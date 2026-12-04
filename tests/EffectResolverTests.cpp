#include <cassert>

#include <evermore/combat/CombatState.h>
#include <evermore/combat/CombatUnit.h>
#include <evermore/combat/EffectResolver.h>
#include <evermore/core/Random.h>

CombatUnit MakeUnit(CombatUnitId id,
                    TeamId team,
                    int hp,
                    int agility = 0,
                    int shield = 0,
                    std::vector<SkillId> skills = {})
{
    UnitResources resources{};
    resources.currentHp = hp;
    resources.currentShield = shield;

    UnitStats stats{};
    stats.baseStats.Set(StatType::Agility, agility);

    return CombatUnit{id, team, stats, resources, CombatUnit::MakeDefaultBasicAttack(), skills};
}

void TestExecuteAppliesOnlyRootEffectsToSelectedTarget()
{
    EffectResolver resolver;
    Random random(12345);

    const CombatUnitId playerId{10};
    const CombatUnitId enemyA{20};
    const CombatUnitId enemyB{30};

    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};

    CombatState state{{MakeUnit(playerId, playerTeam, 40, 1),
                       MakeUnit(enemyA, enemyTeam, 30, 0),
                       MakeUnit(enemyB, enemyTeam, 50, 0)}};

    const EffectSpec attackFirst{
        .target =
            {
                .team = TargetTeam::Enemy,
                .targetMode = EffectTargetMode::Targeted,
            },
        .data =
            DamageEffect{
                .components =
                    {
                        {.type = DamageType::Physical, .powerMultiplier = 0.0},
                    },
            },
    };

    const EffectSpec attackSecond{
        .target =
            {
                .team = TargetTeam::Enemy,
                .targetMode = EffectTargetMode::Targeted,
            },
        .data =
            DamageEffect{
                .components =
                    {
                        {.type = DamageType::Physical, .powerMultiplier = 1.0},
                    },
            },
    };

    EffectGraph graph = {.nodes = {attackFirst, attackSecond}, .roots = {1}};

    EffectContext context{
        .executionId = ActionExecutionId{0}, .sourceId = playerId, .targets = {enemyB}};

    int targetHp = state.FindUnit(enemyB)->GetHp();
    int otherHp = state.FindUnit(enemyA)->GetHp();

    EffectExecutionResult result = resolver.Execute(state, graph, context, random);

    int targetHpAfter = state.FindUnit(enemyB)->GetHp();
    int otherHpAfter = state.FindUnit(enemyA)->GetHp();

    assert(result.hits.size() == 1);
    assert(result.hits[0].targetId == enemyB);
    assert(result.hits[0].actualHpDamage > 0);
    assert(result.hits[0].actualHpDamage == targetHp - targetHpAfter);
    assert(otherHp == otherHpAfter);
}

void TestHealEffectLimitsMaxHp()
{
    EffectResolver resolver;
    Random random(12345);

    const CombatUnitId playerId{10};
    const CombatUnitId enemyId{20};

    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};

    CombatState state{{MakeUnit(playerId, playerTeam, 45, 1), MakeUnit(enemyId, enemyTeam, 30, 0)}};

    const EffectSpec heal{
        .target =
            EffectTarget{
                .team = TargetTeam::Ally,
                .targetMode = EffectTargetMode::Targeted,
            },
        .data =
            HealEffect{
                .baseAmount = 5,
                .healMultiplier = 4.9,
            },
    };

    const EffectGraph healGraph{
        .nodes = {heal},
        .roots = {0},
    };

    EffectContext context{
        .executionId = ActionExecutionId{0}, .sourceId = playerId, .targets = {playerId}};

    EffectExecutionResult result = resolver.Execute(state, healGraph, context, random);
    assert(result.heals.size() == 1);
    assert(result.heals.front().targetId == playerId);
    assert(result.heals.front().requestedHeal == 30);
    assert(result.heals.front().actualHeal == 10);
}

void TestHealCantRevive()
{
    EffectResolver resolver;
    Random random(12345);

    const CombatUnitId playerId{10};
    const CombatUnitId enemyId{20};
    const CombatUnitId allyId{30};

    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};

    CombatState state{{MakeUnit(playerId, playerTeam, 35, 1),
                       MakeUnit(enemyId, enemyTeam, 30, 0),
                       MakeUnit(allyId, playerTeam, 0, 0)}};

    const EffectSpec heal{
        .target =
            EffectTarget{
                .team = TargetTeam::Ally,
                .targetMode = EffectTargetMode::Targeted,
            },
        .data =
            HealEffect{
                .baseAmount = 5,
                .healMultiplier = 4.9,
            },
    };

    const EffectGraph healGraph{
        .nodes = {heal},
        .roots = {0},
    };

    EffectContext context{
        .executionId = ActionExecutionId{0}, .sourceId = playerId, .targets = {allyId}};

    EffectExecutionResult result = resolver.Execute(state, healGraph, context, random);
    assert(result.heals.empty());
    assert(state.FindUnit(allyId)->GetHp() == 0);
}

void TestApplyShieldAndActualAmount()
{
    EffectResolver resolver;
    Random random(12345);

    const CombatUnitId playerId{10};
    const CombatUnitId enemyId{20};

    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};

    CombatState state{{MakeUnit(playerId, playerTeam, 45, 1, 10), MakeUnit(enemyId, enemyTeam, 30, 0)}};

    const EffectSpec shield{
        .target =
            EffectTarget{
                .team = TargetTeam::Ally,
                .targetMode = EffectTargetMode::Targeted,
            },
        .data =
            ShieldEffect{
                .baseAmount = 10,
                .shieldMultiplier = 2.0,
            },
    };

    const EffectGraph shieldGraph{
        .nodes = {shield},
        .roots = {0},
    };

    EffectContext context{
        .executionId = ActionExecutionId{0}, .sourceId = playerId, .targets = {playerId}};

    EffectExecutionResult result = resolver.Execute(state, shieldGraph, context, random);
    assert(result.shields.size() == 1);
    assert(result.shields.front().targetId == playerId);
    assert(result.shields.front().actualShield == 20);
    assert(state.FindUnit(playerId)->GetHp() == 45);
    assert(state.FindUnit(playerId)->GetShield() == 30);
}

int main()
{
    TestExecuteAppliesOnlyRootEffectsToSelectedTarget();
    TestHealEffectLimitsMaxHp();
    TestHealCantRevive();
    TestApplyShieldAndActualAmount();
}