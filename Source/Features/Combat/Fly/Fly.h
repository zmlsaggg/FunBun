#pragma once

#include <algorithm>
#include <cstdint>

#include <SDL/SdlFunctions.h>

#include <CS2/Classes/Vector.h>
#include <GameClient/Entities/PlayerPawn.h>
#include <GameClient/Input/CUserCmdView.h>
#include <Config/ConfigVariable.h>
#include <HookContext/HookContextMacros.h>

#include "FlyConfigVariables.h"
#include "FlyState.h"

template <typename HookContext>
class Fly {
public:
    explicit Fly(HookContext& hookContext) noexcept
        : hookContext{hookContext}
    {
    }

    void run(void* userCmd = nullptr) const noexcept
    {
        auto& flyState = state();
        if (!enabled()) {
            flyState.active = false;
            flyState.velocity = {};
            return;
        }

        auto&& playerPawn = hookContext.activeLocalPlayerPawn();
        if (!playerPawn || !playerPawn.isAlive().value_or(false)) {
            flyState.active = false;
            flyState.velocity = {};
            return;
        }

        if (!playerPawn.absOrigin().hasValue()) {
            flyState.active = false;
            flyState.velocity = {};
            return;
        }

        // Use engine frame time rather than a fixed per-render-frame lerp.
        // This keeps acceleration consistent at 60/120/240 FPS and clamps
        // hitches so a long frame cannot produce an abrupt velocity jump.
        const auto rawFrameTime = hookContext.globalVars().frametime().valueOr(1.0f / 60.0f);
        const auto safeFrameTime = rawFrameTime == rawFrameTime && rawFrameTime > 0.0f && rawFrameTime < 1.0f
            ? rawFrameTime
            : (1.0f / 60.0f);
        const auto frameTime = std::clamp(safeFrameTime, 0.001f, 0.05f);
        // Rational approximation of exponential smoothing; avoids a runtime
        // expf dependency that breaks Release linking on Linux and Windows.
        const auto response = kAccelerationResponse * frameTime;
        const auto smoothing = response / (1.0f + response);

        // Do not write movement when the required runtime accessors are
        // unavailable. Falling back to a zero vector would make Fly steer
        // from an invented origin/direction and could overwrite valid motion.
        const auto currentVelocity = playerPawn.velocity();
        const auto eyeAngles = playerPawn.eyeAngles();
        if (!currentVelocity || !eyeAngles.hasValue()
            || !isFiniteVector(*currentVelocity) || !isValidEyeAngles(eyeAngles.value())) {
            flyState.active = false;
            flyState.velocity = {};
            return;
        }

        const auto targetVelocity = calculateTargetVelocity(eyeAngles.value());
        if (userCmd) {
            const auto& input = hookContext.inputState();
            const auto forwardAxis = static_cast<float>(input.keyDown(sdl3::SDL_SCANCODE_W))
                - static_cast<float>(input.keyDown(sdl3::SDL_SCANCODE_S));
            const auto sideAxis = static_cast<float>(input.keyDown(sdl3::SDL_SCANCODE_D))
                - static_cast<float>(input.keyDown(sdl3::SDL_SCANCODE_A));
            const auto verticalAxis = static_cast<float>(input.keyDown(sdl3::SDL_SCANCODE_SPACE))
                - static_cast<float>(input.keyDown(descendKey()));
            // CS2 serializes movement as Source movement units, not normalized
            // [-1, 1] axes. Standard forward/side input reaches +/-450 units.
            (void)CUserCmdView::setMovement(userCmd,
                forwardAxis * 450.0f, -sideAxis * 450.0f, verticalAxis * 320.0f);
        }
        flyState.velocity = lerpVelocity(*currentVelocity, targetVelocity, smoothing);
        flyState.active = true;
        playerPawn.setVelocity(flyState.velocity);
    }

private:
    static constexpr float kPi = 3.14159265358979f;
    static constexpr float kTwoPi = 6.28318530717959f;
    // Produces roughly the old 0.1 interpolation at 60 FPS, but is now
    // time-based instead of depending on how often the render hook runs.
    static constexpr float kAccelerationResponse = 6.3216f;

    [[nodiscard]] static constexpr float degToRad(float deg) noexcept
    {
        return deg * kPi / 180.0f;
    }

    [[nodiscard]] static bool isFiniteComponent(float value) noexcept
    {
        return value == value && value >= -100000.0f && value <= 100000.0f;
    }

    [[nodiscard]] static bool isFiniteVector(const cs2::Vector& value) noexcept
    {
        return isFiniteComponent(value.x) && isFiniteComponent(value.y) && isFiniteComponent(value.z);
    }

