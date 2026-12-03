#pragma once

#include <cstdint>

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
        static std::uint32_t previousTargetHandle = 0;
        static int ticksOnTarget = 0;
        const auto resetTarget = [&]() noexcept {
            previousTargetHandle = 0;
            ticksOnTarget = 0;
        };

        if (!userCmd || !GET_CONFIG_VAR(triggerbot_vars::Enabled)) {
            resetTarget();
            return;
        }

        const auto localPawn = hookContext.activeLocalPlayerPawn();
        if (!localPawn || !localPawn.isAlive().value_or(false) || !localPawn.isTTorCT()) {
            resetTarget();
            return;
        }

        if (GET_CONFIG_VAR(triggerbot_vars::IgnoreFlash)
            && localPawn.getRemainingFlashBangTime() > 0.0f) {
            resetTarget();
            return;
        }

        if (GET_CONFIG_VAR(triggerbot_vars::OnlyScoped)
            && !localPawn.isScoped().valueOr(false)) {
            resetTarget();
            return;
        }

        if (GET_CONFIG_VAR(triggerbot_vars::OnlySnipers)
            && !localPawn.isHoldingSniperRifle()) {
            resetTarget();
            return;
        }

        const auto targetIndex = localPawn.entityIndexUnderCrosshair();
        if (!targetIndex || *targetIndex <= 0) {
            resetTarget();
            return;
        }

        auto* targetEntity = hookContext.template make<EntitySystem>().getEntityFromIndex(*targetIndex);
        if (!targetEntity) {
            resetTarget();
            return;
        }

        const auto target = hookContext.template make<BaseEntity>(targetEntity)
            .template cast<PlayerPawn>();
        if (!target || !target.isAlive().value_or(false) || !target.isTTorCT()
            || target.baseEntity().handle() == localPawn.baseEntity().handle()
            || target.hasImmunity().valueOr(false)) {
            resetTarget();
            return;
        }

        if (GET_CONFIG_VAR(triggerbot_vars::IgnoreTeammates)
            && target.teamNumber() == localPawn.teamNumber()) {
            resetTarget();
            return;
        }

        const auto targetHandle = target.baseEntity().handle().value;
        if (targetHandle != previousTargetHandle) {
            previousTargetHandle = targetHandle;
            ticksOnTarget = 1;
        } else if (ticksOnTarget < 255) {
            ++ticksOnTarget;
        }

        // Delay is measured in consecutive command ticks on the same target.
        // Zero remains instant; one waits exactly one additional command tick.
        if (ticksOnTarget <= GET_CONFIG_VAR(triggerbot_vars::DelayTicks))
            return;

        (void)CUserCmdView::setAttack(userCmd);
    }

private:
    HookContext& hookContext;
};
