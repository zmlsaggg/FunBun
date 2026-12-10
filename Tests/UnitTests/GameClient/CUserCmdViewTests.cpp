#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>

#include <gtest/gtest.h>

#include <GameClient/Input/CUserCmdView.h>

TEST(CUserCmdViewTest, UpdatesBaseAndInputHistoryAngles)
{
    alignas(16) std::array<std::byte, 0x800> storage{};
    auto* userCmd = storage.data() + 0x80;
    auto* baseCommand = storage.data() + 0x200;
    auto* baseAngles = storage.data() + 0x300;
    auto* historyRep = storage.data() + 0x400;
    auto* historyEntry = storage.data() + 0x500;
    auto* historyAngles = storage.data() + 0x600;

    const auto write = [](void* object, std::size_t offset, const auto& value) {
        std::memcpy(static_cast<std::byte*>(object) + offset, &value, sizeof(value));
    };
    const auto read = [](const void* object, std::size_t offset, auto& value) {
        std::memcpy(&value, static_cast<const std::byte*>(object) + offset, sizeof(value));
    };

    constexpr std::uintptr_t fakeVtableAddress = 0x10000;
    auto* fakeVtable = reinterpret_cast<void*>(fakeVtableAddress);
    const std::int64_t commandNumber = 17;
    const std::int32_t historySize = 1;
    const std::int32_t historyCapacity = 1;
    const std::int32_t historyAllocated = 1;
    void* basePointer = baseCommand;
    void* baseAnglesPointer = baseAngles;
    void* historyRepPointer = historyRep;
    void* historyEntryPointer = historyEntry;
    void* historyAnglesPointer = historyAngles;

    write(userCmd, 0x00, fakeVtable);
    write(userCmd, 0x08, commandNumber);
    write(userCmd, 0x40, basePointer);
    write(userCmd, 0x30, historySize);
    write(userCmd, 0x34, historyCapacity);
    write(userCmd, 0x38, historyRepPointer);
    write(baseCommand, 0x00, fakeVtable);
    write(baseCommand, 0x48, baseAnglesPointer);
    write(baseAngles, 0x00, fakeVtable);
    write(historyEntry, 0x00, fakeVtable);
    write(historyAngles, 0x00, fakeVtable);
    write(historyRep, 0x00, historyAllocated);
    write(historyRep, 0x08, historyEntryPointer);
    write(historyEntry, 0x18, historyAnglesPointer);

    const float initialPitch = 2.0f;
    const float initialYaw = 15.0f;
    const float initialRoll = 0.0f;
    for (auto* angleObject : {baseAngles, historyAngles}) {
        write(angleObject, 0x18, initialPitch);
        write(angleObject, 0x1C, initialYaw);
        write(angleObject, 0x20, initialRoll);
    }

    CUserCmdView::ViewAngles angles{};
    ASSERT_TRUE(CUserCmdView::getViewAngles(userCmd, angles));
    EXPECT_FLOAT_EQ(angles.pitch, initialPitch);
    EXPECT_FLOAT_EQ(angles.yaw, initialYaw);
    EXPECT_FLOAT_EQ(angles.roll, initialRoll);

    const CUserCmdView::ViewAngles replacement{89.0f, -135.0f, 0.0f};
    ASSERT_TRUE(CUserCmdView::setViewAngles(userCmd, replacement));

    for (auto* angleObject : {baseAngles, historyAngles}) {
        float pitch{};
        float yaw{};
        float roll{};
        read(angleObject, 0x18, pitch);
        read(angleObject, 0x1C, yaw);
        read(angleObject, 0x20, roll);
        EXPECT_FLOAT_EQ(pitch, replacement.pitch);
        EXPECT_FLOAT_EQ(yaw, replacement.yaw);
        EXPECT_FLOAT_EQ(roll, replacement.roll);

        std::uint32_t angleHasBits{};
        read(angleObject, 0x08, angleHasBits);
        EXPECT_EQ(angleHasBits & 0x7, 0x7);
    }

    std::uint32_t commandHasBits{};
    std::uint32_t baseHasBits{};
    std::uint32_t historyEntryHasBits{};
    read(userCmd, 0x20, commandHasBits);
    read(baseCommand, 0x08, baseHasBits);
    read(historyEntry, 0x08, historyEntryHasBits);
    EXPECT_EQ(commandHasBits & 0x1, 0x1);
    EXPECT_EQ(baseHasBits & 0x4, 0x4);
    EXPECT_EQ(historyEntryHasBits & 0x1, 0x1);
}

