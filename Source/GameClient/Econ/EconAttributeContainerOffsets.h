#pragma once

#include <cstdint>

#include <CS2/Classes/Entities/C_AttributeContainer.h>
#include <Utils/FieldOffset.h>

// Resolves the embedded item-view member of the client's attribute container.
struct EconAttributeContainerOffsets {
    EconAttributeContainerOffsets() = default;

    explicit EconAttributeContainerOffsets(auto&& schemaSystem) noexcept
        : item{schemaSystem.fieldOffset("C_AttributeContainer", "m_Item").value_or(0)}
    {
    }

    FieldOffset<cs2::C_AttributeContainer, cs2::C_AttributeContainer::m_Item, std::int32_t> item;

    [[nodiscard]] bool isResolved() const noexcept
    {
        return static_cast<bool>(item);
    }
};
