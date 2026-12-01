#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>

#include <Config/ConfigVariables.h>
#include <Features/Combat/Spinbot/SpinbotConfigVariables.h>
#include <CS2/Classes/CCSGOInput.h>
#include "CSGOInputCallback.h"
#include <Vmt/VmtLengthCalculator.h>
#include <Vmt/VmtSwapper.h>

class CSGOInputHook {
public:
    using SetViewAngles = void(cs2::CCSGOInput*, int, float*);
    using GetViewAngles = float*(cs2::CCSGOInput*, int);

    CSGOInputHook(cs2::CCSGOInput** inputPointer, cs2::CCSGOInput::CreateMove* expectedCreateMove,
        SetViewAngles* setViewAngles, GetViewAngles* getViewAngles, ConfigVariables* configVariables,
        CSGOInputCreateMoveCallback createMoveCallback, const VmtLengthCalculator& vmtLengthCalculator) noexcept
        : inputPointer{inputPointer}, expectedCreateMove{expectedCreateMove},
          setViewAngles{setViewAngles}, getViewAngles{getViewAngles},
          configVariables{configVariables}, createMoveCallback{createMoveCallback},
          vmtLengthCalculator{vmtLengthCalculator}
    {
    }

    [[nodiscard]] cs2::CCSGOInput::CreateMove* getOriginalCreateMove() const noexcept { return originalCreateMove; }

    [[nodiscard]] bool isInstalled() const noexcept
    {
        if (!hook.wasEverInstalled() || !inputPointer || !*inputPointer) return false;
        auto** objectVmt = reinterpret_cast<std::uintptr_t**>(*inputPointer);
        return hook.isInstalled(*objectVmt);
    }

    [[nodiscard]] bool install() noexcept
    {
        if (!inputPointer || !*inputPointer || !expectedCreateMove || hook.wasEverInstalled()) return false;
        auto** objectVmt = reinterpret_cast<std::uintptr_t**>(*inputPointer);
        if (!objectVmt || !*objectVmt) return false;
        const auto length = static_cast<std::size_t>(vmtLengthCalculator(*objectVmt));
        if (length == 0) return false;
        const auto expectedAddress = reinterpret_cast<std::uintptr_t>(expectedCreateMove);
        std::size_t slot = length;
        for (std::size_t i = 0; i < length; ++i) {
            if ((*objectVmt)[i] == expectedAddress) { slot = i; break; }
        }
        if (slot == length) return false;
        originalCreateMove = reinterpret_cast<cs2::CCSGOInput::CreateMove*>((*objectVmt)[slot]);
        activeInstance = this;
        if (!hook.install(vmtLengthCalculator, *objectVmt)) {
            activeInstance = nullptr;
            originalCreateMove = nullptr;
            return false;
        }
        (void)hook.hook(slot, &onCreateMove);
        createMoveSlot = slot;
        return true;
    }

    void uninstall() noexcept
    {
        if (inputPointer && *inputPointer && hook.wasEverInstalled()) {
            auto** objectVmt = reinterpret_cast<std::uintptr_t**>(*inputPointer);
            hook.uninstall(*objectVmt);
        }
        if (activeInstance == this) activeInstance = nullptr;
        originalCreateMove = nullptr;
    }

private:
    static float normalizeYaw(float yaw) noexcept
    {
        while (yaw > 180.0f) yaw -= 360.0f;
        while (yaw < -180.0f) yaw += 360.0f;
        return yaw;
    }

    void applySpinbot(cs2::CCSGOInput* input, int slot) noexcept
    {
        if (!configVariables || !setViewAngles || !getViewAngles
            || !configVariables->getVariableValue<spinbot_vars::Enabled>())
            return;

        auto* angles = getViewAngles(input, slot);
        if (!angles) return;
        const float pitch = angles[0];
        const float currentYaw = angles[1];
        const float roll = angles[2];
        if (!(pitch >= -90.0f && pitch <= 90.0f)
            || !(currentYaw >= -360.0f && currentYaw <= 360.0f)
            || !(roll >= -50.0f && roll <= 50.0f))
            return;

        constexpr float speeds[]{3.0f, 7.0f, 12.0f, 20.0f, 30.0f};
        const auto speedIndex = std::clamp(configVariables->getVariableValue<spinbot_vars::Speed>(), 0, 4);
        const auto speed = speeds[speedIndex];
        const auto mode = configVariables->getVariableValue<spinbot_vars::Mode>();
        float nextYaw = currentYaw;
        if (mode == 1) {
            jitterPositive = !jitterPositive;
            nextYaw += jitterPositive ? speed : -speed;
        } else if (mode == 2) {
            nextYaw = 180.0f;
        } else {
            nextYaw += speed;
        }
        float nextAngles[3]{pitch, normalizeYaw(nextYaw), roll};
        setViewAngles(input, slot, nextAngles);
    }

    static void onCreateMove(cs2::CCSGOInput* thisptr, int slot, char commandType) noexcept
    {
        const auto instance = activeInstance;
        if (!instance || !instance->originalCreateMove) return;

        // Let the game construct/update this tick's command before features inspect it.
        instance->originalCreateMove(thisptr, slot, commandType);
        if (instance->createMoveCallback)
            instance->createMoveCallback(thisptr, slot, commandType);
        instance->applySpinbot(thisptr, slot);
    }

    inline static CSGOInputHook* activeInstance{nullptr};
    inline static bool jitterPositive{false};
    cs2::CCSGOInput** inputPointer{};
    cs2::CCSGOInput::CreateMove* expectedCreateMove{};
    SetViewAngles* setViewAngles{};
    GetViewAngles* getViewAngles{};
    ConfigVariables* configVariables{};
    CSGOInputCreateMoveCallback createMoveCallback{};
    VmtLengthCalculator vmtLengthCalculator;
    VmtSwapper hook;
    cs2::CCSGOInput::CreateMove* originalCreateMove{nullptr};
    std::size_t createMoveSlot{};
};
