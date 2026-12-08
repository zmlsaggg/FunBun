#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

namespace wallhack {

inline constexpr std::size_t kMaxPlayerSlots = 64;

// CS2 player entity handles use the one-based player entity index. Do not
// modulo arbitrary entity indices into the fixed player panel array: that
// aliases unrelated entities to an existing player's Panorama handles.
[[nodiscard]] constexpr std::size_t playerSlotFromEntityIndex(std::int32_t entityIndex) noexcept
{
    if (entityIndex <= 0 || entityIndex > static_cast<std::int32_t>(kMaxPlayerSlots))
        return (std::numeric_limits<std::size_t>::max)();

    return static_cast<std::size_t>(entityIndex - 1);
}

} // namespace wallhack
