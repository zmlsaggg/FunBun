#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include <CS2/Classes/Vector.h>
#include <Features/Common/InWorldPanels.h>
#include <GameClient/Entities/PlayerPawn.h>
#include <GameClient/Panorama/PanelHandle.h>
#include <GameClient/Panorama/PanoramaUiPanel.h>
#include <GameClient/WorldToScreen/WorldToClipSpaceConverter.h>
#include <Config/ConfigVariable.h>

#include "WallhackConfigVariables.h"
#include "WallhackState.h"

template <typename HookContext>
class Wallhack {
public:
    explicit Wallhack(HookContext& hookContext) noexcept
        : hookContext{hookContext}
    {
    }

    void drawForPlayer(auto&& playerPawn) const noexcept
    {
        const auto index = playerIndexOf(playerPawn);
        if (index >= WallhackState::kMaxPlayers)
            return;

        auto& player = state().players[index];
        player.active = true;
        if (!enabled() || !shouldDraw(playerPawn)) {
            hideBox(player);
            return;
        }

        const auto origin = playerPawn.absOrigin();
        if (!origin.hasValue()) {
            hideBox(player);
            return;
        }

        if (showInfo())
            drawInfoPanel(playerPawn, origin.value());

        if (showBoxes())
            drawBox(playerPawn, origin.value(), player);
        else
            hideBox(player);
    }

    void beginFrame() const noexcept
    {
        for (auto& player : state().players)
            player.active = false;
    }

    void endFrame() const noexcept
    {
        for (auto& player : state().players) {
            if (!player.active)
                hideBox(player);
        }
    }

    void onUnload() const noexcept
    {
        for (auto& player : state().players) {
            hookContext.template make<PanoramaUiEngine>().deletePanelByHandle(player.boxHandle);
            player.boxHandle = {};
            player.active = false;
        }
    }

private:
    // These are conservative CS2 standing-player collision extents. They are
    // deliberately isolated here until collision-property offsets can be
    // resolved through the runtime schema on both supported platforms.
    static constexpr float kHalfWidth = 16.0f;
    static constexpr float kHalfDepth = 16.0f;
    static constexpr float kStandingHeight = 72.0f;
    static constexpr float kCrouchedHeight = 54.0f;

    [[nodiscard]] bool enabled() const noexcept { return GET_CONFIG_VAR(wallhack_vars::Enabled); }
    [[nodiscard]] bool showEnemies() const noexcept { return GET_CONFIG_VAR(wallhack_vars::ShowEnemies); }
    [[nodiscard]] bool showTeammates() const noexcept { return GET_CONFIG_VAR(wallhack_vars::ShowTeammates); }
    [[nodiscard]] bool showBoxes() const noexcept { return GET_CONFIG_VAR(wallhack_vars::ShowBoxes); }
    [[nodiscard]] bool showInfo() const noexcept { return GET_CONFIG_VAR(wallhack_vars::ShowInfo); }

    [[nodiscard]] bool shouldDraw(auto&& playerPawn) const noexcept
    {
        if (!playerPawn.isAlive().value_or(false))
            return false;
        if (playerPawn.isControlledByLocalPlayer())
            return false;
        if (playerPawn.isEnemy().value_or(true))
            return showEnemies();
        return showTeammates();
    }

    void drawInfoPanel(auto&& playerPawn, const cs2::Vector& position) const noexcept
    {
        auto&& panel = hookContext.template make<InWorldPanels>().getNextPlayerInfoPanel();
        panel.drawPlayerInfo(playerPawn);
        panel.updatePosition(position);
    }

