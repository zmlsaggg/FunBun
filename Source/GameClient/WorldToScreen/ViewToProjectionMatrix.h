#pragma once

#include <CS2/Classes/VMatrix.h>
#include <CS2/Constants/AspectRatio.h>
#include <MemoryPatterns/PatternTypes/ClientPatternTypes.h>

template <typename HookContext>
class ViewToProjectionMatrix {
public:
    explicit ViewToProjectionMatrix(HookContext& hookContext) noexcept
        : hookContext{hookContext}
    {
    }

    [[nodiscard]] float getAspectRatio() const noexcept
    {
        if (matrix()) {
            const auto horizontalScale = matrix()->m[0][0];
            const auto verticalScale = matrix()->m[1][1];
            if (horizontalScale > 0.001f && verticalScale > 0.001f)
                return verticalScale / horizontalScale;
        }
        return cs2::kDefaultAspectRatio;
    }

    [[nodiscard]] float getFovScale() const noexcept
    {
        if (matrix())
            return matrix()->m[1][1] / cs2::kDefaultAspectRatio;
        return 1.0f;
    }

    [[nodiscard]] std::optional<float> transformY(float yInViewSpace) const noexcept
    {
        if (matrix())
            return yInViewSpace * matrix()->m[1][1];
        return {};
    }

private:
    [[nodiscard]] decltype(auto) matrix() const
    {
        return hookContext.patternSearchResults().template get<ViewToProjectionMatrixPointer>();
    }

    HookContext& hookContext;
};
