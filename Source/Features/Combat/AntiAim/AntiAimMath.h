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

enum class SpinbotMode : int {
    Spin = 0,
    Jitter = 1,
    Static = 2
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

    // Reduce by descending powers-of-two multiples of 360. This is bounded
    // by the exponent range of float and avoids remainderf, which is not
    // consistently linked by the project's Windows Release configurations.
    const auto negative = yaw < 0.0f;
    auto magnitude = negative ? -yaw : yaw;
    auto divisor = 360.0f;

    while (divisor <= magnitude * 0.5f)
        divisor *= 2.0f;

    while (divisor >= 360.0f) {
        if (magnitude >= divisor)
            magnitude -= divisor;
        divisor *= 0.5f;
    }

    if (magnitude > 180.0f)
        magnitude -= 360.0f;

    return negative ? -magnitude : magnitude;
}

[[nodiscard]] inline float spinbotYaw(SpinbotMode mode, float currentYaw,
    float speed, bool jitterPositive) noexcept
{
    if (!isFinite(currentYaw) || !isFinite(speed))
        return 0.0f;

    switch (mode) {
    case SpinbotMode::Jitter:
        return normalizeYaw(currentYaw + (jitterPositive ? speed : -speed));
    case SpinbotMode::Static:
        return 180.0f;
    case SpinbotMode::Spin:
    default:
        return normalizeYaw(currentYaw + speed);
    }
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
