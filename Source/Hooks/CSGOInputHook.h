#pragma once

#include <cstdint>
#include <cstddef>

#include <CS2/Classes/CCSGOInput.h>
#include <Vmt/VmtLengthCalculator.h>
#include <Vmt/VmtSwapper.h>

class CSGOInputHook {
public:
    CSGOInputHook(cs2::CCSGOInput* input, cs2::CCSGOInput::CreateMove* expectedCreateMove,
        const VmtLengthCalculator& vmtLengthCalculator) noexcept
        : input{input}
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
        return hook.wasEverInstalled() && input
            && hook.isInstalled(*reinterpret_cast<std::uintptr_t**>(input));
    }

    [[nodiscard]] bool install() noexcept
    {
        if (!input || !expectedCreateMove || hook.wasEverInstalled())
            return false;

        auto** objectVmt = reinterpret_cast<std::uintptr_t**>(input);
        if (!objectVmt || !*objectVmt)
            return false;

        const auto length = vmtLengthCalculator(*objectVmt);
        if (static_cast<std::size_t>(length) <= cs2::CCSGOInput::kCreateMoveVtableSlot)
            return false;

        // Fail closed: the live object's vtable entry must match the independently
        // resolved CreateMove function signature for this client.dll build.
        const auto expectedAddress = reinterpret_cast<std::uintptr_t>(expectedCreateMove);
        if ((*objectVmt)[cs2::CCSGOInput::kCreateMoveVtableSlot] != expectedAddress)
            return false;

        if (!hook.install(vmtLengthCalculator, *objectVmt))
            return false;

        originalCreateMove = hook.hook(cs2::CCSGOInput::kCreateMoveVtableSlot, &onCreateMove);
        if (!originalCreateMove) {
            hook.uninstall(*objectVmt);
            return false;
        }

        activeInstance = this;
        return true;
    }

    void uninstall() noexcept
    {
        if (activeInstance == this)
            activeInstance = nullptr;

        if (input && hook.wasEverInstalled())
            hook.uninstall(*reinterpret_cast<std::uintptr_t**>(input));

        originalCreateMove = nullptr;
    }

private:
    static bool onCreateMove(cs2::CCSGOInput* thisptr, int slot, cs2::CUserCmd* cmd) noexcept
    {
        const auto instance = activeInstance;
        if (!instance || !instance->originalCreateMove)
            return false;

        // Probe stage only: preserve the engine's original command untouched.
        // Fly is intentionally NOT called until this hook is verified in-game.
        return instance->originalCreateMove(thisptr, slot, cmd);
    }

    inline static CSGOInputHook* activeInstance{nullptr};

    cs2::CCSGOInput* input{};
    cs2::CCSGOInput::CreateMove* expectedCreateMove{};
    VmtLengthCalculator vmtLengthCalculator;
    VmtSwapper hook;
    cs2::CCSGOInput::CreateMove* originalCreateMove{nullptr};
};
