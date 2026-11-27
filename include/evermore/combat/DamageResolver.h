#pragma once

#include <cstdint>
#include <span>

class CombatUnit;
struct CombatStats;
struct Random;

enum class DamageType
{
    Physical,
    Magical
};

enum class HitOutcome
{
    Normal,
    Critical,
    PartialEvade
};

struct DamageComponent
{
    DamageType type;
    double powerMultiplier;
};

struct DamageRequest
{
    std::span<const DamageComponent> components;

    bool canCritical = true;
};

struct DamageRoll
{
    HitOutcome outcome;
    int calculatedDamage;
};

struct DamageApplied
{
    int shieldAbsorbed;
    int actualHpDamage;
    bool targetIncapacitated;
};

class DamageResolver
{
public:
    DamageRoll Calculate(const CombatStats& attacker,
                         const CombatStats& target,
                         const DamageRequest& request,
                         Random& random) const;

    DamageApplied Apply(CombatUnit& target, const DamageRoll& roll) const;
};