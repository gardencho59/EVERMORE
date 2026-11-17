#pragma once

#include <span>
#include <vector>

#include <evermore/combat/ActionError.h>
#include <evermore/combat/CombatState.h>
#include <evermore/combat/TargetRule.h>
#include <evermore/core/StrongId.h>

struct TargetValidationResult
{
    ActionError error = ActionError::None;
    std::vector<CombatUnitId> resolvedTargets;

    bool IsValid() const noexcept
    {
        return error == ActionError::None;
    }
};

class TargetResolver
{
public:
    TargetValidationResult Validate(const CombatState& state,
                                    CombatUnitId actorId,
                                    const TargetRule& rule,
                                    std::span<const CombatUnitId> requestedTargets) const;

    std::vector<CombatUnitId> GetValidTargets(const CombatState& state,
                                              CombatUnitId actorId,
                                              const TargetRule& rule) const;

private:
    ActionError ValidateTarget(const CombatUnit& actor,
                               const CombatUnit& target,
                               const TargetRule& rule) const;
};
