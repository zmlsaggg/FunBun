#pragma once

#include <atomic>
#include <cstddef>
#include <optional>
#include <utility>
#include <cstdint>
#include <span>

#include <BuildConfig.h>
#include <CS2/Classes/CViewRender.h>
#include <CS2/Classes/Entities/C_BaseEntity.h>
#include <CS2/Classes/Entities/C_CSPlayerPawn.h>
#include <CS2/Classes/Entities/C_CSWeaponBase.h>
#include <CS2/Constants/DllNames.h>
#include <GameClient/Entities/BaseEntity.h>
#include <GameClient/Entities/BaseWeapon.h>
#include <GameClient/Entities/PlayerPawn.h>
#include <GameClient/Entities/PreviewPlayer.h>
#include <Features/Combat/Fly/Fly.h>
#include <Features/Combat/Triggerbot/Triggerbot.h>
#include <Features/Combat/SniperRifles/NoScopeInaccuracyVis/NoScopeInaccuracyVis.h>
#include <Features/Hud/DefusingAlert/DefusingAlert.h>
#include <Features/Hud/KillfeedPreserver/KillfeedPreserver.h>
#include <Features/Sound/SoundFeatures.h>
#include <Features/Visuals/ModelGlow/Preview/PlayerModelGlowPreview.h>
#include <Features/Visuals/ViewmodelMod/ViewmodelMod.h>
#include <MemorySearch/PatternNotFoundLogger.h>
#include <MemoryAllocation/FreeMemoryRegionList.h>
#include <MemorySearch/PatternFinder.h>
#include <Platform/DynamicLibrary.h>
#include <Platform/Macros/FunctionAttributes.h>
#include <SDL/SdlDll.h>

#include "DeferredCompleteObject.h"
#include "FullGlobalContext.h"
#include "PartialGlobalContext.h"
#include "HookContext/HookContext.h"
#include <Hooks/ClientModeHooks.h>

class GlobalContext {
public:
    explicit GlobalContext(std::span<std::byte> memoryStorage, DynamicLibrary clientDLL, DynamicLibrary panoramaDLL, SdlDll sdlDll) noexcept
        : _freeRegionList{memoryStorage}
        , deferredCompleteContext{clientDLL, panoramaDLL, sdlDll}
    {
    }

    using Complete = FullGlobalContext;

    static void initializeInstance() noexcept
    {
        if (!globalContext.isInitialized()) {
            auto clientDLL = DynamicLibrary{cs2::CLIENT_DLL};
            auto tier0DLL = DynamicLibrary{cs2::TIER0_DLL};
            auto soundSystemDLL = DynamicLibrary{cs2::SOUNDSYSTEM_DLL};
            auto fileSystemDLL = DynamicLibrary{cs2::FILESYSTEM_DLL};
            auto panoramaDLL = DynamicLibrary{cs2::PANORAMA_DLL};
            auto sdlDll = SdlDll{};
            auto sceneSystemDLL = DynamicLibrary{cs2::SCENESYSTEM_DLL};

            // PartialGlobalContext constructs a PatternFinder for every one of
            // these modules. Validate the complete set before constructing it:
            // a non-null module handle alone is not enough if its PE code section
            // is absent or malformed.
            const auto hasCodeSection = [](const DynamicLibrary& module) noexcept {
                return static_cast<bool>(module) && !module.getCodeSection().raw().empty();
            };
            if (!hasCodeSection(clientDLL)
                || !hasCodeSection(tier0DLL)
                || !hasCodeSection(soundSystemDLL)
                || !hasCodeSection(fileSystemDLL)
                || !hasCodeSection(panoramaDLL)
                || !hasCodeSection(sdlDll)
                || !hasCodeSection(sceneSystemDLL)
                || !sdlDll.peepEvents() || !sdlDll.getKeyboardState())
                return;

            alignas(FreeMemoryRegionList::minimumAlignment()) static constinit std::byte storage[build::MEMORY_CAPACITY];
            globalContext.initialize(storage, clientDLL, panoramaDLL, sdlDll);
            // Diagnostic stage 3: install the SDL callback after the bootstrap
            // scan has been moved off-thread. The callback remains pass-through
            // until FullGlobalContext promotion is tested independently.
            globalContext->deferredCompleteContext.partial().enableIfValid();
        }
    }

    [[nodiscard]] static bool isInitialized() noexcept
    {
        return globalContext.isInitialized();
    }

