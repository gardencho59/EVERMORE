

#include <evermore/combat/ActionResolver.h>

ActionValidationResult ActionResolver::Validate(const CombatState& state,
                                                const GameDatabase& database,
                                                const CombatAction& action) const
{
    return ActionValidationResult();
}

ActionPrepareResult ActionResolver::Prepare(const CombatState& state,
                                            const GameDatabase& database,
                                            const CombatAction& aciton) const
{
    return ActionPrepareResult();
}
