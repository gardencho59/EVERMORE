#include <array>
#include <cassert>
#include <cstdint>

#include <evermore/combat/CombatEngine.h>
#include <evermore/combat/DamageResolver.h>
#include <evermore/data/SampleDefinition.h>

CombatUnit MakeUnit(CombatUnitId id,
                    TeamId team,
                    int hp,
                    int agility = 0,
                    int shield = 0,
                    std::vector<SkillId> skills = {},
                    std::vector<Element> elements = {})
{
    UnitResources resources{};
    resources.currentHp = hp;
    resources.currentShield = shield;

    UnitStats stats{};
    stats.baseStats.Set(StatType::Agility, agility);

    return CombatUnit{
        id, team, stats, resources, CombatUnit::MakeDefaultBasicAttack(), skills, elements};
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

void TestRejectingUnknownSkillPreservesCurrentTurn()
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
    assert(skillError == ActionError::InvalidSkill);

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

void TestBasicAttackApProgressionAndCap()
{
    const CombatUnitId playerId{10};
    const CombatUnitId enemyId{20};
    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};

    const CombatUnit player = MakeUnit(playerId, playerTeam, 55, 1);
    const CombatUnit enemy = MakeUnit(enemyId, enemyTeam, 55, 0);
    const GameDatabase database;
    const Random random{12345};

    CombatEngine engine{{player, enemy}, database, random, playerTeam};
    engine.InitializeCombat();
    assert(engine.GetUnitAp(playerId) == 1);

    const CombatAction playerAttack{
        .actorId = playerId,
        .data = BasicAttackAction{enemyId},
    };
    const CombatAction enemyAttack{
        .actorId = enemyId,
        .data = BasicAttackAction{playerId},
    };

    engine.BeginNextTurn();
    assert(engine.GetActiveUnitId() == playerId);
    assert(engine.GetUnitAp(playerId) == 2);

    const auto firstAttackResult = engine.SubmitAction(playerAttack);
    assert(firstAttackResult == ActionError::None);
    assert(engine.GetUnitAp(playerId) == 3);

    constexpr int maxAp = 7;
    constexpr int turnLimit = 20;

    for (int turn = 0; turn < turnLimit; ++turn)
    {
        const int playerApBeforeTurn = engine.GetUnitAp(playerId);

        engine.BeginNextTurn();
        const auto actorId = engine.GetActiveUnitId();
        assert(actorId == playerId || actorId == enemyId);

        const bool isPlayerTurn = actorId == playerId;
        const bool startsAtCap = isPlayerTurn && playerApBeforeTurn == maxAp;

        if (startsAtCap)
        {
            assert(engine.GetUnitAp(playerId) == maxAp);
        }

        const auto result = engine.SubmitAction(isPlayerTurn ? playerAttack : enemyAttack);
        assert(result == ActionError::None);

        if (startsAtCap)
        {
            assert(engine.GetUnitAp(playerId) == maxAp);
            return;
        }
    }

    assert(false && "Expected a player turn starting at the AP cap");
}

void TestCombatReplaysSameResultsWithSameSeed()
{
    struct TurnResult
    {
        CombatUnitId actorId;
        int playerAp;
        int enemyAp;

        bool operator==(const TurnResult&) const = default;
    };

    struct ReplayResult
    {
        std::vector<TurnResult> turns;
        CombatOutcome outcome = CombatOutcome::Ongoing;

        bool operator==(const ReplayResult&) const = default;
    };

    const auto runCombat = [](std::uint32_t seed)
    {
        const CombatUnitId playerId{10};
        const CombatUnitId enemyId{20};
        const TeamId playerTeam{1};
        const TeamId enemyTeam{2};
        const GameDatabase database;
        const Random random{seed};

        CombatEngine engine{
            {MakeUnit(playerId, playerTeam, 50, 1), MakeUnit(enemyId, enemyTeam, 50)},
            database,
            random,
            playerTeam,
        };
        engine.InitializeCombat();

        ReplayResult replay;
        int playerTurns = 0;
        int enemyTurns = 0;
        constexpr int turnLimit = 50;

        for (int turn = 0; turn < turnLimit && engine.GetCombatOutcome() == CombatOutcome::Ongoing;
             ++turn)
        {
            engine.BeginNextTurn();
            const auto actorId = engine.GetActiveUnitId();
            assert(actorId == playerId || actorId == enemyId);

            const bool isPlayerTurn = actorId == playerId;
            const CombatUnitId targetId = isPlayerTurn ? enemyId : playerId;
            const auto error = engine.SubmitAction({
                .actorId = actorId.value(),
                .data = BasicAttackAction{targetId},
            });
            assert(error == ActionError::None);

            if (isPlayerTurn)
            {
                ++playerTurns;
            }
            else
            {
                ++enemyTurns;
            }

            replay.turns.push_back({
                .actorId = actorId.value(),
                .playerAp = engine.GetUnitAp(playerId),
                .enemyAp = engine.GetUnitAp(enemyId),
            });
        }

        replay.outcome = engine.GetCombatOutcome();
        assert(playerTurns > 1 && enemyTurns > 1);
        assert(replay.outcome == CombatOutcome::Victory || replay.outcome == CombatOutcome::Defeat);
        return replay;
    };

    const auto first = runCombat(12345);
    const auto second = runCombat(12345);
    assert(first == second);
}

