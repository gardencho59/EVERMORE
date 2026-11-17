#pragma once

#include <evermore/combat/ActionError.h>
#include <evermore/combat/CombatAction.h>
#include <evermore/combat/CombatState.h>
#include <evermore/data/GameDatabase.h>

struct ActionValidationResult
{
    ActionError error = ActionError::None;

    bool IsValid() const noexcept
    {
        return error == ActionError::None;
    }
};

struct ActionPrepareResult {};

class ActionResolver
{
public:
    ActionValidationResult Validate(const CombatState& state,
                                    const GameDatabase& database,
                                    const CombatAction& action) const;

    ActionPrepareResult Prepare(const CombatState& state,
                                const GameDatabase& database,
                                const CombatAction& aciton) const;
};