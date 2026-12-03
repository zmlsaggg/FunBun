#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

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

    [[nodiscard]] static float fastSin(float angle) noexcept
    {
        constexpr float pi = 3.14159265358979f;
        constexpr float twoPi = 6.28318530717959f;
        if (angle > pi)
            angle -= twoPi;
        if (angle < -pi)
            angle += twoPi;
        const auto sign = angle < 0.0f ? -1.0f : 1.0f;
        const auto x = angle * sign;
        const auto parabola = (4.0f / pi) * x - (4.0f / (pi * pi)) * x * x;
        return sign * (parabola + 0.225f * (parabola * parabola - parabola));
    }

    [[nodiscard]] static float fastCos(float angle) noexcept
    {
        return fastSin(angle + 1.57079632679489661923f);
    }

    struct ProjectedBox {
        float x{};
        float y{};
        float width{};
        float height{};
    };

    static void accumulateProjectedPoint(const ClipSpaceCoordinates& point, float nearW,
        float& minX, float& minY, float& maxX, float& maxY, bool& hasProjectedPoint) noexcept
    {
        if (!(point.w > nearW))
            return;
        const auto ndc = point.toNormalizedDeviceCoordinates();
        const auto x = ndc.getX().m_flValue;
        const auto y = ndc.getY().m_flValue;
        if (!(x == x && y == y))
            return;
        hasProjectedPoint = true;
        minX = x < minX ? x : minX;
        minY = y < minY ? y : minY;
        maxX = x > maxX ? x : maxX;
        maxY = y > maxY ? y : maxY;
    }

    [[nodiscard]] static std::optional<ProjectedBox> projectBoxCorners(
        const std::array<cs2::Vector, 8>& corners, auto&& converter) noexcept
    {
        static constexpr std::array<std::array<std::uint8_t, 2>, 12> boxEdges{{
            {{0, 1}}, {{1, 3}}, {{3, 2}}, {{2, 0}},
            {{4, 5}}, {{5, 7}}, {{7, 6}}, {{6, 4}},
            {{0, 4}}, {{1, 5}}, {{2, 6}}, {{3, 7}}
        }};
        constexpr float nearW = 0.0011f;
        std::array<ClipSpaceCoordinates, 8> clipCorners{};
        auto minX = 100.0f;
        auto minY = 100.0f;
        auto maxX = 0.0f;
        auto maxY = 0.0f;
        bool hasProjectedPoint = false;

        for (std::size_t i = 0; i < corners.size(); ++i) {
            clipCorners[i] = converter.toClipSpace(corners[i]);
            accumulateProjectedPoint(clipCorners[i], nearW, minX, minY, maxX, maxY, hasProjectedPoint);
        }

        // Clip the 12 hull edges against the near plane.
        for (const auto& edge : boxEdges) {
            const auto& first = clipCorners[edge[0]];
            const auto& second = clipCorners[edge[1]];
            const auto firstInFront = first.w > nearW;
            const auto secondInFront = second.w > nearW;
            if (firstInFront == secondInFront)
                continue;

            const auto denominator = second.w - first.w;
            if (denominator == 0.0f)
                continue;
            constexpr float clippedW = nearW + 0.00001f;
            const auto t = (clippedW - first.w) / denominator;
            const ClipSpaceCoordinates intersection{
                .x = first.x + (second.x - first.x) * t,
                .y = first.y + (second.y - first.y) * t,
                .z = first.z + (second.z - first.z) * t,
                .w = clippedW
            };
            accumulateProjectedPoint(intersection, nearW, minX, minY, maxX, maxY, hasProjectedPoint);
        }

        if (!hasProjectedPoint)
            return {};

        minX = std::clamp(minX, 0.0f, 100.0f);
        minY = std::clamp(minY, 0.0f, 100.0f);
        maxX = std::clamp(maxX, 0.0f, 100.0f);
        maxY = std::clamp(maxY, 0.0f, 100.0f);
        const auto width = maxX - minX;
        const auto height = maxY - minY;
        if (width < 0.1f || height < 0.1f || width > 100.0f || height > 100.0f)
            return {};
        return ProjectedBox{minX, minY, width, height};
    }

    void drawBox(auto&& playerPawn, const cs2::Vector& origin, auto& player) const noexcept
    {
        const auto collisionBounds = playerPawn.collisionBounds();
        if (!collisionBounds) {
            // Never fabricate a hull or project through an unvalidated pointer.
            hideBox(player);
            return;
        }
        const auto& mins = collisionBounds->mins;
        const auto& maxs = collisionBounds->maxs;
        const auto angles = playerPawn.absAngles();
        if (!angles) {
            hideBox(player);
            return;
        }

        // Collision bounds are local to the entity. Apply the live absolute yaw
        // before projection; adding mins/maxs directly to absOrigin produces a
        // box that slides sideways whenever the player turns.
        const auto yawRadians = angles->y * 0.01745329251994329577f;
        // This DLL intentionally links without the CRT math library. Use
        // the same bounded polynomial approximation as Fly instead of sin/cos.
        const auto sinYaw = fastSin(yawRadians);
        const auto cosYaw = fastCos(yawRadians);
        const auto worldCorner = [&](float x, float y, float z) noexcept {
            return origin + cs2::Vector{
                x * cosYaw - y * sinYaw,
                x * sinYaw + y * cosYaw,
                z
            };
        };
        const std::array<cs2::Vector, 8> corners{
            worldCorner(mins.x, mins.y, mins.z),
            worldCorner(maxs.x, mins.y, mins.z),
            worldCorner(mins.x, maxs.y, mins.z),
            worldCorner(maxs.x, maxs.y, mins.z),
            worldCorner(mins.x, mins.y, maxs.z),
            worldCorner(maxs.x, mins.y, maxs.z),
            worldCorner(mins.x, maxs.y, maxs.z),
            worldCorner(maxs.x, maxs.y, maxs.z)
        };

        auto&& converter = hookContext.template make<WorldToClipSpaceConverter>();
        const auto projected = projectBoxCorners(corners, converter);
        if (!projected) {
            hideBox(player);
            return;
        }

        auto&& panel = boxPanel(player);
        if (!panel)
            return;

        panel.setVisible(true);
        panel.setWidth(cs2::CUILength::percent(projected->width));
        panel.setHeight(cs2::CUILength::percent(projected->height));
        // Position is relative to the parent reticle. Do not translate from
        // 50%: CSS/Panorama percentage transforms are relative to the element
        // itself, which made small boxes drift toward the screen center.
        panel.setPosition(cs2::CUILength::percent(projected->x), cs2::CUILength::percent(projected->y));
        panel.setBackgroundColor(cs2::Color{0, 0, 0, 0});
        panel.setBorder(cs2::CUILength::pixels(1.0f), playerPawn.isEnemy().value_or(true)
            ? cs2::Color{255, 80, 80, 230}
            : cs2::Color{120, 200, 255, 230});
    }

    void drawSkeleton(auto&& playerPawn, const cs2::Vector& origin, auto& player) const noexcept
    {
        static constexpr std::array<std::uint8_t, WallhackState::kJoints> boneIndices{
            6, 5, 4, 2, 0,       // head, neck, spine, pelvis
            8, 9, 10,             // left arm and hand
            13, 14, 15,            // right arm and hand
            22, 23, 24,            // left leg and ankle
            25, 26, 27             // right leg and ankle
        };

        const auto boneArray = playerPawn.boneArray();
        if (!boneArray) {
            // Fail closed when the live model bone buffer is not fully readable.
            // Approximate fallback joints can be misleading and must not hide a
            // failed memory validation.
            hideSkeleton(player);
            return;
        }

        auto&& converter = hookContext.template make<WorldToClipSpaceConverter>();
        const auto distance = distanceTo(origin);
        for (std::size_t joint = 0; joint < boneIndices.size(); ++joint) {
            const auto position = playerPawn.bonePosition(*boneArray, boneIndices[joint]);
            if (!position) {
                hideJointPanel(player, joint);
                continue;
            }
            drawJointMarker(playerPawn, *position, distance, player, joint, converter);
        }
    }

    void drawJointMarker(auto&& playerPawn, const cs2::Vector& position, float distance,
        auto& player, std::size_t joint, auto&& converter) const noexcept
    {
        const auto clip = converter.toClipSpace(position);
        if (!clip.onScreen()) {
            hideJointPanel(player, joint);
            return;
        }

        auto&& panel = jointPanel(player, joint);
        if (!panel)
            return;

        const auto size = distance > 0.0f ? std::clamp(2600.0f / distance, 2.0f, 6.0f) : 4.0f;
        const auto ndc = clip.toNormalizedDeviceCoordinates();
        panel.setVisible(true);
        panel.setWidth(cs2::CUILength{size, cs2::CUILength::k_EUILengthLength});
        panel.setHeight(cs2::CUILength{size, cs2::CUILength::k_EUILengthLength});
        panel.setPosition(ndc.getX(), ndc.getY());
        panel.setBackgroundColor(playerPawn.isEnemy().value_or(true)
            ? cs2::Color{255, 80, 80, 220}
            : cs2::Color{120, 200, 255, 220});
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
