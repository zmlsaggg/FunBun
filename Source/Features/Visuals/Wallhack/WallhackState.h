#pragma once

#include <array>
#include <cstddef>

#include <CS2/Panorama/PanelHandle.h>

struct WallhackState {
    static constexpr std::size_t kMaxPlayers = 64;
    static constexpr std::size_t kJoints = 10;

    struct PlayerEsp {
        bool active{false};
        cs2::PanelHandle boxHandle{};
        std::array<cs2::PanelHandle, kJoints> skeletonHandles{};
    };

    std::array<PlayerEsp, kMaxPlayers> players{};
};
