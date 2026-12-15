#pragma once

#include <cstddef>
#include <cstdint>

#include "VmtLength.h"
#include <Utils/MemorySection.h>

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
