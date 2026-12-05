#pragma once

#include <algorithm>
#include <cstdint>
#include <limits>
#include <type_traits>

#include "ConfigVariableTypes.h"
#include <HookContext/HookContextMacros.h>

template <typename HookContext>
class ConfigSchema {
public:
    explicit ConfigSchema(HookContext& hookContext) noexcept
        : hookContext{hookContext}
    {
    }

    [[nodiscard]] decltype(auto) performConversion(auto&& configConversion)
    {
        configConversion.beginRoot();
        combatObject(configConversion);
        hudObject(configConversion);
        visualsObject(configConversion);
        soundObject(configConversion);
        return configConversion.endRoot();
    }

private:
    void combatObject(auto&& configConversion)
    {
        configConversion.beginObject(u8"Combat");

        configConversion.beginObject(u8"Fly");
        configConversion.boolean(u8"Enabled", loadVariable<fly_vars::Enabled>(), saveVariable<fly_vars::Enabled>());
        configConversion.real(u8"SpeedMultiplier", loadVariable<fly_vars::SpeedMultiplier>(), saveVariable<fly_vars::SpeedMultiplier>());
        configConversion.uint(u8"FlyKey", loadVariable<fly_vars::FlyKey>(), saveVariable<fly_vars::FlyKey>());
        configConversion.endObject();

        configConversion.beginObject(u8"Spinbot");
        configConversion.boolean(u8"Enabled", loadVariable<spinbot_vars::Enabled>(), saveVariable<spinbot_vars::Enabled>());
        configConversion.uint(u8"Mode", loadVariable<spinbot_vars::Mode>(), saveVariable<spinbot_vars::Mode>());
        configConversion.uint(u8"Speed", loadVariable<spinbot_vars::Speed>(), saveVariable<spinbot_vars::Speed>());
        configConversion.uint(u8"PitchMode", loadVariable<spinbot_vars::PitchMode>(), saveVariable<spinbot_vars::PitchMode>());
        configConversion.endObject();

        configConversion.beginObject(u8"AntiAim");
        configConversion.boolean(u8"Enabled", loadVariable<anti_aim_vars::Enabled>(), saveVariable<anti_aim_vars::Enabled>());
        configConversion.uint(u8"Pitch", loadVariable<anti_aim_vars::Pitch>(), saveVariable<anti_aim_vars::Pitch>());
        configConversion.uint(u8"Yaw", loadVariable<anti_aim_vars::Yaw>(), saveVariable<anti_aim_vars::Yaw>());
        configConversion.uint(u8"SpinRange", loadVariable<anti_aim_vars::SpinRange>(), saveVariable<anti_aim_vars::SpinRange>());
        configConversion.uint(u8"JitterRange", loadVariable<anti_aim_vars::JitterRange>(), saveVariable<anti_aim_vars::JitterRange>());
        configConversion.uint(u8"ManualDirection", loadVariable<anti_aim_vars::ManualDirection>(), saveVariable<anti_aim_vars::ManualDirection>());
        configConversion.boolean(u8"AtTargets", loadVariable<anti_aim_vars::AtTargets>(), saveVariable<anti_aim_vars::AtTargets>());
        configConversion.boolean(u8"AvoidBackstab", loadVariable<anti_aim_vars::AvoidBackstab>(), saveVariable<anti_aim_vars::AvoidBackstab>());
        configConversion.boolean(u8"DisableWhileUse", loadVariable<anti_aim_vars::DisableWhileUse>(), saveVariable<anti_aim_vars::DisableWhileUse>());
        configConversion.boolean(u8"DisableWhileGrenade", loadVariable<anti_aim_vars::DisableWhileGrenade>(), saveVariable<anti_aim_vars::DisableWhileGrenade>());
        configConversion.boolean(u8"DisableWhileLadder", loadVariable<anti_aim_vars::DisableWhileLadder>(), saveVariable<anti_aim_vars::DisableWhileLadder>());
        configConversion.endObject();

        configConversion.beginObject(u8"Triggerbot");
        configConversion.boolean(u8"Enabled", loadVariable<triggerbot_vars::Enabled>(), saveVariable<triggerbot_vars::Enabled>());
        configConversion.uint(u8"DelayTicks", loadVariable<triggerbot_vars::DelayTicks>(), saveVariable<triggerbot_vars::DelayTicks>());
        configConversion.uint(u8"AimTimeMs", loadVariable<triggerbot_vars::AimTimeMs>(), saveVariable<triggerbot_vars::AimTimeMs>());
        configConversion.uint(u8"DelayMilliseconds", loadVariable<triggerbot_vars::DelayMilliseconds>(), saveVariable<triggerbot_vars::DelayMilliseconds>());
        configConversion.boolean(u8"IgnoreTeammates", loadVariable<triggerbot_vars::IgnoreTeammates>(), saveVariable<triggerbot_vars::IgnoreTeammates>());
        configConversion.boolean(u8"IgnoreFlash", loadVariable<triggerbot_vars::IgnoreFlash>(), saveVariable<triggerbot_vars::IgnoreFlash>());
        configConversion.boolean(u8"OnlyScoped", loadVariable<triggerbot_vars::OnlyScoped>(), saveVariable<triggerbot_vars::OnlyScoped>());
        configConversion.boolean(u8"OnlySnipers", loadVariable<triggerbot_vars::OnlySnipers>(), saveVariable<triggerbot_vars::OnlySnipers>());
        configConversion.endObject();

        configConversion.beginObject(u8"NoScopeInaccuracyVis");
        configConversion.boolean(u8"Enabled", loadVariable<no_scope_inaccuracy_vis_vars::Enabled>(), saveVariable<no_scope_inaccuracy_vis_vars::Enabled>());
        configConversion.endObject();

        configConversion.beginObject(u8"SkinChanger");
        configConversion.boolean(u8"Enabled", loadVariable<skin_changer_vars::Enabled>(), saveVariable<skin_changer_vars::Enabled>());
        configConversion.boolean(u8"StatTrakEnabled", loadVariable<skin_changer_vars::StatTrakEnabled>(), saveVariable<skin_changer_vars::StatTrakEnabled>());
        configConversion.uint(u8"StatTrakValue", loadVariable<skin_changer_vars::StatTrakValue>(), saveVariable<skin_changer_vars::StatTrakValue>());
        configConversion.beginObject(u8"Knife");
        configConversion.uint(u8"ModelCT", loadVariable<skin_changer_vars::KnifeModelCT>(), saveVariable<skin_changer_vars::KnifeModelCT>());
        configConversion.uint(u8"ModelTT", loadVariable<skin_changer_vars::KnifeModelTT>(), saveVariable<skin_changer_vars::KnifeModelTT>());
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::KnifeSkin>(), saveVariable<skin_changer_vars::KnifeSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::KnifeSkinWear>(), saveVariable<skin_changer_vars::KnifeSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::KnifeSkinSeed>(), saveVariable<skin_changer_vars::KnifeSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"Defaults");
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::DefaultWear>(), saveVariable<skin_changer_vars::DefaultWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::DefaultSeed>(), saveVariable<skin_changer_vars::DefaultSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"Weapons");
        configConversion.beginObject(u8"M4A4");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::M4A4Skin>(), saveVariable<skin_changer_vars::M4A4Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::M4A4SkinWear>(), saveVariable<skin_changer_vars::M4A4SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::M4A4SkinSeed>(), saveVariable<skin_changer_vars::M4A4SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"AK47");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::AK47Skin>(), saveVariable<skin_changer_vars::AK47Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::AK47SkinWear>(), saveVariable<skin_changer_vars::AK47SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::AK47SkinSeed>(), saveVariable<skin_changer_vars::AK47SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"AWP");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::AWPSkin>(), saveVariable<skin_changer_vars::AWPSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::AWPSkinWear>(), saveVariable<skin_changer_vars::AWPSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::AWPSkinSeed>(), saveVariable<skin_changer_vars::AWPSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"DesertEagle");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::DesertEagleSkin>(), saveVariable<skin_changer_vars::DesertEagleSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::DesertEagleSkinWear>(), saveVariable<skin_changer_vars::DesertEagleSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::DesertEagleSkinSeed>(), saveVariable<skin_changer_vars::DesertEagleSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"USPS");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::USPSSkin>(), saveVariable<skin_changer_vars::USPSSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::USPSSkinWear>(), saveVariable<skin_changer_vars::USPSSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::USPSSkinSeed>(), saveVariable<skin_changer_vars::USPSSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"Glock18");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::Glock18Skin>(), saveVariable<skin_changer_vars::Glock18Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::Glock18SkinWear>(), saveVariable<skin_changer_vars::Glock18SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::Glock18SkinSeed>(), saveVariable<skin_changer_vars::Glock18SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"M249");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::M249Skin>(), saveVariable<skin_changer_vars::M249Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::M249SkinWear>(), saveVariable<skin_changer_vars::M249SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::M249SkinSeed>(), saveVariable<skin_changer_vars::M249SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"XM1014");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::XM1014Skin>(), saveVariable<skin_changer_vars::XM1014Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::XM1014SkinWear>(), saveVariable<skin_changer_vars::XM1014SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::XM1014SkinSeed>(), saveVariable<skin_changer_vars::XM1014SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"MAG7");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::MAG7Skin>(), saveVariable<skin_changer_vars::MAG7Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::MAG7SkinWear>(), saveVariable<skin_changer_vars::MAG7SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::MAG7SkinSeed>(), saveVariable<skin_changer_vars::MAG7SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"Negev");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::NegevSkin>(), saveVariable<skin_changer_vars::NegevSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::NegevSkinWear>(), saveVariable<skin_changer_vars::NegevSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::NegevSkinSeed>(), saveVariable<skin_changer_vars::NegevSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"SawedOff");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::SawedOffSkin>(), saveVariable<skin_changer_vars::SawedOffSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::SawedOffSkinWear>(), saveVariable<skin_changer_vars::SawedOffSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::SawedOffSkinSeed>(), saveVariable<skin_changer_vars::SawedOffSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"Nova");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::NovaSkin>(), saveVariable<skin_changer_vars::NovaSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::NovaSkinWear>(), saveVariable<skin_changer_vars::NovaSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::NovaSkinSeed>(), saveVariable<skin_changer_vars::NovaSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"DualBerettas");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::DualBerettasSkin>(), saveVariable<skin_changer_vars::DualBerettasSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::DualBerettasSkinWear>(), saveVariable<skin_changer_vars::DualBerettasSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::DualBerettasSkinSeed>(), saveVariable<skin_changer_vars::DualBerettasSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"FiveSeveN");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::FiveSeveNSkin>(), saveVariable<skin_changer_vars::FiveSeveNSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::FiveSeveNSkinWear>(), saveVariable<skin_changer_vars::FiveSeveNSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::FiveSeveNSkinSeed>(), saveVariable<skin_changer_vars::FiveSeveNSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"Tec9");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::Tec9Skin>(), saveVariable<skin_changer_vars::Tec9Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::Tec9SkinWear>(), saveVariable<skin_changer_vars::Tec9SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::Tec9SkinSeed>(), saveVariable<skin_changer_vars::Tec9SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"P2000");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::P2000Skin>(), saveVariable<skin_changer_vars::P2000Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::P2000SkinWear>(), saveVariable<skin_changer_vars::P2000SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::P2000SkinSeed>(), saveVariable<skin_changer_vars::P2000SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"P250");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::P250Skin>(), saveVariable<skin_changer_vars::P250Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::P250SkinWear>(), saveVariable<skin_changer_vars::P250SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::P250SkinSeed>(), saveVariable<skin_changer_vars::P250SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"CZ75Auto");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::CZ75AutoSkin>(), saveVariable<skin_changer_vars::CZ75AutoSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::CZ75AutoSkinWear>(), saveVariable<skin_changer_vars::CZ75AutoSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::CZ75AutoSkinSeed>(), saveVariable<skin_changer_vars::CZ75AutoSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"R8Revolver");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::R8RevolverSkin>(), saveVariable<skin_changer_vars::R8RevolverSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::R8RevolverSkinWear>(), saveVariable<skin_changer_vars::R8RevolverSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::R8RevolverSkinSeed>(), saveVariable<skin_changer_vars::R8RevolverSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"AUG");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::AUGSkin>(), saveVariable<skin_changer_vars::AUGSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::AUGSkinWear>(), saveVariable<skin_changer_vars::AUGSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::AUGSkinSeed>(), saveVariable<skin_changer_vars::AUGSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"Famas");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::FamasSkin>(), saveVariable<skin_changer_vars::FamasSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::FamasSkinWear>(), saveVariable<skin_changer_vars::FamasSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::FamasSkinSeed>(), saveVariable<skin_changer_vars::FamasSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"GalilAR");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::GalilARSkin>(), saveVariable<skin_changer_vars::GalilARSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::GalilARSkinWear>(), saveVariable<skin_changer_vars::GalilARSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::GalilARSkinSeed>(), saveVariable<skin_changer_vars::GalilARSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"SG553");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::SG553Skin>(), saveVariable<skin_changer_vars::SG553Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::SG553SkinWear>(), saveVariable<skin_changer_vars::SG553SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::SG553SkinSeed>(), saveVariable<skin_changer_vars::SG553SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"M4A1S");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::M4A1SSkin>(), saveVariable<skin_changer_vars::M4A1SSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::M4A1SSkinWear>(), saveVariable<skin_changer_vars::M4A1SSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::M4A1SSkinSeed>(), saveVariable<skin_changer_vars::M4A1SSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"MAC10");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::MAC10Skin>(), saveVariable<skin_changer_vars::MAC10Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::MAC10SkinWear>(), saveVariable<skin_changer_vars::MAC10SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::MAC10SkinSeed>(), saveVariable<skin_changer_vars::MAC10SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"P90");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::P90Skin>(), saveVariable<skin_changer_vars::P90Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::P90SkinWear>(), saveVariable<skin_changer_vars::P90SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::P90SkinSeed>(), saveVariable<skin_changer_vars::P90SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"MP5SD");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::MP5SDSkin>(), saveVariable<skin_changer_vars::MP5SDSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::MP5SDSkinWear>(), saveVariable<skin_changer_vars::MP5SDSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::MP5SDSkinSeed>(), saveVariable<skin_changer_vars::MP5SDSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"UMP45");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::UMP45Skin>(), saveVariable<skin_changer_vars::UMP45Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::UMP45SkinWear>(), saveVariable<skin_changer_vars::UMP45SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::UMP45SkinSeed>(), saveVariable<skin_changer_vars::UMP45SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"PPBizon");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::PPBizonSkin>(), saveVariable<skin_changer_vars::PPBizonSkin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::PPBizonSkinWear>(), saveVariable<skin_changer_vars::PPBizonSkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::PPBizonSkinSeed>(), saveVariable<skin_changer_vars::PPBizonSkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"MP7");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::MP7Skin>(), saveVariable<skin_changer_vars::MP7Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::MP7SkinWear>(), saveVariable<skin_changer_vars::MP7SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::MP7SkinSeed>(), saveVariable<skin_changer_vars::MP7SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"MP9");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::MP9Skin>(), saveVariable<skin_changer_vars::MP9Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::MP9SkinWear>(), saveVariable<skin_changer_vars::MP9SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::MP9SkinSeed>(), saveVariable<skin_changer_vars::MP9SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"G3SG1");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::G3SG1Skin>(), saveVariable<skin_changer_vars::G3SG1Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::G3SG1SkinWear>(), saveVariable<skin_changer_vars::G3SG1SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::G3SG1SkinSeed>(), saveVariable<skin_changer_vars::G3SG1SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"SCAR20");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::SCAR20Skin>(), saveVariable<skin_changer_vars::SCAR20Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::SCAR20SkinWear>(), saveVariable<skin_changer_vars::SCAR20SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::SCAR20SkinSeed>(), saveVariable<skin_changer_vars::SCAR20SkinSeed>());
        configConversion.endObject();
        configConversion.beginObject(u8"SSG08");
        configConversion.uint(u8"PaintKit", loadVariable<skin_changer_vars::SSG08Skin>(), saveVariable<skin_changer_vars::SSG08Skin>());
        configConversion.uint(u8"Wear", loadVariable<skin_changer_vars::SSG08SkinWear>(), saveVariable<skin_changer_vars::SSG08SkinWear>());
        configConversion.uint(u8"Seed", loadVariable<skin_changer_vars::SSG08SkinSeed>(), saveVariable<skin_changer_vars::SSG08SkinSeed>());
        configConversion.endObject();
        configConversion.endObject();
        configConversion.endObject();
        configConversion.endObject();
    }

    void hudObject(auto&& configConversion)
    {
        configConversion.beginObject(u8"Hud");

        configConversion.beginObject(u8"BombTimer");
        configConversion.boolean(u8"Enabled", loadVariable<BombTimerEnabled>(), saveVariable<BombTimerEnabled>());
        configConversion.endObject();

        configConversion.beginObject(u8"BombDefuseAlert");
        configConversion.boolean(u8"Enabled", loadVariable<DefusingAlertEnabled>(), saveVariable<DefusingAlertEnabled>());
        configConversion.endObject();

        configConversion.beginObject(u8"PreserveKillfeed");
        configConversion.boolean(u8"Enabled", loadVariable<KillfeedPreserverEnabled>(), saveVariable<KillfeedPreserverEnabled>());
        configConversion.endObject();

        configConversion.beginObject(u8"PostRoundTimer");
        configConversion.boolean(u8"Enabled", loadVariable<PostRoundTimerEnabled>(), saveVariable<PostRoundTimerEnabled>());
        configConversion.endObject();

        configConversion.beginObject(u8"BombPlantAlert");
        configConversion.boolean(u8"Enabled", loadVariable<BombPlantAlertEnabled>(), saveVariable<BombPlantAlertEnabled>());
        configConversion.endObject();

        configConversion.endObject();
    }

    void visualsObject(auto&& configConversion)
    {
        configConversion.beginObject(u8"Visuals");

        configConversion.beginObject(u8"ModelGlow");
        configConversion.boolean(u8"Enabled", loadVariable<model_glow_vars::Enabled>(), saveVariable<model_glow_vars::Enabled>());
        configConversion.beginObject(u8"Players");
        configConversion.boolean(u8"Enabled", loadVariable<model_glow_vars::GlowPlayers>(), saveVariable<model_glow_vars::GlowPlayers>());
        configConversion.boolean(u8"OnlyEnemies", loadVariable<model_glow_vars::GlowOnlyEnemies>(), saveVariable<model_glow_vars::GlowOnlyEnemies>());
        configConversion.uint(u8"ColorMode", loadVariable<model_glow_vars::PlayerGlowColorMode>(), saveVariable<model_glow_vars::PlayerGlowColorMode>());
        configConversion.endObject();
        configConversion.boolean(u8"Weapons", loadVariable<model_glow_vars::GlowWeapons>(), saveVariable<model_glow_vars::GlowWeapons>());
        configConversion.boolean(u8"DroppedBomb", loadVariable<model_glow_vars::GlowDroppedBomb>(), saveVariable<model_glow_vars::GlowDroppedBomb>());
        configConversion.boolean(u8"TickingBomb", loadVariable<model_glow_vars::GlowTickingBomb>(), saveVariable<model_glow_vars::GlowTickingBomb>());
        configConversion.boolean(u8"DefuseKits", loadVariable<model_glow_vars::GlowDefuseKits>(), saveVariable<model_glow_vars::GlowDefuseKits>());
        configConversion.boolean(u8"GrenadeProjectiles", loadVariable<model_glow_vars::GlowGrenadeProjectiles>(), saveVariable<model_glow_vars::GlowGrenadeProjectiles>());
        configConversion.beginObject(u8"Hues");
        configConversion.uint(u8"PlayerBlue", loadVariable<model_glow_vars::PlayerBlueHue>(), saveVariable<model_glow_vars::PlayerBlueHue>());
        configConversion.uint(u8"PlayerGreen", loadVariable<model_glow_vars::PlayerGreenHue>(), saveVariable<model_glow_vars::PlayerGreenHue>());
        configConversion.uint(u8"PlayerYellow", loadVariable<model_glow_vars::PlayerYellowHue>(), saveVariable<model_glow_vars::PlayerYellowHue>());
        configConversion.uint(u8"PlayerOrange", loadVariable<model_glow_vars::PlayerOrangeHue>(), saveVariable<model_glow_vars::PlayerOrangeHue>());
        configConversion.uint(u8"PlayerPurple", loadVariable<model_glow_vars::PlayerPurpleHue>(), saveVariable<model_glow_vars::PlayerPurpleHue>());
        configConversion.uint(u8"TeamT", loadVariable<model_glow_vars::TeamTHue>(), saveVariable<model_glow_vars::TeamTHue>());
        configConversion.uint(u8"TeamCT", loadVariable<model_glow_vars::TeamCTHue>(), saveVariable<model_glow_vars::TeamCTHue>());
        configConversion.uint(u8"LowHealth", loadVariable<model_glow_vars::LowHealthHue>(), saveVariable<model_glow_vars::LowHealthHue>());
        configConversion.uint(u8"HighHealth", loadVariable<model_glow_vars::HighHealthHue>(), saveVariable<model_glow_vars::HighHealthHue>());
        configConversion.uint(u8"Enemy", loadVariable<model_glow_vars::EnemyHue>(), saveVariable<model_glow_vars::EnemyHue>());
        configConversion.uint(u8"Ally", loadVariable<model_glow_vars::AllyHue>(), saveVariable<model_glow_vars::AllyHue>());
        configConversion.uint(u8"Molotov", loadVariable<model_glow_vars::MolotovHue>(), saveVariable<model_glow_vars::MolotovHue>());
        configConversion.uint(u8"Flashbang", loadVariable<model_glow_vars::FlashbangHue>(), saveVariable<model_glow_vars::FlashbangHue>());
        configConversion.uint(u8"HEGrenade", loadVariable<model_glow_vars::HEGrenadeHue>(), saveVariable<model_glow_vars::HEGrenadeHue>());
        configConversion.uint(u8"SmokeGrenade", loadVariable<model_glow_vars::SmokeGrenadeHue>(), saveVariable<model_glow_vars::SmokeGrenadeHue>());
        configConversion.uint(u8"DroppedBomb", loadVariable<model_glow_vars::DroppedBombHue>(), saveVariable<model_glow_vars::DroppedBombHue>());
        configConversion.uint(u8"TickingBomb", loadVariable<model_glow_vars::TickingBombHue>(), saveVariable<model_glow_vars::TickingBombHue>());
        configConversion.uint(u8"DefuseKit", loadVariable<model_glow_vars::DefuseKitHue>(), saveVariable<model_glow_vars::DefuseKitHue>());
        configConversion.endObject();
        configConversion.endObject();

        configConversion.beginObject(u8"OutlineGlow");
        configConversion.boolean(u8"Enabled", loadVariable<outline_glow_vars::Enabled>(), saveVariable<outline_glow_vars::Enabled>());
        configConversion.beginObject(u8"Players");
        configConversion.boolean(u8"Enabled", loadVariable<outline_glow_vars::GlowPlayers>(), saveVariable<outline_glow_vars::GlowPlayers>());
        configConversion.boolean(u8"OnlyEnemies", loadVariable<outline_glow_vars::GlowOnlyEnemies>(), saveVariable<outline_glow_vars::GlowOnlyEnemies>());
        configConversion.uint(u8"ColorMode", loadVariable<outline_glow_vars::PlayerGlowColorMode>(), saveVariable<outline_glow_vars::PlayerGlowColorMode>());
        configConversion.endObject();
        configConversion.boolean(u8"Weapons", loadVariable<outline_glow_vars::GlowWeapons>(), saveVariable<outline_glow_vars::GlowWeapons>());
        configConversion.boolean(u8"DroppedBomb", loadVariable<outline_glow_vars::GlowDroppedBomb>(), saveVariable<outline_glow_vars::GlowDroppedBomb>());
        configConversion.boolean(u8"TickingBomb", loadVariable<outline_glow_vars::GlowTickingBomb>(), saveVariable<outline_glow_vars::GlowTickingBomb>());
        configConversion.boolean(u8"DefuseKits", loadVariable<outline_glow_vars::GlowDefuseKits>(), saveVariable<outline_glow_vars::GlowDefuseKits>());
        configConversion.boolean(u8"Hostages", loadVariable<outline_glow_vars::GlowHostages>(), saveVariable<outline_glow_vars::GlowHostages>());
        configConversion.boolean(u8"GrenadeProjectiles", loadVariable<outline_glow_vars::GlowGrenadeProjectiles>(), saveVariable<outline_glow_vars::GlowGrenadeProjectiles>());
        configConversion.beginObject(u8"Hues");
        configConversion.uint(u8"PlayerBlue", loadVariable<outline_glow_vars::PlayerBlueHue>(), saveVariable<outline_glow_vars::PlayerBlueHue>());
        configConversion.uint(u8"PlayerGreen", loadVariable<outline_glow_vars::PlayerGreenHue>(), saveVariable<outline_glow_vars::PlayerGreenHue>());
        configConversion.uint(u8"PlayerYellow", loadVariable<outline_glow_vars::PlayerYellowHue>(), saveVariable<outline_glow_vars::PlayerYellowHue>());
        configConversion.uint(u8"PlayerOrange", loadVariable<outline_glow_vars::PlayerOrangeHue>(), saveVariable<outline_glow_vars::PlayerOrangeHue>());
        configConversion.uint(u8"PlayerPurple", loadVariable<outline_glow_vars::PlayerPurpleHue>(), saveVariable<outline_glow_vars::PlayerPurpleHue>());
        configConversion.uint(u8"TeamT", loadVariable<outline_glow_vars::TeamTHue>(), saveVariable<outline_glow_vars::TeamTHue>());
        configConversion.uint(u8"TeamCT", loadVariable<outline_glow_vars::TeamCTHue>(), saveVariable<outline_glow_vars::TeamCTHue>());
        configConversion.uint(u8"LowHealth", loadVariable<outline_glow_vars::LowHealthHue>(), saveVariable<outline_glow_vars::LowHealthHue>());
        configConversion.uint(u8"HighHealth", loadVariable<outline_glow_vars::HighHealthHue>(), saveVariable<outline_glow_vars::HighHealthHue>());
        configConversion.uint(u8"Enemy", loadVariable<outline_glow_vars::EnemyHue>(), saveVariable<outline_glow_vars::EnemyHue>());
        configConversion.uint(u8"Ally", loadVariable<outline_glow_vars::AllyHue>(), saveVariable<outline_glow_vars::AllyHue>());
        configConversion.uint(u8"Molotov", loadVariable<outline_glow_vars::MolotovHue>(), saveVariable<outline_glow_vars::MolotovHue>());
        configConversion.uint(u8"Flashbang", loadVariable<outline_glow_vars::FlashbangHue>(), saveVariable<outline_glow_vars::FlashbangHue>());
        configConversion.uint(u8"HEGrenade", loadVariable<outline_glow_vars::HEGrenadeHue>(), saveVariable<outline_glow_vars::HEGrenadeHue>());
        configConversion.uint(u8"SmokeGrenade", loadVariable<outline_glow_vars::SmokeGrenadeHue>(), saveVariable<outline_glow_vars::SmokeGrenadeHue>());
        configConversion.uint(u8"DroppedBomb", loadVariable<outline_glow_vars::DroppedBombHue>(), saveVariable<outline_glow_vars::DroppedBombHue>());
        configConversion.uint(u8"TickingBomb", loadVariable<outline_glow_vars::TickingBombHue>(), saveVariable<outline_glow_vars::TickingBombHue>());
        configConversion.uint(u8"DefuseKit", loadVariable<outline_glow_vars::DefuseKitHue>(), saveVariable<outline_glow_vars::DefuseKitHue>());
        configConversion.uint(u8"Hostage", loadVariable<outline_glow_vars::HostageHue>(), saveVariable<outline_glow_vars::HostageHue>());
        configConversion.endObject();
        configConversion.endObject();

        configConversion.beginObject(u8"PlayerInfoInWorld");
        configConversion.boolean(u8"Enabled", loadVariable<player_info_vars::Enabled>(), saveVariable<player_info_vars::Enabled>());
        configConversion.boolean(u8"OnlyEnemies", loadVariable<player_info_vars::OnlyEnemies>(), saveVariable<player_info_vars::OnlyEnemies>());

        configConversion.beginObject(u8"PlayerPositionArrow");
        configConversion.boolean(u8"Enabled", loadVariable<player_info_vars::PlayerPositionArrowEnabled>(), saveVariable<player_info_vars::PlayerPositionArrowEnabled>());
        configConversion.uint(u8"ColorMode", loadVariable<player_info_vars::PlayerPositionArrowColorMode>(), saveVariable<player_info_vars::PlayerPositionArrowColorMode>());
        configConversion.endObject();

        configConversion.beginObject(u8"Health");
        configConversion.boolean(u8"Enabled", loadVariable<player_info_vars::PlayerHealthEnabled>(), saveVariable<player_info_vars::PlayerHealthEnabled>());
        configConversion.uint(u8"ColorMode", loadVariable<player_info_vars::PlayerHealthColorMode>(), saveVariable<player_info_vars::PlayerHealthColorMode>());
        configConversion.endObject();

        configConversion.boolean(u8"ActiveWeaponIcon", loadVariable<player_info_vars::ActiveWeaponIconEnabled>(), saveVariable<player_info_vars::ActiveWeaponIconEnabled>());
        configConversion.boolean(u8"BombCarrierIcon", loadVariable<player_info_vars::BombCarrierIconEnabled>(), saveVariable<player_info_vars::BombCarrierIconEnabled>());
        configConversion.boolean(u8"BombPlantIcon", loadVariable<player_info_vars::BombPlantIconEnabled>(), saveVariable<player_info_vars::BombPlantIconEnabled>());
        configConversion.boolean(u8"ActiveWeaponAmmo", loadVariable<player_info_vars::ActiveWeaponAmmoEnabled>(), saveVariable<player_info_vars::ActiveWeaponAmmoEnabled>());
        configConversion.boolean(u8"BombDefuseIcon", loadVariable<player_info_vars::BombDefuseIconEnabled>(), saveVariable<player_info_vars::BombDefuseIconEnabled>());
        configConversion.boolean(u8"HostagePickupIcon", loadVariable<player_info_vars::HostagePickupIconEnabled>(), saveVariable<player_info_vars::HostagePickupIconEnabled>());
        configConversion.boolean(u8"HostageRescueIcon", loadVariable<player_info_vars::HostageRescueIconEnabled>(), saveVariable<player_info_vars::HostageRescueIconEnabled>());
        configConversion.boolean(u8"BlindedIcon", loadVariable<player_info_vars::BlindedIconEnabled>(), saveVariable<player_info_vars::BlindedIconEnabled>());
        configConversion.endObject();

        configConversion.beginObject(u8"ViewmodelMod");
        configConversion.boolean(u8"Enabled", loadVariable<viewmodel_mod_vars::Enabled>(), saveVariable<viewmodel_mod_vars::Enabled>());
        configConversion.boolean(u8"ModifyFov", loadVariable<viewmodel_mod_vars::ModifyFov>(), saveVariable<viewmodel_mod_vars::ModifyFov>());
        configConversion.uint(u8"Fov", loadVariable<viewmodel_mod_vars::Fov>(), saveVariable<viewmodel_mod_vars::Fov>());
        configConversion.endObject();

        configConversion.beginObject(u8"Wallhack");
        configConversion.boolean(u8"Enabled", loadVariable<wallhack_vars::Enabled>(), saveVariable<wallhack_vars::Enabled>());
        configConversion.boolean(u8"ShowEnemies", loadVariable<wallhack_vars::ShowEnemies>(), saveVariable<wallhack_vars::ShowEnemies>());
        configConversion.boolean(u8"ShowTeammates", loadVariable<wallhack_vars::ShowTeammates>(), saveVariable<wallhack_vars::ShowTeammates>());
        configConversion.boolean(u8"ShowBoxes", loadVariable<wallhack_vars::ShowBoxes>(), saveVariable<wallhack_vars::ShowBoxes>());
        configConversion.boolean(u8"ShowSkeleton", loadVariable<wallhack_vars::ShowSkeleton>(), saveVariable<wallhack_vars::ShowSkeleton>());
        configConversion.boolean(u8"ShowInfo", loadVariable<wallhack_vars::ShowInfo>(), saveVariable<wallhack_vars::ShowInfo>());
        configConversion.boolean(u8"ShowDistance", loadVariable<wallhack_vars::ShowDistance>(), saveVariable<wallhack_vars::ShowDistance>());
        configConversion.boolean(u8"ShowHealth", loadVariable<wallhack_vars::ShowHealth>(), saveVariable<wallhack_vars::ShowHealth>());
        configConversion.endObject();

        configConversion.endObject();
    }

    void soundObject(auto&& configConversion)
    {
        configConversion.beginObject(u8"Sound");
        configConversion.beginObject(u8"Visualizations");

        configConversion.beginObject(u8"Footsteps");
        configConversion.boolean(u8"Enabled", loadVariable<FootstepSoundVisualizationEnabled>(), saveVariable<FootstepSoundVisualizationEnabled>());
        configConversion.endObject();

        configConversion.beginObject(u8"BombPlant");
        configConversion.boolean(u8"Enabled", loadVariable<BombPlantSoundVisualizationEnabled>(), saveVariable<BombPlantSoundVisualizationEnabled>());
        configConversion.endObject();

        configConversion.beginObject(u8"BombBeep");
        configConversion.boolean(u8"Enabled", loadVariable<BombBeepSoundVisualizationEnabled>(), saveVariable<BombBeepSoundVisualizationEnabled>());
        configConversion.endObject();

        configConversion.beginObject(u8"BombDefuse");
        configConversion.boolean(u8"Enabled", loadVariable<BombDefuseSoundVisualizationEnabled>(), saveVariable<BombDefuseSoundVisualizationEnabled>());
        configConversion.endObject();

        configConversion.beginObject(u8"WeaponScope");
        configConversion.boolean(u8"Enabled", loadVariable<WeaponScopeSoundVisualizationEnabled>(), saveVariable<WeaponScopeSoundVisualizationEnabled>());
        configConversion.endObject();

        configConversion.beginObject(u8"WeaponReload");
        configConversion.boolean(u8"Enabled", loadVariable<WeaponReloadSoundVisualizationEnabled>(), saveVariable<WeaponReloadSoundVisualizationEnabled>());
        configConversion.endObject();

        configConversion.endObject();
        configConversion.endObject();
    }

    template <std::unsigned_integral T>
    [[nodiscard]] static T saturateCast(std::unsigned_integral auto value) noexcept
    {
        if constexpr (std::is_same_v<T, bool>) {
            return value != 0;
        } else {
            if (value < (std::numeric_limits<T>::min)())
                return (std::numeric_limits<T>::min)();
            if (value > (std::numeric_limits<T>::max)())
                return (std::numeric_limits<T>::max)();
            return static_cast<T>(value);
        }
    }

    template <typename ConfigVariable>
    [[nodiscard]] auto loadVariable()
    {
        if constexpr (IsRangeConstrained<typename ConfigVariable::ValueType>::value) {
            return [this](auto value) {
                if constexpr (std::is_same_v<color::HueInteger, typename ConfigVariable::ValueType::ValueType>) {
                    color::HueInteger hue{std::clamp(saturateCast<color::HueInteger::UnderlyingType>(value), color::HueInteger::kMin, color::HueInteger::kMax)};
                    hookContext.config().template setVariableWithoutAutoSave<ConfigVariable>(typename ConfigVariable::ValueType{std::clamp(hue, ConfigVariable::ValueType::kMin, ConfigVariable::ValueType::kMax)});
                } else if constexpr (std::is_same_v<std::uint8_t, typename ConfigVariable::ValueType::ValueType>) {
                    hookContext.config().template setVariableWithoutAutoSave<ConfigVariable>(typename ConfigVariable::ValueType{std::clamp(saturateCast<std::uint8_t>(value), ConfigVariable::ValueType::kMin, ConfigVariable::ValueType::kMax)});
                } else {
                    static_assert(!std::is_same_v<ConfigVariable, ConfigVariable>, "Unsupported type");
                }
            };
        } else if constexpr (std::is_enum_v<typename ConfigVariable::ValueType>) {
            return [this](std::integral auto value) {
                hookContext.config().template setVariableWithoutAutoSave<ConfigVariable>(static_cast<ConfigVariable::ValueType>(value));
            };
        } else if constexpr (std::is_integral_v<typename ConfigVariable::ValueType> && std::is_unsigned_v<typename ConfigVariable::ValueType>) {
            return [this](std::uint64_t value) {
                using ValueType = typename ConfigVariable::ValueType;
                hookContext.config().template setVariableWithoutAutoSave<ConfigVariable>(saturateCast<ValueType>(value));
            };
        } else if constexpr (std::is_integral_v<typename ConfigVariable::ValueType> && std::is_signed_v<typename ConfigVariable::ValueType>) {
            return [this](std::uint64_t value) {
                using ValueType = typename ConfigVariable::ValueType;
                const auto maximum = static_cast<std::uint64_t>((std::numeric_limits<ValueType>::max)());
                hookContext.config().template setVariableWithoutAutoSave<ConfigVariable>(
                    static_cast<ValueType>((std::min)(value, maximum)));
            };
        } else {
            return [this](ConfigVariable::ValueType value) {
                hookContext.config().template setVariableWithoutAutoSave<ConfigVariable>(value);
            };
        }
    }

    template <typename ConfigVariable>
    [[nodiscard]] auto saveVariable()
    {
        if constexpr (IsRangeConstrained<typename ConfigVariable::ValueType>::value) {
            return [this] {
                return static_cast<typename ConfigVariable::ValueType::ValueType>(GET_CONFIG_VAR(ConfigVariable));
            };
        } else if constexpr (std::is_enum_v<typename ConfigVariable::ValueType>) {
            return [this] {
                return static_cast<std::underlying_type_t<typename ConfigVariable::ValueType>>(GET_CONFIG_VAR(ConfigVariable));
            };
        } else {
            return [this] {
                return GET_CONFIG_VAR(ConfigVariable);
            };
        }
    }

    HookContext& hookContext;
};
