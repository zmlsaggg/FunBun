#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <array>
#include <cstring>

#include <Config/ConfigVariables.h>
#include <Features/Combat/Spinbot/SpinbotConfigVariables.h>
#include <Features/Combat/AntiAim/AntiAimConfigVariables.h>
#include <Features/Combat/AntiAim/AntiAimMath.h>
#include <CS2/Classes/CCSGOInput.h>
#include <GameClient/Input/CUserCmdView.h>
#include "CSGOInputCallback.h"
#include <Vmt/VmtLengthCalculator.h>
#include <Vmt/VmtSwapper.h>
#include <Platform/Macros/IsPlatform.h>
#include <Platform/PlatformMemory.h>
#if IS_WIN64()
#include <Platform/Windows/Syscalls/WindowsSyscalls.h>
#include <Platform/DynamicLibrary.h>
#endif

class CSGOInputHook {
#if IS_WIN64()
    // CreateMoveUserCmd is a standalone client.dll function, not a CCSGOInput
    // VMT slot. Its known 14-byte prologue contains no relative instructions;
    // validate that exact signature before installing this small trampoline.
    class UserCmdFunctionDetour {
    public:
        [[nodiscard]] bool install(void* target, void* replacement) noexcept
        {
            if (installed || !target || !replacement
                || !PlatformMemory::isMemoryReadableRange(reinterpret_cast<std::uintptr_t>(target), kPatchSize)
                || !hasExpectedPrologue(target))
                return false;

            using NtAllocateVirtualMemory = NTSTATUS(NTAPI*)(HANDLE, PVOID*, ULONG_PTR, PSIZE_T, ULONG, ULONG);
            using NtProtectVirtualMemory = NTSTATUS(NTAPI*)(HANDLE, PVOID*, PSIZE_T, ULONG, PULONG);
            using NtFreeVirtualMemory = NTSTATUS(NTAPI*)(HANDLE, PVOID*, PSIZE_T, ULONG);
            using NtFlushInstructionCache = NTSTATUS(NTAPI*)(HANDLE, PVOID, ULONG);
            const DynamicLibrary ntdll{"ntdll.dll"};
            const auto allocate = ntdll.getFunctionAddress("NtAllocateVirtualMemory").as<NtAllocateVirtualMemory>();
            const auto protect = ntdll.getFunctionAddress("NtProtectVirtualMemory").as<NtProtectVirtualMemory>();
            const auto freeMemory = ntdll.getFunctionAddress("NtFreeVirtualMemory").as<NtFreeVirtualMemory>();
            const auto flush = ntdll.getFunctionAddress("NtFlushInstructionCache").as<NtFlushInstructionCache>();
            if (!ntdll || !allocate || !protect || !freeMemory || !flush)
                return false;

            const auto process = reinterpret_cast<HANDLE>(static_cast<std::intptr_t>(-1));
            void* allocation{};
            SIZE_T allocationSize = kTrampolineSize;
            if (!NT_SUCCESS(allocate(process, &allocation, 0, &allocationSize,
                    MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)))
                return false;

            std::memcpy(originalBytes.data(), target, kPatchSize);
            std::memcpy(allocation, originalBytes.data(), kPatchSize);
            writeAbsoluteJump(static_cast<std::byte*>(allocation) + kPatchSize,
                static_cast<std::byte*>(target) + kPatchSize);
            if (!NT_SUCCESS(flush(process, allocation, static_cast<ULONG>(kTrampolineSize)))) {
                SIZE_T releaseSize{};
                (void)freeMemory(process, &allocation, &releaseSize, MEM_RELEASE);
                return false;
            }

            void* protectedBase = target;
            SIZE_T protectedSize = kPatchSize;
            ULONG oldProtection{};
            if (!NT_SUCCESS(protect(process, &protectedBase, &protectedSize,
                    PAGE_EXECUTE_READWRITE, &oldProtection))) {
                SIZE_T releaseSize{};
                (void)freeMemory(process, &allocation, &releaseSize, MEM_RELEASE);
                return false;
            }

            writeAbsoluteJump(target, replacement);
            ULONG ignoredProtection{};
            const auto protectionRestored = NT_SUCCESS(protect(process, &protectedBase,
                &protectedSize, oldProtection, &ignoredProtection));
            const auto instructionCacheFlushed = NT_SUCCESS(flush(process, target,
                static_cast<ULONG>(kPatchSize)));
            if (!protectionRestored || !instructionCacheFlushed) {
                // Roll back regardless of which post-write step failed. Reacquire
                // write access explicitly rather than assuming the first protect
                // call left the page in a particular state.
                void* rollbackBase = target;
                SIZE_T rollbackSize = kPatchSize;
                ULONG rollbackProtection{};
                if (NT_SUCCESS(protect(process, &rollbackBase, &rollbackSize,
                        PAGE_EXECUTE_READWRITE, &rollbackProtection))) {
                    std::memcpy(target, originalBytes.data(), kPatchSize);
                    (void)flush(process, target, static_cast<ULONG>(kPatchSize));
                    ULONG ignored{};
                    (void)protect(process, &rollbackBase, &rollbackSize, rollbackProtection, &ignored);
                }
                SIZE_T releaseSize{};
                (void)freeMemory(process, &allocation, &releaseSize, MEM_RELEASE);
                return false;
            }

            targetAddress = target;
            trampolineAddress = allocation;
            installed = true;
            return true;
        }

