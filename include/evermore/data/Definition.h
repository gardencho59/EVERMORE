#pragma once

#include <string>

#include <evermore/core/StrongId.h>
#include <evermore/data/UnitStats.h>

struct UnitDefinition
{
    UnitDefinitionId id;
    std::string name;
    UnitStats stats;
};