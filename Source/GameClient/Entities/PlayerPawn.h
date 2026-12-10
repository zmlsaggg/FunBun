#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>

#include <CS2/Classes/Color.h>
#include <CS2/Classes/Entities/C_CSPlayerPawn.h>
#include <CS2/Classes/Entities/CCSPlayerController.h>
#include <CS2/Classes/ConVarTypes.h>
#include <GameClient/Entities/TeamNumber.h>
#include <GameClient/EntitySystem/EntitySystem.h>
#include <MemoryPatterns/PatternTypes/PlayerPawnPatternTypes.h>
#include <Utils/ColorUtils.h>
#include <Platform/PlatformMemory.h>

#include "BaseEntity.h"
#include "C4.h"
#include "HostageServices.h"
#include "WeaponServices.h"

class EntityFromHandleFinder;

template <typename HookContext>
class PlayerController;

template <typename HookContext>
class PlayerPawn {
public:
    using RawType = cs2::C_CSPlayerPawn;

    PlayerPawn(HookContext& hookContext, cs2::C_CSPlayerPawn* playerPawn) noexcept
        : hookContext{hookContext}
        , playerPawn{playerPawn}
    {
    }

    [[nodiscard]] decltype(auto) baseEntity() const noexcept
    {
        return hookContext.template make<BaseEntity>(playerPawn);
    }

    [[nodiscard]] explicit operator bool() const noexcept
    {
        return playerPawn != nullptr;
    }

    template <template <typename...> typename EntityType>
    [[nodiscard]] decltype(auto) cast() const noexcept
    {
        if (baseEntity().template is<EntityType>())
            return hookContext.template make<EntityType<HookContext>>(static_cast<typename EntityType<HookContext>::RawType*>(playerPawn));
        return hookContext.template make<EntityType<HookContext>>(nullptr);
    }

    [[nodiscard]] decltype(auto) weaponServices() const noexcept
    {
        return hookContext.template make<WeaponServices>(hookContext.patternSearchResults().template get<OffsetToWeaponServices>().of(playerPawn).valueOr(nullptr));
    }

    [[nodiscard]] decltype(auto) weapons() const noexcept
    {
        return weaponServices().weapons();
    }

    [[nodiscard]] TeamNumber teamNumber() const noexcept
    {
        return baseEntity().teamNumber();
    }

    [[nodiscard]] std::optional<bool> isAlive() const noexcept
    {
        return baseEntity().isAlive();
    }

    [[nodiscard]] decltype(auto) playerController() const noexcept
    {
        const auto playerControllerHandle = hookContext.patternSearchResults().template get<OffsetToPlayerController>().of(playerPawn).get();
        if (!playerControllerHandle)
            return hookContext.template make<PlayerController>(nullptr);
        return hookContext.template make<PlayerController>(static_cast<cs2::CCSPlayerController*>(hookContext.template make<EntitySystem>().getEntityFromHandle(*playerControllerHandle)));
    }

    [[nodiscard]] auto health() const noexcept
    {
        return baseEntity().health();
    }

    [[nodiscard]] auto hasImmunity() const noexcept
    {
        return hookContext.patternSearchResults().template get<OffsetToPlayerPawnImmunity>().of(playerPawn).toOptional();
    }

    [[nodiscard]] decltype(auto) absOrigin() const noexcept
    {
        return baseEntity().absOrigin();
    }

    [[nodiscard]] std::optional<cs2::Vector> velocity() const noexcept
    {
        if (const auto fn = hookContext.patternSearchResults().template get<GetAbsVelocityFunction>())
            return *fn(playerPawn);
        return std::nullopt;
    }

    [[nodiscard]] bool setVelocity(const cs2::Vector& velocity) const noexcept
    {
        if (const auto fn = hookContext.patternSearchResults().template get<SetAbsVelocityFunction>()) {
            fn(playerPawn, velocity);
            return true;
        }
        return false;
    }

    [[nodiscard]] std::optional<std::uint8_t> actualMoveType() const noexcept
    {
        if (!playerPawn)
            return std::nullopt;
        const auto offset = hookContext.schemaSystem().fieldOffset("C_BaseEntity", "m_nActualMoveType");
        if (!offset || *offset < 0 || *offset > 0x100000)
            return std::nullopt;
        const auto address = reinterpret_cast<std::uintptr_t>(playerPawn) + static_cast<std::uintptr_t>(*offset);
        if (!PlatformMemory::isMemoryReadable(address))
            return std::nullopt;
        std::uint8_t moveType{};
        std::memcpy(&moveType, reinterpret_cast<const void*>(address), sizeof(moveType));
        return moveType;
    }