TEST(CUserCmdViewTest, ReadsLiveCommandButtonState)
{
    alignas(16) std::array<std::byte, 0x200> storage{};
    auto* userCmd = storage.data() + 0x80;
    auto* fakeVtable = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x10000));
    constexpr std::uint64_t pressedButtons = (1ULL << 1) | (1ULL << 3) | (1ULL << 10);
    std::memcpy(userCmd, &fakeVtable, sizeof(fakeVtable));
    std::memcpy(userCmd + 0x60, &pressedButtons, sizeof(pressedButtons));

    std::uint64_t buttons{};
    ASSERT_TRUE(CUserCmdView::getButtons(userCmd, buttons));
    EXPECT_EQ(buttons, pressedButtons);
    EXPECT_FALSE(CUserCmdView::getButtons(nullptr, buttons));
}

TEST(CUserCmdViewTest, RejectsNullOrInvalidCommand)
{
    CUserCmdView::ViewAngles angles{};
    EXPECT_FALSE(CUserCmdView::getViewAngles(nullptr, angles));
    EXPECT_FALSE(CUserCmdView::setViewAngles(nullptr, {0.0f, 0.0f, 0.0f}));
}

TEST(CUserCmdViewTest, SetsLegacyAndSerializedAttackButtonState)
{
    alignas(16) std::array<std::byte, 0x800> storage{};
    auto* userCmd = storage.data() + 0x80;
    auto* baseCommand = storage.data() + 0x200;
    auto* buttonStateMessage = storage.data() + 0x300;
    auto* historyRep = storage.data() + 0x400;
    auto* historyEntry = storage.data() + 0x500;

    const auto write = [](void* object, std::size_t offset, const auto& value) {
        std::memcpy(static_cast<std::byte*>(object) + offset, &value, sizeof(value));
    };
    const auto read = [](const void* object, std::size_t offset, auto& value) {
        std::memcpy(&value, static_cast<const std::byte*>(object) + offset, sizeof(value));
    };

    constexpr std::uintptr_t fakeVtableAddress = 0x10000;
    auto* fakeVtable = reinterpret_cast<void*>(fakeVtableAddress);
    const std::int64_t commandNumber = 18;
    const std::int32_t historySize = 1;
    const std::int32_t historyCapacity = 1;
    const std::int32_t historyAllocated = 1;
    void* basePointer = baseCommand;
    void* buttonStatePointer = buttonStateMessage;
    void* historyRepPointer = historyRep;
    void* historyEntryPointer = historyEntry;
    write(userCmd, 0x00, fakeVtable);
    write(userCmd, 0x08, commandNumber);
    write(userCmd, 0x40, basePointer);
    write(userCmd, 0x30, historySize);
    write(userCmd, 0x34, historyCapacity);
    write(userCmd, 0x38, historyRepPointer);
    write(baseCommand, 0x00, fakeVtable);
    write(baseCommand, 0x40, buttonStatePointer);
    write(buttonStateMessage, 0x00, fakeVtable);
    write(historyEntry, 0x00, fakeVtable);
    write(historyRep, 0x00, historyAllocated);
    write(historyRep, 0x08, historyEntryPointer);

    ASSERT_TRUE(CUserCmdView::setAttack(userCmd));

    std::uint64_t liveButtons{};
    std::uint64_t liveChanged{};
    std::uint64_t serializedButtons{};
    std::uint64_t serializedChanged{};
    std::uint32_t commandHasBits{};
    std::uint32_t baseHasBits{};
    std::uint32_t buttonHasBits{};
    std::int32_t attackHistoryIndex{};
    read(userCmd, 0x20, commandHasBits);
    read(userCmd, 0x60, liveButtons);
    read(userCmd, 0x68, liveChanged);
    read(buttonStateMessage, 0x18, serializedButtons);
    read(buttonStateMessage, 0x20, serializedChanged);
    read(baseCommand, 0x08, baseHasBits);
    read(buttonStateMessage, 0x08, buttonHasBits);
    read(userCmd, 0x4C, attackHistoryIndex);

    EXPECT_EQ(liveButtons & 1, 1);
    EXPECT_EQ(liveChanged & 1, 1);
    EXPECT_EQ(serializedButtons & 1, 1);
    EXPECT_EQ(serializedChanged & 1, 1);
    EXPECT_EQ(baseHasBits & 0x2, 0x2);
    EXPECT_EQ(buttonHasBits & 0x3, 0x3);
    EXPECT_EQ(attackHistoryIndex, 0);
    EXPECT_EQ(commandHasBits & 0x21, 0x21);
    EXPECT_EQ(commandHasBits & 0x08, 0x00);
}

