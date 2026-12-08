#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>

struct LinuxMemory {
    [[nodiscard]] static bool isMemoryReadable(std::uintptr_t address) noexcept
    {
        return isMemoryRangeAccessible(address, 1, false);
    }

    [[nodiscard]] static bool isMemoryReadableRange(std::uintptr_t address, std::size_t size) noexcept
    {
        return isMemoryRangeAccessible(address, size, false);
    }

    [[nodiscard]] static bool isMemoryWritableRange(std::uintptr_t address, std::size_t size) noexcept
    {
        return isMemoryRangeAccessible(address, size, true);
    }

private:
    [[nodiscard]] static bool isMemoryRangeAccessible(std::uintptr_t address,
        std::size_t size, bool requireWrite) noexcept
    {
        if (size == 0 || address < 0x10000 || size > UINTPTR_MAX - address)
            return false;

        const auto requestedEnd = address + size;
        auto cursor = address;
        auto* maps = std::fopen("/proc/self/maps", "r");
        if (!maps)
            return false;

        char line[512]{};
        while (cursor < requestedEnd && std::fgets(line, sizeof(line), maps)) {
            unsigned long long rawStart{};
            unsigned long long rawEnd{};
            char permissions[5]{};
            if (std::sscanf(line, "%llx-%llx %4s", &rawStart, &rawEnd, permissions) != 3)
                continue;

            const auto regionStart = static_cast<std::uintptr_t>(rawStart);
            const auto regionEnd = static_cast<std::uintptr_t>(rawEnd);
            if (regionEnd <= cursor)
                continue;
            if (regionStart > cursor)
                break;

            if (permissions[0] != 'r' || (requireWrite && permissions[1] != 'w'))
                break;

            cursor = regionEnd < requestedEnd ? regionEnd : requestedEnd;
        }

        std::fclose(maps);
        return cursor == requestedEnd;
    }
};
