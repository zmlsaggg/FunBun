#include <Features/Visuals/Wallhack/WallhackPlayerSlot.h>

#include <limits>

#include <gtest/gtest.h>

TEST(WallhackPlayerSlot, MapsOneBasedPlayerIndicesToUniqueSlots)
{
    EXPECT_EQ(wallhack::playerSlotFromEntityIndex(1), 0u);
    EXPECT_EQ(wallhack::playerSlotFromEntityIndex(2), 1u);
    EXPECT_EQ(wallhack::playerSlotFromEntityIndex(64), 63u);
}

TEST(WallhackPlayerSlot, RejectsIndicesOutsideThePlayerRange)
{
    constexpr auto invalid = std::numeric_limits<std::size_t>::max();
    EXPECT_EQ(wallhack::playerSlotFromEntityIndex(-1), invalid);
    EXPECT_EQ(wallhack::playerSlotFromEntityIndex(0), invalid);
    EXPECT_EQ(wallhack::playerSlotFromEntityIndex(65), invalid);
    EXPECT_EQ(wallhack::playerSlotFromEntityIndex(32767), invalid);
}