TEST(CUserCmdViewTest, WritesMovementAxesAndSetsProtobufPresenceBits)
{
    alignas(16) std::array<std::byte, 0x600> storage{};
    auto* userCmd = storage.data() + 0x80;
    auto* baseCommand = storage.data() + 0x200;
    const auto write = [](void* object, std::size_t offset, const auto& value) {
        std::memcpy(static_cast<std::byte*>(object) + offset, &value, sizeof(value));
    };
    const auto read = [](const void* object, std::size_t offset, auto& value) {
        std::memcpy(&value, static_cast<const std::byte*>(object) + offset, sizeof(value));
    };

    auto* fakeVtable = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x10000));
    const std::int64_t commandNumber = 19;
    void* basePointer = baseCommand;
    write(userCmd, 0x00, fakeVtable);
    write(userCmd, 0x08, commandNumber);
    write(userCmd, 0x40, basePointer);
    write(baseCommand, 0x00, fakeVtable);

    ASSERT_TRUE(CUserCmdView::setMovement(userCmd, 337.5f, -225.0f, 320.0f));

    float forward{};
    float left{};
    float up{};
    std::uint32_t commandHasBits{};
    std::uint32_t baseHasBits{};
    read(baseCommand, 0x58, forward);
    read(baseCommand, 0x5C, left);
    read(baseCommand, 0x60, up);
    read(userCmd, 0x20, commandHasBits);
    read(baseCommand, 0x08, baseHasBits);
    EXPECT_FLOAT_EQ(forward, 337.5f);
    EXPECT_FLOAT_EQ(left, -225.0f);
    EXPECT_FLOAT_EQ(up, 320.0f);
    EXPECT_EQ(commandHasBits & 0x1, 0x1);
    EXPECT_EQ(baseHasBits & 0xE0, 0xE0);
}

TEST(CUserCmdViewTest, RejectsOutOfRangeMovementAxes)
{
    alignas(16) std::array<std::byte, 0x400> storage{};
    auto* userCmd = storage.data() + 0x80;
    auto* baseCommand = storage.data() + 0x200;
    auto* fakeVtable = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x10000));
    const std::int64_t commandNumber = 20;
    void* basePointer = baseCommand;
    std::memcpy(userCmd, &fakeVtable, sizeof(fakeVtable));
    std::memcpy(userCmd + 0x08, &commandNumber, sizeof(commandNumber));
    std::memcpy(userCmd + 0x40, &basePointer, sizeof(basePointer));
    std::memcpy(baseCommand, &fakeVtable, sizeof(fakeVtable));

    EXPECT_FALSE(CUserCmdView::setMovement(userCmd, 450.01f, 0.0f, 0.0f));
    EXPECT_FALSE(CUserCmdView::setMovement(userCmd, 0.0f, -450.01f, 0.0f));
    EXPECT_FALSE(CUserCmdView::setMovement(userCmd, 0.0f, 0.0f, 320.01f));
}
