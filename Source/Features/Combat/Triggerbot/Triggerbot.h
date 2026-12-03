#pragma once

#include <cstdint>

#include <Features/Combat/Triggerbot/TriggerbotTiming.h>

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
        static float targetAcquiredAt = -1.0f;
        const auto resetTarget = [&]() noexcept {
            previousTargetHandle = 0;
            ticksOnTarget = 0;
            targetAcquiredAt = -1.0f;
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
            && !localPawn.isUsingSniperRifle()) {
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
            targetAcquiredAt = hookContext.globalVars().curtime().valueOr(-1.0f);
        } else if (ticksOnTarget < 255) {
            ++ticksOnTarget;
        }

        // Preserve the legacy tick delay and add target dwell/reaction timing.
        if (targetAcquiredAt < 0.0f)
            targetAcquiredAt = hookContext.globalVars().curtime().valueOr(-1.0f);
        if (ticksOnTarget <= GET_CONFIG_VAR(triggerbot_vars::DelayTicks))
            return;
        const auto currentTime = hookContext.globalVars().curtime();
        if (currentTime.hasValue() && targetAcquiredAt >= 0.0f
            && !triggerbot::delayElapsed(currentTime.value(), targetAcquiredAt,
                GET_CONFIG_VAR(triggerbot_vars::AimTimeMs),
                GET_CONFIG_VAR(triggerbot_vars::DelayMilliseconds)))
            return;

        (void)CUserCmdView::setAttack(userCmd);
    }

private:
    HookContext& hookContext;
};
