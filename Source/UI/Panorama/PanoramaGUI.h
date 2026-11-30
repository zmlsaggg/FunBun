#pragma once

#include <CS2/Panorama/CUIPanel.h>
#include <GameClient/Entities/PreviewPlayer.h>
#include <Features/Visuals/ModelGlow/Preview/PlayerModelGlowPreview.h>
#include <Features/Visuals/ModelGlow/Preview/PlayerModelGlowPreviewColorMode.h>
#include <Features/Visuals/ModelGlow/Preview/WeaponModelGlowPreview.h>
#include <GameClient/Entities/TeamNumber.h>
#include <GlobalContext/UnloadFlag.h>
#include <GameClient/Panorama/PanoramaLabel.h>
#include <GameClient/Panorama/PanoramaUiEngine.h>
#include <GameClient/Panorama/PanoramaUiPanel.h>
#include <GameClient/Panorama/Ui3dPanel.h>
#include <Utils/StringBuilder.h>

#include "PanoramaCommandDispatcher.h"
#include "CombatTab.h"
#include "HudTab.h"
#include "SoundTab.h"
#include "VisualsTab.h"
#include "Tabs/VisualsTab/ViewmodelModPreviewPanel.h"

template <typename HookContext>
class PlayerModelGlowPreviewPanel {
public:
    PlayerModelGlowPreviewPanel(HookContext& hookContext, cs2::CUIPanel* panel, TeamNumber teamNumber) noexcept
        : hookContext{hookContext}
        , panel{panel}
        , teamNumber{teamNumber}
    {
    }

    void update() const noexcept
    {
        if (!state().shouldUpdatePanel)
            return;

        StringBuilderStorage<100> storage;
        auto builder = storage.builder();
        builder.put(playerName(), ' ', teamName());

        if (state().colorMode == PlayerModelGlowPreviewColorMode::PlayerOrTeamColor) {
            if (const auto colorString = colorIndexToString()) {
                builder.put(" - ");
                builder.put(colorString);
            }
        } else if (state().colorMode == PlayerModelGlowPreviewColorMode::HealthBased) {
            builder.put(" - ", state().previewPlayerHealth, " HP");
        }

        labelPanel().setText(builder.cstring());
    }

private:
    [[nodiscard]] const char* playerName() const noexcept
    {
        switch (state().enemyTeam) {
        case EnemyTeam::Both: return "Enemy";
        case EnemyTeam::CT: return teamNumber == TeamNumber::CT ? "Enemy" : "Ally";
        case EnemyTeam::T: return teamNumber == TeamNumber::TT ? "Enemy" : "Ally";
        default: return "Player";
        }
    }

    [[nodiscard]] const char* teamName() const noexcept
    {
        return teamNumber == TeamNumber::TT ? "T" : "CT";
    }

    [[nodiscard]] auto& state() const noexcept
    {
        return hookContext.playerModelGlowPreviewState();
    }

    [[nodiscard]] decltype(auto) labelPanel() const noexcept
    {
        return hookContext.template make<PanoramaUiPanel>(panel).clientPanel().template as<PanoramaLabel>();
    }

    [[nodiscard]] const char* colorIndexToString() const noexcept
    {
        switch (state().previewPlayerColorIndex) {
        using enum cs2::PlayerColorIndex;
        case Blue: return "Blue";
        case Green: return "Green";
        case Yellow: return "Yellow";
        case Orange: return "Orange";
        case Purple: return "Purple";
        default: return nullptr;
        }
    }

    HookContext& hookContext;
    cs2::CUIPanel* panel;
    TeamNumber teamNumber;
};

template <typename HookContext>
class PanoramaGUI {
public:
    explicit PanoramaGUI(HookContext& hookContext) noexcept
        : hookContext{hookContext}
    {
    }

