#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include <Platform/Macros/IsPlatform.h>
#if IS_WIN64()
#include <Platform/Windows/WindowsMemory.h>
#endif

class CUserCmdView {
public:
    struct ViewAngles {
        float pitch{};
        float yaw{};
        float roll{};
    };

    // Layout references the current public CS2 SDK command definitions. Every
    // pointer and scalar is checked before the command is modified.
    [[nodiscard]] static bool getViewAngles(void* userCmd, ViewAngles& angles) noexcept
    {
        void* baseCommand{};
        void* viewAngles{};
        if (!getBaseCommand(userCmd, baseCommand)
            || !readPointer(baseCommand, kBaseViewAnglesOffset, viewAngles)
            || !isPlausibleObject(viewAngles))
            return false;

        return readAngles(viewAngles, angles);
    }

    // Writes the three analog movement axes into CBaseUserCmdPB. These are
    // protobuf fields, so the parent and leaf presence bits must be set too.
    [[nodiscard]] static bool setMovement(void* userCmd, float forward, float left, float up) noexcept
    {
        if (!validMovement(forward, kMaxForwardMove) || !validMovement(left, kMaxLeftMove)
            || !validMovement(up, kMaxUpMove))
            return false;

        void* baseCommand{};
        if (!getBaseCommand(userCmd, baseCommand))
            return false;

        if (!writeAt(baseCommand, kBaseForwardMoveOffset, forward)
            || !writeAt(baseCommand, kBaseLeftMoveOffset, left)
            || !writeAt(baseCommand, kBaseUpMoveOffset, up))
            return false;

        setBits(baseCommand, kProtoHasBitsOffset,
            kBaseForwardMoveHasBit | kBaseLeftMoveHasBit | kBaseUpMoveHasBit);
        setBits(userCmd, kCsgoUserCmdHasBitsOffset, kCsgoUserCmdBaseHasBit);
        return true;
    }

    // Read the live CInButtonState on CUserCmd. This is the input state
    // consumed by the engine for this exact command, not the UI/SDL key cache.
    [[nodiscard]] static bool getButtons(void* userCmd, std::uint64_t& buttons) noexcept
    {
        if (!isPlausibleObject(userCmd) || !readAt(userCmd, kButtonStateValueOffset, buttons))
            return false;
        return true;
    }

    [[nodiscard]] static bool setAttack(void* userCmd) noexcept
    {
        void* baseCommand{};
        void* buttonStateMessage{};
        if (!getBaseCommand(userCmd, baseCommand)
            || !readPointer(baseCommand, kBaseButtonsOffset, buttonStateMessage)
            || !isPlausibleObject(buttonStateMessage) || !hasPlausibleVtable(buttonStateMessage))
            return false;

        std::int32_t historySize{};
        if (!readAt(userCmd, kInputHistorySizeOffset, historySize)
            || !hasValidHistoryEntry(userCmd, historySize))
            return false;

        std::uint64_t liveButtons{};
        std::uint64_t liveChanged{};
        std::uint64_t serializedButtons{};
        std::uint64_t serializedChanged{};
        if (!readAt(userCmd, kButtonStateValueOffset, liveButtons)
            || !readAt(userCmd, kButtonStateChangedOffset, liveChanged)
            || !readAt(buttonStateMessage, kButtonStateProtoHeldOffset, serializedButtons)
            || !readAt(buttonStateMessage, kButtonStateProtoChangedOffset, serializedChanged))
            return false;

        constexpr std::uint64_t kAttackButton = 1;
        const auto attackHistoryIndex = historySize - 1;
        if (!writeAt(userCmd, kAttack1StartHistoryIndexOffset, attackHistoryIndex)
            || !writeAt(userCmd, kButtonStateValueOffset, liveButtons | kAttackButton)
            || !writeAt(userCmd, kButtonStateChangedOffset, liveChanged | kAttackButton)
            || !writeAt(buttonStateMessage, kButtonStateProtoHeldOffset, serializedButtons | kAttackButton)
            || !writeAt(buttonStateMessage, kButtonStateProtoChangedOffset, serializedChanged | kAttackButton))
            return false;

        // input_history is a repeated protobuf field and has no presence bit.
        // Attack1's actual CSGOUserCmdPB bit is 0x08 (not the left-hand bit).
        setBits(userCmd, kCsgoUserCmdHasBitsOffset,
            kCsgoUserCmdBaseHasBit | kCsgoUserCmdAttack1HistoryIndexHasBit);
        setBits(baseCommand, kProtoHasBitsOffset, kBaseButtonsHasBit);
        setBits(buttonStateMessage, kProtoHasBitsOffset, kButtonStateProtoHasBits);
        return true;
    }

