#include <variant>

#include <evermore/data/GameDatabase.h>

namespace
{
bool HasValidDamageElements(const EffectGraph& graph)
{
    for (const auto& node : graph.nodes)
    {
        const auto* damage = std::get_if<DamageEffect>(&node.data);
        if (!damage)
        {
            continue;
        }

        for (const auto& component : damage->components)
        {
            if (component.element != Element::None && !IsTypedElement(component.element))
            {
                return false;
            }
        }
    }

    return true;
}
} // namespace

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

const SkillDefinition* GameDatabase::FindSkillDefinition(SkillId id) const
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

    const auto& elements = definition.elements;
    const bool isExplicitlyNeutral = elements.size() == 1 && elements.front() == Element::None;

    if (!isExplicitlyNeutral)
    {
        for (Element element : definition.elements)
        {
            if (!IsTypedElement(element))
            {
                return false;
            }
        }
    }

    if (!HasValidDamageElements(definition.basicAttack))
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

    if (!HasValidDamageElements(definition.effects))
    {
        return false;
    }

    auto result = skillDefinitionData_.emplace(definition.id, definition);
    return result.second;
}