#pragma once

#include <algorithm>
#include <limits>

namespace triggerbot {

[[nodiscard]] inline bool delayElapsed(float now, float acquiredAt,
    int aimTimeMilliseconds, int reactionDelayMilliseconds) noexcept
{
    constexpr auto maxFloat = (std::numeric_limits<float>::max)();
    const auto isFinite = [](float value) noexcept {
        return value == value && value <= maxFloat && value >= -maxFloat;
    };
    if (!isFinite(now) || !isFinite(acquiredAt) || acquiredAt < 0.0f)
        return false;

    const auto aimTime = std::clamp(aimTimeMilliseconds, 0, 1000);
    const auto reactionDelay = std::clamp(reactionDelayMilliseconds, 0, 2000);
    const auto requiredSeconds = static_cast<float>(aimTime + reactionDelay) / 1000.0f;
    return now >= acquiredAt + requiredSeconds;
}

// A configured time delay must never silently disappear when the engine time
// sample is unavailable. With no time delay configured, the legacy tick-only
// path remains usable without GlobalVars::curtime().
[[nodiscard]] inline bool timeDelaySatisfied(bool hasCurrentTime, float now,
    float acquiredAt, int aimTimeMilliseconds, int reactionDelayMilliseconds) noexcept
{
    const auto aimTime = std::clamp(aimTimeMilliseconds, 0, 1000);
    const auto reactionDelay = std::clamp(reactionDelayMilliseconds, 0, 2000);
    if (aimTime == 0 && reactionDelay == 0)
        return true;
    return hasCurrentTime && delayElapsed(now, acquiredAt, aimTime, reactionDelay);
}

} // namespace triggerbot