    [[nodiscard]] bool isInitialized() const noexcept
    {
        if (!state().guiPanelHandle.isValid())
            return false;
        return static_cast<bool>(uiEngine().getPanelFromHandle(state().guiPanelHandle));
    }

    bool init(auto&& mainMenu) noexcept
    {
        if (!mainMenu)
            return false;
        if (isInitialized())
            return true;

        // A handle can remain numerically valid after Panorama destroys its panel.
        // Never treat that stale handle as a successfully initialized GUI.
        state().guiPanelHandle = {};
        state().guiButtonHandle = {};
        state().modelGlowPreviewPlayerLabelHandleTT = {};
        state().modelGlowPreviewPlayerLabelHandleCT = {};
        state().viewmodelPreviewPanelHandle = {};

        // Create the navigation hit target independently of the settings GUI.
        // A missing/incomplete OsirisMenuTab must never suppress the button itself.
        uiEngine().runScript(mainMenu, R"(
(function () {
  var root = $.GetContextPanel();
  var settingsButton = root.FindChildTraverse('MainMenuNavBarSettings');
  var navBar = settingsButton ? settingsButton.GetParent() : root.FindChildTraverse('JsMainMenuTopNavBar');
  if (!navBar)
      return;

  var openMenuButton = root.FindChildTraverse('OsirisOpenMenuButton');
  if (!openMenuButton) {
    openMenuButton = $.CreatePanel('RadioButton', navBar, 'OsirisOpenMenuButton', {
      class: 'mainmenu-top-navbar__radio-iconbtn',
      group: 'NavBar',
      onactivate: "MainMenu.NavigateToTab('OsirisMenuTab', '');"
    });
  } else if (openMenuButton.GetParent() !== navBar) {
    openMenuButton.SetParent(navBar);
  }

  if (!openMenuButton.FindChildTraverse('OsirisRabbitIcon')) {
    var rabbit = $.CreatePanel('Panel', openMenuButton, 'OsirisRabbitIcon', {
      class: 'mainmenu-top-navbar__radio-btn__icon',
      style: 'width: 24px; height: 24px; flow-children: none;'
    });
    $.CreatePanel('Panel', rabbit, 'RabbitEarLeft', {
      style: 'position: 0px 0px 0px; x: 5px; y: 1px; width: 6px; height: 14px; border-radius: 5px; background-color: #f5e9f2;'
    });
    $.CreatePanel('Panel', rabbit, 'RabbitEarRight', {
      style: 'position: 0px 0px 0px; x: 14px; y: 1px; width: 6px; height: 14px; border-radius: 5px; background-color: #f5e9f2;'
    });
    $.CreatePanel('Panel', rabbit, 'RabbitInnerEarLeft', {
      style: 'position: 0px 0px 0px; x: 7px; y: 3px; width: 2px; height: 9px; border-radius: 3px; background-color: #f064b6;'
    });
    $.CreatePanel('Panel', rabbit, 'RabbitInnerEarRight', {
      style: 'position: 0px 0px 0px; x: 16px; y: 3px; width: 2px; height: 9px; border-radius: 3px; background-color: #f064b6;'
    });
    $.CreatePanel('Panel', rabbit, 'RabbitFace', {
      style: 'position: 0px 0px 0px; x: 4px; y: 10px; width: 16px; height: 13px; border-radius: 8px; background-color: #f5e9f2;'
    });
    $.CreatePanel('Panel', rabbit, 'RabbitEyeLeft', {
      style: 'position: 0px 0px 0px; x: 9px; y: 15px; width: 2px; height: 2px; border-radius: 50%; background-color: #22112b;'
    });
    $.CreatePanel('Panel', rabbit, 'RabbitEyeRight', {
      style: 'position: 0px 0px 0px; x: 15px; y: 15px; width: 2px; height: 2px; border-radius: 50%; background-color: #22112b;'
    });
  }})();
)");

        // ensure settings tab is loaded because we use CSS classes from settings
        // TODO: replace use of settings CSS classes with raw style properties
        uiEngine().runScript(mainMenu, "if (!$('#JsSettings')) MainMenu.NavigateToTab('JsSettings', 'settings/settings');");

        const auto settings = mainMenu.findChildTraverse("JsSettings");
        if (!settings)
            return false;

        state().settingsPanelHandle = settings.getHandle();

        // Preserve the original tab lifecycle: build in JsSettings, where
        // Panorama's settings layout context is active, then reparent the
        // completed panel into the main-menu content container.
        const auto mainMenuContent = mainMenu.findChildTraverse("JsMainMenuContent");
        if (!mainMenuContent)
            return false;

        const auto findGuiPanel = [&]() noexcept -> cs2::CUIPanel* {
            if (const auto panel = settings.findChildTraverse("OsirisMenuTab"))
                return panel;
            if (const auto panel = mainMenuContent.findChildTraverse("OsirisMenuTab"))
                return panel;
            return nullptr;
        };

        const auto initCompleteSymbol = uiEngine().makeSymbol(0, "funbun_init_complete");
        const auto isCompleteGuiTree = [&](auto&& panel) noexcept {
            const auto complete = panel.getAttributeString(initCompleteSymbol, "");
            return complete && complete[0] == '1'
                && panel.findChildInLayoutFile("ModelGlowPreviewPlayerTTLabel")
                && panel.findChildInLayoutFile("ModelGlowPreviewPlayerCTLabel")
                && panel.findChildInLayoutFile("ViewmodelPreview");
        };

        auto guiPanelPointer = findGuiPanel();
        if (guiPanelPointer) {
            const auto existingPanel = hookContext.template make<PanoramaUiPanel>(guiPanelPointer);
            if (!isCompleteGuiTree(existingPanel)) {
                // A JS exception can happen after the root and preview panels
                // have been created. The completion marker is written only
                // after the entire CreateGUI.js script finishes successfully.
                uiEngine().deletePanelByHandle(existingPanel.getHandle());
                guiPanelPointer = nullptr;
            }
        }

        if (!guiPanelPointer) {
            uiEngine().runScript(settings, reinterpret_cast<const char*>(
#include "CreateGUI.js"
));
            guiPanelPointer = settings.findChildTraverse("OsirisMenuTab");
        }
        if (!guiPanelPointer)
            return false;

        const auto guiPanel = hookContext.template make<PanoramaUiPanel>(guiPanelPointer);
        if (!isCompleteGuiTree(guiPanel)) {
            uiEngine().deletePanelByHandle(guiPanel.getHandle());
            return false;
        }

        const auto ttLabel = guiPanel.findChildInLayoutFile("ModelGlowPreviewPlayerTTLabel");
        const auto ctLabel = guiPanel.findChildInLayoutFile("ModelGlowPreviewPlayerCTLabel");
        const auto viewmodelPreview = guiPanel.findChildInLayoutFile("ViewmodelPreview");
        if (!ttLabel || !ctLabel || !viewmodelPreview)
            return false;

        hookContext.template make<CombatTab>().init(guiPanel);
        hookContext.template make<HudTab>().init(guiPanel);
        hookContext.template make<VisualsTab>().init(guiPanel);
        hookContext.template make<SoundTab>().init(guiPanel);

        // Move the completed tab into CS2's native main-menu content slot.
        // Keep creation in JsSettings so its Panorama settings styles are loaded,
        // but explicitly size the moved content tree (see CreateGUI.js).
        uiEngine().runScript(mainMenu, R"(
(function () {
  var root = $.GetContextPanel();
  var settingsPanel = root.FindChildTraverse('JsSettings');
  var content = root.FindChildTraverse('JsMainMenuContent');
  var menuTab = settingsPanel ? settingsPanel.FindChildTraverse('OsirisMenuTab') : null;
  if (menuTab && content && menuTab.GetParent() !== content)
      menuTab.SetParent(content);
})();
)");

        updateFromConfig();

        const auto attachedGuiPanel = mainMenuContent.findChildTraverse("OsirisMenuTab");
        const auto guiButtonPanel = mainMenu.findChildTraverse("OsirisOpenMenuButton");
        if (!attachedGuiPanel || !guiButtonPanel)
            return false;

        // Mark initialization complete only after Panorama confirms that the
        // menu is attached to the visible main-menu container and its nav
        // button exists. Otherwise PeepEvents keeps retrying the GUI step.
        state().guiPanelHandle = attachedGuiPanel.getHandle();
        state().modelGlowPreviewPlayerLabelHandleTT = ttLabel.getHandle();
        state().modelGlowPreviewPlayerLabelHandleCT = ctLabel.getHandle();
        state().viewmodelPreviewPanelHandle = viewmodelPreview.getHandle();
        state().guiButtonHandle = guiButtonPanel.getHandle();

        return true;
    }

