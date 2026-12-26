#include <exception>

#include <fmt/base.h>

#ifdef TRACY_ENABLE
#include <tracy/Tracy.hpp>
#endif

#include "sk_engine_export.h"
#include "skylabs/engine/engine.hpp"

extern "C" SK_ENGINE_EXPORT int SkMain(int /*argc*/, char* /*argv*/[]) {
#ifdef TRACY_ENABLE
    tracy::StartupProfiler();
#endif

    try {
        sk::Engine engine;
        engine.Run();
    } catch (const std::exception& e) {
        fmt::println("{}", e.what());
        return 1;
    }

#ifdef TRACY_ENABLE
    tracy::ShutdownProfiler();
#endif

    return 0;
}
