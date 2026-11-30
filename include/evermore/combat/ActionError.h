#pragma once

enum class ActionError
{
    None,

    CombatNotReady,
    InvalidActor,
    NotActorsTurn,
    ActorIncapcitated,
    ActorCannotAct,

    InvalidSkill,
    SkillNotEquipped,
    InsufficientAP,

    InvalidItem,
    ItemUnavailable,

    InvalidTarget,
    InvalidTargetCount,
    InvalidTargetTeam,
    TargetIncapcitated,
    TargetBlockedByTaunt,

    UnsupportedAction
};