    template <typename ConfigVariable>
    void onHueSliderValueChanged(const char* panelId, float value) const
    {
        const auto newVariableValue = handleHueSlider(panelId, value, ConfigVariable::ValueType::kMin, ConfigVariable::ValueType::kMax, GET_CONFIG_VAR(ConfigVariable));
        hookContext.config().template setVariable<ConfigVariable>(typename ConfigVariable::ValueType{newVariableValue});
    }

    template <typename ConfigVariable>
    void onHueSliderTextEntrySubmit(const char* panelId, const char* value) const noexcept
    {
        const auto newVariableValue = handleHueTextEntry(panelId, value, ConfigVariable::ValueType::kMin, ConfigVariable::ValueType::kMax, GET_CONFIG_VAR(ConfigVariable));
        hookContext.config().template setVariable<ConfigVariable>(typename ConfigVariable::ValueType{newVariableValue});
    }

    [[nodiscard]] decltype(auto) modelGlowPreviewPanel(const char* panelId) const noexcept
    {
        auto&& guiPanel = uiEngine().getPanelFromHandle(state().guiPanelHandle);
        return guiPanel.findChildInLayoutFile(panelId).clientPanel().template as<Ui3dPanel>();
    }

    void run(UnloadFlag& unloadFlag) const noexcept
    {
        if (!state().guiPanelHandle.isValid())
            return;

        auto&& guiPanel = uiEngine().getPanelFromHandle(state().guiPanelHandle);
        if (!guiPanel)
            return;

        auto&& playerModelGlowPreview = hookContext.template make<PlayerModelGlowPreview>();
        if (!playerModelGlowPreview.isPreviewPlayerSetTT())
            playerModelGlowPreview.setPreviewPlayerTT(guiPanel.findChildInLayoutFile("ModelGlowPreviewPlayerTT").clientPanel().template as<Ui3dPanel>().portraitWorld().findPreviewPlayer());
        if (!playerModelGlowPreview.isPreviewPlayerSetCT())
            playerModelGlowPreview.setPreviewPlayerCT(guiPanel.findChildInLayoutFile("ModelGlowPreviewPlayerCT").clientPanel().template as<Ui3dPanel>().portraitWorld().findPreviewPlayer());

        const auto cmdSymbol = uiEngine().makeSymbol(0, "cmd");
        const auto cmd = guiPanel.getAttributeString(cmdSymbol, "");
        PanoramaCommandDispatcher{cmd, unloadFlag, hookContext}();
        guiPanel.setAttributeString(cmdSymbol, "");

        hookContext.template make<PlayerModelGlowPreview>().update();
        hookContext.template make<PlayerModelGlowPreview>().hookPreviewPlayersSceneObjectUpdaters();

        hookContext.template make<WeaponModelGlowPreview>().updateSceneObjectUpdaterHooks();

        auto&& viewmodelModPreviewPanel = uiEngine().getPanelFromHandle(state().viewmodelPreviewPanelHandle).clientPanel().template as<ViewmodelModPreviewPanel>();
        viewmodelModPreviewPanel.setupPreviewModel();
        viewmodelModPreviewPanel.setFov();

        hookContext.template make<PlayerModelGlowPreviewPanel>(uiEngine().getPanelFromHandle(state().modelGlowPreviewPlayerLabelHandleTT), TeamNumber::TT).update();
        hookContext.template make<PlayerModelGlowPreviewPanel>(uiEngine().getPanelFromHandle(state().modelGlowPreviewPlayerLabelHandleCT), TeamNumber::CT).update();
    }