        [[nodiscard]] void* original() const noexcept { return trampolineAddress; }
        [[nodiscard]] bool isInstalled() const noexcept { return installed; }

        void uninstall() noexcept
        {
            if (!installed || !targetAddress || !trampolineAddress)
                return;

            using NtProtectVirtualMemory = NTSTATUS(NTAPI*)(HANDLE, PVOID*, PSIZE_T, ULONG, PULONG);
            using NtFreeVirtualMemory = NTSTATUS(NTAPI*)(HANDLE, PVOID*, PSIZE_T, ULONG);
            using NtFlushInstructionCache = NTSTATUS(NTAPI*)(HANDLE, PVOID, ULONG);
            const DynamicLibrary ntdll{"ntdll.dll"};
            const auto protect = ntdll.getFunctionAddress("NtProtectVirtualMemory").as<NtProtectVirtualMemory>();
            const auto freeMemory = ntdll.getFunctionAddress("NtFreeVirtualMemory").as<NtFreeVirtualMemory>();
            const auto flush = ntdll.getFunctionAddress("NtFlushInstructionCache").as<NtFlushInstructionCache>();
            if (!protect || !freeMemory || !flush)
                return;

            const auto process = reinterpret_cast<HANDLE>(static_cast<std::intptr_t>(-1));
            void* protectedBase = targetAddress;
            SIZE_T protectedSize = kPatchSize;
            ULONG oldProtection{};
            if (!NT_SUCCESS(protect(process, &protectedBase, &protectedSize,
                    PAGE_EXECUTE_READWRITE, &oldProtection)))
                return;

            std::memcpy(targetAddress, originalBytes.data(), kPatchSize);
            ULONG ignoredProtection{};
            (void)protect(process, &protectedBase, &protectedSize, oldProtection, &ignoredProtection);
            (void)flush(process, targetAddress, static_cast<ULONG>(kPatchSize));

            SIZE_T releaseSize{};
            (void)freeMemory(process, &trampolineAddress, &releaseSize, MEM_RELEASE);
            targetAddress = nullptr;
            trampolineAddress = nullptr;
            installed = false;
        }

    private:
        static constexpr std::size_t kPatchSize = 14;
        static constexpr std::size_t kTrampolineSize = kPatchSize * 2;

        [[nodiscard]] static bool hasExpectedPrologue(const void* target) noexcept
        {
            constexpr std::uint8_t expected[kPatchSize]{
                0x48, 0x8B, 0xC4, 0x4C, 0x89, 0x40, 0x00,
                0x48, 0x89, 0x48, 0x00, 0x55, 0x53, 0x57
            };
            const auto* bytes = static_cast<const std::uint8_t*>(target);
            for (std::size_t i = 0; i < kPatchSize; ++i) {
                if (i != 6 && i != 10 && bytes[i] != expected[i])
                    return false;
            }
            return true;
        }

        static void writeAbsoluteJump(void* destination, const void* address) noexcept
        {
            constexpr std::uint8_t jump[]{0xFF, 0x25, 0x00, 0x00, 0x00, 0x00};
            std::memcpy(destination, jump, sizeof(jump));
            std::memcpy(static_cast<std::byte*>(destination) + sizeof(jump), &address, sizeof(address));
        }

