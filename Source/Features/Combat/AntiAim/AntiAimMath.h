#pragma once

#include <cfloat>
#include <cmath>

namespace anti_aim {

[[nodiscard]] inline bool isFinite(float value) noexcept
{
    return value == value && value <= FLT_MAX && value >= -FLT_MAX;
}

enum class PitchMode : int {
    Off = 0,
    Down = 1,
    Up = 2,
    Level = 3
};

enum class YawMode : int {
    Off = 0,
    Backward = 1,
    Spin = 2,
    Jitter = 3,
    AtTargets = 4
};

enum class ManualDirection : int {
    None = 0,
    Left = 1,
    Right = 2,
    Back = 3
};

[[nodiscard]] inline float normalizeYaw(float yaw) noexcept
{
    if (!isFinite(yaw))
        return 0.0f;

    // Constant-time wrapping is important here: a finite but corrupted
    // angle can be many orders of magnitude outside the normal range. The
    // previous subtract-in-a-loop implementation could effectively hang the
    // game thread when handed such a value.
    return std::remainder(yaw, 360.0f);
}

[[nodiscard]] inline float clampPitch(float pitch) noexcept
{
    if (!isFinite(pitch))
        return 0.0f;
    if (pitch > 89.0f)
        return 89.0f;
    if (pitch < -89.0f)
        return -89.0f;
    return pitch;
}

[[nodiscard]] inline float pitchForMode(PitchMode mode, float currentPitch) noexcept
{
    switch (mode) {
    case PitchMode::Down: return 89.0f;
    case PitchMode::Up: return -89.0f;
    case PitchMode::Level: return 0.0f;
    case PitchMode::Off:
    default: return clampPitch(currentPitch);
    }
}

[[nodiscard]] inline float yawForMode(YawMode mode, float viewYaw, float targetYaw,
    float spinOffset, float jitterOffset) noexcept
{
    switch (mode) {
    case YawMode::Backward:
        return normalizeYaw(viewYaw + 180.0f);
    case YawMode::Spin:
        return normalizeYaw(viewYaw + spinOffset);
    case YawMode::Jitter:
        return normalizeYaw(viewYaw + jitterOffset);
    case YawMode::AtTargets:
        return normalizeYaw(targetYaw + 180.0f);
    case YawMode::Off:
    default:
        return normalizeYaw(viewYaw);
    }
}

[[nodiscard]] inline float yawToTarget(float fromX, float fromY, float toX, float toY) noexcept
{
    const auto deltaX = toX - fromX;
    const auto deltaY = toY - fromY;
    if (!isFinite(deltaX) || !isFinite(deltaY)
        || (deltaX == 0.0f && deltaY == 0.0f))
        return 0.0f;
    constexpr float radiansToDegrees = 57.29577951308232f;
    return normalizeYaw(std::atan2(deltaY, deltaX) * radiansToDegrees);
}

} // namespace anti_aim
