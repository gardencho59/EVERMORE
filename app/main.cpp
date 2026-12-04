#include <iostream>
#include <string>
#include <vector>

#include <evermore/combat/CombatEngine.h>
#include <evermore/combat/CombatUnit.h>
#include <evermore/data/Definition.h>
#include <evermore/data/Element.h>
#include <evermore/data/GameDatabase.h>
#include <evermore/data/SampleDefinition.h>

bool RegisterMonster(GameDatabase& database)
{
    UnitDefinitionId monsterId{20};
    std::string monsterName = "Sample Monster";
    StatBlock monsterStats;
    monsterStats.Set(StatType::Strength, 3);
    monsterStats.Set(StatType::Intelligence, 3);
    monsterStats.Set(StatType::Vitality, 9);
    monsterStats.Set(StatType::Technique, 6);
    monsterStats.Set(StatType::Agility, 6);

    UnitDefinition Monster{
        .id = monsterId,
        .name = monsterName,
        .stats = UnitStats{9, monsterStats},
        .elements = {Element::Water},
        .basicAttack = CombatUnit::MakeDefaultBasicAttack(),
    };
    return database.RegisterUnitDefinition(Monster);
}

int main()
{
    GameDatabase database;
    Random random(12345);
    if (!LoadSampleDefinitions(database) || !RegisterMonster(database))
    {
        std::cerr << "Fail to load sample data\n";
        return 1;
    }

    const auto& knightDefinition = database.GetUnitDefinition(UnitDefinitionId{10});
    const auto& monsterDefinition = database.GetUnitDefinition(UnitDefinitionId{20});

    const CombatUnitId playerId{100};
    const CombatUnitId enemyId{200};

    const TeamId playerTeam{1};
    const TeamId enemyTeam{2};

    CombatUnit knight{
        playerId, playerTeam, knightDefinition.stats, {}, knightDefinition.basicAttack, {}, knightDefinition.elements};
    CombatUnit monster{
        enemyId, enemyTeam, monsterDefinition.stats, {}, monsterDefinition.basicAttack, {}, monsterDefinition.elements};

    knight.ApplyHpDelta(knight.GetMaxHp());
    monster.ApplyHpDelta(monster.GetMaxHp());

    std::vector<CombatUnit> units{knight, monster};

    CombatEngine engine{units, database, random, playerTeam};

    engine.InitializeCombat();

    while (engine.GetCombatOutcome() == CombatOutcome::Ongoing)
    {
        engine.BeginNextTurn();

        const auto activeUnit = engine.GetActiveUnitId();
        if (!activeUnit)
        {
            std::cerr << "Failed to begin the next turn\n";
            return 1;
        }

        const auto actorId = *activeUnit;
        const CombatUnitId targetId = actorId == playerId ? enemyId : playerId;

        const auto error = engine.SubmitAction({
            .actorId = actorId,
            .data = BasicAttackAction{targetId},
        });

        if (error != ActionError::None)
        {
            std::cerr << "Attack rejected (" << static_cast<int>(error) << ")\n";
            return 1;
        }

        const auto& actorName =
            actorId == playerId ? knightDefinition.name : monsterDefinition.name;
        const auto& targetName =
            actorId == playerId ? monsterDefinition.name : knightDefinition.name;
        std::cout << actorName << " attacks " << targetName << '\n';
    }

    const auto outcome = engine.GetCombatOutcome();
    switch (outcome)
    {
    case CombatOutcome::Victory:
        std::cout << "Victory!" << "\n";
        break;

    case CombatOutcome::Defeat:
        std::cout << "Defeat!" << "\n";
        break;

    case CombatOutcome::Draw:
        std::cout << "Draw!" << "\n";
        break;
    }
}