    [[nodiscard]] static bool setViewAngles(void* userCmd, const ViewAngles& angles) noexcept
    {
        if (!isPlausibleObject(userCmd) || !validAngles(angles))
            return false;

        void* baseCommand{};
        void* baseViewAngles{};
        if (!getBaseCommand(userCmd, baseCommand)
            || !readPointer(baseCommand, kBaseViewAnglesOffset, baseViewAngles)
            || !isPlausibleObject(baseViewAngles))
            return false;

        std::array<HistoryAngle, kMaxHistoryEntries> historyAngles{};
        std::size_t historyAngleCount{};
        if (!collectHistoryAngles(userCmd, historyAngles, historyAngleCount))
            return false;

        if (!writeAngles(baseViewAngles, angles))
            return false;

        setBits(baseCommand, kProtoHasBitsOffset, kBaseViewAnglesHasBit);
        setBits(userCmd, kCsgoUserCmdHasBitsOffset, kCsgoUserCmdBaseHasBit);
        for (std::size_t i = 0; i < historyAngleCount; ++i) {
            setBits(historyAngles[i].entry, kProtoHasBitsOffset, kHistoryViewAnglesHasBit);
            if (!writeAngles(historyAngles[i].angles, angles))
                return false;
        }
        return true;
    }

private:
    // These offsets follow the current public CS2 CUserCmd/CSGOUserCmdPB layout.
    // Keep this group synchronized when the upstream SDK layout changes.
    static constexpr std::size_t kCommandNumberOffset = 0x08;
    static constexpr std::size_t kCsgoUserCmdHasBitsOffset = 0x20;
    static constexpr std::size_t kInputHistorySizeOffset = 0x30;
    static constexpr std::size_t kInputHistoryCapacityOffset = 0x34;
    static constexpr std::size_t kInputHistoryRepOffset = 0x38;
    static constexpr std::size_t kBaseCommandOffset = 0x40;
    static constexpr std::size_t kBaseViewAnglesOffset = 0x48;
    static constexpr std::size_t kBaseButtonsOffset = 0x40;
    static constexpr std::size_t kBaseForwardMoveOffset = 0x58;
    static constexpr std::size_t kBaseLeftMoveOffset = 0x5C;
    static constexpr std::size_t kBaseUpMoveOffset = 0x60;
    static constexpr std::size_t kButtonStateValueOffset = 0x60;
    static constexpr std::size_t kButtonStateChangedOffset = 0x68;
    static constexpr std::size_t kButtonStateProtoHeldOffset = 0x18;
    static constexpr std::size_t kButtonStateProtoChangedOffset = 0x20;
    static constexpr std::size_t kAttack1StartHistoryIndexOffset = 0x4C;
    static constexpr std::size_t kProtoHasBitsOffset = 0x08;
    static constexpr std::size_t kAngleHasBitsOffset = 0x08;
    static constexpr std::size_t kAngleValueOffset = 0x18;
    static constexpr std::size_t kHistoryEntryViewAnglesOffset = 0x18;
    static constexpr std::size_t kHistoryRepElementsOffset = 0x08;
    static constexpr std::size_t kMaxHistoryEntries = 128;
    static constexpr std::uint32_t kCsgoUserCmdBaseHasBit = 0x01;
    static constexpr std::uint32_t kCsgoUserCmdAttack1HistoryIndexHasBit = 0x08;
    static constexpr std::uint32_t kBaseViewAnglesHasBit = 0x04;
    static constexpr std::uint32_t kBaseButtonsHasBit = 0x02;
    static constexpr std::uint32_t kBaseForwardMoveHasBit = 0x20;
    static constexpr std::uint32_t kBaseLeftMoveHasBit = 0x40;
    static constexpr std::uint32_t kBaseUpMoveHasBit = 0x80;
    static constexpr float kMaxForwardMove = 450.0f;
    static constexpr float kMaxLeftMove = 450.0f;
    static constexpr float kMaxUpMove = 320.0f;
    static constexpr std::uint32_t kButtonStateProtoHasBits = 0x03;
    static constexpr std::uint32_t kHistoryViewAnglesHasBit = 0x01;
    static constexpr std::uint32_t kAllAngleComponentsHasBits = 0x07;

