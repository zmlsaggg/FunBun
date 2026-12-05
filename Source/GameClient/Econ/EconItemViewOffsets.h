#pragma once

#include <cstdint>

#include <CS2/Classes/Entities/C_EconItemView.h>
#include <Utils/FieldOffset.h>

// Client schema offsets for identity-bearing item-view fields. Attribute-list
// mutation and model refresh are deliberately separate: resolving these fields
// does not imply that changing them alone is sufficient to update a weapon.
struct EconItemViewOffsets {
    EconItemViewOffsets() = default;

    explicit EconItemViewOffsets(auto&& schemaSystem) noexcept
        : itemDefinitionIndex{resolve(schemaSystem, "m_iItemDefinitionIndex")}
        , entityQuality{resolve(schemaSystem, "m_iEntityQuality")}
        , itemId{resolve(schemaSystem, "m_iItemID")}
        , itemIdHigh{resolve(schemaSystem, "m_iItemIDHigh")}
        , itemIdLow{resolve(schemaSystem, "m_iItemIDLow")}
        , accountId{resolve(schemaSystem, "m_iAccountID")}
        , initialized{resolve(schemaSystem, "m_bInitialized")}
        , disallowSOC{resolve(schemaSystem, "m_bDisallowSOC")}
        , restoreCustomMaterialAfterPrecache{resolve(schemaSystem, "m_bRestoreCustomMaterialAfterPrecache")}
    {
    }

    FieldOffset<cs2::C_EconItemView, cs2::C_EconItemView::m_iItemDefinitionIndex, std::int32_t> itemDefinitionIndex;
    FieldOffset<cs2::C_EconItemView, cs2::C_EconItemView::m_iEntityQuality, std::int32_t> entityQuality;
    FieldOffset<cs2::C_EconItemView, cs2::C_EconItemView::m_iItemID, std::int32_t> itemId;
    FieldOffset<cs2::C_EconItemView, cs2::C_EconItemView::m_iItemIDHigh, std::int32_t> itemIdHigh;
    FieldOffset<cs2::C_EconItemView, cs2::C_EconItemView::m_iItemIDLow, std::int32_t> itemIdLow;
    FieldOffset<cs2::C_EconItemView, cs2::C_EconItemView::m_iAccountID, std::int32_t> accountId;
    FieldOffset<cs2::C_EconItemView, cs2::C_EconItemView::m_bInitialized, std::int32_t> initialized;
    FieldOffset<cs2::C_EconItemView, cs2::C_EconItemView::m_bDisallowSOC, std::int32_t> disallowSOC;
    FieldOffset<cs2::C_EconItemView, cs2::C_EconItemView::m_bRestoreCustomMaterialAfterPrecache, std::int32_t> restoreCustomMaterialAfterPrecache;

    [[nodiscard]] bool isFullyResolved() const noexcept
    {
        return itemDefinitionIndex && entityQuality && itemId && itemIdHigh
            && itemIdLow && accountId && initialized && disallowSOC && restoreCustomMaterialAfterPrecache;
    }

private:
    [[nodiscard]] static std::int32_t resolve(auto&& schemaSystem, const char* fieldName) noexcept
    {
        return schemaSystem.fieldOffset("C_EconItemView", fieldName).value_or(0);
    }
};
