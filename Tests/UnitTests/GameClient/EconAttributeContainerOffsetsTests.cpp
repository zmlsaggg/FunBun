#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

#include <gtest/gtest.h>

#include <CS2/Classes/Entities/C_AttributeContainer.h>
#include <GameClient/Econ/EconAttributeContainerOffsets.h>

namespace
{

struct MockAttributeContainerSchema {
    [[nodiscard]] std::optional<std::int32_t> fieldOffset(const char* className, const char* fieldName) const noexcept
    {
        if (std::string_view{className} == "C_AttributeContainer"
            && std::string_view{fieldName} == "m_Item")
            return 0x10;
        return std::nullopt;
    }
};

}

TEST(EconAttributeContainerOffsetsTest, ResolvesEmbeddedItemView)
{
    MockAttributeContainerSchema schema;
    const EconAttributeContainerOffsets offsets{schema};
    ASSERT_TRUE(offsets.isResolved());

    alignas(cs2::C_AttributeContainer) std::byte storage[0x40]{};
    auto* container = reinterpret_cast<cs2::C_AttributeContainer*>(storage);
    auto* itemView = offsets.item.of(container).get();

    EXPECT_EQ(reinterpret_cast<std::byte*>(itemView) - storage, 0x10);
}

TEST(EconAttributeContainerOffsetsTest, DoesNotAssumeMissingItemViewOffset)
{
    struct MissingSchema {
        [[nodiscard]] std::optional<std::int32_t> fieldOffset(const char*, const char*) const noexcept
        {
            return std::nullopt;
        }
    } schema;

    const EconAttributeContainerOffsets offsets{schema};
    EXPECT_FALSE(offsets.isResolved());
}