    [[nodiscard]] bool setActualMoveType(std::uint8_t moveType) const noexcept
    {
        if (!playerPawn)
            return false;
        const auto offset = hookContext.schemaSystem().fieldOffset("C_BaseEntity", "m_nActualMoveType");
        if (!offset || *offset < 0 || *offset > 0x100000)
            return false;
        const auto address = reinterpret_cast<std::uintptr_t>(playerPawn) + static_cast<std::uintptr_t>(*offset);
        if (!PlatformMemory::isMemoryWritableRange(address, sizeof(moveType)))
            return false;
        std::memcpy(reinterpret_cast<void*>(address), &moveType, sizeof(moveType));
        return true;
    }

    [[nodiscard]] std::optional<cs2::Vector> absAngles() const noexcept
    {
        if (!playerPawn)
            return std::nullopt;

        auto&& sceneNode = baseEntity().gameSceneNode();
        if (!sceneNode)
            return std::nullopt;

        const auto offset = hookContext.schemaSystem().fieldOffset("CGameSceneNode", "m_angAbsRotation");
        if (!offset || *offset < 0 || *offset > 0x100000)
            return std::nullopt;

        const auto sceneNodeAddress = reinterpret_cast<std::uintptr_t>(sceneNode.get());
        const auto fieldOffset = static_cast<std::uintptr_t>(*offset);
        if (sceneNodeAddress < 0x10000 || fieldOffset > UINTPTR_MAX - sceneNodeAddress)
            return std::nullopt;

        const auto address = sceneNodeAddress + fieldOffset;
        if (!isReadableRange(address, sizeof(cs2::Vector)))
            return std::nullopt;

        cs2::Vector angles{};
        std::memcpy(&angles, reinterpret_cast<const void*>(address), sizeof(angles));
        const auto valid = [](float value) noexcept {
            return value == value && value >= -360.0f && value <= 360.0f;
        };
        if (!valid(angles.x) || !valid(angles.y) || !valid(angles.z))
            return std::nullopt;
        return angles;
    }

    [[nodiscard]] std::optional<std::int32_t> entityIndexUnderCrosshair() const noexcept
    {
        if (!playerPawn)
            return std::nullopt;
        const auto offset = hookContext.schemaSystem().fieldOffset("C_CSPlayerPawnBase", "m_iIDEntIndex");
        if (!offset || *offset > 0x100000)
            return std::nullopt;
        const auto pawnAddress = reinterpret_cast<std::uintptr_t>(playerPawn);
        const auto fieldOffset = static_cast<std::uintptr_t>(*offset);
        if (pawnAddress < 0x10000 || fieldOffset > UINTPTR_MAX - pawnAddress)
            return std::nullopt;

        const auto fieldAddress = pawnAddress + fieldOffset;
        if (!isReadableRange(fieldAddress, sizeof(std::int32_t)))
            return std::nullopt;

        std::int32_t entityIndex{};
        std::memcpy(&entityIndex, reinterpret_cast<const void*>(fieldAddress), sizeof(entityIndex));
        if (entityIndex < 0 || entityIndex > 0x7FFF)
            return std::nullopt;
        return entityIndex;
    }

    struct CollisionBounds {
        cs2::Vector mins{};
        cs2::Vector maxs{};
    };

    // Resolve collision bounds from the live client schema. This naturally
    // follows standing/crouched hull changes instead of assuming a fixed box.
    // CSkeletonInstance embeds CModelState; its bone-array pointer is at
    // CModelState + 0x80. The model-state field itself is resolved by schema.
    [[nodiscard]] std::optional<const std::byte*> boneArray() const noexcept
    {
#if !defined(_WIN64)
        return std::nullopt;
#else
        if (!playerPawn)
            return std::nullopt;

        auto&& sceneNode = baseEntity().gameSceneNode();
        if (!sceneNode)
            return std::nullopt;

        const auto modelStateOffset = hookContext.schemaSystem().fieldOffset("CSkeletonInstance", "m_modelState");
        if (!modelStateOffset || *modelStateOffset < 0 || *modelStateOffset > 0x100000)
            return std::nullopt;

        constexpr std::uintptr_t kBoneArrayOffset = 0x80;
        constexpr std::uintptr_t kBoneStride = 0x20;

        const auto sceneNodeAddress = reinterpret_cast<std::uintptr_t>(sceneNode.get());
        if (sceneNodeAddress < 0x10000 || sceneNodeAddress % alignof(void*) != 0
            || static_cast<std::uintptr_t>(*modelStateOffset) > UINTPTR_MAX - sceneNodeAddress - kBoneArrayOffset)
            return std::nullopt;

        const auto boneArrayFieldAddress = sceneNodeAddress
            + static_cast<std::uintptr_t>(*modelStateOffset) + kBoneArrayOffset;
        if (!PlatformMemory::isMemoryReadableRange(boneArrayFieldAddress, sizeof(void*)))
            return std::nullopt;

        void* boneArray{};
        std::memcpy(&boneArray, reinterpret_cast<const void*>(boneArrayFieldAddress), sizeof(boneArray));
        const auto boneArrayAddress = reinterpret_cast<std::uintptr_t>(boneArray);
        if (boneArrayAddress < 0x10000 || boneArrayAddress % alignof(void*) != 0)
            return std::nullopt;

        constexpr auto kBoneReadRange = 27 * kBoneStride + sizeof(cs2::Vector);
        if (kBoneReadRange > UINTPTR_MAX - boneArrayAddress
            || !PlatformMemory::isMemoryReadableRange(boneArrayAddress, kBoneReadRange))
            return std::nullopt;

        return reinterpret_cast<const std::byte*>(boneArray);
#endif
    }