    struct HistoryAngle {
        void* entry{};
        void* angles{};
    };

    [[nodiscard]] static bool isPlausibleAddress(const void* pointer) noexcept
    {
        return reinterpret_cast<std::uintptr_t>(pointer) >= 0x10000;
    }

    [[nodiscard]] static bool isPlausibleObject(const void* pointer) noexcept
    {
        return isPlausibleAddress(pointer)
            && (reinterpret_cast<std::uintptr_t>(pointer) % alignof(void*)) == 0;
    }

    // Keep the original protobuf-object sanity check. The range-aware
    // readPointer below now validates the complete pointer field before
    // dereferencing it, while this additionally rejects null/low vtable values.
    [[nodiscard]] static bool hasPlausibleVtable(const void* object) noexcept
    {
        void* vtable{};
        return readPointer(object, 0, vtable) && isPlausibleAddress(vtable);
    }

    [[nodiscard]] static bool isReadableRange(std::uintptr_t address, std::size_t size) noexcept
    {
#if IS_WIN64()
        return WindowsMemory::isMemoryReadableRange(address, size);
#else
        // LinuxMemory has no range-query implementation yet. Fail closed
        // rather than dereferencing an unverified command pointer.
        (void)address;
        (void)size;
        return false;
#endif
    }

    [[nodiscard]] static bool isWritableRange(std::uintptr_t address, std::size_t size) noexcept
    {
#if IS_WIN64()
        return WindowsMemory::isMemoryWritableRange(address, size);
#else
        (void)address;
        (void)size;
        return false;
#endif
    }

    template <typename T>
    [[nodiscard]] static bool readAt(const void* object, std::size_t offset, T& value) noexcept
    {
        const auto base = reinterpret_cast<std::uintptr_t>(object);
        if (!isPlausibleAddress(object) || offset > UINTPTR_MAX - base)
            return false;
        const auto address = base + offset;
        if (!isReadableRange(address, sizeof(T)))
            return false;
        std::memcpy(&value, reinterpret_cast<const void*>(address), sizeof(T));
        return true;
    }

    template <typename T>
    [[nodiscard]] static bool writeAt(void* object, std::size_t offset, const T& value) noexcept
    {
        const auto base = reinterpret_cast<std::uintptr_t>(object);
        if (!isPlausibleAddress(object) || offset > UINTPTR_MAX - base)
            return false;
        const auto address = base + offset;
        if (!isWritableRange(address, sizeof(T)))
            return false;
        std::memcpy(reinterpret_cast<void*>(address), &value, sizeof(T));
        return true;
    }

    [[nodiscard]] static bool readPointer(const void* object, std::size_t offset, void*& pointer) noexcept
    {
        return readAt(object, offset, pointer);
    }

    [[nodiscard]] static bool getBaseCommand(void* userCmd, void*& baseCommand) noexcept
    {
        if (!isPlausibleObject(userCmd))
            return false;

        void* commandVtable{};
        if (!readPointer(userCmd, 0, commandVtable) || !isPlausibleAddress(commandVtable))
            return false;

        std::int64_t commandNumber{};
        if (!readAt(userCmd, kCommandNumberOffset, commandNumber)
            || commandNumber < 0 || commandNumber > 1000000000)
            return false;

        if (!readPointer(userCmd, kBaseCommandOffset, baseCommand)
            || !isPlausibleObject(baseCommand))
            return false;

        return hasPlausibleVtable(baseCommand);
    }

    [[nodiscard]] static bool validMovement(float value, float maximum) noexcept
    {
        return value >= -maximum && value <= maximum;
    }

    [[nodiscard]] static bool validAngles(const ViewAngles& angles) noexcept
    {
        // Bounded comparisons also reject NaN and infinities without pulling
        // floating-point CRT helpers into the DLL's custom-CRT link.
        return angles.pitch >= -90.0f && angles.pitch <= 90.0f
            && angles.yaw >= -360.0f && angles.yaw <= 360.0f
            && angles.roll >= -50.0f && angles.roll <= 50.0f;
    }

