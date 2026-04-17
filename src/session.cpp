#include "session.hpp"

#include <chrono>

namespace lst {

SessionManager::SessionManager(AppConfig config, Glossary glossary)
    : config_(std::move(config)),
      glossary_(std::move(glossary)),
      transcriber_(make_transcriber(config_)),
      translator_(make_translator(config_.translation)) {}

SessionManager::~SessionManager() {
    stop();
}

void SessionManager::start() {
    std::scoped_lock lock(mutex_);
    if (running_) {
        return;
    }
    stop_requested_ = false;
    running_ = true;
    transcriber_->start();
    worker_ = std::thread(&SessionManager::worker_loop, this);
}

void SessionManager::stop() {
    {
        std::scoped_lock lock(mutex_);
        if (!running_) {
            return;
        }
        stop_requested_ = true;
        running_ = false;
        transcriber_->stop();
    }
    if (worker_.joinable()) {
        worker_.join();
    }
}

void SessionManager::update_session_config(const SessionConfig& config) {
    std::scoped_lock lock(mutex_);
    config_.session = config;
}

void SessionManager::submit_demo_phrase(const std::string& phrase) {
    transcriber_->push_demo_phrase(phrase);
}

CaptionSnapshot SessionManager::snapshot() const {
    std::scoped_lock lock(mutex_);
    return CaptionSnapshot{
        .running = running_,
        .source_language = config_.session.source_language,
        .target_language = config_.session.target_language,
        .mode = config_.session.mode,
        .transcription_backend = transcriber_->backend_name(),
        .translation_backend = translator_->backend_name(),
        .latest_transcript = latest_transcript_,
        .latest_translation = latest_translation_,
        .projection_lines = projection_lines_,
    };
}

const AppConfig& SessionManager::config() const {
    return config_;
}

void SessionManager::worker_loop() {
    while (true) {
        {
            std::scoped_lock lock(mutex_);
            if (stop_requested_) {
                return;
            }
        }

        auto phrase = transcriber_->next_phrase();
        if (!phrase) {
            std::this_thread::sleep_for(std::chrono::milliseconds(150));
            continue;
        }

        CaptionSnapshot view = snapshot();
        TranslationRequest request{
            .text = *phrase,
            .source_language = view.source_language,
            .target_language = view.target_language,
        };
        std::string translated = translator_->translate(request, glossary_);

        std::scoped_lock lock(mutex_);
        latest_transcript_ = *phrase;
        latest_translation_ = translated;
        projection_lines_.push_back(translated);
        if (projection_lines_.size() > 6) {
            projection_lines_.erase(projection_lines_.begin());
        }
    }
}

}  // namespace lst
