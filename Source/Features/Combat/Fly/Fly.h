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

    void onUnload() const noexcept
    {
        auto& flyState = state();
        auto&& playerPawn = hookContext.activeLocalPlayerPawn();
        restoreMoveType(playerPawn, flyState);
        flyState.active = false;
        flyState.velocity = {};
    }

    void run(void* userCmd = nullptr) const noexcept
    {
        auto& flyState = state();
        auto&& playerPawn = hookContext.activeLocalPlayerPawn();

        if (!enabled()) {
            restoreMoveType(playerPawn, flyState);
            flyState.active = false;
            flyState.velocity = {};
            return;
        }

        if (!playerPawn || !playerPawn.isAlive().value_or(false)) {
            restoreMoveType(playerPawn, flyState);
            flyState.active = false;
            flyState.velocity = {};
            return;
        }

        if (!playerPawn.absOrigin().hasValue()) {
            restoreMoveType(playerPawn, flyState);
            flyState.active = false;
            flyState.velocity = {};
            return;
        }

        // Capture the original movement type once per pawn. If the local pawn
        // changes (death/respawn), never write the old pawn's state into the new one.
        const auto pawnHandle = playerPawn.baseEntity().handle().value;
        if (!flyState.hasOriginalMoveType || flyState.pawnHandle != pawnHandle) {
            const auto originalMoveType = playerPawn.actualMoveType();
            if (!originalMoveType || *originalMoveType == kNoClipMoveType) {
                flyState.active = false;
                flyState.velocity = {};
                return;
            }
            // A respawn creates a new pawn. Never carry the previous pawn's
            // momentum into the new one.
            flyState.velocity = {};
            flyState.pawnHandle = pawnHandle;
            flyState.originalMoveType = *originalMoveType;
            flyState.hasOriginalMoveType = true;
        }

        // GetAbsVelocity is an optional pattern. Its absence must not disable
        // Fly when the independently resolved SetAbsVelocity function exists.
        // Keep the last commanded velocity as the smoothing origin in that case.
        const auto currentVelocity = playerPawn.velocity();
        const auto eyeAngles = playerPawn.eyeAngles();
        if (!eyeAngles.hasValue() || !isValidEyeAngles(eyeAngles.value())) {
            restoreMoveType(playerPawn, flyState);
            flyState.active = false;
            flyState.velocity = {};
            return;
        }
        const auto startingVelocity = currentVelocity && isFiniteVector(*currentVelocity)
            ? *currentVelocity
            : (isFiniteVector(flyState.velocity) ? flyState.velocity : cs2::Vector{});

        // MOVETYPE_NOCLIP is 7 in the current CS2 client MoveType_t schema.
        // Change only m_nActualMoveType (the local simulation mode); leave the
        // networked m_MoveType untouched and restore the captured value on disable.
        if (!playerPawn.setActualMoveType(kNoClipMoveType)) {
            restoreMoveType(playerPawn, flyState);
            flyState.active = false;
            flyState.velocity = {};
            return;
        }

        // Use engine frame time rather than a fixed per-render-frame lerp.
        const auto rawFrameTime = hookContext.globalVars().frametime().valueOr(1.0f / 60.0f);
        const auto safeFrameTime = rawFrameTime == rawFrameTime && rawFrameTime > 0.0f && rawFrameTime < 1.0f
            ? rawFrameTime
            : (1.0f / 60.0f);
        const auto frameTime = std::clamp(safeFrameTime, 0.001f, 0.05f);
        const auto response = kAccelerationResponse * frameTime;
        const auto smoothing = response / (1.0f + response);

        const auto& input = hookContext.inputState();
        std::uint64_t commandButtons{};
        const auto hasCommandButtons = userCmd && CUserCmdView::getButtons(userCmd, commandButtons);
        constexpr std::uint64_t kInJump = 1ULL << 1;
        constexpr std::uint64_t kInForward = 1ULL << 3;
        constexpr std::uint64_t kInBack = 1ULL << 4;
        constexpr std::uint64_t kInMoveLeft = 1ULL << 9;
        constexpr std::uint64_t kInMoveRight = 1ULL << 10;

        const auto forwardAxis = hasCommandButtons
            ? static_cast<float>((commandButtons & kInForward) != 0) - static_cast<float>((commandButtons & kInBack) != 0)
            : static_cast<float>(input.keyDown(sdl3::SDL_SCANCODE_W)) - static_cast<float>(input.keyDown(sdl3::SDL_SCANCODE_S));
        const auto sideAxis = hasCommandButtons
            ? static_cast<float>((commandButtons & kInMoveRight) != 0) - static_cast<float>((commandButtons & kInMoveLeft) != 0)
            : static_cast<float>(input.keyDown(sdl3::SDL_SCANCODE_D)) - static_cast<float>(input.keyDown(sdl3::SDL_SCANCODE_A));
        const auto jumpAxis = hasCommandButtons
            ? static_cast<float>((commandButtons & kInJump) != 0)
            : static_cast<float>(input.keyDown(sdl3::SDL_SCANCODE_SPACE));
        const auto verticalAxis = jumpAxis - static_cast<float>(input.keyDown(descendKey()));

        const auto targetVelocity = calculateTargetVelocity(eyeAngles.value(), forwardAxis, sideAxis, verticalAxis);
        const auto movementCommandWritten = userCmd && CUserCmdView::setMovement(userCmd,
            forwardAxis * 450.0f, -sideAxis * 450.0f, verticalAxis * 320.0f);

        flyState.velocity = lerpVelocity(startingVelocity, targetVelocity, smoothing);
        const auto velocityWritten = playerPawn.setVelocity(flyState.velocity);
        flyState.active = movementCommandWritten || velocityWritten;
        if (!flyState.active) {
            restoreMoveType(playerPawn, flyState);
            flyState.velocity = {};
        }
    }

private:
    static constexpr float kPi = 3.14159265358979f;
    static constexpr float kTwoPi = 6.28318530717959f;
    // Produces roughly the old 0.1 interpolation at 60 FPS, but is now
    // time-based instead of depending on how often the render hook runs.
    static constexpr float kAccelerationResponse = 6.3216f;

    static constexpr std::uint8_t kNoClipMoveType = 7;

    void restoreMoveType(auto&& playerPawn, FlyState& flyState) const noexcept
    {
        if (!flyState.hasOriginalMoveType)
            return;

        if (playerPawn && playerPawn.baseEntity().handle().value == flyState.pawnHandle) {
            const auto currentMoveType = playerPawn.actualMoveType();
            if (currentMoveType && *currentMoveType == kNoClipMoveType)
                (void)playerPawn.setActualMoveType(flyState.originalMoveType);
            flyState.hasOriginalMoveType = false;
        }
    }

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

    [[nodiscard]] cs2::Vector calculateTargetVelocity(const cs2::Vector& angles,
        float forwardAxis, float sideAxis, float verticalAxis) const noexcept
    {
        const auto pitch = degToRad(angles.x);
        const auto yaw = degToRad(angles.y);

        const auto sinPitch = fastSin(pitch);
        const auto cosPitch = fastCos(pitch);
        const auto sinYaw = fastSin(yaw);
        const auto cosYaw = fastCos(yaw);
        const cs2::Vector forward{cosPitch * cosYaw, cosPitch * sinYaw, -sinPitch};
        const cs2::Vector right{sinYaw, -cosYaw, 0.0f};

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
