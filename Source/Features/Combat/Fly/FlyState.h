#pragma once

#include <cstdint>

#include <CS2/Classes/Vector.h>

struct FlyState {
    cs2::Vector velocity{};
    std::uint32_t pawnHandle{};
    std::uint8_t originalMoveType{};
    bool hasOriginalMoveType{false};
    bool active{false};
};
