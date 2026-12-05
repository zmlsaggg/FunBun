#include "Utils/ManuallyDestructible.h"
#include "Platform/Macros/IsPlatform.h"

#include "GlobalContext/GlobalContext.h"
#include "MemoryAllocation/MemoryAllocatorBaseImpl.h"

constinit ManuallyDestructible<GlobalContext> GlobalContext::globalContext;

#include "EntryPoints/EntryPoints.h"

#if IS_WIN64()
#include "BuildConfig.h"
#include "MemoryPatterns/Windows/WindowsPatterns.h"
#include "Platform/Windows/WindowsPlatformApiImpl.h"

#include <Windows.h>

void operator delete(void*, std::size_t) noexcept
{
    // for 'placement new' to work
}

namespace {

DWORD WINAPI initializeGlobalContextThread(void*) noexcept
{
    // GlobalContext performs module discovery and installs the SDL bootstrap
    // hook. Never do that while the Windows loader lock is held by DllMain.
    // Retry briefly because an injector may attach while CS2 is still loading
    // its client, Panorama, or SDL modules. The worker never blocks LoadLibrary.
    constexpr unsigned int maxAttempts = 300;
    for (unsigned int attempt = 0; attempt < maxAttempts; ++attempt) {
        GlobalContext::initializeInstance();
        if (GlobalContext::isInitialized()) {
            // Diagnostic isolation: stop after PartialGlobalContext construction.
            // Do not scan module signatures, publish the complete context, or
            // install the SDL event hook in this build. This separates loader /
            // module-discovery startup from every later initialization stage.
            return 0;
        }
        Sleep(100);
    }
    return 0;
}

} // namespace

extern "C" BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) noexcept
{
    if (reason == DLL_PROCESS_ATTACH) {
        (void)DisableThreadLibraryCalls(instance);

        // Keep DllMain minimal. The worker starts after the loader has released
        // its lock, so module enumeration and hook setup cannot block LoadLibrary.
        const auto thread = CreateThread(nullptr, 0, &initializeGlobalContextThread, nullptr, 0, nullptr);
        if (!thread)
            return FALSE;

        (void)CloseHandle(thread);
    }
    return TRUE;
}

#elif IS_LINUX()

#include "MemoryPatterns/Linux/LinuxPatterns.h"
#include "Platform/Linux/LinuxPlatformApiImpl.h"

void __attribute__((constructor)) DllEntryPoint()
{
    GlobalContext::initializeInstance();
    if (GlobalContext::isInitialized())
        GlobalContext::instance().preparePatternSearchResults();
}

#endif
