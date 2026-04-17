#include "transcription.hpp"

#include <mutex>

namespace lst {

namespace {

class QueueTranscriber final : public Transcriber {
public:
    explicit QueueTranscriber(std::string backend) : backend_(std::move(backend)) {}

    void start() override {
        running_ = true;
    }

    void stop() override {
        running_ = false;
    }

    void push_demo_phrase(std::string phrase) override {
        std::scoped_lock lock(mutex_);
        phrases_.push(std::move(phrase));
    }

    std::optional<std::string> next_phrase() override {
        std::scoped_lock lock(mutex_);
        if (!running_ || phrases_.empty()) {
            return std::nullopt;
        }
        std::string phrase = std::move(phrases_.front());
        phrases_.pop();
        return phrase;
    }

    std::string backend_name() const override {
        return backend_;
    }

private:
    std::string backend_;
    bool running_ = false;
    std::queue<std::string> phrases_;
    mutable std::mutex mutex_;
};

}  // namespace

std::unique_ptr<Transcriber> make_transcriber(const AppConfig& config) {
    if (!config.whisper.executable_path.empty()) {
        return std::make_unique<QueueTranscriber>("whisper.cpp-adapter");
    }
    return std::make_unique<QueueTranscriber>("demo");
}

}  // namespace lst