    void drawBox(auto&& playerPawn, const cs2::Vector& origin, auto& player) const noexcept
    {
        const auto height = playerPawn.isCrouched().value_or(false) ? kCrouchedHeight : kStandingHeight;
        const std::array<cs2::Vector, 8> corners{
            origin + cs2::Vector{-kHalfWidth, -kHalfDepth, 0.0f},
            origin + cs2::Vector{ kHalfWidth, -kHalfDepth, 0.0f},
            origin + cs2::Vector{-kHalfWidth,  kHalfDepth, 0.0f},
            origin + cs2::Vector{ kHalfWidth,  kHalfDepth, 0.0f},
            origin + cs2::Vector{-kHalfWidth, -kHalfDepth, height},
            origin + cs2::Vector{ kHalfWidth, -kHalfDepth, height},
            origin + cs2::Vector{-kHalfWidth,  kHalfDepth, height},
            origin + cs2::Vector{ kHalfWidth,  kHalfDepth, height}
        };

        auto&& converter = hookContext.template make<WorldToClipSpaceConverter>();
        auto minX = 1.0f;
        auto minY = 1.0f;
        auto maxX = -1.0f;
        auto maxY = -1.0f;

        for (const auto& corner : corners) {
            const auto clip = converter.toClipSpace(corner);
            if (!clip.onScreen()) {
                hideBox(player);
                return;
            }

            const auto ndc = clip.toNormalizedDeviceCoordinates();
            if (!std::isfinite(ndc.getX()) || !std::isfinite(ndc.getY())) {
                hideBox(player);
                return;
            }
            minX = std::min(minX, ndc.getX());
            minY = std::min(minY, ndc.getY());
            maxX = std::max(maxX, ndc.getX());
            maxY = std::max(maxY, ndc.getY());
        }

        const auto width = (maxX - minX) * 50.0f;
        const auto heightPercent = (maxY - minY) * 50.0f;
        if (width < 0.1f || heightPercent < 0.1f || width > 100.0f || heightPercent > 100.0f) {
            hideBox(player);
            return;
        }

        auto&& panel = boxPanel(player);
        if (!panel)
            return;

        panel.setVisible(true);
        panel.setWidth(cs2::CUILength::percent(width));
        panel.setHeight(cs2::CUILength::percent(heightPercent));
        panel.setPosition(cs2::CUILength::percent(50.0f), cs2::CUILength::percent(50.0f));
        panel.setBackgroundColor(cs2::Color{0, 0, 0, 0});
        panel.setBorder(cs2::CUILength::pixels(1.0f), playerPawn.isEnemy().value_or(true)
            ? cs2::Color{255, 80, 80, 230}
            : cs2::Color{120, 200, 255, 230});

        const auto centerX = (minX + maxX) * 0.5f;
        const auto centerY = (minY + maxY) * 0.5f;
        PanoramaTransformations{
            hookContext.panoramaTransformFactory().scale(1.0f),
            hookContext.panoramaTransformFactory().translate(
                cs2::CUILength::percent(centerX * 50.0f),
                cs2::CUILength::percent(-centerY * 50.0f))
        }.applyTo(panel);
    }

    void hideBox(auto& player) const noexcept
    {
        if (!player.boxHandle.isValid())
            return;
        auto&& panel = hookContext.template make<PanelHandle>(player.boxHandle).get();
        if (panel)
            panel.setVisible(false);
    }

    [[nodiscard]] auto boxPanel(auto& player) const noexcept
    {
        auto&& handle = hookContext.template make<PanelHandle>(player.boxHandle);
        return handle.getOrInit([this] {
            auto&& reticle = hookContext.hud().getHudReticle();
            if (!reticle)
                return hookContext.template make<PanoramaUiPanel>(nullptr);

            auto&& panel = hookContext.panelFactory().createPanel(reticle).uiPanel();
            if (panel)
                panel.fitParent();
            return panel;
        });
    }

    [[nodiscard]] std::size_t playerIndexOf(auto&& playerPawn) const noexcept
    {
        const auto entityIndex = playerPawn.baseEntity().handle().index();
        if (!entityIndex.isValid())
            return WallhackState::kMaxPlayers;
        return static_cast<std::size_t>(entityIndex.value) % WallhackState::kMaxPlayers;
    }

    [[nodiscard]] auto& state() const noexcept
    {
        return hookContext.featuresStates().visualFeaturesStates.wallhackState;
    }

    HookContext& hookContext;
};
