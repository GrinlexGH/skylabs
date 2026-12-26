#include "skylabs/engine/sdl/context.hpp"

#include <mutex>
#include <stdexcept>
#include <utility>

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_log.h>

#include "sk_project_info.hpp"

namespace sk::sdl {
Context::Context(const SDL_InitFlags flags) {
    static std::once_flag metaFlag;
    std::call_once(metaFlag, [] {
        SDL_SetLogPriority(SDL_LOG_CATEGORY_APPLICATION, SDL_LOG_PRIORITY_TRACE);

        SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_NAME_STRING, sk::project_info::kName);
        SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_VERSION_STRING, sk::project_info::kVersion);
        SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_CREATOR_STRING, sk::project_info::kCompany);
        SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_COPYRIGHT_STRING, sk::project_info::kCopyright);
        SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_URL_STRING, sk::project_info::kHomepage);
        SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_TYPE_STRING, "game");

        SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft");
    });

    if (!SDL_InitSubSystem(flags)) {
        throw std::runtime_error(SDL_GetError());
    }

    m_flags = flags;
}

Context::Context(Context&& other) noexcept : m_flags(std::exchange(other.m_flags, 0)) { }

Context& Context::operator=(Context&& rhs) noexcept {
    if (this != &rhs) {
        Cleanup();
        m_flags = std::exchange(rhs.m_flags, 0);
    }
    return *this;
}

Context::~Context() { Cleanup(); }

void Context::Cleanup() {
    if (m_flags) {
        SDL_QuitSubSystem(m_flags);
        m_flags = 0;
    }
}
}
