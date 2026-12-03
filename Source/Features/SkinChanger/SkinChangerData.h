#pragma once

#include <optional>
#include <utility>

#include <CS2/Econ/ItemDefinitionIndex.h>
#include <Features/SkinChanger/SkinChangerConfigVariables.h>
#include <GameClient/Entities/TeamNumber.h>
#include <HookContext/HookContextMacros.h>

class SkinChangerData {
public:
    template <typename HookContext>
    [[nodiscard]] static std::optional<int> configuredPaintKitId(HookContext& hookContext, cs2::ItemDefinitionIndex weapon) noexcept
    {
        switch (weapon) {
        case cs2::ItemDefinitionIndex::M4A4: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::M4A4Skin));
        case cs2::ItemDefinitionIndex::AK47: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::AK47Skin));
        case cs2::ItemDefinitionIndex::AWP: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::AWPSkin));
        case cs2::ItemDefinitionIndex::DesertEagle: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::DesertEagleSkin));
        case cs2::ItemDefinitionIndex::USPS: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::USPSSkin));
        case cs2::ItemDefinitionIndex::Glock18: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::Glock18Skin));
        case cs2::ItemDefinitionIndex::M249: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::M249Skin));
        case cs2::ItemDefinitionIndex::XM1014: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::XM1014Skin));
        case cs2::ItemDefinitionIndex::MAG7: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::MAG7Skin));
        case cs2::ItemDefinitionIndex::Negev: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::NegevSkin));
        case cs2::ItemDefinitionIndex::SawedOff: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::SawedOffSkin));
        case cs2::ItemDefinitionIndex::Nova: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::NovaSkin));
        case cs2::ItemDefinitionIndex::DualBerettas: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::DualBerettasSkin));
        case cs2::ItemDefinitionIndex::FiveSeveN: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::FiveSeveNSkin));
        case cs2::ItemDefinitionIndex::Tec9: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::Tec9Skin));
        case cs2::ItemDefinitionIndex::P2000: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::P2000Skin));
        case cs2::ItemDefinitionIndex::P250: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::P250Skin));
        case cs2::ItemDefinitionIndex::CZ75Auto: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::CZ75AutoSkin));
        case cs2::ItemDefinitionIndex::R8Revolver: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::R8RevolverSkin));
        case cs2::ItemDefinitionIndex::AUG: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::AUGSkin));
        case cs2::ItemDefinitionIndex::Famas: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::FamasSkin));
        case cs2::ItemDefinitionIndex::GalilAR: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::GalilARSkin));
        case cs2::ItemDefinitionIndex::SG553: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::SG553Skin));
        case cs2::ItemDefinitionIndex::M4A1S: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::M4A1SSkin));
        case cs2::ItemDefinitionIndex::MAC10: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::MAC10Skin));
        case cs2::ItemDefinitionIndex::P90: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::P90Skin));
        case cs2::ItemDefinitionIndex::MP5SD: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::MP5SDSkin));
        case cs2::ItemDefinitionIndex::UMP45: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::UMP45Skin));
        case cs2::ItemDefinitionIndex::PPBizon: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::PPBizonSkin));
        case cs2::ItemDefinitionIndex::MP7: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::MP7Skin));
        case cs2::ItemDefinitionIndex::MP9: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::MP9Skin));
        case cs2::ItemDefinitionIndex::G3SG1: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::G3SG1Skin));
        case cs2::ItemDefinitionIndex::SCAR20: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::SCAR20Skin));
        case cs2::ItemDefinitionIndex::SSG08: return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::SSG08Skin));
        default: return std::nullopt;
        }
    }

    template <typename HookContext>
    [[nodiscard]] static std::pair<int, int> configuredWearAndSeed(HookContext& hookContext, cs2::ItemDefinitionIndex weapon) noexcept
    {
        switch (weapon) {
        case cs2::ItemDefinitionIndex::M4A4: return {GET_CONFIG_VAR(skin_changer_vars::M4A4SkinWear), GET_CONFIG_VAR(skin_changer_vars::M4A4SkinSeed)};
        case cs2::ItemDefinitionIndex::AK47: return {GET_CONFIG_VAR(skin_changer_vars::AK47SkinWear), GET_CONFIG_VAR(skin_changer_vars::AK47SkinSeed)};
        case cs2::ItemDefinitionIndex::AWP: return {GET_CONFIG_VAR(skin_changer_vars::AWPSkinWear), GET_CONFIG_VAR(skin_changer_vars::AWPSkinSeed)};
        case cs2::ItemDefinitionIndex::DesertEagle: return {GET_CONFIG_VAR(skin_changer_vars::DesertEagleSkinWear), GET_CONFIG_VAR(skin_changer_vars::DesertEagleSkinSeed)};
        case cs2::ItemDefinitionIndex::USPS: return {GET_CONFIG_VAR(skin_changer_vars::USPSSkinWear), GET_CONFIG_VAR(skin_changer_vars::USPSSkinSeed)};
        case cs2::ItemDefinitionIndex::Glock18: return {GET_CONFIG_VAR(skin_changer_vars::Glock18SkinWear), GET_CONFIG_VAR(skin_changer_vars::Glock18SkinSeed)};
        case cs2::ItemDefinitionIndex::M249: return {GET_CONFIG_VAR(skin_changer_vars::M249SkinWear), GET_CONFIG_VAR(skin_changer_vars::M249SkinSeed)};
        case cs2::ItemDefinitionIndex::XM1014: return {GET_CONFIG_VAR(skin_changer_vars::XM1014SkinWear), GET_CONFIG_VAR(skin_changer_vars::XM1014SkinSeed)};
        case cs2::ItemDefinitionIndex::MAG7: return {GET_CONFIG_VAR(skin_changer_vars::MAG7SkinWear), GET_CONFIG_VAR(skin_changer_vars::MAG7SkinSeed)};
        case cs2::ItemDefinitionIndex::Negev: return {GET_CONFIG_VAR(skin_changer_vars::NegevSkinWear), GET_CONFIG_VAR(skin_changer_vars::NegevSkinSeed)};
        case cs2::ItemDefinitionIndex::SawedOff: return {GET_CONFIG_VAR(skin_changer_vars::SawedOffSkinWear), GET_CONFIG_VAR(skin_changer_vars::SawedOffSkinSeed)};
        case cs2::ItemDefinitionIndex::Nova: return {GET_CONFIG_VAR(skin_changer_vars::NovaSkinWear), GET_CONFIG_VAR(skin_changer_vars::NovaSkinSeed)};
        case cs2::ItemDefinitionIndex::DualBerettas: return {GET_CONFIG_VAR(skin_changer_vars::DualBerettasSkinWear), GET_CONFIG_VAR(skin_changer_vars::DualBerettasSkinSeed)};
        case cs2::ItemDefinitionIndex::FiveSeveN: return {GET_CONFIG_VAR(skin_changer_vars::FiveSeveNSkinWear), GET_CONFIG_VAR(skin_changer_vars::FiveSeveNSkinSeed)};
        case cs2::ItemDefinitionIndex::Tec9: return {GET_CONFIG_VAR(skin_changer_vars::Tec9SkinWear), GET_CONFIG_VAR(skin_changer_vars::Tec9SkinSeed)};
        case cs2::ItemDefinitionIndex::P2000: return {GET_CONFIG_VAR(skin_changer_vars::P2000SkinWear), GET_CONFIG_VAR(skin_changer_vars::P2000SkinSeed)};
        case cs2::ItemDefinitionIndex::P250: return {GET_CONFIG_VAR(skin_changer_vars::P250SkinWear), GET_CONFIG_VAR(skin_changer_vars::P250SkinSeed)};
        case cs2::ItemDefinitionIndex::CZ75Auto: return {GET_CONFIG_VAR(skin_changer_vars::CZ75AutoSkinWear), GET_CONFIG_VAR(skin_changer_vars::CZ75AutoSkinSeed)};
        case cs2::ItemDefinitionIndex::R8Revolver: return {GET_CONFIG_VAR(skin_changer_vars::R8RevolverSkinWear), GET_CONFIG_VAR(skin_changer_vars::R8RevolverSkinSeed)};
        case cs2::ItemDefinitionIndex::AUG: return {GET_CONFIG_VAR(skin_changer_vars::AUGSkinWear), GET_CONFIG_VAR(skin_changer_vars::AUGSkinSeed)};
        case cs2::ItemDefinitionIndex::Famas: return {GET_CONFIG_VAR(skin_changer_vars::FamasSkinWear), GET_CONFIG_VAR(skin_changer_vars::FamasSkinSeed)};
        case cs2::ItemDefinitionIndex::GalilAR: return {GET_CONFIG_VAR(skin_changer_vars::GalilARSkinWear), GET_CONFIG_VAR(skin_changer_vars::GalilARSkinSeed)};
        case cs2::ItemDefinitionIndex::SG553: return {GET_CONFIG_VAR(skin_changer_vars::SG553SkinWear), GET_CONFIG_VAR(skin_changer_vars::SG553SkinSeed)};
        case cs2::ItemDefinitionIndex::M4A1S: return {GET_CONFIG_VAR(skin_changer_vars::M4A1SSkinWear), GET_CONFIG_VAR(skin_changer_vars::M4A1SSkinSeed)};
        case cs2::ItemDefinitionIndex::MAC10: return {GET_CONFIG_VAR(skin_changer_vars::MAC10SkinWear), GET_CONFIG_VAR(skin_changer_vars::MAC10SkinSeed)};
        case cs2::ItemDefinitionIndex::P90: return {GET_CONFIG_VAR(skin_changer_vars::P90SkinWear), GET_CONFIG_VAR(skin_changer_vars::P90SkinSeed)};
        case cs2::ItemDefinitionIndex::MP5SD: return {GET_CONFIG_VAR(skin_changer_vars::MP5SDSkinWear), GET_CONFIG_VAR(skin_changer_vars::MP5SDSkinSeed)};
        case cs2::ItemDefinitionIndex::UMP45: return {GET_CONFIG_VAR(skin_changer_vars::UMP45SkinWear), GET_CONFIG_VAR(skin_changer_vars::UMP45SkinSeed)};
        case cs2::ItemDefinitionIndex::PPBizon: return {GET_CONFIG_VAR(skin_changer_vars::PPBizonSkinWear), GET_CONFIG_VAR(skin_changer_vars::PPBizonSkinSeed)};
        case cs2::ItemDefinitionIndex::MP7: return {GET_CONFIG_VAR(skin_changer_vars::MP7SkinWear), GET_CONFIG_VAR(skin_changer_vars::MP7SkinSeed)};
        case cs2::ItemDefinitionIndex::MP9: return {GET_CONFIG_VAR(skin_changer_vars::MP9SkinWear), GET_CONFIG_VAR(skin_changer_vars::MP9SkinSeed)};
        case cs2::ItemDefinitionIndex::G3SG1: return {GET_CONFIG_VAR(skin_changer_vars::G3SG1SkinWear), GET_CONFIG_VAR(skin_changer_vars::G3SG1SkinSeed)};
        case cs2::ItemDefinitionIndex::SCAR20: return {GET_CONFIG_VAR(skin_changer_vars::SCAR20SkinWear), GET_CONFIG_VAR(skin_changer_vars::SCAR20SkinSeed)};
        case cs2::ItemDefinitionIndex::SSG08: return {GET_CONFIG_VAR(skin_changer_vars::SSG08SkinWear), GET_CONFIG_VAR(skin_changer_vars::SSG08SkinSeed)};
        default: return {10, 0};
        }
    }

    [[nodiscard]] static std::optional<cs2::ItemDefinitionIndex> resolveKnifeModel(KnifeModelSelection selection) noexcept
    {
        switch (selection) {
        case KnifeModelSelection::Bayonet: return cs2::ItemDefinitionIndex::Bayonet;
        case KnifeModelSelection::BowieKnife: return cs2::ItemDefinitionIndex::BowieKnife;
        case KnifeModelSelection::ButterflyKnife: return cs2::ItemDefinitionIndex::ButterflyKnife;
        case KnifeModelSelection::ClassicKnife: return cs2::ItemDefinitionIndex::ClassicKnife;
        case KnifeModelSelection::FalchionKnife: return cs2::ItemDefinitionIndex::FalchionKnife;
        case KnifeModelSelection::FlipKnife: return cs2::ItemDefinitionIndex::FlipKnife;
        case KnifeModelSelection::GutKnife: return cs2::ItemDefinitionIndex::GutKnife;
        case KnifeModelSelection::HuntsmanKnife: return cs2::ItemDefinitionIndex::HuntsmanKnife;
        case KnifeModelSelection::Karambit: return cs2::ItemDefinitionIndex::Karambit;
        case KnifeModelSelection::KukriKnife: return cs2::ItemDefinitionIndex::KukriKnife;
        case KnifeModelSelection::M9Bayonet: return cs2::ItemDefinitionIndex::M9Bayonet;
        case KnifeModelSelection::NavajaKnife: return cs2::ItemDefinitionIndex::NavajaKnife;
        case KnifeModelSelection::NomadKnife: return cs2::ItemDefinitionIndex::NomadKnife;
        case KnifeModelSelection::ParacordKnife: return cs2::ItemDefinitionIndex::ParacordKnife;
        case KnifeModelSelection::ShadowDaggers: return cs2::ItemDefinitionIndex::ShadowDaggers;
        case KnifeModelSelection::SkeletonKnife: return cs2::ItemDefinitionIndex::SkeletonKnife;
        case KnifeModelSelection::StilettoKnife: return cs2::ItemDefinitionIndex::StilettoKnife;
        case KnifeModelSelection::SurvivalKnife: return cs2::ItemDefinitionIndex::SurvivalKnife;
        case KnifeModelSelection::TalonKnife: return cs2::ItemDefinitionIndex::TalonKnife;
        case KnifeModelSelection::UrsusKnife: return cs2::ItemDefinitionIndex::UrsusKnife;
        default: return std::nullopt;
        }
    }

    template <typename HookContext>
    [[nodiscard]] static std::optional<cs2::ItemDefinitionIndex> configuredKnifeModel(HookContext& hookContext) noexcept
    {
        const auto team = hookContext.localPlayerController().teamNumber();
        if (team == TeamNumber::TT)
            return resolveKnifeModel(GET_CONFIG_VAR(skin_changer_vars::KnifeModelTT));
        return resolveKnifeModel(GET_CONFIG_VAR(skin_changer_vars::KnifeModelCT));
    }

    template <typename HookContext>
    [[nodiscard]] static int configuredKnifePaintKitId(HookContext& hookContext) noexcept
    {
        return static_cast<int>(GET_CONFIG_VAR(skin_changer_vars::KnifeSkin));
    }

    template <typename HookContext>
    [[nodiscard]] static std::pair<int, int> configuredKnifeWearAndSeed(HookContext& hookContext) noexcept
    {
        return {GET_CONFIG_VAR(skin_changer_vars::KnifeSkinWear), GET_CONFIG_VAR(skin_changer_vars::KnifeSkinSeed)};
    }
};
