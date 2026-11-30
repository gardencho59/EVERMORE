#pragma once

#include <unordered_map>

#include <evermore/data/Definition.h>

class GameDatabase
{

public:
    explicit GameDatabase();

    const UnitDefinition& GetUnitDefinition(UnitDefinitionId id) const;
    const SkillDefinition* FindSkillDefinition(SkillId id) const;

    bool RegisterUnitDefinition(const UnitDefinition& definition);
    bool RegisterSkillDefinition(const SkillDefinition& definition);

private:
    std::unordered_map<UnitDefinitionId, UnitDefinition> unitDefinitionData_;
    std::unordered_map<SkillId, SkillDefinition> skillDefinitionData_;
};