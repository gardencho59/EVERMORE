#include <cassert>
#include <vector>

#include <evermore/combat/CombatState.h>
#include <evermore/combat/TargetResolver.h>
#include <evermore/combat/TargetRule.h>

CombatUnit MakeUnit(CombatUnitId::value_type id = 10, TeamId::value_type team = 1)
{
    return CombatUnit{CombatUnitId{id}, TeamId{team}, UnitStats{}, UnitResources{}};
}

void TestInvalidActor()
{
    CombatState state{std::vector<CombatUnit>{MakeUnit(10, 1), MakeUnit(20, 2)}};
    TargetResolver resolver{};
    TargetRule rule{};
    std::vector<CombatUnitId> targets{CombatUnitId{10}};

    TargetValidationResult result = resolver.Validate(state, CombatUnitId{30}, rule, targets);

    assert(result.error == ActionError::InvalidActor);
    assert(result.resolvedTargets.empty());
}

void TestIncapacitatedActor()
{
    CombatState state{std::vector<CombatUnit>{MakeUnit(10, 1), MakeUnit(20, 2)}};
    CombatUnit* actor = state.FindUnit(CombatUnitId{10});
    assert(actor != nullptr);

    actor->ApplyHpDelta(-actor->GetHp());
    assert(actor->IsIncapacitated());

    TargetResolver resolver{};
    TargetRule rule{};
    std::vector<CombatUnitId> targets{CombatUnitId{20}};

    TargetValidationResult result = resolver.Validate(state, CombatUnitId{10}, rule, targets);

    assert(result.error == ActionError::ActorIncapcitated);
    assert(result.resolvedTargets.empty());
}

void TestSingleValidation()
{
    CombatState state{std::vector<CombatUnit>{MakeUnit(10, 1), MakeUnit(20, 2), MakeUnit(40, 2)}};
    TargetResolver targetResolver{};
    TargetRule rule{};
    rule.selection = TargetSelection::Single;
    rule.team = TargetTeam::Enemy;
    rule.lifeState = TargetLifeState::Alive;

    std::vector<CombatUnitId> targets{CombatUnitId{20}};

    TargetValidationResult result = targetResolver.Validate(state, CombatUnitId{10}, rule, targets);
    assert(result.error == ActionError::None);
    assert(result.resolvedTargets == targets);
}

void TestSingleInvalidTargetCount()
{
    CombatState state{std::vector<CombatUnit>{MakeUnit(10, 1), MakeUnit(30, 2), MakeUnit(40, 2)}};

    TargetResolver resolver{};

    TargetRule rule{};
    rule.selection = TargetSelection::Single;
    rule.team = TargetTeam::Enemy;
    rule.lifeState = TargetLifeState::Alive;

    TargetValidationResult emptyResult = resolver.Validate(state, CombatUnitId{10}, rule, {});

    assert(emptyResult.error == ActionError::InvalidTargetCount);
    assert(emptyResult.resolvedTargets.empty());

    std::vector<CombatUnitId> twoTargets{CombatUnitId{30}, CombatUnitId{40}};

    TargetValidationResult twoTargetResult =
        resolver.Validate(state, CombatUnitId{10}, rule, twoTargets);

    assert(twoTargetResult.error == ActionError::InvalidTargetCount);
    assert(twoTargetResult.resolvedTargets.empty());
}

void TestMultipleMinMaxTargetsInRange()
{
    CombatState state{std::vector<CombatUnit>{
        MakeUnit(10, 1), MakeUnit(20, 1), MakeUnit(30, 2), MakeUnit(40, 2), MakeUnit(50, 3)}};

    TargetResolver resolver{};

    TargetRule rule{};
    rule.selection = TargetSelection::Multiple;
    rule.team = TargetTeam::Enemy;
    rule.lifeState = TargetLifeState::Alive;
    rule.minTargets = 1;
    rule.maxTargets = 3;

    std::vector<CombatUnitId> singleTarget{CombatUnitId{40}};
    TargetValidationResult singleResult =
        resolver.Validate(state, CombatUnitId{10}, rule, singleTarget);
    assert(singleResult.error == ActionError::None);
    assert(singleResult.resolvedTargets == singleTarget);

    std::vector<CombatUnitId> twoTargets{CombatUnitId{40}, CombatUnitId{50}};
    TargetValidationResult twoResult = resolver.Validate(state, CombatUnitId{10}, rule, twoTargets);
    assert(twoResult.error == ActionError::None);
    assert(twoResult.resolvedTargets == twoTargets);

    std::vector<CombatUnitId> threeTargets{CombatUnitId{30}, CombatUnitId{40}, CombatUnitId{50}};
    TargetValidationResult threeResult =
        resolver.Validate(state, CombatUnitId{10}, rule, threeTargets);
    assert(threeResult.error == ActionError::None);
    assert(threeResult.resolvedTargets == threeTargets);
}

