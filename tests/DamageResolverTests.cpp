#include <array>
#include <cassert>

#include <evermore/combat/CombatUnit.h>
#include <evermore/combat/DamageResolver.h>
#include <evermore/core/Random.h>

CombatUnit MakeTarget(int hp, int shield = 0)
{
    UnitResources resources{};
    resources.currentHp = hp;
    resources.currentShield = shield;

    return CombatUnit{CombatUnitId{10}, TeamId{1}, UnitStats{}, resources};
}

void TestApplyDamageConsumeShieldBeforeHp()
{
    DamageResolver resolver;

    CombatUnit target = MakeTarget(20, 5);

    const DamageRoll roll{
        .outcome = HitOutcome::Normal,
        .calculatedDamage = 8,
    };
    const DamageApplied applied = resolver.Apply(target, roll);

    assert(applied.shieldAbsorbed == 5);
    assert(applied.actualHpDamage == 3);
    assert(target.GetHp() == 17);
    assert(!applied.targetIncapacitated);
}

void TestApplyDamageLeavesHpUnchangedWhenShieldAbsorbsAllDamage()
{
    DamageResolver resolver;

    CombatUnit target = MakeTarget(20, 5);

    const DamageRoll roll{
        .outcome = HitOutcome::Normal,
        .calculatedDamage = 3,
    };
    const DamageApplied applied = resolver.Apply(target, roll);

    assert(applied.shieldAbsorbed == 3);
    assert(applied.actualHpDamage == 0);
    assert(target.GetHp() == 20);
    assert(target.GetShield() == 2);
}

void TestApplyLethalDamageReportsIncapacitation()
{
    DamageResolver resolver;

    CombatUnit target = MakeTarget(4, 0);

    const DamageRoll roll{
        .outcome = HitOutcome::Normal,
        .calculatedDamage = 10,
    };
    const DamageApplied applied = resolver.Apply(target, roll);

    assert(applied.actualHpDamage == 4);
    assert(target.GetHp() == 0);
    assert(applied.targetIncapacitated);
}

void TestCalculateNormalHitUsesDefenseAdjustedDamage()
{
    DamageResolver resolver;
    Random random{12345};

    const CombatStats attackerStats{.physicalAttack = 40};
    const CombatStats targetStats{.physicalDefense = 100};

    const std::array components{
        DamageComponent{.type = DamageType::Physical, .powerMultiplier = 1.0},
    };

    const DamageRequest request{
        .components = components,
        .canCritical = false,
    };

    const DamageRoll roll = resolver.Calculate(attackerStats, targetStats, request, random);

    assert(roll.outcome == HitOutcome::Normal);
    assert(roll.calculatedDamage == 20);
}

void TestCalculateCriticalHitAppliesCriticalMultiplier()
{
    DamageResolver resolver;
    Random random{12345};

    const CombatStats attackerStats{.physicalAttack = 40, .criticalChance = 1.0};
    const CombatStats targetStats{.physicalDefense = 100};

    const std::array components{
        DamageComponent{.type = DamageType::Physical, .powerMultiplier = 1.0},
    };

    const DamageRequest request{
        .components = components,
        .canCritical = true,
    };

    const DamageRoll roll = resolver.Calculate(attackerStats, targetStats, request, random);

    assert(roll.outcome == HitOutcome::Critical);
    assert(roll.calculatedDamage == 30);
}

void TestCalculatePartialEvadeTakesPrecedenceOverCritical()
{
    DamageResolver resolver;
    Random random{12344};

    const CombatStats attackerStats{.physicalAttack = 40, .criticalChance = 1.0};
    const CombatStats targetStats{.physicalDefense = 100};

    const std::array components{
        DamageComponent{.type = DamageType::Physical, .powerMultiplier = 1.0},
    };

    const DamageRequest request{
        .components = components,
        .canCritical = true,
    };

    const DamageRoll roll = resolver.Calculate(attackerStats, targetStats, request, random);

    assert(roll.outcome == HitOutcome::PartialEvade);
    assert(roll.calculatedDamage == 13);
}

void TestCalculateMixedDamageUsesMatchingAttackAndDefense()
{
    DamageResolver resolver;
    Random random{12345};

    const CombatStats attackerStats{.physicalAttack = 40, .magicAttack = 30};
    const CombatStats targetStats{.physicalDefense = 100};

    const std::array components{
        DamageComponent{.type = DamageType::Physical, .powerMultiplier = 1.0},
        DamageComponent{.type = DamageType::Magical, .powerMultiplier = 1.0},
    };

    const DamageRequest request{
        .components = components,
        .canCritical = false,
    };

    const DamageRoll roll = resolver.Calculate(attackerStats, targetStats, request, random);

    assert(roll.outcome == HitOutcome::Normal);
    assert(roll.calculatedDamage == 50);
}

void TestDamageRollsMatchWithSameSeed()
{
    const DamageResolver resolver;
    Random firstRandom{12345};
    Random secondRandom{12345};

    const CombatStats attackerStats{
        .physicalAttack = 40,
        .criticalChance = 0.25,
    };
    const CombatStats targetStats{.physicalDefense = 100};

    const std::array components{
        DamageComponent{.type = DamageType::Physical, .powerMultiplier = 1.0},
    };
    const DamageRequest request{
        .components = components,
        .canCritical = true,
    };

    for (int hit = 0; hit < 32; ++hit)
    {
        const auto first = resolver.Calculate(attackerStats, targetStats, request, firstRandom);
        const auto second = resolver.Calculate(attackerStats, targetStats, request, secondRandom);

        assert(first.outcome == second.outcome);
        assert(first.calculatedDamage == second.calculatedDamage);
    }
}

void TestElementalDamageUsesTargetResistance()
{
    struct DamageCase
    {
        Element attackElement;
        int resistanceScore;
        int expectedDamage;
    };

    const std::array testCases{
        DamageCase{Element::None, 40, 100},
        DamageCase{Element::Sun, 0, 100},
        DamageCase{Element::Sun, 40, 67},
        DamageCase{Element::Sun, -40, 122},
        DamageCase{Element::Sun, 60, 59},
    };

    DamageResolver resolver;
    const auto sunIndex = ToElementIndex(Element::Sun);
    const CombatStats attackerStats{.physicalAttack = 200};

    for (const auto test : testCases)
    {
        Random random{12345};

        CombatStats targetStats{.physicalDefense = 100};
        targetStats.resistance.at(sunIndex) = test.resistanceScore;

        const std::array components{DamageComponent{
            .type = DamageType::Physical,
            .element = test.attackElement,
            .powerMultiplier = 1.0,
        }};
        const DamageRequest request{
            .components = components,
            .canCritical = false,
        };

        const auto result = resolver.Calculate(attackerStats, targetStats, request, random);
        assert(result.outcome == HitOutcome::Normal);
        assert(result.calculatedDamage == test.expectedDamage);
    }
}

int main()
{
    TestApplyDamageConsumeShieldBeforeHp();
    TestApplyDamageLeavesHpUnchangedWhenShieldAbsorbsAllDamage();
    TestApplyLethalDamageReportsIncapacitation();
    TestCalculateNormalHitUsesDefenseAdjustedDamage();
    TestCalculateCriticalHitAppliesCriticalMultiplier();
    TestCalculatePartialEvadeTakesPrecedenceOverCritical();
    TestCalculateMixedDamageUsesMatchingAttackAndDefense();
    TestDamageRollsMatchWithSameSeed();
    TestElementalDamageUsesTargetResistance();
}