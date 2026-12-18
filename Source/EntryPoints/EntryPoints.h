#pragma once

#include "GlobalContext/GlobalContext.h"
#include "Hooks/PeepEventsHook.h"
#include "Utils/ReturnAddress.h"
#include "Features/Visuals/Wallhack/Wallhack.h"
#include "Features/Combat/Fly/Fly.h"
#include "Platform/SimpleMessageBox.h"

// SDL_PeepEvents is called from the game thread. Retry GUI initialization
// every 64 calls instead of on every event. Keep this counter statically
// initialized so the custom Release CRT does not need C++ TLS/chrono support.
static unsigned int panoramaGuiRetryCounter = 63;

// Panorama panels may be created after the global context is ready. Retrying
// on every SDL_PeepEvents call can execute repeated lookups/scripts and stall
// menu startup, so retries are throttled by the event-pump count.
[[NOINLINE]] void tryInitializePanoramaGUI(auto& hookContext) noexcept
{
    if (++panoramaGuiRetryCounter < 64)
        return;
    panoramaGuiRetryCounter = 0;

    if (const auto mainMenu{hookContext.patternSearchResults().template get<MainMenuPanelPointer>()}; mainMenu && *mainMenu)
        hookContext.template make<PanoramaGUI>().init(hookContext.template make<PanoramaUiPanel>((*mainMenu)->uiPanel));

    if (hookContext.template make<PanoramaGUI>().isInitialized())
        hookContext.hooks().peepEventsHook.disable();
}

static unsigned int viewRenderRetryCounter = 63;
static unsigned int viewRenderRetryAttempts = 0;
static bool viewRenderFailureReported = false;
static unsigned int entityClassifierRetryAttempts = 0;
static bool entityClassifierFailureReported = false;

// CViewRender may not exist when the global context is first promoted.
// Retry from the game-thread event pump instead of permanently giving up
// after the one-time initialization attempt.
[[NOINLINE]] void tryInstallViewRenderHook(auto& hookContext) noexcept
{
    auto& hook = hookContext.hooks().viewRenderHook;
    if (hook.isInstalled())
        return;

    if (++viewRenderRetryCounter < 64)
        return;
    viewRenderRetryCounter = 0;

    if (hook.install())
        return;

    if (++viewRenderRetryAttempts >= 30 && !viewRenderFailureReported) {
        viewRenderFailureReported = true;
        SimpleMessageBox{}.showWarning("FunBun - ViewRender hook",
            "The ViewRender hook is still unavailable after 30 retries. Visual features remain inactive; retrying continues.");
    }
}

#if IS_WIN64()
static unsigned int csgoInputRetryCounter = 63;
static unsigned int csgoInputRetryAttempts = 0;
static bool csgoInputFailureReported = false;
#endif

[[NOINLINE]] void tryInstallCSGOInputHook(auto& hookContext) noexcept
{
#if IS_WIN64()
    auto& hook = hookContext.hooks().csgoInputHook;
    if (hook.isInstalled() || csgoInputFailureReported)
        return;

    if (++csgoInputRetryCounter < 64)
        return;
    csgoInputRetryCounter = 0;

    if (hook.install())
        return;

    const auto reason = hook.installFailure();
    if (reason == CSGOInputHook::InstallFailure::InputObjectUnavailable
        || reason == CSGOInputHook::InstallFailure::InputObjectUnreadable
        || reason == CSGOInputHook::InstallFailure::VmtPointerNull
        || reason == CSGOInputHook::InstallFailure::InvalidVmt) {
        if (++csgoInputRetryAttempts < 30)
            return;
    }

    const char* message = "CSGOInput hook installation failed.";
    switch (reason) {
    case CSGOInputHook::InstallFailure::InputPointerUnavailable:
        message = "CSGOInput global pointer pattern was not resolved.";
        break;
    case CSGOInputHook::InstallFailure::InputObjectUnavailable:
        message = "CSGOInput object was not published after 30 retries.";
        break;
    case CSGOInputHook::InstallFailure::CreateMovePatternUnavailable:
        message = "CreateMove function pattern was not resolved.";
        break;
    case CSGOInputHook::InstallFailure::InvalidVmt:
        message = "CSGOInput VMT length could not be validated after 30 retries.";
        break;
    case CSGOInputHook::InstallFailure::InputObjectUnreadable:
        message = "CSGOInput object address was not readable after 30 retries.";
        break;
    case CSGOInputHook::InstallFailure::VmtPointerNull:
        message = "CSGOInput object still has a null VMT pointer after 30 retries.";
        break;
    case CSGOInputHook::InstallFailure::VmtUnreadable:
        message = "CSGOInput VMT memory range is not readable. Refusing to inspect an invalid table.";
        break;
    case CSGOInputHook::InstallFailure::FirstVmtEntryOutsideClientText:
        message = "The first CSGOInput VMT entry does not point into client.dll .text. Refusing to hook an unrecognized table.";
        break;
    case CSGOInputHook::InstallFailure::CreateMoveNotInVmt:
        message = "Resolved CreateMove function was not present in the live CSGOInput VMT.";
        break;
    case CSGOInputHook::InstallFailure::VmtInstallFailed:
        message = "Could not create the CSGOInput VMT copy.";
        break;
    case CSGOInputHook::InstallFailure::HookSlotFailed:
        message = "Could not replace the validated CreateMove VMT slot.";
        break;
    default:
        break;
    }

    csgoInputFailureReported = true;
    SimpleMessageBox{}.showWarning("FunBun - CSGOInput hook", message);
#endif
}

