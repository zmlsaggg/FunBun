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

        constexpr auto kUnreadableMask = PAGE_NOACCESS | PAGE_GUARD;
        const auto rangeEnd = address + size;
        auto cursor = address;

        // A valid range may span multiple adjacent VirtualQuery regions (for
        // example, two separately protected committed pages). Validate every
        // region intersecting the requested range instead of requiring the
        // entire range to fit inside the first region.
        while (cursor < rangeEnd) {
            MEMORY_BASIC_INFORMATION mbi{};
            if (VirtualQuery(reinterpret_cast<const void*>(cursor), &mbi, sizeof(mbi)) != sizeof(mbi))
                return false;

            const auto regionStart = reinterpret_cast<std::uintptr_t>(mbi.BaseAddress);
            if (mbi.RegionSize > UINTPTR_MAX - regionStart)
                return false;

            const auto regionEnd = regionStart + mbi.RegionSize;
            if (regionStart > cursor || regionEnd <= cursor || mbi.State != MEM_COMMIT)
                return false;

            const auto protection = mbi.Protect & 0xFF;
            if (!(protection & allowedProtectionMask) || (mbi.Protect & kUnreadableMask))
                return false;

            // Advance only through the region VirtualQuery confirmed. A gap,
            // uncommitted region, guard page, or disallowed protection fails.
            cursor = regionEnd < rangeEnd ? regionEnd : rangeEnd;
        }

        return true;
    }
};
