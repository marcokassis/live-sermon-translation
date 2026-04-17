#pragma once

#include "config.hpp"

#include <memory>
#include <optional>
#include <queue>
#include <string>

namespace lst {

class Transcriber {
public:
    virtual ~Transcriber() = default;
    virtual void start() = 0;
    virtual void stop() = 0;
    virtual void push_demo_phrase(std::string phrase) = 0;
    virtual std::optional<std::string> next_phrase() = 0;
    virtual std::string backend_name() const = 0;
};

std::unique_ptr<Transcriber> make_transcriber(const AppConfig& config);

}  // namespace lst