void TestMultipleMinMaxTargetsOutOfRange()
{
    CombatState state{std::vector<CombatUnit>{
        MakeUnit(10, 1), MakeUnit(20, 1), MakeUnit(30, 2), MakeUnit(40, 2), MakeUnit(50, 3)}};

    TargetResolver resolver{};

    TargetRule rule{};
    rule.selection = TargetSelection::Multiple;
    rule.team = TargetTeam::Enemy;
    rule.lifeState = TargetLifeState::Alive;
    rule.minTargets = 2;
    rule.maxTargets = 2;

    std::vector<CombatUnitId> tooFewTargets{CombatUnitId{40}};
    TargetValidationResult minResult =
        resolver.Validate(state, CombatUnitId{10}, rule, tooFewTargets);
    assert(minResult.error == ActionError::InvalidTargetCount);
    assert(minResult.resolvedTargets.empty());

    std::vector<CombatUnitId> tooManyTargets{CombatUnitId{30}, CombatUnitId{40}, CombatUnitId{50}};
    TargetValidationResult maxResult =
        resolver.Validate(state, CombatUnitId{10}, rule, tooManyTargets);
    assert(maxResult.error == ActionError::InvalidTargetCount);
    assert(maxResult.resolvedTargets.empty());
}

void TestSelfTargetTeam()
{
    CombatState state{std::vector<CombatUnit>{
        MakeUnit(10, 1), MakeUnit(20, 1), MakeUnit(30, 2), MakeUnit(40, 2)}};

    TargetResolver resolver{};

    TargetRule rule{};
    rule.selection = TargetSelection::Single;
    rule.team = TargetTeam::Self;
    rule.lifeState = TargetLifeState::Alive;

    const auto actorId = CombatUnitId{10};

    std::vector<CombatUnitId> selfTarget{actorId};
    TargetValidationResult selfResult = resolver.Validate(state, actorId, rule, selfTarget);
    assert(selfResult.error == ActionError::None);
    assert(selfResult.resolvedTargets == selfTarget);

    const auto allyId = CombatUnitId{20};

    std::vector<CombatUnitId> allyTarget{allyId};
    TargetValidationResult allyResult = resolver.Validate(state, actorId, rule, allyTarget);
    assert(allyResult.error == ActionError::InvalidTargetTeam);
    assert(allyResult.resolvedTargets.empty());

    const auto enemyId = CombatUnitId{30};

    std::vector<CombatUnitId> enemyTarget{enemyId};
    TargetValidationResult enemyResult = resolver.Validate(state, actorId, rule, enemyTarget);
    assert(enemyResult.error == ActionError::InvalidTargetTeam);
    assert(enemyResult.resolvedTargets.empty());
}

void TestAllyTargetTeam()
{
    CombatState state{std::vector<CombatUnit>{
        MakeUnit(10, 1), MakeUnit(20, 1), MakeUnit(30, 2), MakeUnit(40, 2)}};

    TargetResolver resolver{};

    TargetRule rule{};
    rule.selection = TargetSelection::Single;
    rule.team = TargetTeam::Ally;
    rule.lifeState = TargetLifeState::Alive;

    const auto actorId = CombatUnitId{10};

    std::vector<CombatUnitId> selfTarget{actorId};
    TargetValidationResult selfResult = resolver.Validate(state, actorId, rule, selfTarget);
    assert(selfResult.error == ActionError::None);
    assert(selfResult.resolvedTargets == selfTarget);

    const auto allyId = CombatUnitId{20};

    std::vector<CombatUnitId> allyTarget{allyId};
    TargetValidationResult allyResult = resolver.Validate(state, actorId, rule, allyTarget);
    assert(allyResult.error == ActionError::None);
    assert(allyResult.resolvedTargets == allyTarget);

    const auto enemyId = CombatUnitId{30};

    std::vector<CombatUnitId> enemyTarget{enemyId};
    TargetValidationResult enemyResult = resolver.Validate(state, actorId, rule, enemyTarget);
    assert(enemyResult.error == ActionError::InvalidTargetTeam);
    assert(enemyResult.resolvedTargets.empty());
}

