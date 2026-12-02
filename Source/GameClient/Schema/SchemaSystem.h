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

    [[nodiscard]] std::optional<std::int32_t> fieldOffset(const char* className, const char* fieldName) const noexcept
    {
        if (!className || !fieldName)
            return std::nullopt;

        const bool isCrosshairEntityIndex = isCrosshairField(className, fieldName);
        if (isCrosshairEntityIndex && crosshairEntityIndexOffset)
            return crosshairEntityIndexOffset;

        auto* classInfo = findDeclaredClass(className);
        if (!classInfo)
            return std::nullopt;

        const auto offset = findFieldOffset(classInfo, fieldName);
        if (offset && isCrosshairEntityIndex)
            crosshairEntityIndexOffset = offset;
        return offset;
    }

private:
    [[nodiscard]] static bool isCrosshairField(const char* className, const char* fieldName) noexcept
    {
        return std::strcmp(className, "C_CSPlayerPawnBase") == 0
            && std::strcmp(fieldName, "m_iIDEntIndex") == 0;
    }

    [[nodiscard]] void* findDeclaredClass(const char* className) const noexcept
    {
        using CreateInterface = void*(const char*, int*);
        auto createInterface = schemaSystemDll.getFunctionAddress("CreateInterface").as<CreateInterface*>();
        if (!createInterface)
            return nullptr;

        auto* schemaInterface = createInterface("SchemaSystem_001", nullptr);
        if (!isPlausibleObject(schemaInterface))
            return nullptr;

        auto** schemaVtable = *reinterpret_cast<void***>(schemaInterface);
        if (!isPlausibleObject(schemaVtable) || !isPlausibleAddress(schemaVtable[13]))
            return nullptr;

        using FindTypeScopeForModule = void*(void*, const char*, void*);
        auto findTypeScope = reinterpret_cast<FindTypeScopeForModule*>(schemaVtable[13]);
        auto* typeScope = findTypeScope(schemaInterface, cs2::CLIENT_DLL, nullptr);
        if (!isPlausibleObject(typeScope))
            return nullptr;

        auto** scopeVtable = *reinterpret_cast<void***>(typeScope);
        if (!isPlausibleObject(scopeVtable) || !isPlausibleAddress(scopeVtable[2]))
            return nullptr;

        using FindDeclaredClass = void*(void*, const char*);
        auto findClass = reinterpret_cast<FindDeclaredClass*>(scopeVtable[2]);
        auto* classInfo = findClass(typeScope, className);
        return isPlausibleObject(classInfo) ? classInfo : nullptr;
    }

    [[nodiscard]] static std::optional<std::int32_t> findFieldOffset(const void* classInfo, const char* fieldName) noexcept
    {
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
            const auto* field = static_cast<const std::byte*>(fields) + static_cast<std::size_t>(i) * 0x20;
            const char* name{};
            std::memcpy(&name, field, sizeof(name));
            if (!isPlausibleAddress(name) || !fieldNameMatches(name, fieldName))
                continue;

            std::int32_t offset{};
            std::memcpy(&offset, field + 0x10, sizeof(offset));
            if (offset < 0 || offset > 0x100000)
                return std::nullopt;
            return offset;
        }
        return std::nullopt;
    }

    [[nodiscard]] static bool fieldNameMatches(const char* candidate, const char* fieldName) noexcept
    {
        constexpr std::size_t kMaxFieldNameLength = 128;
        const auto* terminator = static_cast<const char*>(std::memchr(candidate, '\0', kMaxFieldNameLength));
        if (!terminator)
            return false;
        const auto candidateLength = static_cast<std::size_t>(terminator - candidate);
        const auto requestedLength = std::strlen(fieldName);
        return candidateLength == requestedLength
            && std::memcmp(candidate, fieldName, candidateLength) == 0;
    }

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
