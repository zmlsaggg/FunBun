#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

#include <gtest/gtest.h>

#include <CS2/Classes/Entities/C_EconEntity.h>
#include <GameClient/Econ/EconEntityOffsets.h>

namespace
{

struct MockSchemaSystem {
    bool omitWear{};

    [[nodiscard]] std::optional<std::int32_t> fieldOffset(const char* className, const char* fieldName) const noexcept
    {
        if (std::string_view{className} != "C_EconEntity")
            return std::nullopt;

        const auto name = std::string_view{fieldName};
        if (name == "m_AttributeManager")
            return 0x08;
        if (name == "m_nFallbackPaintKit")
            return 0x10;
        if (name == "m_nFallbackSeed")
            return 0x14;
        if (name == "m_flFallbackWear")
            return omitWear ? std::nullopt : std::optional<std::int32_t>{0x18};
        if (name == "m_nFallbackStatTrak")
            return 0x1C;
        return std::nullopt;
    }
};

}

TEST(EconEntityOffsetsTest, ResolvesAndWritesOnlySchemaProvidedFields)
{
    MockSchemaSystem schema;
    const EconEntityOffsets offsets{schema};
    ASSERT_TRUE(offsets.isFullyResolved());

    alignas(std::max_align_t) std::array<std::byte, 0x40> storage{};
    auto* entity = reinterpret_cast<cs2::C_EconEntity*>(storage.data());

    offsets.fallbackPaintKit.of(entity) = 600;
    offsets.fallbackSeed.of(entity) = 17;
    offsets.fallbackWear.of(entity) = 0.125f;
    offsets.fallbackStatTrak.of(entity) = 42;

    EXPECT_EQ(offsets.fallbackPaintKit.of(entity).valueOr(0), 600);
    EXPECT_EQ(offsets.fallbackSeed.of(entity).valueOr(0), 17);
    EXPECT_FLOAT_EQ(offsets.fallbackWear.of(entity).valueOr(0.0f), 0.125f);
    EXPECT_EQ(offsets.fallbackStatTrak.of(entity).valueOr(0), 42);
}

TEST(EconEntityOffsetsTest, ReportsIncompleteSchemaInsteadOfAssumingOffsets)
{
    MockSchemaSystem schema{.omitWear = true};
    const EconEntityOffsets offsets{schema};

    EXPECT_FALSE(offsets.isFullyResolved());
    EXPECT_FALSE(static_cast<bool>(offsets.fallbackWear));
    EXPECT_TRUE(static_cast<bool>(offsets.fallbackPaintKit));
    EXPECT_FALSE(schema.fieldOffset("C_EconItemView", "m_nFallbackPaintKit").has_value());
}