[[NOINLINE]] void finishInit(auto& hookContext)
{
    // Diagnostic isolation: defer EntitySystem class enumeration until its
    // runtime readiness is validated. The previous eager lookup ran on the
    // first SDL event immediately after context promotion and could dereference
    // partially initialized entity-system data during injection.

    // Initialize the core once; Panorama GUI initialization is retried at a
    // bounded rate until the main-menu panels are available.
    hookContext.config().init();
    hookContext.config().scheduleLoad();
    // Restore the render callback: it drives the existing player ESP and HUD
    // entity loop. EntityClassifier now tolerates missing non-player classes.
    tryInstallViewRenderHook(hookContext);
#if IS_WIN64()
    // Install only after FullGlobalContext has published the pattern results.
    // CSGOInputHook independently validates the live CCSGOInput VMT target;
    // its optional CreateMoveUserCmd detour additionally checks the current
    // function prologue and fails closed when the client build differs.
    // This activates the command callback path used by Triggerbot/Fly without
    // guessing a WriteMoveCrc slot or patching an unverified VMT entry.
    const auto csgoInputHookInstalled = hookContext.hooks().csgoInputHook.install()
        && hookContext.hooks().csgoInputHook.isInstalled();
    if (!csgoInputHookInstalled)
        tryInstallCSGOInputHook(hookContext);
    else if (!hookContext.hooks().csgoInputHook.hasUserCmdHook())
        SimpleMessageBox{}.showWarning("FunBun - command hook",
            "The main CSGOInput hook is installed, but CreateMoveUserCmd was not installed.\n"
            "Features that require the live user command (including Triggerbot and command-based Fly) will not run.");
#else
    const auto csgoInputHookInstalled = false;
    (void)csgoInputHookInstalled;
#endif
    tryInitializePanoramaGUI(hookContext);
}

int SDLHook_PeepEvents(void* events, int numevents, int action, unsigned minType, unsigned maxType) noexcept
{
    // Promote only after the worker has published the completed pattern scan.
    // The first successful promotion is followed by one-time core/config
    // initialization; game hooks and EntityClassifier remain isolated.
    const auto wasComplete = HookContext<GlobalContext>::isGlobalContextComplete();
    if (!GlobalContext::initCompleteContextFromGameThreadIfReady()) {
        const auto original = GlobalContext::originalPeepEvents();
        return original ? original(events, numevents, action, minType, maxType) : 0;
    }

    HookContext<GlobalContext> hookContext;
    if (!wasComplete) {
        finishInit(hookContext);
    } else if (!hookContext.template make<PanoramaGUI>().isInitialized()) {
        tryInitializePanoramaGUI(hookContext);
    }

    // Keep retrying late-bound render interfaces even after core initialization.
    tryInstallViewRenderHook(hookContext);

    const auto original = hookContext.hooks().peepEventsHook.original;
    if (!original)
        return 0;

    return original(events, numevents, action, minType, maxType);
}

