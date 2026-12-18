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
#include <CS2/Classes/Entities/C_CSPlayerPawn.h>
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
    enum class InitFailureReason {
        None,
        EntityClassTableUnavailable,
        NoEntityClassesResolved,
        PlayerPawnClassUnavailable
    };

    [[nodiscard]] bool isInitialized() const noexcept
    {
        return initialized;
    }

    [[nodiscard]] InitFailureReason initFailureReason() const noexcept
    {
        return initFailure;
    }

    [[nodiscard]] bool init(auto& hookContext) noexcept
    {
        if (initialized)
            return true;

        auto entitySystem = hookContext.template make<EntitySystem>();
        if (!entitySystem.hasEntityClasses()) {
            initFailure = InitFailureReason::EntityClassTableUnavailable;
            return false;
        }

        constexpr auto kClassCount = std::tuple_size_v<cs2::EntityClasses>;
        constexpr auto kInvalidIndex = (std::numeric_limits<EntityTypeInfo::Index>::max)();
        std::array<const cs2::CEntityClass*, kClassCount> resolvedClasses{};
        std::array<EntityTypeInfo::Index, kClassCount> sortedClassIndexToTypeIndex{};
        std::array<EntityTypeInfo::Index, kClassCount> typeIndexToSortedClassIndex{};
        typeIndexToSortedClassIndex.fill(kInvalidIndex);

        // A single missing, non-player class must not disable the entire ESP
        // pipeline. Keep only classes that are actually present, sorted by
        // pointer for classifyEntity(), and retain their original type index.
        std::size_t resolvedCount = 0;
        std::size_t typeIndex = 0;
        cs2::kEntityClassNames.forEach([&](const auto typeName) {
            const auto currentTypeIndex = typeIndex++;
            const auto entityClass = entitySystem.findEntityClass(typeName);
            if (!entityClass)
                return;

            auto insertAt = resolvedCount;
            while (insertAt > 0 && std::less{}(entityClass, resolvedClasses[insertAt - 1])) {
                resolvedClasses[insertAt] = resolvedClasses[insertAt - 1];
                sortedClassIndexToTypeIndex[insertAt] = sortedClassIndexToTypeIndex[insertAt - 1];
                --insertAt;
            }
            resolvedClasses[insertAt] = entityClass;
            sortedClassIndexToTypeIndex[insertAt] = static_cast<EntityTypeInfo::Index>(currentTypeIndex);
            ++resolvedCount;
        });

        constexpr auto playerTypeIndex = utils::typeIndex<cs2::C_CSPlayerPawn, cs2::EntityClasses>();
        if (resolvedCount == 0) {
            initFailure = InitFailureReason::NoEntityClassesResolved;
            return false;
        }
        if (typeIndexToSortedClassIndex.size() <= playerTypeIndex) {
            initFailure = InitFailureReason::PlayerPawnClassUnavailable;
            return false;
        }

        for (std::size_t sortedIndex = 0; sortedIndex < resolvedCount; ++sortedIndex)
            typeIndexToSortedClassIndex[sortedClassIndexToTypeIndex[sortedIndex]] = static_cast<EntityTypeInfo::Index>(sortedIndex);

        // Player classification is essential for the render entity loop.
        // Retain a specific reason so a missing class is distinguishable from
        // an unavailable entity-class table during runtime diagnostics.
        if (typeIndexToSortedClassIndex[playerTypeIndex] == kInvalidIndex) {
            initFailure = InitFailureReason::PlayerPawnClassUnavailable;
            return false;
        }

        entityClasses = resolvedClasses;
        entityClassIndexToTypeIndex = sortedClassIndexToTypeIndex;
        entityTypeIndexToClassIndex = typeIndexToSortedClassIndex;
        classCount = resolvedCount;
        initialized = true;
        initFailure = InitFailureReason::None;
        return true;
    }

    template <typename EntityType>
    [[nodiscard]] bool entityIs(const cs2::CEntityClass* entityClass) const noexcept
    {
        if (!initialized || !entityClass)
            return false;

        constexpr auto typeIndex = utils::typeIndex<EntityType, cs2::EntityClasses>();
        if (typeIndex >= entityTypeIndexToClassIndex.size())
            return false;
        const auto sortedIndex = entityTypeIndexToClassIndex[typeIndex];
        return sortedIndex != (std::numeric_limits<EntityTypeInfo::Index>::max)()
            && entityClass == entityClasses[sortedIndex];
    }

    [[nodiscard]] EntityTypeInfo classifyEntity(const cs2::CEntityClass* entityClass) const noexcept
    {
        if (!initialized || !entityClass)
            return {};

        const auto end = entityClasses.begin() + classCount;
        const auto it = std::ranges::lower_bound(entityClasses.begin(), end, entityClass);
        if (it != end && *it == entityClass)
            return EntityTypeInfo{entityClassIndexToTypeIndex[std::distance(entityClasses.begin(), it)]};
        return {};
    }

private:
    std::array<const cs2::CEntityClass*, std::tuple_size_v<cs2::EntityClasses>> entityClasses{};
    std::array<EntityTypeInfo::Index, std::tuple_size_v<cs2::EntityClasses>> entityTypeIndexToClassIndex{};
    std::array<EntityTypeInfo::Index, std::tuple_size_v<cs2::EntityClasses>> entityClassIndexToTypeIndex{};
    std::size_t classCount{0};
    bool initialized{false};
    InitFailureReason initFailure{InitFailureReason::None};
};
