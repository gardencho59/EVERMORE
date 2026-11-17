#include <iostream>
#include <string>

#include <evermore/data/Definition.h>
#include <evermore/data/GameDatabase.h>
#include <evermore/data/SampleDefinition.h>

int main()
{
    GameDatabase database;

    if (!LoadSampleDefinitions(database))
    {
        std::cerr << "Fail to load sample data\n";
        return 1;
    }

    const auto& knight = database.GetUnitDefinition(UnitDefinitionId(10));

    std::cout << "Definition ID: " << knight.id.Value() << "\n";
    std::cout << "Name : " << knight.name << "\n";
    std::cout << "STR " << knight.stats.baseStats.Get(StatType::Strength) << " INT "
              << knight.stats.baseStats.Get(StatType::Intelligence) << " VIT "
              << knight.stats.baseStats.Get(StatType::Vitality) << " TEC "
              << knight.stats.baseStats.Get(StatType::Technique) << " AGI "
              << knight.stats.baseStats.Get(StatType::Agility) << '\n';

    return 0;
}