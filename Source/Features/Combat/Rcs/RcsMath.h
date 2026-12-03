#pragma once

#include <cmath>

namespace rcs {

struct Angles {
    float pitch{};
    float yaw{};
};

[[nodiscard]] inline bool isValid(const Angles& angles) noexcept
{
    return std::isfinite(angles.pitch) && std::isfinite(angles.yaw)
        && angles.pitch >= -89.0f && angles.pitch <= 89.0f
        && angles.yaw >= -180.0f && angles.yaw <= 180.0f;
}

[[nodiscard]] inline float normalizeYaw(float yaw) noexcept
{
    if (!std::isfinite(yaw))
        return 0.0f;
    while (yaw > 180.0f) yaw -= 360.0f;
    while (yaw < -180.0f) yaw += 360.0f;
    return yaw;
}

// Returns the view-angle correction for the change in aim punch between shots.
// The caller owns weapon/state validation and applies this to the command.
[[nodiscard]] inline Angles correction(const Angles& previousPunch,
    const Angles& currentPunch, float scale) noexcept
{
    if (!isValid(previousPunch) || !isValid(currentPunch) || !std::isfinite(scale))
        return {};

    const auto boundedScale = scale < 0.0f ? 0.0f : (scale > 2.0f ? 2.0f : scale);
    return {
        (previousPunch.pitch - currentPunch.pitch) * boundedScale,
        normalizeYaw((previousPunch.yaw - currentPunch.yaw) * boundedScale)
    };
}

[[nodiscard]] inline Angles apply(const Angles& view, const Angles& delta) noexcept
{
    if (!isValid(view) || !std::isfinite(delta.pitch) || !std::isfinite(delta.yaw))
        return view;

    auto result = Angles{view.pitch + delta.pitch, normalizeYaw(view.yaw + delta.yaw)};
    if (result.pitch > 89.0f) result.pitch = 89.0f;
    if (result.pitch < -89.0f) result.pitch = -89.0f;
    return result;
}

} // namespace rcs