void TestEnemyTargetTeam()
{
    CombatState state{std::vector<CombatUnit>{
        MakeUnit(10, 1), MakeUnit(20, 1), MakeUnit(30, 2), MakeUnit(40, 2)}};

    TargetResolver resolver{};

    TargetRule rule{};
    rule.selection = TargetSelection::Single;
    rule.team = TargetTeam::Enemy;
    rule.lifeState = TargetLifeState::Alive;

    const auto actorId = CombatUnitId{10};

    std::vector<CombatUnitId> selfTarget{actorId};
    TargetValidationResult selfResult = resolver.Validate(state, actorId, rule, selfTarget);
    assert(selfResult.error == ActionError::InvalidTargetTeam);
    assert(selfResult.resolvedTargets.empty());

    const auto allyId = CombatUnitId{20};

    std::vector<CombatUnitId> allyTarget{allyId};
    TargetValidationResult allyResult = resolver.Validate(state, actorId, rule, allyTarget);
    assert(allyResult.error == ActionError::InvalidTargetTeam);
    assert(allyResult.resolvedTargets.empty());

    const auto enemyId = CombatUnitId{30};

    std::vector<CombatUnitId> enemyTarget{enemyId};
    TargetValidationResult enemyResult = resolver.Validate(state, actorId, rule, enemyTarget);
    assert(enemyResult.error == ActionError::None);
    assert(enemyResult.resolvedTargets == enemyTarget);
}

void TestAnyTargetTeam()
{
    CombatState state{std::vector<CombatUnit>{
        MakeUnit(10, 1), MakeUnit(20, 1), MakeUnit(30, 2), MakeUnit(40, 2)}};

    TargetResolver resolver{};

    TargetRule rule{};
    rule.selection = TargetSelection::Single;
    rule.team = TargetTeam::Any;
    rule.lifeState = TargetLifeState::Alive;

    const auto actorId = CombatUnitId{10};

    std::vector<CombatUnitId> selfTarget{actorId};
    TargetValidationResult selfResult = resolver.Validate(state, actorId, rule, selfTarget);
    assert(selfResult.error == ActionError::None);
    assert(selfResult.resolvedTargets == selfTarget);

    const auto allyId = CombatUnitId{20};

    std::vector<CombatUnitId> allyTarget{allyId};
    TargetValidationResult allyResult = resolver.Validate(state, actorId, rule, allyTarget);
    assert(allyResult.error == ActionError::None);
    assert(allyResult.resolvedTargets == allyTarget);

    const auto enemyId = CombatUnitId{30};

    std::vector<CombatUnitId> enemyTarget{enemyId};
    TargetValidationResult enemyResult = resolver.Validate(state, actorId, rule, enemyTarget);
    assert(enemyResult.error == ActionError::None);
    assert(enemyResult.resolvedTargets == enemyTarget);
}

void TestInvalidTarget()
{
    CombatState state{std::vector<CombatUnit>{MakeUnit(10, 1), MakeUnit(20, 2)}};
    TargetResolver resolver{};
    const TargetRule rule{TargetTeam::Enemy, TargetSelection::Single, TargetLifeState::Alive};
    const std::vector<CombatUnitId> targets{CombatUnitId{999}};

    const auto result = resolver.Validate(state, CombatUnitId{10}, rule, targets);
    assert(result.error == ActionError::InvalidTarget);
    assert(result.resolvedTargets.empty());
}

void TestDuplicateTargets()
{
    CombatState state{std::vector<CombatUnit>{MakeUnit(10, 1), MakeUnit(20, 2)}};
    TargetResolver resolver{};
    const TargetRule rule{
        TargetTeam::Enemy, TargetSelection::Multiple, TargetLifeState::Alive, 2, 3};
    const std::vector<CombatUnitId> targets{CombatUnitId{20}, CombatUnitId{20}};

    const auto result = resolver.Validate(state, CombatUnitId{10}, rule, targets);
    assert(result.error == ActionError::InvalidTarget);
    assert(result.resolvedTargets.empty());
}

void TestInvalidMultipleTargetBounds()
{
    CombatState state{std::vector<CombatUnit>{MakeUnit(10, 1), MakeUnit(20, 2)}};
    TargetResolver resolver{};
    const std::vector<CombatUnitId> targets{CombatUnitId{20}};
    const std::vector<TargetRule> rules{
        {TargetTeam::Enemy, TargetSelection::Multiple, TargetLifeState::Alive, 0, 2},
        {TargetTeam::Enemy, TargetSelection::Multiple, TargetLifeState::Alive, -1, 2},
        {TargetTeam::Enemy, TargetSelection::Multiple, TargetLifeState::Alive, 1, 0},
        {TargetTeam::Enemy, TargetSelection::Multiple, TargetLifeState::Alive, 1, -1},
        {TargetTeam::Enemy, TargetSelection::Multiple, TargetLifeState::Alive, 3, 2}};

    for (const auto& rule : rules)
    {
        const auto result = resolver.Validate(state, CombatUnitId{10}, rule, targets);
        assert(result.error == ActionError::InvalidTargetCount);
        assert(result.resolvedTargets.empty());
    }
}

