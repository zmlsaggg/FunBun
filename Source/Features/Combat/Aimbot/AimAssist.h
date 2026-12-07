#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace aim_assist {

enum class Mode : std::uint8_t {
    Smooth,
    Magnet,
    Snap
};

struct Step {
    float pitch{};
    float yaw{};
};

struct Parameters {
    Mode mode{Mode::Smooth};
    float smooth{5.0f};
    float strength{65.0f};
    float deadzone{0.05f};
    float speed{180.0f};
    float snapFov{2.0f};
};

// Time-based response adapted from the GameSense CS2 LegitAimbot/AimAssist
// implementation. The exponential blend keeps response consistent when the
// command callback frequency changes; the speed cap prevents overshooting.
[[nodiscard]] inline Step step(float pitch, float yaw, float deltaTime,
    const Parameters& parameters) noexcept
{
    if (!std::isfinite(pitch) || !std::isfinite(yaw) || !std::isfinite(deltaTime)
        || deltaTime <= 0.0f || !std::isfinite(parameters.smooth)
        || !std::isfinite(parameters.strength) || !std::isfinite(parameters.speed)
        || !std::isfinite(parameters.deadzone) || !std::isfinite(parameters.snapFov))
        return {};

    yaw = std::remainder(yaw, 360.0f);
    const float distance = std::hypot(pitch, yaw);
    if (!std::isfinite(distance) || distance <= std::max(0.0f, parameters.deadzone))
        return {};

    if (parameters.mode == Mode::Snap && distance <= std::max(0.0f, parameters.snapFov))
        return {pitch, yaw};

    const float smooth = std::max(1.0f, parameters.smooth);
    const float blend = 1.0f - std::exp(-deltaTime * 64.0f / smooth);
    float factor = blend * std::clamp(parameters.strength / 100.0f, 0.0f, 1.0f);

    if (parameters.mode == Mode::Magnet) {
        const float magnetRadius = std::max(0.1f, parameters.snapFov * 2.0f);
        factor *= std::clamp(1.0f - distance / magnetRadius, 0.15f, 1.0f);
    }

    const float maximumStep = std::max(0.0f, parameters.speed) * deltaTime;
    factor = std::min(factor, maximumStep / distance);
    return {pitch * factor, yaw * factor};
}

struct Acquisition {
    std::uint32_t handle{};
    std::uint32_t previous{};
    float started{};
    float lastTime{};

    [[nodiscard]] bool ready(std::uint32_t nextHandle, float now,
        float reactionDelay, float switchDelay) noexcept
    {
        if (nextHandle == 0 || !std::isfinite(now)
            || !std::isfinite(reactionDelay) || !std::isfinite(switchDelay)) {
            reset();
            return false;
        }

        if (now < lastTime)
            reset();

        if (handle != nextHandle) {
            previous = handle;
            handle = nextHandle;
            started = now;
        }
        lastTime = now;

        const float requiredDelay = std::max(0.0f, previous != 0 ? switchDelay : reactionDelay);
        return now - started >= requiredDelay;
    }

    void reset() noexcept
    {
        *this = {};
    }
};

} // namespace aim_assist
