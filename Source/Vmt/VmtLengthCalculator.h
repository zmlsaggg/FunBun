#pragma once

#include <cstddef>
#include <cstdint>

#include "VmtLength.h"
#include <Utils/MemorySection.h>
#include <Platform/PlatformMemory.h>

struct VmtLengthCalculator {
    explicit VmtLengthCalculator(MemorySection codeSection, MemorySection vmtSection)
        : codeSection{ codeSection }, vmtSection{ vmtSection }
    {
    }

    [[nodiscard]] VmtLength operator()(const std::uintptr_t* vmt) const noexcept
    {
        std::size_t length = 0;
        while (isVmtEntry(vmt + length))
            ++length;
        return VmtLength{ length };
    }

    // Runtime objects are allowed to use a writable/private VMT copy. Validate
    // the table by memory accessibility and by requiring every discovered entry
    // to point back into client.dll code instead of requiring the VMT itself to
    // live in client.dll .rdata.
    [[nodiscard]] VmtLength runtimeLength(const std::uintptr_t* vmt) const noexcept
    {
        constexpr std::size_t maxEntries = 64;
        if (!vmt || !PlatformMemory::isMemoryReadableRange(
                reinterpret_cast<std::uintptr_t>(vmt), maxEntries * sizeof(std::uintptr_t)))
            return VmtLength{0};

        std::size_t length = 0;
        while (length < maxEntries && codeSection.contains(vmt[length]))
            ++length;
        return VmtLength{ length };
    }

    [[nodiscard]] bool containsVmtSlotAddress(std::uintptr_t address) const noexcept
    {
        return vmtSection.contains(address, sizeof(std::uintptr_t));
    }

    [[nodiscard]] bool containsCodeAddress(std::uintptr_t address) const noexcept
    {
        return codeSection.contains(address);
    }

private:
    [[nodiscard]] bool isVmtEntry(const std::uintptr_t* pointer) const noexcept
    {
        return vmtSection.contains(std::uintptr_t(pointer), sizeof(std::uintptr_t))
            && codeSection.contains(*pointer);
    }

    MemorySection codeSection;
    MemorySection vmtSection;
};
