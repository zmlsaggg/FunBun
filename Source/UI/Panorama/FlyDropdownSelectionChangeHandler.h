#pragma once

#include <HookContext/HookContextMacros.h>

template <typename HookContext, typename ConfigVariable, bool IsKey>
struct FlyDropdownSelectionChangeHandler {
    explicit FlyDropdownSelectionChangeHandler(HookContext& hookContext) noexcept
        : hookContext{hookContext}
    {
    }

    void onSelectionChanged(int selectedIndex)
    {
        if constexpr (IsKey) {
            if (selectedIndex < 0 || selectedIndex > 2)
                return;
            SET_CONFIG_VAR(ConfigVariable, selectedIndex);
        } else {
            if (selectedIndex < 0 || selectedIndex > 5)
                return;
            constexpr float values[] = {0.5f, 1.0f, 1.5f, 2.0f, 3.0f, 5.0f};
            SET_CONFIG_VAR(ConfigVariable, values[selectedIndex]);
        }
    }

private:
    HookContext& hookContext;
};