void TestTargetLifeStates()
{
    CombatState state{std::vector<CombatUnit>{MakeUnit(10, 1), MakeUnit(20, 2), MakeUnit(30, 2)}};
    CombatUnit* incapacitated = state.FindUnit(CombatUnitId{30});
    assert(incapacitated != nullptr);
    incapacitated->ApplyHpDelta(-incapacitated->GetHp());
    TargetResolver resolver{};

    for (const auto lifeState :
         {TargetLifeState::Alive, TargetLifeState::Incapacitated, TargetLifeState::Any})
    {
        const TargetRule rule{TargetTeam::Enemy, TargetSelection::Single, lifeState};
        for (const auto targetId : {CombatUnitId{20}, CombatUnitId{30}})
        {
            const std::vector<CombatUnitId> targets{targetId};
            const auto result = resolver.Validate(state, CombatUnitId{10}, rule, targets);
            const bool allowed =
                lifeState == TargetLifeState::Any
                || (lifeState == TargetLifeState::Alive && targetId == CombatUnitId{20})
                || (lifeState == TargetLifeState::Incapacitated && targetId == CombatUnitId{30});
            if (allowed)
            {
                assert(result.error == ActionError::None);
                assert(result.resolvedTargets == targets);
            }
            else
            {
                assert(result.error == ActionError::InvalidTarget);
                assert(result.resolvedTargets.empty());
            }
        }
    }
}

void TestMultiplePreservesRequestedOrder()
{
    CombatState state{std::vector<CombatUnit>{MakeUnit(10, 1), MakeUnit(20, 2), MakeUnit(30, 2)}};
    TargetResolver resolver{};
    const TargetRule rule{
        TargetTeam::Enemy, TargetSelection::Multiple, TargetLifeState::Alive, 1, 2};
    const std::vector<CombatUnitId> targets{CombatUnitId{30}, CombatUnitId{20}};
    const auto result = resolver.Validate(state, CombatUnitId{10}, rule, targets);
    assert(result.error == ActionError::None);
    assert(result.resolvedTargets == targets);
}

void TestAllIgnoresRequestedTargets()
{
    CombatState state{std::vector<CombatUnit>{
        MakeUnit(10, 1), MakeUnit(20, 1), MakeUnit(30, 2), MakeUnit(40, 2), MakeUnit(50, 2)}};
    CombatUnit* incapacitated = state.FindUnit(CombatUnitId{50});
    assert(incapacitated != nullptr);
    incapacitated->ApplyHpDelta(-incapacitated->GetHp());
    TargetResolver resolver{};
    const TargetRule rule{TargetTeam::Enemy, TargetSelection::All, TargetLifeState::Alive};
    const std::vector<CombatUnitId> expected{CombatUnitId{30}, CombatUnitId{40}};
    const std::vector<std::vector<CombatUnitId>> requests{
        {},
        {CombatUnitId{30}},
        {CombatUnitId{999}},
        {CombatUnitId{10}, CombatUnitId{50}, CombatUnitId{30}, CombatUnitId{30}}};

    for (const auto& requestedTargets : requests)
    {
        const auto result = resolver.Validate(state, CombatUnitId{10}, rule, requestedTargets);
        assert(result.error == ActionError::None);
        assert(result.resolvedTargets == expected);
    }
}

void TestAllWithNoValidTargets()
{
    CombatState state{std::vector<CombatUnit>{MakeUnit(10, 1), MakeUnit(20, 1)}};
    TargetResolver resolver{};
    const TargetRule rule{TargetTeam::Enemy, TargetSelection::All, TargetLifeState::Alive};
    const auto result = resolver.Validate(state, CombatUnitId{10}, rule, {});
    assert(result.error == ActionError::InvalidTarget);
    assert(result.resolvedTargets.empty());
}

void TestAllValidatesActor()
{
    CombatState state{std::vector<CombatUnit>{MakeUnit(10, 1), MakeUnit(20, 2)}};
    TargetResolver resolver{};
    const TargetRule rule{TargetTeam::Enemy, TargetSelection::All, TargetLifeState::Alive};
    const auto missingResult = resolver.Validate(state, CombatUnitId{999}, rule, {});
    assert(missingResult.error == ActionError::InvalidActor);
    assert(missingResult.resolvedTargets.empty());

    CombatUnit* actor = state.FindUnit(CombatUnitId{10});
    assert(actor != nullptr);
    actor->ApplyHpDelta(-actor->GetHp());
    const auto incapacitatedResult = resolver.Validate(state, CombatUnitId{10}, rule, {});
    assert(incapacitatedResult.error == ActionError::ActorIncapcitated);
    assert(incapacitatedResult.resolvedTargets.empty());
}