    [[nodiscard]] std::optional<cs2::Vector> bonePosition(const std::byte* boneArray, std::size_t boneIndex) const noexcept
    {
        if (!boneArray || boneIndex > 27)
            return std::nullopt;

        constexpr std::size_t kBoneStride = 0x20;
        cs2::Vector position{};
        std::memcpy(&position, boneArray + boneIndex * kBoneStride, sizeof(position));
        if (!isValidBonePosition(position))
            return std::nullopt;
        return position;
    }

    [[nodiscard]] std::optional<CollisionBounds> collisionBounds() const noexcept
    {
        if (!playerPawn)
            return std::nullopt;

        const auto collisionOffset = hookContext.schemaSystem().fieldOffset("C_BaseEntity", "m_pCollision");
        const auto minsOffset = hookContext.schemaSystem().fieldOffset("CCollisionProperty", "m_vecMins");
        const auto maxsOffset = hookContext.schemaSystem().fieldOffset("CCollisionProperty", "m_vecMaxs");
        if (!collisionOffset || !minsOffset || !maxsOffset
            || *collisionOffset < 0 || *minsOffset < 0 || *maxsOffset < 0
            || *collisionOffset > 0x100000 || *minsOffset > 0x100000 || *maxsOffset > 0x100000)
            return std::nullopt;

        const auto pawnAddress = reinterpret_cast<std::uintptr_t>(playerPawn);
        const auto collisionFieldOffset = static_cast<std::uintptr_t>(*collisionOffset);
        if (pawnAddress < 0x10000 || collisionFieldOffset > UINTPTR_MAX - pawnAddress)
            return std::nullopt;

        const auto collisionFieldAddress = pawnAddress + collisionFieldOffset;
        if (!isReadableRange(collisionFieldAddress, sizeof(void*)))
            return std::nullopt;

        void* collision{};
        std::memcpy(&collision, reinterpret_cast<const void*>(collisionFieldAddress), sizeof(collision));
        const auto collisionAddress = reinterpret_cast<std::uintptr_t>(collision);
        if (collisionAddress < 0x10000 || collisionAddress % alignof(void*) != 0)
            return std::nullopt;

        const auto minsFieldOffset = static_cast<std::uintptr_t>(*minsOffset);
        const auto maxsFieldOffset = static_cast<std::uintptr_t>(*maxsOffset);
        if (minsFieldOffset > UINTPTR_MAX - collisionAddress || maxsFieldOffset > UINTPTR_MAX - collisionAddress)
            return std::nullopt;

        const auto minsAddress = collisionAddress + minsFieldOffset;
        const auto maxsAddress = collisionAddress + maxsFieldOffset;
        if (!isReadableRange(minsAddress, sizeof(cs2::Vector))
            || !isReadableRange(maxsAddress, sizeof(cs2::Vector)))
            return std::nullopt;

        CollisionBounds bounds{};
        std::memcpy(&bounds.mins, reinterpret_cast<const void*>(minsAddress), sizeof(bounds.mins));
        std::memcpy(&bounds.maxs, reinterpret_cast<const void*>(maxsAddress), sizeof(bounds.maxs));
        if (!isValidBounds(bounds))
            return std::nullopt;
        return bounds;
    }

    [[nodiscard]] auto eyeAngles() const noexcept
    {
        return hookContext.patternSearchResults().template get<OffsetToEyeAngles>().of(playerPawn).toOptional();
    }

    [[nodiscard]] bool isControlledByLocalPlayer() const noexcept
    {
        return playerController() == hookContext.localPlayerController();
    }

    [[nodiscard]] std::optional<bool> isEnemy() const noexcept
    {
        return teamNumber() != hookContext.localPlayerController().teamNumber() || teammatesAreEnemies();
    }