    [[nodiscard]] static bool readAngles(const void* angleMessage, ViewAngles& angles) noexcept
    {
        if (!hasPlausibleVtable(angleMessage)
            || !readAt(angleMessage, kAngleValueOffset, angles.pitch)
            || !readAt(angleMessage, kAngleValueOffset + sizeof(float), angles.yaw)
            || !readAt(angleMessage, kAngleValueOffset + 2 * sizeof(float), angles.roll))
            return false;
        return validAngles(angles);
    }

    [[nodiscard]] static bool writeAngles(void* angleMessage, const ViewAngles& angles) noexcept
    {
        if (!validAngles(angles))
            return false;
        setBits(angleMessage, kAngleHasBitsOffset, kAllAngleComponentsHasBits);
        return writeAt(angleMessage, kAngleValueOffset, angles.pitch)
            && writeAt(angleMessage, kAngleValueOffset + sizeof(float), angles.yaw)
            && writeAt(angleMessage, kAngleValueOffset + 2 * sizeof(float), angles.roll);
    }

    static void setBits(void* object, std::size_t offset, std::uint32_t bits) noexcept
    {
        std::uint32_t currentBits{};
        if (readAt(object, offset, currentBits))
            (void)writeAt(object, offset, currentBits | bits);
    }

    [[nodiscard]] static bool hasValidHistoryEntry(void* userCmd, std::int32_t size) noexcept
    {
        std::int32_t capacity{};
        void* rep{};
        if (size <= 0 || size > static_cast<std::int32_t>(kMaxHistoryEntries)
            || !readAt(userCmd, kInputHistoryCapacityOffset, capacity)
            || capacity < size || capacity > static_cast<std::int32_t>(kMaxHistoryEntries)
            || !readPointer(userCmd, kInputHistoryRepOffset, rep)
            || !isPlausibleObject(rep))
            return false;

        std::int32_t allocated{};
        if (!readAt(rep, 0, allocated) || allocated < size
            || allocated > static_cast<std::int32_t>(kMaxHistoryEntries))
            return false;

        void* lastEntry{};
        return readPointer(rep, kHistoryRepElementsOffset + static_cast<std::size_t>(size - 1) * sizeof(void*), lastEntry)
            && isPlausibleObject(lastEntry) && hasPlausibleVtable(lastEntry);
    }

    [[nodiscard]] static bool getHistoryRep(void* userCmd, std::int32_t& size, void*& rep) noexcept
    {
        std::int32_t capacity{};
        if (!readAt(userCmd, kInputHistorySizeOffset, size)
            || !readAt(userCmd, kInputHistoryCapacityOffset, capacity)
            || !readPointer(userCmd, kInputHistoryRepOffset, rep))
            return false;

        if (size < 0 || size > static_cast<std::int32_t>(kMaxHistoryEntries)
            || capacity < size || capacity > static_cast<std::int32_t>(kMaxHistoryEntries))
            return false;
        if (size == 0)
            return true;
        if (!isPlausibleObject(rep))
            return false;

        std::int32_t allocated{};
        return readAt(rep, 0, allocated) && allocated >= size
            && allocated <= static_cast<std::int32_t>(kMaxHistoryEntries);
    }

    [[nodiscard]] static bool getHistoryAngle(void* rep, std::int32_t index, HistoryAngle& angle) noexcept
    {
        void* entry{};
        if (!readPointer(rep, kHistoryRepElementsOffset + static_cast<std::size_t>(index) * sizeof(void*), entry))
            return false;
        if (!entry)
            return true;
        if (!isPlausibleObject(entry) || !hasPlausibleVtable(entry))
            return false;

        void* entryAngles{};
        if (!readPointer(entry, kHistoryEntryViewAnglesOffset, entryAngles))
            return false;
        if (!entryAngles)
            return true;
        if (!isPlausibleObject(entryAngles))
            return false;

        ViewAngles currentAngles{};
        if (!readAngles(entryAngles, currentAngles))
            return false;
        angle = {entry, entryAngles};
        return true;
    }

    [[nodiscard]] static bool collectHistoryAngles(void* userCmd, std::array<HistoryAngle, kMaxHistoryEntries>& angles,
        std::size_t& angleCount) noexcept
    {
        angleCount = 0;
        std::int32_t size{};
        void* rep{};
        if (!getHistoryRep(userCmd, size, rep))
            return false;

        for (std::int32_t i = 0; i < size; ++i) {
            HistoryAngle angle{};
            if (!getHistoryAngle(rep, i, angle))
                return false;
            if (angle.angles)
                angles[angleCount++] = angle;
        }
        return true;
    }
};
