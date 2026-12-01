#pragma once

#include <array>
#include <cstddef>

#include <CS2/Panorama/PanelHandle.h>

struct WallhackState {
    static constexpr std::size_t kMaxPlayers = 64;

    struct PlayerEsp {
        bool active{false};
        cs2::PanelHandle boxHandle{};
    };

    std::array<PlayerEsp, kMaxPlayers> players{};
};
