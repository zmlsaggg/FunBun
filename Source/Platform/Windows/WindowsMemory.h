#pragma once

#include <cstddef>
#include <cstdint>

#include <Platform/Windows/Syscalls/WindowsSyscalls.h>

struct WindowsMemory {
    [[nodiscard]] static bool isMemoryReadable(std::uintptr_t address) noexcept
    {
        return isMemoryReadableRange(address, 1);
    }

    [[nodiscard]] static bool isMemoryReadableRange(std::uintptr_t address, std::size_t size) noexcept
    {
        if (size == 0 || size > UINTPTR_MAX - address)
            return false;

        MEMORY_BASIC_INFORMATION mbi;
        const auto status = WindowsSyscalls::NtQueryVirtualMemory(
            reinterpret_cast<HANDLE>(-1),
            reinterpret_cast<void*>(address),
            MEMORY_INFORMATION_CLASS::MemoryBasicInformation,
            &mbi,
            sizeof(mbi),
            nullptr
        );

        constexpr auto kReadableMask = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
        constexpr auto kUnreadableMask = PAGE_NOACCESS | PAGE_GUARD;

        if (!NT_SUCCESS(status) || mbi.State != MEM_COMMIT
            || !(mbi.Protect & kReadableMask) || (mbi.Protect & kUnreadableMask))
            return false;

        const auto regionStart = reinterpret_cast<std::uintptr_t>(mbi.BaseAddress);
        if (mbi.RegionSize > UINTPTR_MAX - regionStart)
            return false;
        const auto regionEnd = regionStart + mbi.RegionSize;
        return address >= regionStart && address + size <= regionEnd;
    }
};