    [[nodiscard]] bool isTTorCT() const noexcept
    {
        const auto _teamNumber = teamNumber();
        return _teamNumber == TeamNumber::TT || _teamNumber == TeamNumber::CT;
    }

    [[nodiscard]] auto isPickingUpHostage() const noexcept
    {
        return hookContext.patternSearchResults().template get<OffsetToIsPickingUpHostage>().of(playerPawn).toOptional();
    }

    [[nodiscard]] auto isDefusing() const noexcept
    {
        return hookContext.patternSearchResults().template get<OffsetToIsDefusing>().of(playerPawn).toOptional();
    }

    [[nodiscard]] auto isScoped() const noexcept
    {
        return hookContext.patternSearchResults().template get<OffsetToIsScoped>().of(playerPawn).toOptional();
    }

    [[nodiscard]] bool isRescuingHostage() const noexcept
    {
        return hostageServices().hasCarriedHostage();
    }

    [[nodiscard]] bool isCarryingC4() const noexcept
    {
        return weapons().template has<C4>();
    }

    [[nodiscard]] decltype(auto) carriedC4() const noexcept
    {
        return weapons().template get<C4>();
    }

    [[nodiscard]] float getRemainingFlashBangTime() const noexcept
    {
        const auto curTime = hookContext.globalVars().curtime();
        if (!curTime.hasValue())
            return 0.0f;
        const auto flashBangEndTime = hookContext.patternSearchResults().template get<OffsetToFlashBangEndTime>().of(playerPawn).get();
        if (!flashBangEndTime)
            return 0.0f;
        if (*flashBangEndTime <= curTime.value())
            return 0.0f;
        return *flashBangEndTime - curTime.value();
    }

    [[nodiscard]] decltype(auto) getActiveWeapon() const noexcept
    {
        return weaponServices().getActiveWeapon();
    }

    [[nodiscard]] auto getSceneObjectUpdater() const noexcept
    {
        return reinterpret_cast<std::uint64_t(*)(cs2::C_CSPlayerPawn*, void*, bool)>(sceneObjectUpdaterHandle() ? sceneObjectUpdaterHandle()->updaterFunction : nullptr);
    }

    void setSceneObjectUpdater(auto x) const noexcept
    {
        if (sceneObjectUpdaterHandle())
            sceneObjectUpdaterHandle()->updaterFunction = reinterpret_cast<std::uint64_t(*)(void*, void*, bool)>(x);
    }

    [[nodiscard]] decltype(auto) isUsingSniperRifle() const
    {
        return getActiveWeapon().isSniperRifle();
    }

private:
    [[nodiscard]] static bool isReadableRange(std::uintptr_t address, std::size_t size) noexcept
    {
        if (size == 0 || address < 0x10000 || size > UINTPTR_MAX - address)
            return false;
#if defined(_WIN64)
        return PlatformMemory::isMemoryReadableRange(address, size);
#else
        // LinuxMemory currently has no range-query implementation. Fail closed
        // rather than dereferencing an unverified entity pointer.
        return false;
#endif
    }

    [[nodiscard]] static bool isValidBonePosition(const cs2::Vector& position) noexcept
    {
        const auto valid = [](float value) noexcept {
            return value == value && value >= -100000.0f && value <= 100000.0f;
        };
        return valid(position.x) && valid(position.y) && valid(position.z);
    }

    [[nodiscard]] static bool isValidBounds(const CollisionBounds& bounds) noexcept
    {
        const auto valid = [](float value) noexcept {
            return value == value && value >= -256.0f && value <= 256.0f;
        };
        return valid(bounds.mins.x) && valid(bounds.mins.y) && valid(bounds.mins.z)
            && valid(bounds.maxs.x) && valid(bounds.maxs.y) && valid(bounds.maxs.z)
            && bounds.mins.x < bounds.maxs.x && bounds.mins.y < bounds.maxs.y
            && bounds.mins.z < bounds.maxs.z;
    }

    [[nodiscard]] auto sceneObjectUpdaterHandle() const noexcept
    {
        return hookContext.patternSearchResults().template get<OffsetToPlayerPawnSceneObjectUpdaterHandle>().of(playerPawn).valueOr(nullptr);
    }

    [[nodiscard]] decltype(auto) hostageServices() const noexcept
    {
        return hookContext.template make<HostageServices>(hookContext.patternSearchResults().template get<OffsetToHostageServices>().of(playerPawn).valueOr(nullptr));
    }

    [[nodiscard]] bool teammatesAreEnemies() const noexcept
    {
        return hookContext.cvarSystem().template getConVarValue<cs2::mp_teammates_are_enemies>().value_or(true);
    }

    HookContext& hookContext;
    cs2::C_CSPlayerPawn* playerPawn;
};