    [[nodiscard]] static bool isValidEyeAngles(const cs2::Vector& angles) noexcept
    {
        // CS2 eye pitch is bounded around +/-90 degrees; yaw should be
        // normalized by the engine. Reject corrupt values before trig math.
        return isFiniteComponent(angles.x) && isFiniteComponent(angles.y)
            && angles.x >= -90.0f && angles.x <= 90.0f
            && angles.y >= -360.0f && angles.y <= 360.0f;
    }

    [[nodiscard]] static float fastSin(float angle) noexcept
    {
        // Inputs are validated before reaching this function. At most two
        // constant-time reductions are needed, never an unbounded loop.
        if (angle > kPi)
            angle -= kTwoPi;
        if (angle < -kPi)
            angle += kTwoPi;

        const auto sign = angle < 0.0f ? -1.0f : 1.0f;
        const auto x = angle * sign;
        const auto parabola = (4.0f / kPi) * x - (4.0f / (kPi * kPi)) * x * x;
        return sign * (parabola + 0.225f * (parabola * parabola - parabola));
    }

    [[nodiscard]] static float fastCos(float angle) noexcept
    {
        return fastSin(angle + kPi * 0.5f);
    }

    [[nodiscard]] bool enabled() const noexcept
    {
        return GET_CONFIG_VAR(fly_vars::Enabled);
    }

    [[nodiscard]] float speedMultiplier() const noexcept
    {
        const auto value = GET_CONFIG_VAR(fly_vars::SpeedMultiplier);
        return value < 0.1f ? 0.1f : (value > 5.0f ? 5.0f : value);
    }

    [[nodiscard]] float speed() const noexcept
    {
        return 300.0f * speedMultiplier();
    }

    [[nodiscard]] float verticalSpeed() const noexcept
    {
        return 200.0f * speedMultiplier();
    }

    [[nodiscard]] std::uint32_t descendKey() const noexcept
    {
        switch (GET_CONFIG_VAR(fly_vars::FlyKey)) {
        case 1: return sdl3::SDL_SCANCODE_LCTRL;
        case 2: return sdl3::SDL_SCANCODE_LALT;
        default: return sdl3::SDL_SCANCODE_LSHIFT;
        }
    }

    [[nodiscard]] cs2::Vector calculateTargetVelocity(const cs2::Vector& angles) const noexcept
    {
        const auto pitch = degToRad(angles.x);
        const auto yaw = degToRad(angles.y);

        const auto sinPitch = fastSin(pitch);
        const auto cosPitch = fastCos(pitch);
        const auto sinYaw = fastSin(yaw);
        const auto cosYaw = fastCos(yaw);
        const cs2::Vector forward{cosPitch * cosYaw, cosPitch * sinYaw, -sinPitch};
        const cs2::Vector right{sinYaw, -cosYaw, 0.0f};

        const auto& input = hookContext.inputState();
        const auto forwardAxis = static_cast<float>(input.keyDown(sdl3::SDL_SCANCODE_W))
            - static_cast<float>(input.keyDown(sdl3::SDL_SCANCODE_S));
        const auto sideAxis = static_cast<float>(input.keyDown(sdl3::SDL_SCANCODE_D))
            - static_cast<float>(input.keyDown(sdl3::SDL_SCANCODE_A));
        const auto verticalAxis = static_cast<float>(input.keyDown(sdl3::SDL_SCANCODE_SPACE))
            - static_cast<float>(input.keyDown(descendKey()));

        auto target = forward * (forwardAxis * speed())
            + right * (sideAxis * speed())
            + cs2::Vector{0.0f, 0.0f, verticalAxis * verticalSpeed()};

        // Normalize active movement axes without sqrtf: two simultaneous
        // axes use 1/sqrt(2), three use 1/sqrt(3). This keeps diagonal and
        // combined vertical movement within the configured maximum speed.
        const auto activeAxes = static_cast<unsigned>(forwardAxis != 0.0f)
            + static_cast<unsigned>(sideAxis != 0.0f)
            + static_cast<unsigned>(verticalAxis != 0.0f);
        if (activeAxes == 2)
            target = target * 0.70710678f;
        else if (activeAxes == 3)
            target = target * 0.57735027f;

        return target;
    }

    [[nodiscard]] static cs2::Vector lerpVelocity(const cs2::Vector& from, const cs2::Vector& to, float factor) noexcept
    {
        return cs2::Vector{
            from.x + (to.x - from.x) * factor,
            from.y + (to.y - from.y) * factor,
            from.z + (to.z - from.z) * factor
        };
    }

    [[nodiscard]] auto& state() const noexcept
    {
        return hookContext.featuresStates().combatFeaturesStates.flyState;
    }

    HookContext& hookContext;
};