        std::array<std::byte, kPatchSize> originalBytes{};
        void* targetAddress{};
        void* trampolineAddress{};
        bool installed{};
    };
#endif

public:
    enum class InstallFailure {
        None,
        InputPointerUnavailable,
        InputObjectUnavailable,
        CreateMovePatternUnavailable,
        InvalidVmt,
        InputObjectUnreadable,
        VmtPointerNull,
        VmtUnreadable,
        FirstVmtEntryOutsideClientText,
        CreateMoveNotInVmt,
        VmtInstallFailed,
        HookSlotFailed,
        AlreadyInstalled
    };

    [[nodiscard]] InstallFailure installFailure() const noexcept { return installFailureReason; }

    using SetViewAngles = void(cs2::CCSGOInput*, int, float*);
    using GetViewAngles = float*(cs2::CCSGOInput*, int);
    using CreateMoveUserCmd = bool(cs2::CCSGOInput*, int, void*);
    // CCSGOInput::WriteMoveCrc (slot 7 in the current GameSense/Osiris-derived layout).
    // CUserCmd stays opaque here so the hook layer does not own protobuf layout.
    using WriteMoveCrc = std::uint64_t(cs2::CCSGOInput*, void*);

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

    void setWriteMoveCrcCallback(CSGOInputWriteMoveCrcCallback callback) noexcept
    {
        writeMoveCrcCallback = callback;
    }

    [[nodiscard]] bool hasWriteMoveCrcHook() const noexcept
    {
        return originalWriteMoveCrc != nullptr;
    }

    [[nodiscard]] bool hasUserCmdHook() const noexcept
    {
#if IS_WIN64()
        return userCmdFunctionDetour.isInstalled() && originalCreateMoveUserCmd != nullptr;
#else
        return false;
#endif
    }

    [[nodiscard]] bool isInstalled() const noexcept
    {
        if (!hook.wasEverInstalled() || !inputPointer || !*inputPointer) return false;
        auto** objectVmt = reinterpret_cast<std::uintptr_t**>(*inputPointer);
        return hook.isInstalled(*objectVmt);
    }

    [[nodiscard]] bool install() noexcept
    {
        installFailureReason = InstallFailure::None;
        if (hook.wasEverInstalled()) {
            installFailureReason = InstallFailure::AlreadyInstalled;
            return false;
        }
        if (!inputPointer) {
            installFailureReason = InstallFailure::InputPointerUnavailable;
            return false;
        }
        if (!*inputPointer) {
            installFailureReason = InstallFailure::InputObjectUnavailable;
            return false;
        }
        if (!expectedCreateMove) {
            installFailureReason = InstallFailure::CreateMovePatternUnavailable;
            return false;
        }
        auto** objectVmt = reinterpret_cast<std::uintptr_t**>(*inputPointer);
        if (!PlatformMemory::isMemoryReadableRange(
                reinterpret_cast<std::uintptr_t>(objectVmt), sizeof(std::uintptr_t))) {
            installFailureReason = InstallFailure::InputObjectUnreadable;
            return false;
        }
        if (!*objectVmt) {
            installFailureReason = InstallFailure::VmtPointerNull;
            return false;
        }

        const auto vmtAddress = reinterpret_cast<std::uintptr_t>(*objectVmt);
        if (!PlatformMemory::isMemoryReadableRange(
                vmtAddress, 64 * sizeof(std::uintptr_t))) {
            installFailureReason = InstallFailure::VmtUnreadable;
            return false;
        }

        // Do not require the live VMT pointer itself to reside in client.dll
        // .rdata. Some engine/runtime objects use a private VMT copy. What
        // matters here is that the table is readable and its entries resolve
        // to executable addresses in the expected client.dll code section.
        const auto firstVmtEntry = (*objectVmt)[0];
        if (!vmtLengthCalculator.containsCodeAddress(firstVmtEntry)) {
            installFailureReason = InstallFailure::FirstVmtEntryOutsideClientText;
            return false;
        }

        const auto length = static_cast<std::size_t>(vmtLengthCalculator.runtimeLength(*objectVmt));
        if (length == 0) {
            installFailureReason = InstallFailure::InvalidVmt;
            return false;
        }

        const auto expectedAddress = reinterpret_cast<std::uintptr_t>(expectedCreateMove);
        std::size_t slot = length;
        for (std::size_t i = 0; i < length; ++i) {
            if ((*objectVmt)[i] == expectedAddress)
                slot = i;
        }
        if (slot == length) {
            installFailureReason = InstallFailure::CreateMoveNotInVmt;
            return false;
        }

        originalCreateMoveUserCmd = nullptr;
        activeInstance = this;
        if (!hook.install(vmtLengthCalculator, *objectVmt)) {
            activeInstance = nullptr;
            installFailureReason = InstallFailure::VmtInstallFailed;
            return false;
        }

        originalCreateMove = hook.hook(slot, &onCreateMove);
        if (!originalCreateMove) {
            hook.uninstall(*objectVmt);
            activeInstance = nullptr;
            installFailureReason = InstallFailure::HookSlotFailed;
            return false;
        }
        createMoveSlot = slot;

        // Do not patch the guessed WriteMoveCrc slot. Its index and ABI are
        // not validated against the current client.dll build; an incorrect VMT
        // entry can freeze or crash the game during the first command cycle.
        // Keep this hook disabled until a build-specific target is verified.

#if IS_WIN64()
        if (expectedCreateMoveUserCmd
            && userCmdFunctionDetour.install(reinterpret_cast<void*>(expectedCreateMoveUserCmd),
                reinterpret_cast<void*>(&onCreateMoveUserCmd)))
            originalCreateMoveUserCmd = reinterpret_cast<CreateMoveUserCmd*>(userCmdFunctionDetour.original());
#endif
        return true;
    }

