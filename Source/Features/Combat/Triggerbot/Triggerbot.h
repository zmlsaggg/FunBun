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
        auto& state = hookContext.featuresStates().combatFeaturesStates.triggerbotState;
        const auto resetTarget = [&]() noexcept { state.reset(); };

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

        const auto currentTime = hookContext.globalVars().curtime();
        if (currentTime.hasValue() && state.lastObservedTime >= 0.0f
            && currentTime.value() < state.lastObservedTime) {
            // Round/time reset: don't let a previous target dwell period carry
            // over into a new round or a restarted local clock.
            resetTarget();
        }

        const auto targetHandle = target.baseEntity().handle().value;
        if (targetHandle == 0) {
            resetTarget();
            return;
        }

        if (targetHandle != state.targetHandle) {
            state.targetHandle = targetHandle;
            state.ticksOnTarget = 1;
            state.targetAcquiredAt = currentTime.valueOr(-1.0f);
        } else if (state.ticksOnTarget < 255) {
            ++state.ticksOnTarget;
        }

        if (currentTime.hasValue())
            state.lastObservedTime = currentTime.value();

        // Preserve the legacy tick delay. A configured time delay is fail-closed:
        // if curtime is unavailable, the trigger does not fire early.
        const auto delayTicks = GET_CONFIG_VAR(triggerbot_vars::DelayTicks);
        if (delayTicks > 0 && state.ticksOnTarget <= static_cast<std::uint32_t>(delayTicks))
            return;

        if (state.targetAcquiredAt < 0.0f && currentTime.hasValue())
            state.targetAcquiredAt = currentTime.value();

        if (!triggerbot::timeDelaySatisfied(currentTime.hasValue(),
                currentTime.valueOr(-1.0f), state.targetAcquiredAt,
                GET_CONFIG_VAR(triggerbot_vars::AimTimeMs),
                GET_CONFIG_VAR(triggerbot_vars::DelayMilliseconds)))
            return;

        (void)CUserCmdView::setAttack(userCmd);
    }

private:
    HookContext& hookContext;
};
