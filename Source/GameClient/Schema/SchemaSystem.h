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

    // Resolves fields from the live client schema. The crosshair field is
    // cached only after a successful runtime lookup; no build-specific
    // fallback offset is used.
    [[nodiscard]] std::optional<std::int32_t> fieldOffset(const char* className, const char* fieldName) const noexcept
    {
        if (!className || !fieldName)
            return std::nullopt;

        const bool isCrosshairEntityIndex =
            std::strcmp(className, "C_CSPlayerPawnBase") == 0
            && std::strcmp(fieldName, "m_iIDEntIndex") == 0;
        if (isCrosshairEntityIndex && crosshairEntityIndexOffset)
            return crosshairEntityIndexOffset;

        using CreateInterface = void*(const char*, int*);
        auto createInterface = schemaSystemDll.getFunctionAddress("CreateInterface").as<CreateInterface*>();
        if (!createInterface)
            return std::nullopt;

        auto* schemaInterface = createInterface("SchemaSystem_001", nullptr);
        if (!isPlausibleObject(schemaInterface))
            return std::nullopt;

        auto** schemaVtable = *reinterpret_cast<void***>(schemaInterface);
        if (!isPlausibleObject(schemaVtable) || !isPlausibleAddress(schemaVtable[13]))
            return std::nullopt;
        using FindTypeScopeForModule = void*(void*, const char*, void*);
        auto findTypeScope = reinterpret_cast<FindTypeScopeForModule*>(schemaVtable[13]);
        if (!findTypeScope)
            return std::nullopt;

        auto* typeScope = findTypeScope(schemaInterface, cs2::CLIENT_DLL, nullptr);
        if (!isPlausibleObject(typeScope))
            return std::nullopt;

        auto** scopeVtable = *reinterpret_cast<void***>(typeScope);
        if (!isPlausibleObject(scopeVtable) || !isPlausibleAddress(scopeVtable[2]))
            return std::nullopt;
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

            bool matches = true;
            bool terminated = false;
            for (std::size_t character = 0; character < 128; ++character) {
                if (name[character] == '\0') {
                    terminated = true;
                    matches = fieldName[character] == '\0';
                    break;
                }
                if (fieldName[character] == '\0' || name[character] != fieldName[character]) {
                    matches = false;
                    break;
                }
            }
            if (!matches || !terminated)
                continue;

            std::int32_t offset{};
            std::memcpy(&offset, field + 0x10, sizeof(offset));
            if (offset < 0 || offset > 0x100000)
                return std::nullopt;
            if (isCrosshairEntityIndex)
                crosshairEntityIndexOffset = offset;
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
    mutable std::optional<std::int32_t> crosshairEntityIndexOffset;
};
