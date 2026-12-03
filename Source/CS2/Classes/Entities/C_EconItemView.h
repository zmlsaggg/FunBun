#pragma once

#include <cstdint>

namespace cs2
{

// Client-side item-view fields. Their locations are resolved through the live
// schema; these aliases describe field types only.
struct C_EconItemView {
    using m_iItemDefinitionIndex = std::int16_t;
    using m_iEntityQuality = std::uint8_t;
    using m_iItemLevel = std::int32_t;
    using m_iItemID = std::uint64_t;
    using m_iItemIDHigh = std::int32_t;
    using m_iItemIDLow = std::int32_t;
    using m_iAccountID = std::uint32_t;
    using m_iInventoryPosition = std::uint32_t;
    using m_bInitialized = bool;
};

}
