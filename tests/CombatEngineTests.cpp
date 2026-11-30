#include <array>
#include <cassert>
#include <cstdint>

#include <evermore/combat/CombatEngine.h>
#include <evermore/combat/DamageResolver.h>

CombatUnit MakeUnit(CombatUnitId id, TeamId team, int hp, int agility = 0, int shield = 0)
{
    UnitResources resources{};
    resources.currentHp = hp;
    resources.currentShield = shield;

    UnitStats stats{};
    stats.baseStats.Set(StatType::Agility, agility);

    return CombatUnit{id, team, stats, resources};
}

void TestBasicAttackEndsCombatWithVictory()
{
    const CombatUnitId playerId{10};
    const CombatUnitId enemyId{20};

    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};

    std::vector<CombatUnit> units{
        MakeUnit(playerId, playerTeam, 10, 1),
        MakeUnit(enemyId, enemyTeam, 1),
    };
    const GameDatabase database;
    const Random random(12345);

    CombatEngine engine{units, database, random, playerTeam};

    engine.InitializeCombat();
    engine.BeginNextTurn();

    const CombatAction attack{
        .actorId = playerId,
        .data = BasicAttackAction{enemyId},
    };

    const auto error = engine.SubmitAction(attack);

    assert(error == ActionError::None);
    assert(engine.GetPhase() == CombatPhase::Finished);
    assert(engine.GetCombatOutcome() == CombatOutcome::Victory);
}

void TestRejectingOutOfTurnActionPreservesCurrentTurn()
{
    const CombatUnitId playerId{10};
    const CombatUnitId enemyId{20};

    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};

    std::vector<CombatUnit> units{
        MakeUnit(playerId, playerTeam, 10, 1),
        MakeUnit(enemyId, enemyTeam, 1),
    };
    const GameDatabase database;
    const Random random(12345);

    CombatEngine engine{units, database, random, playerTeam};

    engine.InitializeCombat();
    engine.BeginNextTurn();

    CombatAction attack{
        .actorId = enemyId,
        .data = BasicAttackAction{playerId},
    };

    auto error = engine.SubmitAction(attack);
    assert(error == ActionError::NotActorsTurn);

    attack = CombatAction{
        .actorId = playerId,
        .data = BasicAttackAction{enemyId},
    };

    error = engine.SubmitAction(attack);
    assert(error == ActionError::None);
}

void TestCombatContinuesWhenAnotherEnemySurvives()
{
    const CombatUnitId playerId{10};
    const CombatUnitId enemyA{20};
    const CombatUnitId enemyB{30};

    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};

    std::vector<CombatUnit> units{
        MakeUnit(playerId, playerTeam, 10, 1),
        MakeUnit(enemyA, enemyTeam, 1),
        MakeUnit(enemyB, enemyTeam, 1),
    };
    const GameDatabase database;
    const Random random(12345);

    CombatEngine engine{units, database, random, playerTeam};

    engine.InitializeCombat();
    engine.BeginNextTurn();

    CombatAction attack{
        .actorId = playerId,
        .data = BasicAttackAction{enemyA},
    };

    const auto error = engine.SubmitAction(attack);
    assert(error == ActionError::None);
    assert(engine.GetCombatOutcome() == CombatOutcome::Ongoing);
}

void TestEnemyAttackEndsCombatWithDefeat()
{
    const CombatUnitId playerId{10};
    const CombatUnitId enemyId{20};

    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};

    std::vector<CombatUnit> units{
        MakeUnit(enemyId, enemyTeam, 10, 1),
        MakeUnit(playerId, playerTeam, 1),
    };
    const GameDatabase database;
    const Random random(12345);

    CombatEngine engine{units, database, random, playerTeam};

    engine.InitializeCombat();
    engine.BeginNextTurn();

    const CombatAction attack{
        .actorId = enemyId,
        .data = BasicAttackAction{playerId},
    };

    const auto error = engine.SubmitAction(attack);

    assert(error == ActionError::None);
    assert(engine.GetPhase() == CombatPhase::Finished);
    assert(engine.GetCombatOutcome() == CombatOutcome::Defeat);
}

