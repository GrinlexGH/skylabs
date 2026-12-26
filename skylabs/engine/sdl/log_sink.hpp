#pragma once
#include <string>

#include "skylabs/engine/logging.hpp"

namespace sk::sdl {
class LogSink final : public log::ISink {
public:
    ~LogSink() override = default;

    void Write(log::Category category, log::Level level, const std::string& message) override;
};
}
