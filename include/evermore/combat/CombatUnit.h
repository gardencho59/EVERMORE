#pragma once

#include <vector>

#include <evermore/combat/CombatStats.h>
#include <evermore/combat/EffectSpec.h>
#include <evermore/core/StrongId.h>
#include <evermore/data/UnitStats.h>

struct UnitResources
{
    int currentHp = 1;
    int currentAp = 1;
    int maxAp = 7;
    int currentShield = 0;
};

class CombatUnit
{
public:
    CombatUnit(CombatUnitId unitId,
               TeamId teamId,
               UnitStats stats,
               UnitResources resources,
               EffectGraph basicAttack = MakeDefaultBasicAttack(),
               std::vector<SkillId> equippedSkills = {},
               std::vector<Element> elements = {});

    CombatUnitId GetId() const noexcept;
    TeamId GetTeam() const noexcept;

    int GetHp() const noexcept;
    int GetMaxHp() const;

    int GetAp() const noexcept;
    int GetMaxAp() const noexcept;

    int GetShield() const noexcept;
    const EffectGraph& GetBasicAttack() const noexcept;

    bool IsIncapacitated() const noexcept;
    bool CanAct() const noexcept;

    int ApplyHpDelta(int delta);
    int ApplyApDelta(int delta);
    int ApplyShieldDelta(int delta);

    void ClearShield() noexcept;

    CombatStats GetCombatStats() const;

    bool HasEquippedSkill(const SkillId Id) const;

    static EffectGraph MakeDefaultBasicAttack();

private:

    CombatUnitId id_;
    TeamId team_;

    UnitStats stats_;

    UnitResources resources_;

    std::vector<Element> elements_;
    std::array<int, elementCount> resistance_{};

    EffectGraph basicAttack_;
    std::vector<SkillId> equippedSkills_;

    /*
    std::vector<ActiveStatus> statuses_;
    */
};