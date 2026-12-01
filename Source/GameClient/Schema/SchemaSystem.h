#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>

#include <Platform/DynamicLibrary.h>
#include <CS2/Constants/DllNames.h>

class SchemaSystem {
public:
    explicit SchemaSystem(DynamicLibrary schemaSystemDll) noexcept
        : schemaSystemDll{schemaSystemDll}
    {
    }

    // Resolves a field from the live client schema. No build-specific field
    // offsets are cached or used as fallback values.
    [[nodiscard]] std::optional<std::int32_t> fieldOffset(const char* className, const char* fieldName) const noexcept
    {
        if (!className || !fieldName)
            return std::nullopt;

        using CreateInterface = void*(const char*, int*);
        auto createInterface = schemaSystemDll.getFunctionAddress("CreateInterface").as<CreateInterface*>();
        if (!createInterface)
            return std::nullopt;

        auto* schemaInterface = createInterface("SchemaSystem_001", nullptr);
        if (!isPlausibleObject(schemaInterface))
            return std::nullopt;

        auto** schemaVtable = *reinterpret_cast<void***>(schemaInterface);
        using FindTypeScopeForModule = void*(void*, const char*, void*);
        auto findTypeScope = reinterpret_cast<FindTypeScopeForModule*>(schemaVtable[13]);
        if (!findTypeScope)
            return std::nullopt;

        auto* typeScope = findTypeScope(schemaInterface, cs2::CLIENT_DLL, nullptr);
        if (!isPlausibleObject(typeScope))
            return std::nullopt;

        auto** scopeVtable = *reinterpret_cast<void***>(typeScope);
        using FindDeclaredClass = void*(void*, const char*);
        auto findDeclaredClass = reinterpret_cast<FindDeclaredClass*>(scopeVtable[2]);
        if (!findDeclaredClass)
            return std::nullopt;

        auto* classInfo = findDeclaredClass(typeScope, className);
        if (!isPlausibleObject(classInfo))
            return std::nullopt;

        // Current Source 2 SchemaClassInfoData layout from the SDK:
        // field_count at 0x24, fields pointer at 0x30.
        std::int16_t fieldCount{};
        std::memcpy(&fieldCount, static_cast<const std::byte*>(classInfo) + 0x24, sizeof(fieldCount));
        if (fieldCount < 0 || fieldCount > 4096)
            return std::nullopt;

        void* fields{};
        std::memcpy(&fields, static_cast<const std::byte*>(classInfo) + 0x30, sizeof(fields));
        if (fieldCount != 0 && !isPlausibleObject(fields))
            return std::nullopt;

        for (std::int16_t i = 0; i < fieldCount; ++i) {
            const auto* field = reinterpret_cast<const std::byte*>(fields) + static_cast<std::size_t>(i) * 0x20;
            const char* name{};
            std::memcpy(&name, field, sizeof(name));
            if (!isPlausibleAddress(name))
                continue;

            // Compare bounded names; never trust schema strings to be terminated indefinitely.
            char candidate[128]{};
            std::memcpy(candidate, name, sizeof(candidate) - 1);
            if (std::strcmp(candidate, fieldName) != 0)
                continue;

            std::int32_t offset{};
            std::memcpy(&offset, field + 0x10, sizeof(offset));
            if (offset < 0 || offset > 0x100000)
                return std::nullopt;
            return offset;
        }
        return std::nullopt;
    }

private:
    [[nodiscard]] static bool isPlausibleAddress(const void* pointer) noexcept
    {
        return reinterpret_cast<std::uintptr_t>(pointer) >= 0x10000;
    }

    [[nodiscard]] static bool isPlausibleObject(const void* pointer) noexcept
    {
        const auto address = reinterpret_cast<std::uintptr_t>(pointer);
        return isPlausibleAddress(pointer) && (address % alignof(void*)) == 0;
    }

    DynamicLibrary schemaSystemDll;
};
