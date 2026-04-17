#pragma once

#include "config.hpp"
#include "glossary.hpp"
#include "translation.hpp"
#include "transcription.hpp"

#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace lst {

struct CaptionSnapshot {
    bool running = false;
    std::string source_language;
    std::string target_language;
    std::string mode;
    std::string transcription_backend;
    std::string translation_backend;
    std::string latest_transcript;
    std::string latest_translation;
    std::vector<std::string> projection_lines;
};

class SessionManager {
public:
    SessionManager(AppConfig config, Glossary glossary);
    ~SessionManager();

    void start();
    void stop();
    void update_session_config(const SessionConfig& config);
    void submit_demo_phrase(const std::string& phrase);
    CaptionSnapshot snapshot() const;
    const AppConfig& config() const;

private:
    void worker_loop();

    AppConfig config_;
    Glossary glossary_;
    std::unique_ptr<Transcriber> transcriber_;
    std::unique_ptr<Translator> translator_;
    mutable std::mutex mutex_;
    bool stop_requested_ = false;
    bool running_ = false;
    std::thread worker_;
    std::string latest_transcript_;
    std::string latest_translation_;
    std::vector<std::string> projection_lines_;
};

}  // namespace lst