void TestActionRequiresAnOpenTurn()
{
    const CombatUnitId playerId{10};
    const CombatUnitId enemyId{20};
    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};
    const GameDatabase database;
    const Random random(12345);

    CombatEngine engine{{MakeUnit(playerId, playerTeam, 10, 1), MakeUnit(enemyId, enemyTeam, 10)},
                        database,
                        random,
                        playerTeam};
    engine.InitializeCombat();

    const CombatAction attack{
        .actorId = playerId,
        .data = BasicAttackAction{enemyId},
    };

    const auto prematureError = engine.SubmitAction(attack);
    assert(prematureError == ActionError::CombatNotReady);
    assert(engine.GetPhase() == CombatPhase::WaitForTurn);

    engine.BeginNextTurn();
    const auto acceptedError = engine.SubmitAction(attack);
    assert(acceptedError == ActionError::None);
}

void TestInvalidTargetDoesNotConsumeTurn()
{
    const CombatUnitId playerId{10};
    const CombatUnitId enemyId{20};
    const CombatUnitId unknownId{30};
    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};
    const GameDatabase database;
    const Random random(12345);

    CombatEngine engine{{MakeUnit(playerId, playerTeam, 10, 1), MakeUnit(enemyId, enemyTeam, 10)},
                        database,
                        random,
                        playerTeam};
    engine.InitializeCombat();
    engine.BeginNextTurn();

    const CombatAction invalidAttack{
        .actorId = playerId,
        .data = BasicAttackAction{unknownId},
    };
    const auto invalidError = engine.SubmitAction(invalidAttack);
    assert(invalidError == ActionError::InvalidTarget);

    const CombatAction validAttack{
        .actorId = playerId,
        .data = BasicAttackAction{enemyId},
    };
    const auto validError = engine.SubmitAction(validAttack);
    assert(validError == ActionError::None);
}

void TestCombatStartsFinishedWhenNeitherTeamHasLivingUnits()
{
    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};
    const GameDatabase database;
    const Random random(12345);

    CombatEngine engine{
        {MakeUnit(CombatUnitId{10}, playerTeam, 0), MakeUnit(CombatUnitId{20}, enemyTeam, 0)},
        database,
        random,
        playerTeam};

    engine.InitializeCombat();

    assert(engine.GetPhase() == CombatPhase::Finished);
    assert(engine.GetCombatOutcome() == CombatOutcome::Draw);
}

void TestSkipIncapacitatedUnit()
{
    const CombatUnitId playerId{10};
    const CombatUnitId enemyA{20};
    const CombatUnitId enemyB{30};
    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};
    const GameDatabase database;
    const Random random(12345);

    CombatEngine engine{{MakeUnit(playerId, playerTeam, 1, 3),
                         MakeUnit(enemyA, enemyTeam, 1, 2),
                         MakeUnit(enemyB, enemyTeam, 1, 1)},
                        database,
                        random,
                        playerTeam};

    engine.InitializeCombat();

    engine.BeginNextTurn();

    CombatAction attack{
        .actorId = playerId,
        .data = BasicAttackAction{enemyA},
    };

    auto error = engine.SubmitAction(attack);

    assert(error == ActionError::None);
    assert(engine.GetCombatOutcome() == CombatOutcome::Ongoing);

    engine.BeginNextTurn();

    attack = CombatAction{
        .actorId = enemyB,
        .data = BasicAttackAction{playerId},
    };

    error = engine.SubmitAction(attack);

    assert(error == ActionError::None);
}

