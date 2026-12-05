#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <limits>
#include <tuple>
#include <type_traits>

#include <CS2/Classes/Entities/C_BaseCSGrenadeProjectile.h>
#include <CS2/Classes/Entities/C_BaseModelEntity.h>
#include <CS2/Classes/Entities/C_CSWeaponBase.h>
#include <CS2/Classes/EntitySystem/CEntityClass.h>
#include <CS2/Constants/EntityClasses.h>
#include <GameClient/EntitySystem/EntitySystem.h>
#include <Utils/TypeIndex.h>

struct EntityTypeInfo {
    using Index = std::uint8_t;
    static_assert((std::numeric_limits<Index>::max)() >= std::tuple_size_v<cs2::EntityClasses>, "Index type is too small");

    Index typeIndex{(std::numeric_limits<Index>::max)()};

    [[nodiscard]] constexpr bool isWeapon() const noexcept
    {
        return EntityBaseTypeInfo<cs2::C_CSWeaponBase>::isBaseOf(typeIndex);
    }

    [[nodiscard]] constexpr bool isGrenadeProjectile() const noexcept
    {
        return EntityBaseTypeInfo<cs2::C_BaseCSGrenadeProjectile>::isBaseOf(typeIndex);
    }

    [[nodiscard]] constexpr bool isModelEntity() const noexcept
    {
        return EntityBaseTypeInfo<cs2::C_BaseModelEntity>::isBaseOf(typeIndex);
    }

    template <typename EntityType>
    [[nodiscard]] constexpr bool is() const noexcept
    {
        return typeIndex == indexOf<EntityType>();
    }

    template <typename EntityType>
    [[nodiscard]] static constexpr auto indexOf() noexcept
    {
        return utils::typeIndex<EntityType, cs2::EntityClasses>();
    }

private:
    template <typename BaseEntityType>
    struct EntityBaseTypeInfo {
        [[nodiscard]] static constexpr bool isBaseOf(Index typeIndex) noexcept
        {
            if (typeIndex < kIsBase.size())
                return kIsBase[typeIndex];
            return false;
        }

        static constexpr auto kIsBase{
            []<typename... EntityTypes>(std::type_identity<std::tuple<EntityTypes...>>) {
                return std::array<bool, sizeof...(EntityTypes)>{
                    std::is_base_of_v<BaseEntityType, EntityTypes>...
                };
            }(std::type_identity<cs2::EntityClasses>{})
        };
    };
};

class EntityClassifier {
public:
    [[nodiscard]] bool isInitialized() const noexcept
    {
        return initialized;
    }

    [[nodiscard]] bool init(auto& hookContext) noexcept
    {
        if (initialized)
            return true;

        auto entitySystem = hookContext.template make<EntitySystem>();
        if (!entitySystem.hasEntityClasses())
            return false;

        constexpr auto kClassCount = std::tuple_size_v<cs2::EntityClasses>;
        std::array<const cs2::CEntityClass*, kClassCount> resolvedClasses{};
        std::array<EntityTypeInfo::Index, kClassCount> sortedClassIndexToTypeIndex{};
        std::array<EntityTypeInfo::Index, kClassCount> typeIndexToSortedClassIndex{};

        bool allClassesResolved = true;
        std::size_t typeIndex = 0;
        cs2::kEntityClassNames.forEach([&](const auto typeName) {
            const auto currentTypeIndex = typeIndex++;
            const auto entityClass = entitySystem.findEntityClass(typeName);
            if (!entityClass) {
                allClassesResolved = false;
                return;
            }

            auto insertAt = currentTypeIndex;
            while (insertAt > 0 && std::less{}(entityClass, resolvedClasses[insertAt - 1])) {
                resolvedClasses[insertAt] = resolvedClasses[insertAt - 1];
                sortedClassIndexToTypeIndex[insertAt] = sortedClassIndexToTypeIndex[insertAt - 1];
                --insertAt;
            }
            resolvedClasses[insertAt] = entityClass;
            sortedClassIndexToTypeIndex[insertAt] = static_cast<EntityTypeInfo::Index>(currentTypeIndex);
        });

        if (!allClassesResolved)
            return false;

        for (std::size_t sortedIndex = 0; sortedIndex < kClassCount; ++sortedIndex)
            typeIndexToSortedClassIndex[sortedClassIndexToTypeIndex[sortedIndex]] = static_cast<EntityTypeInfo::Index>(sortedIndex);

        entityClasses = resolvedClasses;
        entityClassIndexToTypeIndex = sortedClassIndexToTypeIndex;
        entityTypeIndexToClassIndex = typeIndexToSortedClassIndex;
        initialized = true;
        return true;
    }

    template <typename EntityType>
    [[nodiscard]] bool entityIs(const cs2::CEntityClass* entityClass) const noexcept
    {
        if (!initialized || !entityClass)
            return false;

        constexpr auto typeIndex = utils::typeIndex<EntityType, cs2::EntityClasses>();
        return typeIndex < entityTypeIndexToClassIndex.size()
            && entityClass == entityClasses[entityTypeIndexToClassIndex[typeIndex]];
    }

    [[nodiscard]] EntityTypeInfo classifyEntity(const cs2::CEntityClass* entityClass) const noexcept
    {
        if (!initialized || !entityClass)
            return {};

        const auto it = std::ranges::lower_bound(entityClasses, entityClass);
        if (it != entityClasses.end() && *it == entityClass)
            return EntityTypeInfo{entityClassIndexToTypeIndex[std::distance(entityClasses.begin(), it)]};
        return {};
    }

private:
    std::array<const cs2::CEntityClass*, std::tuple_size_v<cs2::EntityClasses>> entityClasses{};
    std::array<EntityTypeInfo::Index, std::tuple_size_v<cs2::EntityClasses>> entityTypeIndexToClassIndex{};
    std::array<EntityTypeInfo::Index, std::tuple_size_v<cs2::EntityClasses>> entityClassIndexToTypeIndex{};
    bool initialized{false};
};