    void updateFromConfig() noexcept
    {
        const auto mainMenuPointer = hookContext.patternSearchResults().template get<MainMenuPanelPointer>();
        auto&& mainMenu = hookContext.template make<ClientPanel>(mainMenuPointer ? *mainMenuPointer : nullptr).uiPanel();
        hookContext.template make<CombatTab>().updateFromConfig(mainMenu);
        hookContext.template make<HudTab>().updateFromConfig(mainMenu);
        hookContext.template make<VisualsTab>().updateFromConfig(mainMenu);
        hookContext.template make<SoundTab>().updateFromConfig(mainMenu);
    }

    void onUnload() const noexcept
    {
        uiEngine().deletePanelByHandle(state().guiButtonHandle);
        uiEngine().deletePanelByHandle(state().guiPanelHandle);

        if (auto&& settingsPanel = uiEngine().getPanelFromHandle(state().settingsPanelHandle))
            uiEngine().runScript(settingsPanel, "delete $.Osiris");

        // Clear every cached handle so a later load cannot mistake deleted
        // Panorama panels for a live GUI.
        state().guiPanelHandle = {};
        state().guiButtonHandle = {};
        state().settingsPanelHandle = {};
        state().modelGlowPreviewPlayerLabelHandleTT = {};
        state().modelGlowPreviewPlayerLabelHandleCT = {};
        state().viewmodelPreviewPanelHandle = {};
    }

private:
    [[nodiscard]] decltype(auto) getHueSlider(const char* sliderId) const noexcept
    {
        auto&& guiPanel = uiEngine().getPanelFromHandle(state().guiPanelHandle);
        return hookContext.template make<HueSlider>(guiPanel.findChildInLayoutFile(sliderId));
    }