void TestRejectingNextTurnWhenCombatEnds()
{
    const CombatUnitId playerId{10};
    const CombatUnitId enemyId{20};

    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};

    std::vector<CombatUnit> units{
        MakeUnit(playerId, playerTeam, 10, 1),
        MakeUnit(enemyId, enemyTeam, 1),
    };
    const GameDatabase database;
    const Random random(12345);

    CombatEngine engine{units, database, random, playerTeam};

    engine.InitializeCombat();
    engine.BeginNextTurn();

    const CombatAction attack{
        .actorId = playerId,
        .data = BasicAttackAction{enemyId},
    };

    const auto error = engine.SubmitAction(attack);

    assert(error == ActionError::None);
    assert(engine.GetPhase() == CombatPhase::Finished);
    assert(engine.GetCombatOutcome() == CombatOutcome::Victory);
    
    engine.BeginNextTurn();
    assert(engine.GetPhase() == CombatPhase::Finished);
    assert(engine.GetCombatOutcome() == CombatOutcome::Victory);
}

void TestRejectingUnsupportedSkillPreservesCurrentTurn()
{
    const CombatUnitId playerId{10};
    const CombatUnitId enemyId{20};
    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};
    const GameDatabase database;
    const Random random(12345);

    CombatEngine engine{{MakeUnit(playerId, playerTeam, 10, 1), MakeUnit(enemyId, enemyTeam, 10)},
                        database,
                        random,
                        playerTeam};
    engine.InitializeCombat();
    engine.BeginNextTurn();

    const CombatAction skill{
        .actorId = playerId,
        .data = SkillAction{SkillId{1}, {enemyId}},
    };
    const auto skillError = engine.SubmitAction(skill);
    assert(skillError == ActionError::UnsupportedAction);

    const CombatAction attack{
        .actorId = playerId,
        .data = BasicAttackAction{enemyId},
    };
    const auto attackError = engine.SubmitAction(attack);
    assert(attackError == ActionError::None);
}

void CheckBasicAttackApReward(std::uint32_t seed, HitOutcome expectedOutcome, int expectedApGain)
{
    const CombatUnitId playerId{10};
    const CombatUnitId enemyId{20};
    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};
    const CombatUnit player = MakeUnit(playerId, playerTeam, 10, 1);
    const CombatUnit enemy = MakeUnit(enemyId, enemyTeam, 10);
    const GameDatabase database;
    const Random random{seed};

    // Verify the fixture's hit outcome without advancing the engine's RNG.
    auto previewRandom = random;
    const std::array components{
        DamageComponent{.type = DamageType::Physical, .powerMultiplier = 1.0},
    };
    const DamageRequest request{.components = components};
    const DamageRoll preview = DamageResolver{}.Calculate(
        player.GetCombatStats(), enemy.GetCombatStats(), request, previewRandom);
    assert(preview.outcome == expectedOutcome);

    CombatEngine engine{{player, enemy}, database, random, playerTeam};
    engine.InitializeCombat();
    engine.BeginNextTurn();
    const int apBeforeAttack = engine.GetUnitAp(playerId);

    const CombatAction attack{
        .actorId = playerId,
        .data = BasicAttackAction{enemyId},
    };
    const auto error = engine.SubmitAction(attack);

    assert(error == ActionError::None);
    assert(engine.GetUnitAp(playerId) == apBeforeAttack + expectedApGain);
}

void TestBasicAttackGrantsOneApOnNormalHit()
{
    CheckBasicAttackApReward(12345, HitOutcome::Normal, 1);
}

void TestBasicAttackGrantsNoApOnPartialEvade()
{
    CheckBasicAttackApReward(12344, HitOutcome::PartialEvade, 0);
}

int main()
{
    TestBasicAttackEndsCombatWithVictory();
    TestRejectingOutOfTurnActionPreservesCurrentTurn();
    TestCombatContinuesWhenAnotherEnemySurvives();
    TestEnemyAttackEndsCombatWithDefeat();
    TestActionRequiresAnOpenTurn();
    TestInvalidTargetDoesNotConsumeTurn();
    TestCombatStartsFinishedWhenNeitherTeamHasLivingUnits();
    TestSkipIncapacitatedUnit();
    TestRejectingNextTurnWhenCombatEnds();
    TestRejectingUnsupportedSkillPreservesCurrentTurn();
    TestBasicAttackGrantsOneApOnNormalHit();
    TestBasicAttackGrantsNoApOnPartialEvade();
}
