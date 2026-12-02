#pragma once

#include <MemoryPatterns/PatternTypes/ClientPatternTypes.h>
#include <MemorySearch/CodePattern.h>

struct ClientPatterns {
    [[nodiscard]] static consteval auto addClientPatterns(auto clientPatterns) noexcept
    {
        return clientPatterns
            .template addPattern<MainMenuPanelPointer, CodePattern{"EC ? 48 8B 05 ? ? ? ? 48 8D 15 ? ? ? ? 48 8B 48"}.add(5).abs()>()
            .template addPattern<HudPanelPointer, CodePattern{"48 89 35 ? ? ? ? E8 ? ? ? ? 48 85"}.add(3).abs()>()
            .template addPattern<GlobalVarsPointer, CodePattern{"48 8B 05 ? ? ? ? 0F 57 C0 8B 48"}.add(3).abs()>()
            .template addPattern<TransformTranslate3dVMT, CodePattern{"00 00 80 00 48 8D 05 ? ? ? ? 48 C7 42 ? 00"}.add(7).abs()>()
            .template addPattern<TransformScale3dVMT, CodePattern{"48 8D 0D ? ? ? ? F3 0F 10 4B ? F3 0F 10 43"}.add(3).abs()>()
            .template addPattern<WorldToProjectionMatrixPointer, CodePattern{"48 8D 0D ? ? ? ? 48 C1 E0 06"}.add(3).abs()>()
            .template addPattern<ViewToProjectionMatrixPointer, CodePattern{"48 89 4C 24 ? 4C 8D 0D ? ? ? ? 48 8B 0D"}.add(8).abs()>()
            .template addPattern<ViewRenderPointer, CodePattern{"48 89 05 ? ? ? ? 48 8B C8 48 85 C0"}.add(3).abs()>()
            .template addPattern<LocalPlayerControllerPointer, CodePattern{"48 83 3D ? ? ? ? 00 0F 95"}.add(3).abs(5)>()
            .template addPattern<ManageGlowSceneObjectPointer, CodePattern{"E8 ? ? ? ? 48 8B 4F ? 0F 28 7C"}.add(1).abs()>()
            .template addPattern<SetSceneObjectAttributeFloat4, CodePattern{"0F ? 74 24 ? E8 ? ? ? ? FF C6 48 ? C3"}.add(6).abs()>()
            .template addPattern<PointerToClientMode, CodePattern{"57 48 83 EC ? 33 DB 48 8D 3D ? ? ? ? 48 8D"}.add(10).abs()>()
            // Current pCSGOInputInstance global pointer and CreateMove signatures.
            .template addPattern<CSGOInputPointer, CodePattern{"48 89 05 ? ? ? ? 0F 57 C0 0F 11 05"}.add(3).abs()>()
            .template addPattern<CSGOInputCreateMoveFunction, CodePattern{"85 D2 0F 85 ? ? ? ? 48 8B C4 44 88 40 18 89"}>()
            // Separate command-building entry point; callback receives the live CUserCmd pointer.
            .template addPattern<CSGOInputCreateMoveUserCmdFunction, CodePattern{"48 8B C4 4C 89 40 ? 48 89 48 ? 55 53 57"}>()
            .template addPattern<CSGOInputSetViewAnglesFunction, CodePattern{"85 D2 75 ? 48 63 81 50 0B 00 00 F2 41 0F 10 00"}>()
            .template addPattern<CSGOInputGetViewAnglesFunction, CodePattern{"4C 8B C1 85 D2 74 08 48 8D 05 ? ? ? ? C3"}>()
            // Candidate CUserCmd accessors (validated against the current SDK donor; runtime use still requires pointer/layout checks).
            .template addPattern<GetUserCmdManagerFunction, CodePattern{"41 56 41 57 48 83 EC ? 48 8D 54 24"}>()
            .template addPattern<GetCUserCmdBySequenceNumberFunction, CodePattern{"40 53 48 83 EC ? 8B DA E8 ? ? ? ? 4C 8B C0"}>();
    }
};
