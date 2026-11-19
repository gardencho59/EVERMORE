#include <evermore/data/GameDatabase.h>

GameDatabase::GameDatabase()
{
    // load static data
    // validate data
    // validata between definition
}

const UnitDefinition& GameDatabase::GetUnitDefinition(UnitDefinitionId id) const
{
    return unitDefinitionData_.at(id);
}

const SkillDefinition* GameDatabase::findSkillDefinition(SkillId id) const
{
    const auto it = skillDefinitionData_.find(id);
    if (it == skillDefinitionData_.end())
    {
        return nullptr;
    }

    return &it->second;
}

bool GameDatabase::RegisterUnitDefinition(const UnitDefinition& definition)
{
    if (!definition.id.IsValid())
    {
        return false;
    }

    auto result = unitDefinitionData_.emplace(definition.id, definition);
    return result.second;
}

bool GameDatabase::RegisterSkillDefinition(const SkillDefinition& definition)
{
    if (!definition.id.IsValid())
    {
        return false;
    }

    auto result = skillDefinitionData_.emplace(definition.id, definition);
    return result.second;
}