    void uninstall() noexcept
    {
#if IS_WIN64()
        userCmdFunctionDetour.uninstall();
#endif
        if (inputPointer && *inputPointer && hook.wasEverInstalled()) {
            auto** objectVmt = reinterpret_cast<std::uintptr_t**>(*inputPointer);
            hook.uninstall(*objectVmt);
        }
        if (activeInstance == this) activeInstance = nullptr;
        originalCreateMove = nullptr;
        originalCreateMoveUserCmd = nullptr;
        originalWriteMoveCrc = nullptr;
    }

private:
    static float normalizeYaw(float yaw) noexcept
    {
        while (yaw > 180.0f) yaw -= 360.0f;
        while (yaw < -180.0f) yaw += 360.0f;
        return yaw;
    }

    [[nodiscard]] bool applyViewAngleAntiAim(cs2::CCSGOInput* input, int slot) noexcept
    {
        if (!configVariables || !setViewAngles || !getViewAngles
            || !configVariables->getVariableValue<anti_aim_vars::Enabled>())
            return false;

        auto* angles = getViewAngles(input, slot);
        if (!angles)
            return false;

        const auto pitchMode = static_cast<anti_aim::PitchMode>(
            std::clamp(configVariables->getVariableValue<anti_aim_vars::Pitch>(), 0, 3));
        const auto yawMode = static_cast<anti_aim::YawMode>(
            std::clamp(configVariables->getVariableValue<anti_aim_vars::Yaw>(), 0, 4));
        const auto manualDirection = static_cast<anti_aim::ManualDirection>(
            std::clamp(configVariables->getVariableValue<anti_aim_vars::ManualDirection>(), 0, 3));

        const auto currentPitch = angles[0];
        const auto currentYaw = angles[1];
        const auto currentRoll = angles[2];
        if (!(currentPitch >= -90.0f && currentPitch <= 90.0f)
            || !(currentYaw >= -360.0f && currentYaw <= 360.0f)
            || !(currentRoll >= -50.0f && currentRoll <= 50.0f))
            return false;

        constexpr float spinSpeeds[]{3.0f, 7.0f, 12.0f, 20.0f, 30.0f};
        const auto speedIndex = std::clamp(
            configVariables->getVariableValue<anti_aim_vars::SpinRange>(), 0, 4);
        const auto spinOffset = spinSpeeds[speedIndex];

        jitterPositive = !jitterPositive;
        const auto jitterRange = static_cast<float>(std::clamp(
            configVariables->getVariableValue<anti_aim_vars::JitterRange>(), 0, 180));
        const auto jitterOffset = jitterPositive ? jitterRange : -jitterRange;

        const auto nextPitch = anti_aim::pitchForMode(pitchMode, currentPitch);
        // This fallback runs only when the command detour is unavailable.
        // AtTargets has no validated target snapshot in this hook, so use the
        // safe backward baseline rather than pretending a target was resolved.
        const auto effectiveYawMode = yawMode == anti_aim::YawMode::AtTargets
            ? anti_aim::YawMode::Backward : yawMode;
        auto nextYaw = anti_aim::yawForMode(
            effectiveYawMode, currentYaw, currentYaw, spinOffset, jitterOffset);

        switch (manualDirection) {
        case anti_aim::ManualDirection::Left:
            nextYaw = anti_aim::normalizeYaw(currentYaw - 90.0f);
            break;
        case anti_aim::ManualDirection::Right:
            nextYaw = anti_aim::normalizeYaw(currentYaw + 90.0f);
            break;
        case anti_aim::ManualDirection::Back:
            nextYaw = anti_aim::normalizeYaw(currentYaw + 180.0f);
            break;
        case anti_aim::ManualDirection::None:
        default:
            break;
        }

        float nextAngles[3]{nextPitch, nextYaw, 0.0f};
        setViewAngles(input, slot, nextAngles);
        return true;
    }

