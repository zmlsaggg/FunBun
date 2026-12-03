#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include <CS2/Classes/Entities/C_EconItemView.h>
#include <GameClient/Econ/EconItemViewOffsets.h>

namespace
{

struct MockEconItemSchema {
    [[nodiscard]] std::optional<std::int32_t> fieldOffset(const char* className, const char* fieldName) const noexcept
    {
        if (std::string_view{className} != "C_EconItemView")
            return std::nullopt;

        constexpr std::pair<std::string_view, std::int32_t> fields[]{
            {"m_iItemDefinitionIndex", 0x10},
            {"m_iEntityQuality", 0x14},
            {"m_iItemID", 0x18},
            {"m_iItemIDHigh", 0x20},
            {"m_iItemIDLow", 0x24},
            {"m_iAccountID", 0x28},
            {"m_bInitialized", 0x2C},
            {"m_bDisallowSOC", 0x2D},
            {"m_bRestoreCustomMaterialAfterPrecache", 0x2E}
        };
        for (const auto& [name, offset] : fields) {
            if (name == fieldName)
                return offset;
        }
        return std::nullopt;
    }
};

}

TEST(EconItemViewOffsetsTest, ResolvesIdentityFieldsFromClientSchema)
{
    MockEconItemSchema schema;
    const EconItemViewOffsets offsets{schema};
    ASSERT_TRUE(offsets.isFullyResolved());

    alignas(std::max_align_t) std::array<std::byte, 0x40> storage{};
    auto* itemView = reinterpret_cast<cs2::C_EconItemView*>(storage.data());

    offsets.itemDefinitionIndex.of(itemView) = 7;
    offsets.entityQuality.of(itemView) = 3;
    offsets.itemId.of(itemView) = 0x1122334455667788ULL;
    offsets.itemIdHigh.of(itemView) = 0xFFFFFFFFu;
    offsets.itemIdLow.of(itemView) = 1234u;
    offsets.accountId.of(itemView) = 5678;
    offsets.initialized.of(itemView) = true;

    EXPECT_EQ(offsets.itemDefinitionIndex.of(itemView).valueOr(0), 7);
    EXPECT_EQ(offsets.entityQuality.of(itemView).valueOr(0), 3);
    EXPECT_EQ(offsets.itemId.of(itemView).valueOr(0), 0x1122334455667788ULL);
    EXPECT_EQ(offsets.itemIdHigh.of(itemView).valueOr(0), 0xFFFFFFFFu);
    EXPECT_EQ(offsets.itemIdLow.of(itemView).valueOr(0), 1234);
    EXPECT_EQ(offsets.accountId.of(itemView).valueOr(0), 5678);
    EXPECT_TRUE(offsets.initialized.of(itemView).valueOr(false));
    offsets.disallowSOC.of(itemView) = true;
    offsets.restoreCustomMaterialAfterPrecache.of(itemView) = true;
    EXPECT_TRUE(offsets.disallowSOC.of(itemView).valueOr(false));
    EXPECT_TRUE(offsets.restoreCustomMaterialAfterPrecache.of(itemView).valueOr(false));
}