    [[nodiscard]] static GlobalContext& instance() noexcept
    {
        return *globalContext;
    }

    static void destroyInstance() noexcept
    {
        globalContext.destroy();
    }

    // Runs from the hooked game-thread CreateMove path. HookContext is scoped to
    // this invocation and never retained by the hook or another thread.
    static void onCreateMove(cs2::CCSGOInput*, int slot, char) noexcept
    {
        if (slot != 0 || !HookContext<GlobalContext>::isGlobalContextComplete())
            return;

        HookContext<GlobalContext> hookContext;
        hookContext.updateInputState();

        // The command-aware path applies Fly after the engine has built the
        // current CUserCmd. Retain the guarded velocity fallback only when the
        // optional command hook could not be resolved on this game build.
        if (!hookContext.hooks().csgoInputHook.hasUserCmdHook())
            hookContext.template make<Fly>().run();

        const auto localPawn = hookContext.activeLocalPlayerPawn();
        if (!localPawn)
            return;

        // Warm the live-schema lookup; the command-aware hook samples the target
        // after the game has built the current CUserCmd.
        (void)localPawn.entityIndexUnderCrosshair();
    }

    static void onCreateMoveUserCmd(cs2::CCSGOInput*, int slot, void* userCmd) noexcept
    {
        if (slot != 0 || !userCmd || !HookContext<GlobalContext>::isGlobalContextComplete())
            return;

        HookContext<GlobalContext> hookContext;
        // CreateMoveUserCmd may be called from inside the original CreateMove
        // before the outer callback runs. Sample SDL here so Fly sees this tick's keys.
        hookContext.updateInputState();
        const auto localPawn = hookContext.activeLocalPlayerPawn();
        if (!localPawn || !localPawn.isAlive().value_or(false))
            return;

        // The command callback is the correct point for both movement protobuf
        // fields and the attack button: the engine has already built this tick's command.
        hookContext.template make<Fly>().run(userCmd);
        hookContext.template make<Triggerbot>().run(userCmd);
    }

    [[nodiscard]] FreeMemoryRegionList& freeRegionList() noexcept
    {
        return _freeRegionList;
    }

    [[nodiscard]] FullGlobalContext& fullContext() noexcept
    {
        return deferredCompleteContext.complete();
    }

    [[nodiscard]] bool isComplete() noexcept
    {
        return deferredCompleteContext.isComplete();
    }

    // Called only by the bootstrap worker. It scans immutable module code
    // sections and publishes the completed result set with release semantics.
    void preparePatternSearchResults() noexcept
    {
        const auto& partialContext = deferredCompleteContext.partial();
        preparedPatternSearchResults.emplace(MemoryPatterns{partialContext.patternFinders});
        patternSearchResultsReady.store(true, std::memory_order_release);
    }

    [[nodiscard]] static sdl3::SDL_PeepEvents* originalPeepEvents() noexcept
    {
        if (!globalContext.isInitialized())
            return nullptr;

        auto& context = *globalContext;
        if (context.isComplete())
            return context.fullContext().hooks.peepEventsHook.original;
        return context.deferredCompleteContext.partial().peepEventsHook.original;
    }

    [[nodiscard]] static bool initCompleteContextFromGameThreadIfReady() noexcept
    {
        if (!globalContext.isInitialized())
            return false;

        auto& context = *globalContext;
        if (context.isComplete())
            return true;
        if (!context.patternSearchResultsReady.load(std::memory_order_acquire))
            return false;

        const auto partialContext = context.deferredCompleteContext.partial();
        context.deferredCompleteContext.makeComplete(
            partialContext.peepEventsHook,
            partialContext.sdlGetKeyboardState,
            partialContext.clientDLL,
            partialContext.panoramaDLL,
            std::move(*context.preparedPatternSearchResults),
            Tier0Dll{},
            &GlobalContext::onCreateMove,
            &GlobalContext::onCreateMoveUserCmd
        );
        context.preparedPatternSearchResults.reset();
        return true;
    }

private:
    FreeMemoryRegionList _freeRegionList;
    DeferredCompleteObject<PartialGlobalContext, FullGlobalContext> deferredCompleteContext;
    std::optional<AllMemoryPatternSearchResults> preparedPatternSearchResults;
    std::atomic_bool patternSearchResultsReady{false};

    static constinit ManuallyDestructible<GlobalContext> globalContext;
};
