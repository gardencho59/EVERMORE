#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

enum class StatType : std::uint8_t
{
    Strength,
    Intelligence,
    Vitality,
    Technique,
    Agility,
    Count
};

constexpr std::size_t kStatCount = static_cast<std::size_t>(StatType::Count);

struct StatBlock
{
    int Get(StatType type) const
    {
        return values_.at(static_cast<std::size_t>(type));
    }

    void Set(StatType type, int value)
    {
        values_.at(static_cast<std::size_t>(type)) = value;
    }

private:
    std::array<int, kStatCount> values_{};
};

struct UnitStats
{
    int level = 1;
    StatBlock baseStats;
};