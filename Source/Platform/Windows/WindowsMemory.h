#pragma once

#include <Windows.h>

#include <cstddef>
#include <cstdint>

struct WindowsMemory {
    [[nodiscard]] static bool isMemoryReadable(std::uintptr_t address) noexcept
    {
        return isMemoryReadableRange(address, 1);
    }

    [[nodiscard]] static bool isMemoryReadableRange(std::uintptr_t address, std::size_t size) noexcept
    {
        return isMemoryRangeWithProtection(address, size,
            PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY);
    }

    [[nodiscard]] static bool isMemoryWritableRange(std::uintptr_t address, std::size_t size) noexcept
    {
        return isMemoryRangeWithProtection(address, size,
            PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY);
    }

private:
    [[nodiscard]] static bool isMemoryRangeWithProtection(std::uintptr_t address, std::size_t size,
        DWORD allowedProtectionMask) noexcept
    {
        if (size == 0 || address < 0x10000 || size > UINTPTR_MAX - address)
            return false;

        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQuery(reinterpret_cast<const void*>(address), &mbi, sizeof(mbi)) != sizeof(mbi))
            return false;

        constexpr auto kUnreadableMask = PAGE_NOACCESS | PAGE_GUARD;
        const auto protection = mbi.Protect & 0xFF;
        if (mbi.State != MEM_COMMIT || !(protection & allowedProtectionMask)
            || (mbi.Protect & kUnreadableMask))
            return false;

        const auto regionStart = reinterpret_cast<std::uintptr_t>(mbi.BaseAddress);
        if (mbi.RegionSize > UINTPTR_MAX - regionStart)
            return false;
        const auto regionEnd = regionStart + mbi.RegionSize;
        return address >= regionStart && address + size <= regionEnd;
    }
};
