#pragma once

#include <Config/ConfigState.h>
#include <utility>
#include <CS2/Classes/CLoopModeGame.h>
#include <GameClient/ConVars/ConVarsBase.h>
#include <GameClient/FileNameSymbolTableState.h>
#include <GameClient/Hud/HudState.h>
#include <GameClient/MemAllocState.h>
#include <GameClient/Panorama/PanoramaSymbols.h>
#include <OutlineGlow/GlowSceneObjectState.h>
#include <GameClient/DLLs/Tier0Dll.h>
#include <GameClient/InputState.h>
#include <GameClient/DLLs/WorldRendererDll.h>
#include <GameClient/Entities/EntityClassifier.h>
#include <Features/Common/InWorldPanelsPerHookState.h>
#include <Features/Common/RenderingHookEntityLoop.h>
#include <Features/Sound/Details/SoundWatcher.h>
#include <Features/Common/InWorldPanelsState.h>
#include <Features/FeaturesStates.h>
#include <Features/SkinChanger/SkinChangerState.h>
#include <GameClient/Econ/EconEntityOffsets.h>
#include <GameClient/Econ/EconItemViewOffsets.h>
#include <GameClient/Econ/EconAttributeContainerOffsets.h>
#include <Features/Visuals/ModelGlow/Preview/PlayerModelGlowPreviewState.h>
#include <Features/Visuals/ModelGlow/Preview/WeaponModelGlowPreviewState.h>
#include <Features/Visuals/PlayerInfoInWorld/PlayerInfoPanelCachePerHookState.h>
#include <Features/Visuals/PlayerInfoInWorld/PlayerInfoPanelCacheState.h>
#include <MemoryPatterns/AllMemoryPatternSearchResults.h>
#include <MemoryPatterns/MemoryPatterns.h>
#include <MemorySearch/PatternNotFoundLogger.h>
#include "UnloadFlag.h"
#include <Hooks/Hooks.h>
#include <Hooks/PeepEventsHook.h>
#include <GameClient/Hud/BombStatus/BombStatusPanelManager.h>
#include <GameClient/Hud/BombStatus/BombStatusPanelState.h>
#include <GameMemoryValidation/GameMemoryValidatorState.h>
#include <MemorySearch/PatternFinder.h>
#include <MemorySearch/PatternSearchResults.h>
#include <UI/Panorama/PanoramaGUI.h>
#include <UI/Panorama/PanoramaGuiState.h>
#include <OutlineGlow/GlowSceneObjectsState.h>
#include <Platform/DynamicLibrary.h>
#include <GameClient/Schema/SchemaSystem.h>
#include <Platform/VmtFinder.h>
#include <Vmt/VmtLengthCalculator.h>
#include <Platform/Macros/IsPlatform.h>

#include "OsirisDirectoryPath.h"

#include <CS2/Classes/ConVarTypes.h>
#include <SDL/SdlFunctions.h>

struct FullGlobalContext {
    FullGlobalContext(PeepEventsHook peepEventsHook, sdl3::SDL_GetKeyboardState* getKeyboardState,
        DynamicLibrary clientDLL, DynamicLibrary panoramaDLL, AllMemoryPatternSearchResults&& preparedPatternSearchResults,
        Tier0Dll tier0Dll, CSGOInputCreateMoveCallback createMoveCallback,
        CSGOInputUserCmdCallback userCmdCallback) noexcept
         : worldRendererDLL{WorldRendererDll{}}, schemaSystem{DynamicLibrary{cs2::SCHEMASYSTEM_DLL}}, patternSearchResults{std::move(preparedPatternSearchResults)}
        , fileNameSymbolTableState{tier0Dll}
        , memAllocState{tier0Dll}
        , stylePropertySymbolsAndVMTs{StylePropertySymbolMap{patternSearchResults.get<PointerToStylePropertySymbols>()}, VmtFinder{panoramaDLL.getVmtFinderParams()}}
        , hooks{
            peepEventsHook,
            patternSearchResults.get<ViewRenderPointer>(),
#if IS_WIN64()
            patternSearchResults.get<CSGOInputPointer>(),
            patternSearchResults.get<CSGOInputCreateMoveFunction>(),
            patternSearchResults.get<CSGOInputCreateMoveUserCmdFunction>(),
            patternSearchResults.get<CSGOInputSetViewAnglesFunction>(),
            patternSearchResults.get<CSGOInputGetViewAnglesFunction>(),
            &configState.configVariables,
            createMoveCallback,
            userCmdCallback,
#else
            nullptr,
            nullptr,
            nullptr,
            nullptr,
            nullptr,
            &configState.configVariables,
            createMoveCallback,
            userCmdCallback,
#endif
            VmtLengthCalculator{clientDLL.getCodeSection(), clientDLL.getVmtSection()}}
        , sdlGetKeyboardState{getKeyboardState}
    {
        // Econ schema offsets are intentionally not resolved during context
        // promotion. SchemaSystem::fieldOffset() performs interface/vtable
        // calls into the live client schema and must not run while the
        // FullGlobalContext is being placement-constructed from the SDL hook.
        // The default FieldOffset values remain zero, making dependent
        // SkinChanger paths fail closed until an explicit safe initialization
        // phase resolves and validates the current client schema.
    }

    OsirisDirectoryPath osirisDirectoryPath;
    WorldRendererDll worldRendererDLL;
    SchemaSystem schemaSystem;
    EconEntityOffsets econEntityOffsets;
    EconItemViewOffsets econItemViewOffsets;
    EconAttributeContainerOffsets econAttributeContainerOffsets;
    ConfigState configState;
    AllMemoryPatternSearchResults patternSearchResults;
    FileNameSymbolTableState fileNameSymbolTableState;
    GlowSceneObjectState glowSceneObjectState;
    HudState hudState;
    MemAllocState memAllocState;
    StylePropertiesSymbolsAndVMTs stylePropertySymbolsAndVMTs;
    std::optional<ConVarsBase> conVars;
    std::optional<PanoramaSymbols> panoramaSymbols;
    Hooks hooks;
    sdl3::SDL_GetKeyboardState* sdlGetKeyboardState{};
    SoundWatcherState soundWatcherState;
    FeaturesStates featuresStates;
    SkinChangerState skinChangerState;
    PanoramaGuiState panoramaGuiState;
    BombStatusPanelState bombStatusPanelState;
    InWorldPanelsState inWorldPanelsState;
    GlowSceneObjectsState glowSceneObjectsState;
    EntityClassifier entityClassifier;
    PlayerInfoPanelCacheState playerInfoPanelCacheState;
    PlayerModelGlowPreviewState playerModelGlowPreviewState;
    WeaponModelGlowPreviewState weaponModelGlowPreviewState;
    InWorldPanelsPerHookState inWorldPanelsPerHookState;
    PlayerInfoPanelCachePerHookState playerInfoPanelCachePerHookState;
    GameMemoryValidatorState gameMemoryValidatorState;
    InputState inputState;
};
