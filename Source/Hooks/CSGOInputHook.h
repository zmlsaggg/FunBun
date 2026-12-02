#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>

#include <Config/ConfigVariables.h>
#include <Features/Combat/Spinbot/SpinbotConfigVariables.h>
#include <CS2/Classes/CCSGOInput.h>
#include <GameClient/Input/CUserCmdView.h>
#include "CSGOInputCallback.h"
#include <Vmt/VmtLengthCalculator.h>
#include <Vmt/VmtSwapper.h>

class CSGOInputHook {
public:
    using SetViewAngles = void(cs2::CCSGOInput*, int, float*);
    using GetViewAngles = float*(cs2::CCSGOInput*, int);
    using CreateMoveUserCmd = bool(cs2::CCSGOInput*, int, void*);

    CSGOInputHook(cs2::CCSGOInput** inputPointer, cs2::CCSGOInput::CreateMove* expectedCreateMove,
        CreateMoveUserCmd* expectedCreateMoveUserCmd, SetViewAngles* setViewAngles, GetViewAngles* getViewAngles,
        ConfigVariables* configVariables, CSGOInputCreateMoveCallback createMoveCallback,
        CSGOInputUserCmdCallback userCmdCallback, const VmtLengthCalculator& vmtLengthCalculator) noexcept
        : inputPointer{inputPointer}, expectedCreateMove{expectedCreateMove},
          expectedCreateMoveUserCmd{expectedCreateMoveUserCmd},
          setViewAngles{setViewAngles}, getViewAngles{getViewAngles},
          configVariables{configVariables}, createMoveCallback{createMoveCallback},
          userCmdCallback{userCmdCallback}, vmtLengthCalculator{vmtLengthCalculator}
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
        std::size_t userCmdSlot = length;
        const auto expectedUserCmdAddress = reinterpret_cast<std::uintptr_t>(expectedCreateMoveUserCmd);
        for (std::size_t i = 0; i < length; ++i) {
            if ((*objectVmt)[i] == expectedAddress)
                slot = i;
            if (expectedCreateMoveUserCmd && (*objectVmt)[i] == expectedUserCmdAddress)
                userCmdSlot = i;
        }
        if (slot == length) return false;

        originalCreateMove = reinterpret_cast<cs2::CCSGOInput::CreateMove*>((*objectVmt)[slot]);
        if (userCmdSlot != length && userCmdSlot != slot)
            originalCreateMoveUserCmd = reinterpret_cast<CreateMoveUserCmd*>((*objectVmt)[userCmdSlot]);

        activeInstance = this;
        if (!hook.install(vmtLengthCalculator, *objectVmt)) {
            activeInstance = nullptr;
            originalCreateMove = nullptr;
            originalCreateMoveUserCmd = nullptr;
            return false;
        }

        (void)hook.hook(slot, &onCreateMove);
        createMoveSlot = slot;
        if (userCmdSlot != length && userCmdSlot != slot) {
            (void)hook.hook(userCmdSlot, &onCreateMoveUserCmd);
        }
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
        originalCreateMoveUserCmd = nullptr;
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

        instance->originalCreateMove(thisptr, slot, commandType);
        if (instance->createMoveCallback)
            instance->createMoveCallback(thisptr, slot, commandType);
        if (!instance->originalCreateMoveUserCmd)
            instance->applySpinbot(thisptr, slot);
    }

    [[nodiscard]] bool applyCommandAntiAim(void* userCmd) noexcept
    {
        if (!configVariables || !configVariables->getVariableValue<spinbot_vars::Enabled>())
            return true;

        CUserCmdView::ViewAngles angles{};
        if (!CUserCmdView::getViewAngles(userCmd, angles))
            return false;

        constexpr float speeds[]{3.0f, 7.0f, 12.0f, 20.0f, 30.0f};
        const auto speedIndex = std::clamp(configVariables->getVariableValue<spinbot_vars::Speed>(), 0, 4);
        const auto mode = configVariables->getVariableValue<spinbot_vars::Mode>();
        if (mode == 1) {
            jitterPositive = !jitterPositive;
            angles.yaw += jitterPositive ? speeds[speedIndex] : -speeds[speedIndex];
        } else if (mode == 2) {
            angles.yaw = 180.0f;
        } else {
            angles.yaw += speeds[speedIndex];
        }

        switch (std::clamp(configVariables->getVariableValue<spinbot_vars::PitchMode>(), 0, 3)) {
        case 1:
            angles.pitch = 89.0f;
            break;
        case 2:
            angles.pitch = -89.0f;
            break;
        case 3:
            angles.pitch = 0.0f;
            break;
        default:
            break;
        }

        angles.yaw = normalizeYaw(angles.yaw);
        return CUserCmdView::setViewAngles(userCmd, angles);
    }

    static bool onCreateMoveUserCmd(cs2::CCSGOInput* thisptr, int slot, void* userCmd) noexcept
    {
        const auto instance = activeInstance;
        if (!instance || !instance->originalCreateMoveUserCmd)
            return false;

        const auto result = instance->originalCreateMoveUserCmd(thisptr, slot, userCmd);
        if (instance->userCmdCallback)
            instance->userCmdCallback(thisptr, slot, userCmd);
        if (slot == 0 && !instance->applyCommandAntiAim(userCmd))
            instance->applySpinbot(thisptr, slot);
        return result;
    }

    inline static CSGOInputHook* activeInstance{nullptr};
    inline static bool jitterPositive{false};
    cs2::CCSGOInput** inputPointer{};
    cs2::CCSGOInput::CreateMove* expectedCreateMove{};
    CreateMoveUserCmd* expectedCreateMoveUserCmd{};
    SetViewAngles* setViewAngles{};
    GetViewAngles* getViewAngles{};
    ConfigVariables* configVariables{};
    CSGOInputCreateMoveCallback createMoveCallback{};
    CSGOInputUserCmdCallback userCmdCallback{};
    VmtLengthCalculator vmtLengthCalculator;
    VmtSwapper hook;
    cs2::CCSGOInput::CreateMove* originalCreateMove{nullptr};
    CreateMoveUserCmd* originalCreateMoveUserCmd{nullptr};
    std::size_t createMoveSlot{};
};
