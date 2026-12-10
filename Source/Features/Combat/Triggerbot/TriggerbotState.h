#pragma once

#include <cstdint>

struct TriggerbotState {
    std::uint32_t targetHandle{};
    std::uint32_t ticksOnTarget{};
    float targetAcquiredAt{-1.0f};
    float lastObservedTime{-1.0f};

    void reset() noexcept
    {
        targetHandle = 0;
        ticksOnTarget = 0;
        targetAcquiredAt = -1.0f;
        lastObservedTime = -1.0f;
    }
};
