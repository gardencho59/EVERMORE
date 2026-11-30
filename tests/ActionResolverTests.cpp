#include <array>
#include <cassert>
#include <vector>

#include <evermore/combat/ActionResolver.h>
#include <evermore/combat/CombatAction.h>
#include <evermore/combat/CombatState.h>
#include <evermore/data/GameDatabase.h>

void TestRejectsActionOutsideWaitingForAction()
{
    CombatUnitId actorId{10};
    CombatUnitId targetId{20};

    CombatUnit actor{actorId, TeamId{1}, UnitStats{}, UnitResources{}};
    CombatUnit target{targetId, TeamId{2}, UnitStats{}, UnitResources{}};

    ActionResolver resolver;
    CombatState state{{actor, target}};
    GameDatabase database;
    CombatAction action{.actorId = actorId, .data = BasicAttackAction{targetId}};

    const std::array phases{CombatPhase::Initializing,
                            CombatPhase::WaitForTurn,
                            CombatPhase::ResolvingAction,
                            CombatPhase::Finished};

    for (const auto phase : phases)
    {
        state.SetPhase(phase);

        const auto result = resolver.Validate(state, database, action);

        assert(result.error == ActionError::CombatNotReady);
    }
}

void TestRejectsIncapacitatedActor()
{
    CombatUnitId actorId{10};
    CombatUnitId targetId{20};

    CombatUnit actor{actorId, TeamId{1}, UnitStats{}, UnitResources{.currentHp = 0}};
    CombatUnit target{targetId, TeamId{2}, UnitStats{}, UnitResources{}};

    ActionResolver resolver;
    CombatState state{{actor, target}};
    GameDatabase database;
    CombatAction action{.actorId = actorId, .data = BasicAttackAction{targetId}};

    state.SetPhase(CombatPhase::WaitingForAction);

    const auto result = resolver.Validate(state, database, action);

    assert(result.error == ActionError::ActorIncapcitated);
}

void TestRejectsBasicAttackAgainstAlly()
{
    CombatUnitId actorId{10};
    CombatUnitId allyId{20};

    CombatUnit actor{actorId, TeamId{1}, UnitStats{}, UnitResources{}};
    CombatUnit ally{allyId, TeamId{1}, UnitStats{}, UnitResources{}};

    ActionResolver resolver;
    CombatState state{{actor, ally}};
    GameDatabase database;
    CombatAction action{.actorId = actorId, .data = BasicAttackAction{allyId}};

    state.SetPhase(CombatPhase::WaitingForAction);

    const auto result = resolver.Validate(state, database, action);

    assert(result.error == ActionError::InvalidTargetTeam);
}

void TestPreparesBasicAttackAgainstLivingEnemy()
{
    CombatUnitId actorId{10};
    CombatUnitId targetId{20};

    CombatUnit actor{actorId, TeamId{1}, UnitStats{}, UnitResources{}};
    CombatUnit target{targetId, TeamId{2}, UnitStats{}, UnitResources{}};

    ActionResolver resolver;
    CombatState state{{actor, target}};
    GameDatabase database;
    CombatAction action{.actorId = actorId, .data = BasicAttackAction{targetId}};

    state.SetPhase(CombatPhase::WaitingForAction);

    const auto result = resolver.Prepare(state, database, action);

    assert(result.IsValid());
    assert(result.resolvedTargets == std::vector<CombatUnitId>{targetId});
    assert(result.apCost == 0);
}

void TestRejectsBasicAttackAgainstIncapacitatedEnemy()
{
    CombatUnitId actorId{10};
    CombatUnitId targetId{20};

    CombatUnit actor{actorId, TeamId{1}, UnitStats{}, UnitResources{}};
    CombatUnit target{targetId, TeamId{2}, UnitStats{}, UnitResources{.currentHp = 0}};

    ActionResolver resolver;
    CombatState state{{actor, target}};
    GameDatabase database;
    CombatAction action{.actorId = actorId, .data = BasicAttackAction{targetId}};

    state.SetPhase(CombatPhase::WaitingForAction);

    const auto result = resolver.Prepare(state, database, action);

    assert(result.error == ActionError::InvalidTarget);
}

int main()
{
    TestRejectsActionOutsideWaitingForAction();
    TestRejectsIncapacitatedActor();
    TestRejectsBasicAttackAgainstAlly();
    TestPreparesBasicAttackAgainstLivingEnemy();
    TestRejectsBasicAttackAgainstIncapacitatedEnemy();
}