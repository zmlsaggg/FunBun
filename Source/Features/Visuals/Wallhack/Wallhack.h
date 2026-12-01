#pragma once

#include <algorithm>
#include <array>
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
            hideSkeleton(player);
            return;
        }

        const auto origin = playerPawn.absOrigin();
        if (!origin.hasValue()) {
            hideBox(player);
            hideSkeleton(player);
            return;
        }

        if (showInfo())
            drawInfoPanel(playerPawn, origin.value());

        if (showBoxes())
            drawBox(playerPawn, origin.value(), player);
        else
            hideBox(player);

        if (showSkeleton())
            drawSkeleton(playerPawn, origin.value(), player);
        else
            hideSkeleton(player);
    }

    void beginFrame() const noexcept
    {
        for (auto& player : state().players)
            player.active = false;
    }

    void endFrame() const noexcept
    {
        for (auto& player : state().players) {
            if (!player.active) {
                hideBox(player);
                hideSkeleton(player);
            }
        }
    }

    void onUnload() const noexcept
    {
        for (auto& player : state().players) {
            hookContext.template make<PanoramaUiEngine>().deletePanelByHandle(player.boxHandle);
            player.boxHandle = {};
            for (auto& handle : player.skeletonHandles) {
                hookContext.template make<PanoramaUiEngine>().deletePanelByHandle(handle);
                handle = {};
            }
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

    [[nodiscard]] bool enabled() const noexcept { return GET_CONFIG_VAR(wallhack_vars::Enabled); }
    [[nodiscard]] bool showEnemies() const noexcept { return GET_CONFIG_VAR(wallhack_vars::ShowEnemies); }
    [[nodiscard]] bool showTeammates() const noexcept { return GET_CONFIG_VAR(wallhack_vars::ShowTeammates); }
    [[nodiscard]] bool showBoxes() const noexcept { return GET_CONFIG_VAR(wallhack_vars::ShowBoxes); }
    [[nodiscard]] bool showSkeleton() const noexcept { return GET_CONFIG_VAR(wallhack_vars::ShowSkeleton); }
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
        const auto height = kStandingHeight;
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
        auto minX = 100.0f;
        auto minY = 100.0f;
        auto maxX = 0.0f;
        auto maxY = 0.0f;

        for (const auto& corner : corners) {
            const auto clip = converter.toClipSpace(corner);
            if (!clip.onScreen()) {
                hideBox(player);
                return;
            }

            const auto ndc = clip.toNormalizedDeviceCoordinates();
            const auto x = ndc.getX().m_flValue;
            const auto y = ndc.getY().m_flValue;
            if (!(x >= 0.0f && x <= 100.0f && y >= 0.0f && y <= 100.0f)) {
                hideBox(player);
                return;
            }
            if (x < minX)
                minX = x;
            if (y < minY)
                minY = y;
            if (x > maxX)
                maxX = x;
            if (y > maxY)
                maxY = y;
        }

        const auto width = maxX - minX;
        const auto heightPercent = maxY - minY;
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
                cs2::CUILength::percent(centerX - 50.0f),
                cs2::CUILength::percent(centerY - 50.0f))
        }.applyTo(panel);
    }

    void drawSkeleton(auto&& playerPawn, const cs2::Vector& origin, auto& player) const noexcept
    {
        static constexpr std::array<float, WallhackState::kJoints> offsets{
            64.0f, 56.0f, 48.0f, 38.0f, 28.0f, 18.0f, 10.0f, 0.0f, -20.0f, -44.0f
        };

        auto&& converter = hookContext.template make<WorldToClipSpaceConverter>();
        for (std::size_t joint = 0; joint < offsets.size(); ++joint) {
            const auto clip = converter.toClipSpace(origin + cs2::Vector{0.0f, 0.0f, offsets[joint]});
            if (!clip.onScreen()) {
                hideJointPanel(player, joint);
                continue;
            }

            auto&& panel = jointPanel(player, joint);
            if (!panel)
                continue;

            const auto distance = distanceTo(origin);
            const auto size = distance > 0.0f ? (2600.0f / distance) : 4.0f;
            const auto ndc = clip.toNormalizedDeviceCoordinates();
            panel.setVisible(true);
            panel.setWidth(cs2::CUILength{size, cs2::CUILength::k_EUILengthLength});
            panel.setHeight(cs2::CUILength{size, cs2::CUILength::k_EUILengthLength});
            panel.setPosition(cs2::CUILength::percent(50.0f), cs2::CUILength::percent(50.0f));
            panel.setBackgroundColor(playerPawn.isEnemy().value_or(true)
                ? cs2::Color{255, 80, 80, 220}
                : cs2::Color{120, 200, 255, 220});
            PanoramaTransformations{
                hookContext.panoramaTransformFactory().scale(1.0f),
                hookContext.panoramaTransformFactory().translate(ndc.getX(), ndc.getY())
            }.applyTo(panel);
        }
    }

    void hideSkeleton(auto& player) const noexcept
    {
        for (std::size_t joint = 0; joint < WallhackState::kJoints; ++joint)
            hideJointPanel(player, joint);
    }

    void hideJointPanel(auto& player, std::size_t joint) const noexcept
    {
        auto& handle = player.skeletonHandles[joint];
        if (!handle.isValid())
            return;
        auto&& panel = hookContext.template make<PanelHandle>(handle).get();
        if (panel)
            panel.setVisible(false);
    }

    [[nodiscard]] auto jointPanel(auto& player, std::size_t joint) const noexcept
    {
        auto&& handle = hookContext.template make<PanelHandle>(player.skeletonHandles[joint]);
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

    [[nodiscard]] float distanceTo(const cs2::Vector& position) const noexcept
    {
        auto&& local = hookContext.activeLocalPlayerPawn();
        if (!local)
            return 0.0f;
        return cs2::Vector::distance(local.absOrigin().valueOr(cs2::Vector{}), position);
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