void TestGetValidTargetsFiltersTeamAndLifeState()
{
    CombatState state{std::vector<CombatUnit>{
        MakeUnit(10, 1), MakeUnit(20, 1), MakeUnit(30, 2), MakeUnit(40, 2)}};
    CombatUnit* incapacitated = state.FindUnit(CombatUnitId{40});
    assert(incapacitated != nullptr);
    incapacitated->ApplyHpDelta(-incapacitated->GetHp());
    TargetResolver resolver{};

    struct TestCase
    {
        TargetTeam team;
        TargetLifeState lifeState;
        std::vector<CombatUnitId> expected;
    };
    const std::vector<TestCase> cases{
        {TargetTeam::Self, TargetLifeState::Alive, {CombatUnitId{10}}},
        {TargetTeam::Ally, TargetLifeState::Alive, {CombatUnitId{10}, CombatUnitId{20}}},
        {TargetTeam::Enemy, TargetLifeState::Alive, {CombatUnitId{30}}},
        {TargetTeam::Enemy, TargetLifeState::Incapacitated, {CombatUnitId{40}}},
        {TargetTeam::Enemy, TargetLifeState::Any, {CombatUnitId{30}, CombatUnitId{40}}},
        {TargetTeam::Any,
         TargetLifeState::Any,
         {CombatUnitId{10}, CombatUnitId{20}, CombatUnitId{30}, CombatUnitId{40}}},
        {TargetTeam::Ally, TargetLifeState::Incapacitated, {}}};

    for (const auto& testCase : cases)
    {
        const TargetRule rule{testCase.team, TargetSelection::Single, testCase.lifeState};
        const auto targets = resolver.GetValidTargets(state, CombatUnitId{10}, rule);
        assert(targets == testCase.expected);
    }
}

void TestGetValidTargetsDoesNotLimitCandidateCount()
{
    CombatState state{std::vector<CombatUnit>{
        MakeUnit(10, 1), MakeUnit(20, 2), MakeUnit(30, 2), MakeUnit(40, 2)}};
    TargetResolver resolver{};
    const std::vector<CombatUnitId> expected{CombatUnitId{20}, CombatUnitId{30}, CombatUnitId{40}};
    for (const auto selection : {TargetSelection::Single, TargetSelection::Multiple})
    {
        const TargetRule rule{TargetTeam::Enemy, selection, TargetLifeState::Alive, 1, 1};
        assert(resolver.GetValidTargets(state, CombatUnitId{10}, rule) == expected);
    }
}

void TestGetValidTargetsWithInvalidActor()
{
    CombatState state{std::vector<CombatUnit>{MakeUnit(10, 1), MakeUnit(20, 2)}};
    TargetResolver resolver{};
    const TargetRule rule{TargetTeam::Enemy, TargetSelection::Single, TargetLifeState::Alive};
    assert(resolver.GetValidTargets(state, CombatUnitId{999}, rule).empty());

    CombatUnit* actor = state.FindUnit(CombatUnitId{10});
    assert(actor != nullptr);
    actor->ApplyHpDelta(-actor->GetHp());
    assert(resolver.GetValidTargets(state, CombatUnitId{10}, rule).empty());

    const CombatState emptyState{std::vector<CombatUnit>{}};
    assert(resolver.GetValidTargets(emptyState, CombatUnitId{10}, rule).empty());
}

int main()
{
    TestInvalidActor();
    TestIncapacitatedActor();
    TestSingleValidation();
    TestSingleInvalidTargetCount();
    TestMultipleMinMaxTargetsInRange();
    TestMultipleMinMaxTargetsOutOfRange();
    TestSelfTargetTeam();
    TestAllyTargetTeam();
    TestEnemyTargetTeam();
    TestAnyTargetTeam();
    TestInvalidTarget();
    TestDuplicateTargets();
    TestInvalidMultipleTargetBounds();
    TestTargetLifeStates();
    TestMultiplePreservesRequestedOrder();
    TestAllIgnoresRequestedTargets();
    TestAllWithNoValidTargets();
    TestAllValidatesActor();
    TestGetValidTargetsFiltersTeamAndLifeState();
    TestGetValidTargetsDoesNotLimitCandidateCount();
    TestGetValidTargetsWithInvalidActor();
}