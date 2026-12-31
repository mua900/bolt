#ifndef PLATFORM_HPP
#define PLATFORM_HPP

#include "util/common.hpp"
#include <SDL3/SDL_platform_defines.h>

namespace bolt
{
    #if SDL_PLATFORM_WINDOWS
        struct IDXGIAdapter3;
    #elif SDL_PLATFORM_LINUX
        // @todo
    #elif SDL_PLATFORM_MACOS
        // @todo
    #elif SDL_PLATFORM_ANDROID
    	// @todo
    #elif SDL_PLATFORM_EMSCRIPTEN
        // @todo
    #else
        #error Platform not recognized
    #endif

    struct PlatformContext
    {
    #if SDL_PLATFORM_WINDOWS
        IDXGIAdapter3 *dxgi_adapter3 = nullptr;
    #elif SDL_PLATFORM_LINUX
        // @todo
    #elif SDL_PLATFORM_MACOS
        // @todo
    #elif SDL_PLATFORM_ANDROID
        // @todo
    #elif SDL_PLATFORM_EMSCRIPTEN
        // @todo
    #endif
    };

    struct VideoMemoryInfo
    {
        size_t budget = 0;
        size_t usage = 0;
    };

    bool init_platform_context(PlatformContext* platform);
    void cleanup_platform_context(PlatformContext* platform);

    // @todo figure out a way to get that info in other platforms
    // only works on windows using dxgi, no-op everywhere else
    // returns wheter it got the info or not
    bool get_process_video_memory_info(PlatformContext* platform, VideoMemoryInfo* info);
} // namespace

#endif // PLATFORM_HPP
