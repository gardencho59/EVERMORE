#pragma once

enum class TargetTeam
{
    Self,
    Ally,
    Enemy,
    Any
};

enum class TargetSelection
{
    Single,
    All,
    Multiple
};

enum class TargetLifeState
{
    Alive,
    Incapacitated,
    Any
};

struct TargetRule
{
    TargetTeam team;
    TargetSelection selection;
    TargetLifeState lifeState;

    int minTargets = 1;
    int maxTargets = 1;
};