[[NOINLINE]] void unload(auto& hookContext) noexcept
{
    hookContext.template make<Fly>().onUnload();
    hookContext.template make<BombTimer>().onUnload();
    hookContext.template make<DefusingAlert>().onUnload();
    hookContext.template make<PostRoundTimer>().onUnload();
    hookContext.template make<OutlineGlow>().onUnload();
    hookContext.template make<BombStatusPanel>().onUnload();
    hookContext.template make<InWorldPanels>().onUnload();
    hookContext.template make<PanoramaGUI>().onUnload();
    hookContext.hooks().csgoInputHook.uninstall();
    hookContext.hooks().viewRenderHook.uninstall();
    hookContext.template make<ClientModeHooks>().restoreGetViewmodelFov();
    hookContext.template make<PlayerModelGlowPreview>().onUnload();
    hookContext.template make<WeaponModelGlowPreview>().onUnload();
    hookContext.template make<NoScopeInaccuracyVis>().onUnload();
    hookContext.template make<Wallhack>().onUnload();
    hookContext.template make<BombPlantAlert>().onUnload();

    hookContext.template make<EntitySystem>().forEachNetworkableEntityIdentity([&hookContext](const auto& entityIdentity) {
        auto&& baseEntity = hookContext.template make<BaseEntity>(static_cast<cs2::C_BaseEntity*>(entityIdentity.entity));
        const auto entityTypeInfo = baseEntity.classify();
        if (entityTypeInfo.template is<cs2::C_CSPlayerPawn>())
            hookContext.template make<ModelGlow>().onUnload()(PlayerModelGlow{hookContext}, baseEntity.template as<PlayerPawn>());
        else if (entityTypeInfo.template is<cs2::C_C4>())
            hookContext.template make<ModelGlow>().onUnload()(DroppedBombModelGlow{hookContext}, baseEntity.template as<BaseWeapon>());
        else if (entityTypeInfo.template is<cs2::CBaseAnimGraph>())
            hookContext.template make<ModelGlow>().onUnload()(DefuseKitModelGlow{hookContext}, baseEntity);
        else if (entityTypeInfo.template is<cs2::CPlantedC4>())
            hookContext.template make<ModelGlow>().onUnload()(TickingBombModelGlow{hookContext}, baseEntity.template as<PlantedC4>());
        else if (entityTypeInfo.isGrenadeProjectile())
            hookContext.template make<ModelGlow>().onUnload()(GrenadeProjectileModelGlow{hookContext}, baseEntity);
        else if (entityTypeInfo.isWeapon())
            hookContext.template make<ModelGlow>().onUnload()(WeaponModelGlow{hookContext}, baseEntity.template as<BaseWeapon>());
    });
}