    [[nodiscard]] bool applyCommandSpinbot(void* userCmd) noexcept
    {
        if (!configVariables || !configVariables->getVariableValue<spinbot_vars::Enabled>())
            return false;

        CUserCmdView::ViewAngles angles{};
        if (!CUserCmdView::getViewAngles(userCmd, angles))
            return false;

        constexpr float speeds[]{3.0f, 7.0f, 12.0f, 20.0f, 30.0f};
        const auto speedIndex = std::clamp(
            configVariables->getVariableValue<spinbot_vars::Speed>(), 0, 4);
        const auto mode = static_cast<anti_aim::SpinbotMode>(std::clamp(
            configVariables->getVariableValue<spinbot_vars::Mode>(), 0, 2));

        spinbotJitterPositive = !spinbotJitterPositive;
        angles.yaw = anti_aim::spinbotYaw(mode, angles.yaw, speeds[speedIndex],
            spinbotJitterPositive);

        const auto pitchMode = static_cast<anti_aim::PitchMode>(std::clamp(
            configVariables->getVariableValue<spinbot_vars::PitchMode>(), 0, 3));
        angles.pitch = anti_aim::pitchForMode(pitchMode, angles.pitch);
        angles.roll = 0.0f;
        return CUserCmdView::setViewAngles(userCmd, angles);
    }

