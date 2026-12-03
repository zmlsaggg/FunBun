#pragma once

#include <cstdint>

#include <CS2/Classes/Entities/C_CSWeaponBase.h>
#include <CS2/Classes/CCSWeaponBaseVData.h>
#include <CS2/Classes/Entities/C_EconEntity.h>
#include <MemoryPatterns/PatternTypes/WeaponPatternTypes.h>
#include <MemoryPatterns/PatternTypes/WeaponVDataPatternTypes.h>
#include "BaseEntity.h"
#include "EntityClassifier.h"
#include "WeaponVData.h"

template <typename HookContext>
class BaseWeapon {
public:
    BaseWeapon(HookContext& hookContext, cs2::C_CSWeaponBase* baseWeapon) noexcept
        : hookContext{hookContext}
        , baseWeapon{baseWeapon}
    {
    }

    using RawType = cs2::C_CSWeaponBase;

    template <template <typename...> typename EntityType>
    [[nodiscard]] bool is() const noexcept
    {
        return baseEntity().template is<EntityType>();
    }

    template <template <typename...> typename EntityType>
    [[nodiscard]] decltype(auto) cast() const noexcept
    {
        return baseEntity().template cast<EntityType>();
    }

    [[nodiscard]] decltype(auto) baseEntity() const noexcept
    {
        return hookContext.template make<BaseEntity>(baseWeapon);
    }

    [[nodiscard]] bool isSniperRifle() const noexcept
    {
        switch (baseEntity().classify().typeIndex) {
        case EntityTypeInfo::indexOf<cs2::C_WeaponSSG08>():
        case EntityTypeInfo::indexOf<cs2::C_WeaponAWP>():
        case EntityTypeInfo::indexOf<cs2::C_WeaponG3SG1>():
        case EntityTypeInfo::indexOf<cs2::C_WeaponSCAR20>(): return true;
        default: return false;
        }
    }

    [[nodiscard]] auto bulletInaccuracy() const noexcept
    {
        return inaccuracy() + spread();
    }

    [[nodiscard]] auto getName() const noexcept
    {
        return vData().name().valueOr(nullptr);
    }

    [[nodiscard]] auto clipAmmo() const noexcept
    {
        return hookContext.patternSearchResults().template get<OffsetToClipAmmo>().of(baseWeapon).toOptional();
    }

    // Returns the embedded item view only when both schema links are available.
    [[nodiscard]] cs2::C_EconItemView* itemView() const noexcept
    {
        const auto econEntity = reinterpret_cast<cs2::C_EconEntity*>(baseWeapon);
        const auto attributeManager = hookContext.econEntityOffsets().attributeManager.of(econEntity).get();
        if (!attributeManager)
            return nullptr;
        return hookContext.econAttributeContainerOffsets().item.of(attributeManager).get();
    }

    [[nodiscard]] auto itemDefinitionIndex() const noexcept
    {
        return hookContext.econItemViewOffsets().itemDefinitionIndex.of(itemView()).toOptional();
    }

    void setItemDefinitionIndex(std::uint16_t value) const noexcept
    {
        hookContext.econItemViewOffsets().itemDefinitionIndex.of(itemView()) = value;
    }

    void setItemIdHigh(std::uint32_t value) const noexcept
    {
        hookContext.econItemViewOffsets().itemIdHigh.of(itemView()) = value;
    }

    void setAccountId(std::uint32_t value) const noexcept
    {
        hookContext.econItemViewOffsets().accountId.of(itemView()) = value;
    }

    void setDisallowSOC(bool value) const noexcept
    {
        hookContext.econItemViewOffsets().disallowSOC.of(itemView()) = value;
    }

    void setRestoreCustomMaterialAfterPrecache(bool value) const noexcept
    {
        hookContext.econItemViewOffsets().restoreCustomMaterialAfterPrecache.of(itemView()) = value;
    }

    [[nodiscard]] auto entityQuality() const noexcept
    {
        return hookContext.econItemViewOffsets().entityQuality.of(itemView()).toOptional();
    }

    void setEntityQuality(std::int32_t value) const noexcept
    {
        hookContext.econItemViewOffsets().entityQuality.of(itemView()) = value;
    }