    [[nodiscard]] color::HueInteger handleHueTextEntry(const char* sliderId, const char* value, color::HueInteger min, color::HueInteger max, color::HueInteger current) const noexcept
    {
        auto&& hueSlider = getHueSlider(sliderId);
        color::HueInteger::UnderlyingType hueIntegral;
        if (!StringParser{value}.parseInt(hueIntegral) || hueIntegral < min || hueIntegral > max) {
            hueSlider.updateTextEntry(current);
            return current;
        }

        if (hueIntegral == current)
            return current;

        const color::HueInteger hue{hueIntegral};
        hueSlider.updateSlider(hue);
        hueSlider.updateColorPreview(hue);
        return hue;
    }

    [[nodiscard]] color::HueInteger handleHueSlider(const char* sliderId, float value, color::HueInteger min, color::HueInteger max, color::HueInteger current) const noexcept
    {
        const auto hueIntegral = static_cast<color::HueInteger::UnderlyingType>(value);
        if (hueIntegral < min || hueIntegral > max || hueIntegral == current)
            return current;

        const auto hue = color::HueInteger{hueIntegral};
        auto&& hueSlider = getHueSlider(sliderId);
        hueSlider.updateTextEntry(hue);
        hueSlider.updateColorPreview(hue);
        return hue;
    }

    [[nodiscard]] decltype(auto) uiEngine() const noexcept
    {
        return hookContext.template make<PanoramaUiEngine>();
    }

    [[nodiscard]] auto& state() const noexcept
    {
        return hookContext.panoramaGuiState();
    }

    HookContext& hookContext;
};