void TestSkillConsumesApAndDefeatsTarget()
{
    const CombatUnitId playerId{10};
    const CombatUnitId enemyId{20};

    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};

    const SkillId skillId{100};

    CombatUnit player = MakeUnit(playerId, playerTeam, 10, 1, 0, {skillId});
    CombatUnit enemy = MakeUnit(enemyId, enemyTeam, 1);

    GameDatabase database;
    const Random random(12345);

    const bool registered = RegisterSampleDamageSkill(database);
    assert(registered);

    CombatEngine engine{{player, enemy}, database, random, playerTeam};

    engine.InitializeCombat();
    engine.BeginNextTurn();
    assert(engine.GetUnitAp(playerId) == 2);

    const CombatAction attack{
        .actorId = playerId,
        .data = SkillAction{.skillId = skillId, .targetIds = {enemyId}},
    };

    const auto error = engine.SubmitAction(attack);

    assert(error == ActionError::None);
    assert(engine.GetUnitAp(playerId) == 0);
    assert(engine.GetPhase() == CombatPhase::Finished);
    assert(engine.GetCombatOutcome() == CombatOutcome::Victory);
}

void TestElementalSkillDamageUsesTargetResistance()
{
    const auto runAgainst = [](std::vector<Element> enemyElements) -> CombatOutcome
    {
        const CombatUnitId playerId{10};
        const CombatUnitId enemyId{20};

        const TeamId playerTeam{1};
        const TeamId enemyTeam{2};

        const SkillId skillId{100};

        CombatUnit player = MakeUnit(playerId, playerTeam, 10, 1, 0, {skillId});
        CombatUnit enemy = MakeUnit(enemyId, enemyTeam, 8, 0, 0, {}, enemyElements);

        GameDatabase database;
        const Random random(12345);

        const bool registered = RegisterSampleDamageSkill(database);
        assert(registered);

        CombatEngine engine{{player, enemy}, database, random, playerTeam};

        engine.InitializeCombat();
        engine.BeginNextTurn();
        assert(engine.GetUnitAp(playerId) == 2);

        const CombatAction attack{
            .actorId = playerId,
            .data = SkillAction{.skillId = skillId, .targetIds = {enemyId}},
        };

        const auto error = engine.SubmitAction(attack);
        assert(error == ActionError::None);
        return engine.GetCombatOutcome();
    };

    assert(runAgainst({}) == CombatOutcome::Victory);
    assert(runAgainst({Element::Sun}) == CombatOutcome::Ongoing);
}

void TestShieldExpiresAtStartOfOwnersTurn()
{
    const CombatUnitId playerId{10};
    const CombatUnitId enemyId{20};
    const CombatUnitId allyId{30};

    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};

    const SkillId shieldSkillId{102};

    CombatUnit player = MakeUnit(playerId, playerTeam, 1, 1, 100, {shieldSkillId});
    CombatUnit enemy = MakeUnit(enemyId, enemyTeam, 55, 0);
    CombatUnit ally = MakeUnit(allyId, playerTeam, 1, 0);

    GameDatabase database;
    const Random random(12345);

    const bool registered = RegisterSampleShieldSkill(database);
    assert(registered);

    CombatEngine engine{{player, enemy}, database, random, playerTeam};

    engine.InitializeCombat();
    engine.BeginNextTurn();
    assert(engine.GetActiveUnitId() == playerId);

    const CombatAction playerAttack{
        .actorId = playerId,
        .data = BasicAttackAction{enemyId},
    };

    auto error = engine.SubmitAction(playerAttack);
    assert(error == ActionError::None);
    assert(engine.GetCombatOutcome() == CombatOutcome::Ongoing);

    engine.BeginNextTurn();
    assert(engine.GetActiveUnitId() == enemyId);

    const CombatAction enemyAttack{
        .actorId = enemyId,
        .data = BasicAttackAction{playerId},
    };

    error = engine.SubmitAction(enemyAttack);
    assert(error == ActionError::None);
    assert(engine.GetCombatOutcome() == CombatOutcome::Defeat);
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
    TestRejectingUnknownSkillPreservesCurrentTurn();
    TestBasicAttackGrantsOneApOnNormalHit();
    TestBasicAttackGrantsNoApOnPartialEvade();
    TestBasicAttackApProgressionAndCap();
    TestCombatReplaysSameResultsWithSameSeed();
    TestSkillConsumesApAndDefeatsTarget();
    TestElementalSkillDamageUsesTargetResistance();
    TestShieldExpiresAtStartOfOwnersTurn();
}
