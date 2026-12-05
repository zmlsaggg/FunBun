#pragma once

#include <GameClient/Panorama/PanoramaDropDown.h>
#include <Features/Combat/Fly/FlyConfigVariables.h>
#include <Features/Combat/Spinbot/SpinbotConfigVariables.h>
#include <Features/Combat/AntiAim/AntiAimConfigVariables.h>
#include <Features/Combat/Triggerbot/TriggerbotConfigVariables.h>
#include "SpinbotDropdownSelectionChangeHandler.h"
#include "FlyDropdownSelectionChangeHandler.h"
#include <EntryPoints/GuiEntryPoints.h>
#include <Platform/Macros/FunctionAttributes.h>
#include "OnOffDropdownSelectionChangeHandler.h"

template <typename HookContext>
class CombatTab {
public:
    explicit CombatTab(HookContext& hookContext) noexcept
        : hookContext{hookContext}
    {
    }

    void init(auto&& guiPanel) const
    {
        initDropDown<OnOffDropdownSelectionChangeHandler<HookContext, no_scope_inaccuracy_vis_vars::Enabled>>(guiPanel, "no_scope_inacc_vis");
        initDropDown<OnOffDropdownSelectionChangeHandler<HookContext, fly_vars::Enabled>>(guiPanel, "fly_enabled");
        initDropDown<FlyDropdownSelectionChangeHandler<HookContext, fly_vars::SpeedMultiplier, false>>(guiPanel, "fly_speed_multiplier");
        initDropDown<FlyDropdownSelectionChangeHandler<HookContext, fly_vars::FlyKey, true>>(guiPanel, "fly_key");
        initDropDown<OnOffDropdownSelectionChangeHandler<HookContext, anti_aim_vars::Enabled>>(guiPanel, "spinbot_enabled");
        initDropDown<OnOffDropdownSelectionChangeHandler<HookContext, triggerbot_vars::Enabled>>(guiPanel, "triggerbot_enabled");
        initDropDown<SpinbotDropdownSelectionChangeHandler<HookContext, triggerbot_vars::DelayTicks>>(guiPanel, "triggerbot_delay");
        initDropDown<OnOffDropdownSelectionChangeHandler<HookContext, triggerbot_vars::IgnoreTeammates>>(guiPanel, "triggerbot_ignore_teammates");
        initDropDown<OnOffDropdownSelectionChangeHandler<HookContext, triggerbot_vars::IgnoreFlash>>(guiPanel, "triggerbot_ignore_flash");
        initDropDown<OnOffDropdownSelectionChangeHandler<HookContext, triggerbot_vars::OnlyScoped>>(guiPanel, "triggerbot_only_scoped");
        initDropDown<OnOffDropdownSelectionChangeHandler<HookContext, triggerbot_vars::OnlySnipers>>(guiPanel, "triggerbot_only_snipers");
        initDropDown<SpinbotDropdownSelectionChangeHandler<HookContext, anti_aim_vars::Yaw>>(guiPanel, "spinbot_mode");
        initDropDown<SpinbotDropdownSelectionChangeHandler<HookContext, anti_aim_vars::SpinRange>>(guiPanel, "spinbot_speed");
        initDropDown<SpinbotDropdownSelectionChangeHandler<HookContext, anti_aim_vars::Pitch>>(guiPanel, "spinbot_pitch_mode");
        initDropDown<SpinbotDropdownSelectionChangeHandler<HookContext, anti_aim_vars::ManualDirection>>(guiPanel, "antiaim_manual_direction");
    }

    void updateFromConfig(auto&& mainMenu) const noexcept
    {
        setDropDownSelectedIndex(mainMenu, "no_scope_inacc_vis", !GET_CONFIG_VAR(no_scope_inaccuracy_vis_vars::Enabled));
        setDropDownSelectedIndex(mainMenu, "fly_enabled", !GET_CONFIG_VAR(fly_vars::Enabled));
        setDropDownSelectedIndex(mainMenu, "fly_speed_multiplier", flySpeedMultiplierIndex(GET_CONFIG_VAR(fly_vars::SpeedMultiplier)));
        setDropDownSelectedIndex(mainMenu, "fly_key", GET_CONFIG_VAR(fly_vars::FlyKey));
        setDropDownSelectedIndex(mainMenu, "spinbot_enabled", !GET_CONFIG_VAR(anti_aim_vars::Enabled));
        setDropDownSelectedIndex(mainMenu, "triggerbot_enabled", !GET_CONFIG_VAR(triggerbot_vars::Enabled));
        setDropDownSelectedIndex(mainMenu, "triggerbot_delay", GET_CONFIG_VAR(triggerbot_vars::DelayTicks));
        setDropDownSelectedIndex(mainMenu, "triggerbot_ignore_teammates", !GET_CONFIG_VAR(triggerbot_vars::IgnoreTeammates));
        setDropDownSelectedIndex(mainMenu, "triggerbot_ignore_flash", !GET_CONFIG_VAR(triggerbot_vars::IgnoreFlash));
        setDropDownSelectedIndex(mainMenu, "triggerbot_only_scoped", !GET_CONFIG_VAR(triggerbot_vars::OnlyScoped));
        setDropDownSelectedIndex(mainMenu, "triggerbot_only_snipers", !GET_CONFIG_VAR(triggerbot_vars::OnlySnipers));
        setDropDownSelectedIndex(mainMenu, "spinbot_mode", GET_CONFIG_VAR(anti_aim_vars::Yaw));
        setDropDownSelectedIndex(mainMenu, "spinbot_speed", GET_CONFIG_VAR(anti_aim_vars::SpinRange));
        setDropDownSelectedIndex(mainMenu, "spinbot_pitch_mode", GET_CONFIG_VAR(anti_aim_vars::Pitch));
        setDropDownSelectedIndex(mainMenu, "antiaim_manual_direction", GET_CONFIG_VAR(anti_aim_vars::ManualDirection));
    }

private:
    [[nodiscard]] static int flySpeedMultiplierIndex(float value) noexcept
    {
        if (value <= 0.5f) return 0;
        if (value <= 1.0f) return 1;
        if (value <= 1.5f) return 2;
        if (value <= 2.0f) return 3;
        if (value <= 3.0f) return 4;
        return 5;
    }

    template <typename Handler>
    void initDropDown(auto&& guiPanel, const char* panelId) const
    {
        auto&& dropDown = guiPanel.findChildInLayoutFile(panelId).clientPanel().template as<PanoramaDropDown>();
        dropDown.registerSelectionChangedHandler(&GuiEntryPoints<HookContext>::template dropDownSelectionChanged<Handler>);
    }

    [[NOINLINE]] void setDropDownSelectedIndex(auto&& mainMenu, const char* dropDownId, int selectedIndex) const noexcept
    {
        mainMenu.findChildInLayoutFile(dropDownId).clientPanel().template as<PanoramaDropDown>().setSelectedIndex(selectedIndex);
    }

    HookContext& hookContext;
};
