#pragma once

#include <Features/Combat/Fly/FlyConfigVariables.h>
#include <Features/Combat/Spinbot/SpinbotConfigVariables.h>
#include <Features/Combat/Triggerbot/TriggerbotConfigVariables.h>
#include <Features/Combat/SniperRifles/NoScopeInaccuracyVis/NoScopeInaccuracyVisConfigVariables.h>
#include <Features/Hud/BombPlantAlert/BombPlantAlertConfigVariables.h>
#include <Features/Hud/BombTimer/BombTimerConfigVariables.h>
#include <Features/Hud/DefusingAlert/DefusingAlertConfigVariables.h>
#include <Features/Hud/KillfeedPreserver/KillfeedPreserverConfigVariables.h>
#include <Features/Hud/PostRoundTimer/PostRoundTimerConfigVariables.h>
#include <Features/Sound/SoundVisualizationConfigVariables.h>
#include <Features/Visuals/ModelGlow/ModelGlowConfigVariables.h>
#include <Features/Visuals/OutlineGlow/OutlineGlowConfigVariables.h>
#include <Features/Visuals/PlayerInfoInWorld/PlayerInfoInWorldConfigVariables.h>
#include <Features/Visuals/ViewmodelMod/ViewmodelModConfigVariables.h>
#include <Features/Visuals/Wallhack/WallhackConfigVariables.h>
#include <Features/SkinChanger/SkinChangerConfigVariables.h>
#include <Utils/TypeList.h>

using ConfigVariableTypes = TypeList<
    BombTimerEnabled,
    DefusingAlertEnabled,
    KillfeedPreserverEnabled,
    PostRoundTimerEnabled,
    BombBeepSoundVisualizationEnabled,
    BombDefuseSoundVisualizationEnabled,
    BombPlantSoundVisualizationEnabled,
    FootstepSoundVisualizationEnabled,
    WeaponReloadSoundVisualizationEnabled,
    WeaponScopeSoundVisualizationEnabled,
    model_glow_vars::Enabled,
    model_glow_vars::GlowPlayers,
    model_glow_vars::PlayerGlowColorMode,
    model_glow_vars::GlowOnlyEnemies,
    model_glow_vars::GlowWeapons,
    model_glow_vars::GlowDroppedBomb,
    model_glow_vars::GlowTickingBomb,
    model_glow_vars::GlowDefuseKits,
    model_glow_vars::GlowGrenadeProjectiles,
    model_glow_vars::PlayerBlueHue,
    model_glow_vars::PlayerGreenHue,
    model_glow_vars::PlayerYellowHue,
    model_glow_vars::PlayerOrangeHue,
    model_glow_vars::PlayerPurpleHue,
    model_glow_vars::TeamTHue,
    model_glow_vars::TeamCTHue,
    model_glow_vars::LowHealthHue,
    model_glow_vars::HighHealthHue,
    model_glow_vars::AllyHue,
    model_glow_vars::EnemyHue,
    model_glow_vars::MolotovHue,
    model_glow_vars::FlashbangHue,
    model_glow_vars::HEGrenadeHue,
    model_glow_vars::SmokeGrenadeHue,
    model_glow_vars::DroppedBombHue,
    model_glow_vars::TickingBombHue,
    model_glow_vars::DefuseKitHue,
    outline_glow_vars::Enabled,
    outline_glow_vars::GlowDefuseKits,
    outline_glow_vars::GlowDroppedBomb,
    outline_glow_vars::GlowGrenadeProjectiles,
    outline_glow_vars::GlowHostages,
    outline_glow_vars::GlowPlayers,
    outline_glow_vars::GlowOnlyEnemies,
    outline_glow_vars::PlayerGlowColorMode,
    outline_glow_vars::GlowTickingBomb,
    outline_glow_vars::GlowWeapons,
    outline_glow_vars::PlayerBlueHue,
    outline_glow_vars::PlayerGreenHue,
    outline_glow_vars::PlayerYellowHue,
    outline_glow_vars::PlayerOrangeHue,
    outline_glow_vars::PlayerPurpleHue,
    outline_glow_vars::TeamTHue,
    outline_glow_vars::TeamCTHue,
    outline_glow_vars::LowHealthHue,
    outline_glow_vars::HighHealthHue,
    outline_glow_vars::AllyHue,
    outline_glow_vars::EnemyHue,
    outline_glow_vars::MolotovHue,
    outline_glow_vars::FlashbangHue,
    outline_glow_vars::HEGrenadeHue,
    outline_glow_vars::SmokeGrenadeHue,
    outline_glow_vars::DroppedBombHue,
    outline_glow_vars::TickingBombHue,
    outline_glow_vars::DefuseKitHue,
    outline_glow_vars::HostageHue,
    player_info_vars::Enabled,
    player_info_vars::OnlyEnemies,
    player_info_vars::PlayerPositionArrowEnabled,
    player_info_vars::PlayerPositionArrowColorMode,
    player_info_vars::PlayerHealthEnabled,
    player_info_vars::PlayerHealthColorMode,
    player_info_vars::ActiveWeaponIconEnabled,
    player_info_vars::ActiveWeaponAmmoEnabled,
    player_info_vars::BombCarrierIconEnabled,
    player_info_vars::BombPlantIconEnabled,
    player_info_vars::BombDefuseIconEnabled,
    player_info_vars::HostagePickupIconEnabled,
    player_info_vars::HostageRescueIconEnabled,
    player_info_vars::BlindedIconEnabled,
    viewmodel_mod_vars::Enabled,
    viewmodel_mod_vars::ModifyFov,
    viewmodel_mod_vars::Fov,
    no_scope_inaccuracy_vis_vars::Enabled,
    fly_vars::Enabled,
    fly_vars::SpeedMultiplier,
    fly_vars::FlyKey,
    spinbot_vars::Enabled,
    spinbot_vars::Mode,
    spinbot_vars::Speed,
    spinbot_vars::PitchMode,
    triggerbot_vars::Enabled,
    triggerbot_vars::DelayTicks,
    triggerbot_vars::IgnoreTeammates,
    triggerbot_vars::IgnoreFlash,
    triggerbot_vars::OnlyScoped,
    triggerbot_vars::OnlySnipers,
    skin_changer_vars::Enabled,
    skin_changer_vars::StatTrakEnabled,
    skin_changer_vars::StatTrakValue,
    skin_changer_vars::KnifeModelCT,
    skin_changer_vars::KnifeModelTT,
    skin_changer_vars::KnifeSkin,
    skin_changer_vars::KnifeSkinWear,
    skin_changer_vars::KnifeSkinSeed,
    skin_changer_vars::DefaultWear,
    skin_changer_vars::DefaultSeed,
#define SKIN_CHANGER_GUN_CONFIG_TYPES(base) \\
    skin_changer_vars::base, \\
    skin_changer_vars::base##Wear, \\
    skin_changer_vars::base##Seed,
    NS_SKIN_CHANGER_GUNS(SKIN_CHANGER_GUN_CONFIG_TYPES)
#undef SKIN_CHANGER_GUN_CONFIG_TYPES
    wallhack_vars::Enabled,
    wallhack_vars::ShowEnemies,
    wallhack_vars::ShowTeammates,
    wallhack_vars::ShowBoxes,
    wallhack_vars::ShowSkeleton,
    wallhack_vars::ShowInfo,
    wallhack_vars::ShowDistance,
    wallhack_vars::ShowHealth,
    BombPlantAlertEnabled
>;
