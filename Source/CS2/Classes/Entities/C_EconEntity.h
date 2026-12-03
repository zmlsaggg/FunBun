#pragma once

#include <cstdint>

#include "C_BaseModelEntity.h"
#include "C_AttributeContainer.h"

namespace cs2
{

// Client-side econ entity base. Field offsets are resolved from the live
// client schema; these aliases describe field types only.
struct C_EconEntity : C_BaseModelEntity {
    using m_AttributeManager = C_AttributeContainer;
    using m_nFallbackPaintKit = std::int32_t;
    using m_nFallbackSeed = std::int32_t;
    using m_flFallbackWear = float;
    using m_nFallbackStatTrak = std::int32_t;
};

}
