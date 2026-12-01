#pragma once

#include <cstdint>
#include <cstddef>

#include <CS2/Classes/CCSGOInput.h>
#include <Vmt/VmtLengthCalculator.h>
#include <Vmt/VmtSwapper.h>

class CSGOInputHook {
public:
    CSGOInputHook(cs2::CCSGOInput** inputPointer, cs2::CCSGOInput::CreateMove* expectedCreateMove,
        const VmtLengthCalculator& vmtLengthCalculator) noexcept
        : inputPointer{inputPointer}
        , expectedCreateMove{expectedCreateMove}
        , vmtLengthCalculator{vmtLengthCalculator}
    {
    }

    [[nodiscard]] cs2::CCSGOInput::CreateMove* getOriginalCreateMove() const noexcept
    {
        return originalCreateMove;
    }

    [[nodiscard]] bool isInstalled() const noexcept
    {
        if (!hook.wasEverInstalled() || !inputPointer || !*inputPointer)
            return false;

        auto** objectVmt = reinterpret_cast<std::uintptr_t**>(*inputPointer);
        return hook.isInstalled(*objectVmt);
    }

    [[nodiscard]] bool install() noexcept
    {
        if (!inputPointer || !*inputPointer || !expectedCreateMove || hook.wasEverInstalled())
            return false;

        auto** objectVmt = reinterpret_cast<std::uintptr_t**>(*inputPointer);
        if (!objectVmt || !*objectVmt)
            return false;

        const auto length = static_cast<std::size_t>(vmtLengthCalculator(*objectVmt));
        if (length == 0)
            return false;

        // Do not assume a hard-coded vtable index. Locate the exact current-build
        // CreateMove function in this live object's vtable and refuse otherwise.
        const auto expectedAddress = reinterpret_cast<std::uintptr_t>(expectedCreateMove);
        std::size_t slot = length;
        for (std::size_t i = 0; i < length; ++i) {
            if ((*objectVmt)[i] == expectedAddress) {
                slot = i;
                break;
            }
        }
        if (slot == length)
            return false;

        // Publish the original before replacing the slot, so a concurrent game
        // thread can never enter the callback before its forwarding target exists.
        originalCreateMove = reinterpret_cast<cs2::CCSGOInput::CreateMove*>((*objectVmt)[slot]);
        activeInstance = this;

        if (!hook.install(vmtLengthCalculator, *objectVmt)) {
            activeInstance = nullptr;
            originalCreateMove = nullptr;
            return false;
        }

        const auto hookedOriginal = hook.hook(slot, &onCreateMove);
        if (!hookedOriginal) {
            hook.uninstall(*objectVmt);
            activeInstance = nullptr;
            originalCreateMove = nullptr;
            return false;
        }

        createMoveSlot = slot;
        return true;
    }

    void uninstall() noexcept
    {
        if (activeInstance == this)
            activeInstance = nullptr;

        if (inputPointer && *inputPointer && hook.wasEverInstalled()) {
            auto** objectVmt = reinterpret_cast<std::uintptr_t**>(*inputPointer);
            hook.uninstall(*objectVmt);
        }

        originalCreateMove = nullptr;
    }

private:
    static void onCreateMove(cs2::CCSGOInput* thisptr, int slot, char commandType) noexcept
    {
        const auto instance = activeInstance;
        if (!instance || !instance->originalCreateMove)
            return;

        // Probe stage only: forward the engine call unchanged. Fly stays detached.
        instance->originalCreateMove(thisptr, slot, commandType);
    }

    inline static CSGOInputHook* activeInstance{nullptr};

    cs2::CCSGOInput** inputPointer{};
    cs2::CCSGOInput::CreateMove* expectedCreateMove{};
    VmtLengthCalculator vmtLengthCalculator;
    VmtSwapper hook;
    cs2::CCSGOInput::CreateMove* originalCreateMove{nullptr};
    std::size_t createMoveSlot{};
};