    // Fallback econ attributes are resolved from the live client schema rather
    // than fixed offsets, so game updates cannot silently shift these writes.
    [[nodiscard]] auto paintKit() const noexcept
    {
        const auto econEntity = reinterpret_cast<cs2::C_EconEntity*>(baseWeapon);
        return hookContext.econEntityOffsets().fallbackPaintKit.of(econEntity).toOptional();
    }

    void setPaintKit(std::int32_t value) const noexcept
    {
        const auto econEntity = reinterpret_cast<cs2::C_EconEntity*>(baseWeapon);
        hookContext.econEntityOffsets().fallbackPaintKit.of(econEntity) = value;
    }

    [[nodiscard]] auto seed() const noexcept
    {
        const auto econEntity = reinterpret_cast<cs2::C_EconEntity*>(baseWeapon);
        return hookContext.econEntityOffsets().fallbackSeed.of(econEntity).toOptional();
    }

    void setSeed(std::int32_t value) const noexcept
    {
        const auto econEntity = reinterpret_cast<cs2::C_EconEntity*>(baseWeapon);
        hookContext.econEntityOffsets().fallbackSeed.of(econEntity) = value;
    }

    [[nodiscard]] auto wear() const noexcept
    {
        const auto econEntity = reinterpret_cast<cs2::C_EconEntity*>(baseWeapon);
        return hookContext.econEntityOffsets().fallbackWear.of(econEntity).toOptional();
    }

    void setWear(float value) const noexcept
    {
        const auto econEntity = reinterpret_cast<cs2::C_EconEntity*>(baseWeapon);
        hookContext.econEntityOffsets().fallbackWear.of(econEntity) = value;
    }

    [[nodiscard]] auto statTrak() const noexcept
    {
        const auto econEntity = reinterpret_cast<cs2::C_EconEntity*>(baseWeapon);
        return hookContext.econEntityOffsets().fallbackStatTrak.of(econEntity).toOptional();
    }

    void setStatTrak(std::int32_t value) const noexcept
    {
        const auto econEntity = reinterpret_cast<cs2::C_EconEntity*>(baseWeapon);
        hookContext.econEntityOffsets().fallbackStatTrak.of(econEntity) = value;
    }

    [[nodiscard]] auto getSceneObjectUpdater() const noexcept
    {
        return reinterpret_cast<std::uint64_t(*)(cs2::C_CSWeaponBase*, void*, bool)>(sceneObjectUpdaterHandle() ? sceneObjectUpdaterHandle()->updaterFunction : nullptr);
    }

    void setSceneObjectUpdater(auto x) const noexcept
    {
        if (sceneObjectUpdaterHandle())
            sceneObjectUpdaterHandle()->updaterFunction = reinterpret_cast<std::uint64_t(*)(void*, void*, bool)>(x);
    }

private:
    [[nodiscard]] Optional<float> inaccuracy() const noexcept
    {
        const auto getInaccuracyFn = hookContext.patternSearchResults().template get<PointerToGetInaccuracyFunction>();
        if (baseWeapon && getInaccuracyFn)
            return getInaccuracyFn(baseWeapon, nullptr, nullptr);
        return {};
    }

    [[nodiscard]] Optional<float> spread() const
    {
        return vData().spread()[spreadIndex()];
    }

    [[nodiscard]] auto sceneObjectUpdaterHandle() const noexcept
    {
        return hookContext.patternSearchResults().template get<OffsetToWeaponSceneObjectUpdaterHandle>().of(baseWeapon).valueOr(nullptr);
    }

    [[nodiscard]] auto spreadIndex() const
    {
        using enum cs2::CSWeaponMode;
        return toUnderlying(weaponMode() == Secondary ? Secondary : Primary);
    }

    [[nodiscard]] auto weaponMode() const
    {
        return hookContext.patternSearchResults().template get<OffsetToWeaponMode>().of(baseWeapon).toOptional();
    }

    [[nodiscard]] auto vData() const
    {
        return hookContext.template make<WeaponVData>(static_cast<cs2::CCSWeaponBaseVData*>(hookContext.template make<BaseEntity>(baseWeapon).vData().valueOr(nullptr)));
    }

    HookContext& hookContext;
    cs2::C_CSWeaponBase* baseWeapon;
};
