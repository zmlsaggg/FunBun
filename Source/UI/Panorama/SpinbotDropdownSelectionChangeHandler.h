#pragma once
#include <HookContext/HookContextMacros.h>
template <typename HookContext, typename ConfigVariable>
struct SpinbotDropdownSelectionChangeHandler {
    explicit SpinbotDropdownSelectionChangeHandler(HookContext& hookContext) noexcept : hookContext{hookContext} {}
    void onSelectionChanged(int selectedIndex) {
        if (selectedIndex < 0 || selectedIndex > 2) return;
        SET_CONFIG_VAR(ConfigVariable, selectedIndex);
    }
private:
    HookContext& hookContext;
};
