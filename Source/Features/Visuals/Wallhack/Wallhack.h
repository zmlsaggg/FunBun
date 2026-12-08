#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cfloat>
#include <optional>

#include <CS2/Classes/Vector.h>
#include <Features/Common/InWorldPanels.h>
#include <GameClient/Entities/PlayerPawn.h>
#include <GameClient/Panorama/PanelHandle.h>
#include <GameClient/Panorama/PanoramaUiPanel.h>
#include <GameClient/WorldToScreen/WorldToClipSpaceConverter.h>
#include <GameClient/WorldToScreen/ViewToProjectionMatrix.h>
#include <Config/ConfigVariable.h>

#include "WallhackConfigVariables.h"
#include "WallhackState.h"
#include "WallhackPlayerSlot.h"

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
            for (auto& handle : player.jointHandles) {
                hookContext.template make<PanoramaUiEngine>().deletePanelByHandle(handle);
                handle = {};
            }
            for (auto& handle : player.skeletonHandles) {
                hookContext.template make<PanoramaUiEngine>().deletePanelByHandle(handle);
                handle = {};
            }
            player.active = false;
        }
    }

private:
    [[nodiscard]] static bool isFinite(float value) noexcept
    {
        return value == value && value <= FLT_MAX && value >= -FLT_MAX;
    }

    [[nodiscard]] static bool isFiniteVector(const cs2::Vector& value) noexcept
    {
        return isFinite(value.x) && isFinite(value.y) && isFinite(value.z);
    }

    [[nodiscard]] static bool isFiniteClip(const ClipSpaceCoordinates& value) noexcept
    {
        return isFinite(value.x) && isFinite(value.y) && isFinite(value.z) && isFinite(value.w);
    }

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
        if (!isFiniteClip(point) || !(point.w > nearW))
            return;
        const auto ndc = point.toNormalizedDeviceCoordinates();
        const auto x = ndc.getX().m_flValue;
        const auto y = ndc.getY().m_flValue;
        if (!isFinite(x) || !isFinite(y))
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
            if (!isFiniteClip(clipCorners[i]))
                return {};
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
            if (!isFinite(denominator) || denominator == 0.0f)
                continue;
            constexpr float clippedW = nearW + 0.00001f;
            const auto t = (clippedW - first.w) / denominator;
            if (!isFinite(t) || t < 0.0f || t > 1.0f)
                continue;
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
        if (!isFinite(minX) || !isFinite(minY) || !isFinite(width) || !isFinite(height)
            || width < 0.1f || height < 0.1f || width > 100.0f || height > 100.0f)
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
        if (!isFiniteVector(origin) || !isFiniteVector(*angles)) {
            hideBox(player);
            return;
        }
        const auto yawRadians = angles->y * 0.01745329251994329577f;
        // This DLL intentionally links without the CRT math library. Use
        // the same bounded polynomial approximation as Fly instead of sin/cos.
        const auto sinYaw = fastSin(yawRadians);
        const auto cosYaw = fastCos(yawRadians);
        if (!isFinite(sinYaw) || !isFinite(cosYaw)) {
            hideBox(player);
            return;
        }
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
            6, 5, 4, 2, 0,
            8, 9, 10,
            13, 14, 15,
            22, 23, 24,
            25, 26, 27
        };
        static constexpr std::array<std::array<std::uint8_t, 2>, WallhackState::kSegments> segments{{
            {{6, 5}}, {{5, 4}}, {{4, 2}}, {{2, 0}},
            {{5, 8}}, {{8, 9}}, {{9, 10}},
            {{5, 13}}, {{13, 14}}, {{14, 15}},
            {{0, 22}}, {{22, 23}}, {{23, 24}},
            {{0, 25}}, {{25, 26}}, {{26, 27}}
        }};

        const auto boneArray = playerPawn.boneArray();
        if (!boneArray) {
            hideSkeleton(player);
            return;
        }

        std::array<std::optional<cs2::Vector>, 28> positions{};
        for (const auto boneIndex : boneIndices)
            positions[boneIndex] = playerPawn.bonePosition(*boneArray, boneIndex);

        auto&& converter = hookContext.template make<WorldToClipSpaceConverter>();
        const auto aspectRatio = hookContext.template make<ViewToProjectionMatrix>().getAspectRatio();
        const auto distance = distanceTo(origin);
        const auto color = playerPawn.isEnemy().value_or(true)
            ? cs2::Color{255, 80, 80, 220}
            : cs2::Color{120, 200, 255, 220};

        for (std::size_t segment = 0; segment < segments.size(); ++segment) {
            const auto& start = positions[segments[segment][0]];
            const auto& end = positions[segments[segment][1]];
            if (!start || !end) {
                hideLinePanel(player, segment);
                continue;
            }
            drawBoneSegment(*start, *end, player, segment, converter, aspectRatio, color);
        }

        // Keep small joint dots at the actual model bone positions so the
        // connected line graph reads as a stickman instead of disconnected bars.
        for (std::size_t joint = 0; joint < boneIndices.size(); ++joint) {
            const auto& position = positions[boneIndices[joint]];
            if (!position) {
                hideJointPanel(player, joint);
                continue;
            }
            drawJointMarker(playerPawn, *position, distance, player, joint, converter);
        }
    }

    [[nodiscard]] static float approximateSqrt(float value) noexcept
    {
        if (!isFinite(value) || value <= 0.0f)
            return 0.0f;
        auto estimate = value > 1.0f ? value / 100.0f + 1.0f : 1.0f;
        for (int iteration = 0; iteration < 7; ++iteration) {
            estimate = 0.5f * (estimate + value / estimate);
            if (!isFinite(estimate))
                return 0.0f;
        }
        return estimate;
    }

    [[nodiscard]] static bool clipLineToViewport(float& x0, float& y0, float& x1, float& y1) noexcept
    {
        if (!isFinite(x0) || !isFinite(y0) || !isFinite(x1) || !isFinite(y1)
            || x0 < -10000.0f || x0 > 10000.0f || y0 < -10000.0f || y0 > 10000.0f
            || x1 < -10000.0f || x1 > 10000.0f || y1 < -10000.0f || y1 > 10000.0f)
            return false;
        const auto dx = x1 - x0;
        const auto dy = y1 - y0;
        float first = 0.0f;
        float last = 1.0f;
        const auto clip = [&](float p, float q) noexcept {
            if (p == 0.0f)
                return q >= 0.0f;
            const auto ratio = q / p;
            if (p < 0.0f) {
                if (ratio > last)
                    return false;
                if (ratio > first)
                    first = ratio;
            } else {
                if (ratio < first)
                    return false;
                if (ratio < last)
                    last = ratio;
            }
            return true;
        };

        if (!clip(-dx, x0) || !clip(dx, 100.0f - x0)
            || !clip(-dy, y0) || !clip(dy, 100.0f - y0))
            return false;

        const auto startX = x0;
        const auto startY = y0;
        x0 = startX + first * dx;
        y0 = startY + first * dy;
        x1 = startX + last * dx;
        y1 = startY + last * dy;
        return isFinite(x0) && isFinite(y0) && isFinite(x1) && isFinite(y1);
    }

    void drawBoneSegment(const cs2::Vector& start, const cs2::Vector& end, auto& player,
        std::size_t segment, auto&& converter, float aspectRatio, cs2::Color color) const noexcept
    {
        const auto startClip = converter.toClipSpace(start);
        const auto endClip = converter.toClipSpace(end);
        if (!isFiniteClip(startClip) || !isFiniteClip(endClip)
            || !(startClip.w > 0.001f) || !(endClip.w > 0.001f)
            || !isFinite(aspectRatio) || !(aspectRatio > 0.1f) || aspectRatio > 10.0f) {
            hideLinePanel(player, segment);
            return;
        }

        const auto startNdc = startClip.toNormalizedDeviceCoordinates();
        const auto endNdc = endClip.toNormalizedDeviceCoordinates();
        auto x0 = startNdc.getX().m_flValue;
        auto y0 = startNdc.getY().m_flValue;
        auto x1 = endNdc.getX().m_flValue;
        auto y1 = endNdc.getY().m_flValue;
        if (!clipLineToViewport(x0, y0, x1, y1)) {
            hideLinePanel(player, segment);
            return;
        }

        const auto dx = x1 - x0;
        const auto dy = (y1 - y0) / aspectRatio;
        const auto length = approximateSqrt(dx * dx + dy * dy);
        if (!isFinite(length) || length < 0.1f || length > 150.0f) {
            hideLinePanel(player, segment);
            return;
        }

        const auto cosine = dx / length;
        const auto sine = dy / length;
        if (!isFinite(cosine) || !isFinite(sine)) {
            hideLinePanel(player, segment);
            return;
        }
        auto transform = cs2::VMatrix::identity();
        transform.m[0][0] = cosine;
        transform.m[0][1] = -sine;
        transform.m[1][0] = sine;
        transform.m[1][1] = cosine;

        constexpr float thicknessPercent = 0.16f;
        const auto middleX = (x0 + x1) * 0.5f;
        const auto middleY = (y0 + y1) * 0.5f;
        if (!isFinite(middleX) || !isFinite(middleY)) {
            hideLinePanel(player, segment);
            return;
        }
        auto&& panel = linePanel(player, segment);
        if (!panel)
            return;

        panel.setVisible(true);
        panel.setWidth(cs2::CUILength::percent(length));
        panel.setHeight(cs2::CUILength::percent(thicknessPercent));
        panel.setPosition(cs2::CUILength::percent(middleX - length * 0.5f),
            cs2::CUILength::percent(middleY - thicknessPercent * 0.5f));
        panel.setTransformOrigin(cs2::CUILength::percent(50.0f), cs2::CUILength::percent(50.0f));
        panel.setTransform3DMatrix(transform);
        panel.setBackgroundColor(color);
        panel.setZIndex(20.0f);
    }

    void drawJointMarker(auto&& playerPawn, const cs2::Vector& position, float distance,
        auto& player, std::size_t joint, auto&& converter) const noexcept
    {
        const auto clip = converter.toClipSpace(position);
        if (!isFiniteClip(clip) || !(clip.w > 0.001f)) {
            hideJointPanel(player, joint);
            return;
        }

        auto&& panel = jointPanel(player, joint);
        if (!panel)
            return;

        const auto safeDistance = isFinite(distance) ? distance : 0.0f;
        const auto size = safeDistance > 0.0f ? std::clamp(2600.0f / safeDistance, 2.0f, 6.0f) : 4.0f;
        const auto ndc = clip.toNormalizedDeviceCoordinates();
        if (!isFinite(ndc.getX().m_flValue) || !isFinite(ndc.getY().m_flValue)) {
            hideJointPanel(player, joint);
            return;
        }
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
        for (std::size_t segment = 0; segment < WallhackState::kSegments; ++segment)
            hideLinePanel(player, segment);
    }

    void hideJointPanel(auto& player, std::size_t joint) const noexcept
    {
        auto& handle = player.jointHandles[joint];
        if (!handle.isValid())
            return;
        auto&& panel = hookContext.template make<PanelHandle>(handle).get();
        if (panel)
            panel.setVisible(false);
    }

    void hideLinePanel(auto& player, std::size_t segment) const noexcept
    {
        auto& handle = player.skeletonHandles[segment];
        if (!handle.isValid())
            return;
        auto&& panel = hookContext.template make<PanelHandle>(handle).get();
        if (panel)
            panel.setVisible(false);
    }

    [[nodiscard]] auto jointPanel(auto& player, std::size_t joint) const noexcept
    {
        auto&& handle = hookContext.template make<PanelHandle>(player.jointHandles[joint]);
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

    [[nodiscard]] auto linePanel(auto& player, std::size_t segment) const noexcept
    {
        auto&& handle = hookContext.template make<PanelHandle>(player.skeletonHandles[segment]);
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
        return wallhack::playerSlotFromEntityIndex(entityIndex.value);
    }

    [[nodiscard]] auto& state() const noexcept
    {
        return hookContext.featuresStates().visualFeaturesStates.wallhackState;
    }

    HookContext& hookContext;
};
