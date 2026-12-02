#pragma once

#include <Features/Combat/Triggerbot/TriggerbotConfigVariables.h>
#include <GameClient/Entities/PlayerPawn.h>
#include <GameClient/EntitySystem/EntitySystem.h>
#include <GameClient/Input/CUserCmdView.h>
#include <HookContext/HookContextMacros.h>

template <typename HookContext>
class Triggerbot {
public:
    explicit Triggerbot(HookContext& hookContext) noexcept
        : hookContext{hookContext}
    {
    }

    void run(void* userCmd) const noexcept
    {
        if (!GET_CONFIG_VAR(triggerbot_vars::Enabled))
            return;

        const auto localPawn = hookContext.activeLocalPlayerPawn();
        if (!localPawn || !localPawn.isAlive().value_or(false) || !localPawn.isTTorCT())
            return;

        const auto targetIndex = localPawn.entityIndexUnderCrosshair();
        if (!targetIndex || *targetIndex <= 0)
            return;

        const auto* targetEntity = hookContext.template make<EntitySystem>().getEntityFromIndex(*targetIndex);
        if (!targetEntity)
            return;

        const auto target = hookContext.template make<BaseEntity>(const_cast<cs2::C_BaseEntity*>(targetEntity))
            .template cast<PlayerPawn>();
        if (!target || !target.isAlive().value_or(false) || !target.isTTorCT())
            return;
        if (target.baseEntity().handle() == localPawn.baseEntity().handle())
            return;
        if (target.teamNumber() == localPawn.teamNumber() || target.hasImmunity().valueOr(false))
            return;

        (void)CUserCmdView::setAttack(userCmd);
    }

private:
    HookContext& hookContext;
};