void ViewRenderHook_onRenderStart(cs2::CViewRender* thisptr) noexcept
{
    HookContext<GlobalContext> hookContext;
    const auto originalOnRenderStart = hookContext.hooks().viewRenderHook.getOriginalOnRenderStart();
    if (!originalOnRenderStart)
        return;

    // The entity-class table is not guaranteed to be populated at context
    // promotion. Retry on render frames and do not enter any entity-dependent
    // visual path until the complete class map has been validated.
    if (!hookContext.entityClassifier().isInitialized()
        && !hookContext.entityClassifier().init(hookContext)) {
        if (++entityClassifierRetryAttempts >= 300 && !entityClassifierFailureReported) {
            entityClassifierFailureReported = true;
            const char* message = "EntityClassifier could not initialize. The render entity loop is being skipped.";
            switch (hookContext.entityClassifier().initFailureReason()) {
            case EntityClassifier::InitFailureReason::EntityClassTableUnavailable:
                message = "The client entity-class table is unavailable. Boxes, Skeleton and other entity visuals are being skipped.";
                break;
            case EntityClassifier::InitFailureReason::NoEntityClassesResolved:
                message = "The client entity-class table was found, but no known entity classes could be resolved. Entity visuals are being skipped.";
                break;
            case EntityClassifier::InitFailureReason::PlayerPawnClassUnavailable:
                message = "The C_CSPlayerPawn class is unavailable in the client entity-class table. Player visuals are being skipped.";
                break;
            case EntityClassifier::InitFailureReason::None:
                break;
            }
            SimpleMessageBox{}.showWarning("FunBun - Entity classifier", message);
        }
        originalOnRenderStart(thisptr);
        return;
    }

    entityClassifierRetryAttempts = 0;
    tryInstallCSGOInputHook(hookContext);
    hookContext.clearRenderHookState();
    originalOnRenderStart(thisptr);
    hookContext.make<InWorldPanels>().updateState();
    SoundWatcher<decltype(hookContext)> soundWatcher{hookContext.soundWatcherState(), hookContext};
    soundWatcher.update();
    SoundFeatures{hookContext.soundWatcherState(), hookContext.hooks().viewRenderHook, hookContext}.runOnViewMatrixUpdate();

    // Movement features run from the validated CSGOInput command callbacks.
    // Keep this render callback limited to visual and HUD work.
    hookContext.updateInputState();
    hookContext.make<NoScopeInaccuracyVis>().update();
    hookContext.make<RenderingHookEntityLoop>().run();
    hookContext.make<GlowSceneObjects>().removeUnreferencedObjects();
    hookContext.make<DefusingAlert>().run();
    hookContext.make<KillfeedPreserver>().run();
    hookContext.make<BombStatusPanelManager>().run();
    hookContext.make<InWorldPanels>().hideUnusedPanels();

    UnloadFlag unloadFlag;
    hookContext.make<PanoramaGUI>().run(unloadFlag);
    hookContext.config().update();
    hookContext.config().performFileOperation();

    if (unloadFlag) {
        unload(hookContext);
        HookContext<GlobalContext>::destroyGlobalContext();
    }  
}

LINUX_ONLY([[gnu::aligned(8)]]) std::uint64_t PlayerPawn_sceneObjectUpdater(cs2::C_CSPlayerPawn* playerPawn, void* unknown, bool unknownBool) noexcept
{
    HookContext<GlobalContext> hookContext;
    const auto originalReturnValue = hookContext.featuresStates().visualFeaturesStates.modelGlowState.originalPlayerPawnSceneObjectUpdater(playerPawn, unknown, unknownBool);

    auto&& playerPawn_ = hookContext.make<PlayerPawn>(playerPawn);
    if (auto&& previewPlayer = playerPawn_.template cast<PreviewPlayer>(); !previewPlayer)
        hookContext.make<ModelGlow>().updateInSceneObjectUpdater()(PlayerModelGlow{hookContext}, playerPawn_, EntityTypeInfo{});
    else
        hookContext.make<PlayerModelGlowPreview>().applyPreviewPlayerModelGlow(previewPlayer);

    return originalReturnValue;
}

LINUX_ONLY([[gnu::aligned(8)]]) std::uint64_t Weapon_sceneObjectUpdater(cs2::C_CSWeaponBase* weapon, void* unknown, bool unknownBool) noexcept
{
    HookContext<GlobalContext> hookContext;
    const auto originalReturnValue = hookContext.featuresStates().visualFeaturesStates.modelGlowState.originalWeaponSceneObjectUpdater(weapon, unknown, unknownBool);
    if (auto&& c4 = hookContext.make<BaseWeapon>(weapon).template cast<C4>())
        hookContext.make<ModelGlow>().updateInSceneObjectUpdater()(DroppedBombModelGlow{hookContext}, c4.baseWeapon(), EntityTypeInfo{});
    else
        hookContext.make<ModelGlow>().updateInSceneObjectUpdater()(WeaponModelGlow{hookContext}, hookContext.make<BaseWeapon>(weapon), hookContext.make<BaseWeapon>(weapon).baseEntity().classify());
    return originalReturnValue;
}

float ClientModeHook_getViewmodelFov(cs2::ClientModeCSNormal* clientMode) noexcept
{
    HookContext<GlobalContext> hookContext;
    const auto originalFov = hookContext.hooks().originalGetViewmodelFov(clientMode);
    if (auto&& viewmodelMod = hookContext.template make<ViewmodelMod>(); viewmodelMod.shouldModifyViewmodelFov())
        return viewmodelMod.viewmodelFov();
    return originalFov;
}