    void applySpinbot(cs2::CCSGOInput* input, int slot) noexcept
    {
        if (!configVariables || !setViewAngles || !getViewAngles
            || !configVariables->getVariableValue<spinbot_vars::Enabled>())
            return;

        auto* angles = getViewAngles(input, slot);
        if (!angles) return;
        auto pitch = angles[0];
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
        switch (std::clamp(configVariables->getVariableValue<spinbot_vars::PitchMode>(), 0, 3)) {
        case 1:
            pitch = 89.0f;
            break;
        case 2:
            pitch = -89.0f;
            break;
        case 3:
            pitch = 0.0f;
            break;
        default:
            break;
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
        if (!instance->originalCreateMoveUserCmd
            && !instance->applyViewAngleAntiAim(thisptr, slot))
            instance->applySpinbot(thisptr, slot);
    }

    [[nodiscard]] bool applyCommandAntiAim(void* userCmd) noexcept
    {
        if (!configVariables || !configVariables->getVariableValue<anti_aim_vars::Enabled>())
            return true;

        CUserCmdView::ViewAngles angles{};
        if (!CUserCmdView::getViewAngles(userCmd, angles))
            return false;

        using anti_aim::ManualDirection;
        using anti_aim::PitchMode;
        using anti_aim::YawMode;

        const auto pitchMode = static_cast<PitchMode>(
            std::clamp(configVariables->getVariableValue<anti_aim_vars::Pitch>(), 0, 3));
        const auto yawMode = static_cast<YawMode>(
            std::clamp(configVariables->getVariableValue<anti_aim_vars::Yaw>(), 0, 4));
        const auto manualDirection = static_cast<ManualDirection>(
            std::clamp(configVariables->getVariableValue<anti_aim_vars::ManualDirection>(), 0, 3));

        constexpr float spinSpeeds[]{3.0f, 7.0f, 12.0f, 20.0f, 30.0f};
        const auto speedIndex = std::clamp(
            configVariables->getVariableValue<anti_aim_vars::SpinRange>(), 0, 4);
        const auto spinOffset = spinSpeeds[speedIndex];

        jitterPositive = !jitterPositive;
        const auto jitterRange = static_cast<float>(std::clamp(
            configVariables->getVariableValue<anti_aim_vars::JitterRange>(), 0, 180));
        const auto jitterOffset = jitterPositive ? jitterRange : -jitterRange;

        auto targetYaw = angles.yaw;
        const auto nextPitch = anti_aim::pitchForMode(pitchMode, angles.pitch);
        auto nextYaw = anti_aim::yawForMode(
            yawMode, angles.yaw, targetYaw, spinOffset, jitterOffset);

        switch (manualDirection) {
        case ManualDirection::Left:
            nextYaw = anti_aim::normalizeYaw(angles.yaw - 90.0f);
            break;
        case ManualDirection::Right:
            nextYaw = anti_aim::normalizeYaw(angles.yaw + 90.0f);
            break;
        case ManualDirection::Back:
            nextYaw = anti_aim::normalizeYaw(angles.yaw + 180.0f);
            break;
        case ManualDirection::None:
        default:
            break;
        }

        angles.pitch = nextPitch;
        angles.yaw = nextYaw;
        angles.roll = 0.0f;
        return CUserCmdView::setViewAngles(userCmd, angles);
    }

    static std::uint64_t onWriteMoveCrc(cs2::CCSGOInput* thisptr, void* userCmd) noexcept
    {
        const auto instance = activeInstance;
        if (!instance || !instance->originalWriteMoveCrc)
            return 0;

        if (instance->writeMoveCrcCallback)
            instance->writeMoveCrcCallback(thisptr, userCmd);
        return instance->originalWriteMoveCrc(thisptr, userCmd);
    }

    static bool onCreateMoveUserCmd(cs2::CCSGOInput* thisptr, int slot, void* userCmd) noexcept
    {
        const auto instance = activeInstance;
        if (!instance || !instance->originalCreateMoveUserCmd)
            return false;

        const auto result = instance->originalCreateMoveUserCmd(thisptr, slot, userCmd);
        if (instance->userCmdCallback)
            instance->userCmdCallback(thisptr, slot, userCmd);
        if (slot == 0) {
            const auto antiAimEnabled = instance->configVariables
                && instance->configVariables->getVariableValue<anti_aim_vars::Enabled>();
            if (antiAimEnabled) {
                if (!instance->applyCommandAntiAim(userCmd)
                    && !instance->applyViewAngleAntiAim(thisptr, slot))
                    instance->applySpinbot(thisptr, slot);
            } else if (!instance->applyCommandSpinbot(userCmd)) {
                // Older builds without a compatible command layout retain the
                // view-angle fallback. The command path is preferred because it
                // updates the current command and its input-history angles.
                instance->applySpinbot(thisptr, slot);
            }
        }
        return result;
    }

    inline static CSGOInputHook* activeInstance{nullptr};
    inline static bool jitterPositive{false};
    inline static bool spinbotJitterPositive{false};
    cs2::CCSGOInput** inputPointer{};
    cs2::CCSGOInput::CreateMove* expectedCreateMove{};
    CreateMoveUserCmd* expectedCreateMoveUserCmd{};
    SetViewAngles* setViewAngles{};
    GetViewAngles* getViewAngles{};
    ConfigVariables* configVariables{};
    CSGOInputCreateMoveCallback createMoveCallback{};
    CSGOInputUserCmdCallback userCmdCallback{};
    CSGOInputWriteMoveCrcCallback writeMoveCrcCallback{};
    VmtLengthCalculator vmtLengthCalculator;
    VmtSwapper hook;
#if IS_WIN64()
    UserCmdFunctionDetour userCmdFunctionDetour;
#endif
    cs2::CCSGOInput::CreateMove* originalCreateMove{nullptr};
    CreateMoveUserCmd* originalCreateMoveUserCmd{nullptr};
    WriteMoveCrc* originalWriteMoveCrc{nullptr};
    std::size_t createMoveSlot{};
    InstallFailure installFailureReason{InstallFailure::None};
};
