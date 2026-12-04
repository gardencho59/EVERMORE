
#include <evermore/combat/CombatUnit.h>
#include <evermore/data/Definition.h>
#include <evermore/data/Element.h>
#include <evermore/data/GameDatabase.h>
#include <evermore/data/SampleDefinition.h>

bool LoadSampleDefinitions(GameDatabase& database)
{
    UnitDefinitionId sampleId{10};
    std::string sampleName = "Sample Knight";
    StatBlock sampleStats;
    sampleStats.Set(StatType::Strength, 6);
    sampleStats.Set(StatType::Intelligence, 12);
    sampleStats.Set(StatType::Vitality, 9);
    sampleStats.Set(StatType::Technique, 8);
    sampleStats.Set(StatType::Agility, 10);

    UnitDefinition sampleKnight{
        .id = sampleId,
        .name = sampleName,
        .stats = UnitStats{15, sampleStats},
        .elements = {Element::Sun},
        .basicAttack = CombatUnit::MakeDefaultBasicAttack(),
    };

    return database.RegisterUnitDefinition(sampleKnight);
}

bool RegisterSampleDamageSkill(GameDatabase& database)
{
    const SkillId skillId{100};

    const TargetRule rule{
        .team = TargetTeam::Enemy,
        .selection = TargetSelection::Single,
        .lifeState = TargetLifeState::Alive,
    };

    const EffectSpec attack{
        .target =
            EffectTarget{
                .team = TargetTeam::Enemy,
                .targetMode = EffectTargetMode::Targeted,
            },
        .data =
            DamageEffect{
                .components =
                    {
                        {.type = DamageType::Physical,
                         .element = Element::Sun,
                         .powerMultiplier = 2.0},
                    },
            },
    };

    const EffectGraph skillGraph{
        .nodes = {attack},
        .roots = {0},
    };

    SkillDefinition skillDefinition{
        .id = skillId,
        .apCost = 2,
        .rule = rule,
        .effects = skillGraph,
    };

    return database.RegisterSkillDefinition(skillDefinition);
}

bool RegisterSampleHealSkill(GameDatabase& database)
{
    const SkillId skillId{101};

    const TargetRule rule{
        .team = TargetTeam::Ally,
        .selection = TargetSelection::Single,
        .lifeState = TargetLifeState::Alive,
    };

    const EffectSpec heal{
        .target =
            EffectTarget{
                .team = TargetTeam::Ally,
                .targetMode = EffectTargetMode::Targeted,
            },
        .data =
            HealEffect{
                .baseAmount = 5,
                .healMultiplier = 0.5,
            },
    };

    const EffectGraph skillGraph{
        .nodes = {heal},
        .roots = {0},
    };

    SkillDefinition skillDefinition{
        .id = skillId,
        .apCost = 2,
        .rule = rule,
        .effects = skillGraph,
    };

    return database.RegisterSkillDefinition(skillDefinition);
}

bool RegisterSampleShieldSkill(GameDatabase& database)
{
    const SkillId skillId{102};

    const TargetRule rule{
        .team = TargetTeam::Ally,
        .selection = TargetSelection::Single,
        .lifeState = TargetLifeState::Alive,
    };

    const EffectSpec shield{
        .target =
            EffectTarget{
                .team = TargetTeam::Ally,
                .targetMode = EffectTargetMode::Targeted,
            },
        .data =
            ShieldEffect{
                .baseAmount = 10,
                .shieldMultiplier = 1.0,
            },
    };

    const EffectGraph skillGraph{
        .nodes = {shield},
        .roots = {0},
    };

    SkillDefinition skillDefinition{
        .id = skillId,
        .apCost = 2,
        .rule = rule,
        .effects = skillGraph,
    };

    return database.RegisterSkillDefinition(skillDefinition);
}