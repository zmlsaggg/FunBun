#pragma once

#include <CS2/Classes/Vector.h>

struct FlyState {
    cs2::Vector velocity{};
    bool active{false};
};