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
    GlobalContext::initializeInstance();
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
}

#endif
