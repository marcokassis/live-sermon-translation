#pragma once

#include "json.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace lst {

struct HttpConfig {
    std::string host = "127.0.0.1";
    int port = 8080;
};

struct SessionConfig {
    std::string source_language = "ar";
    std::string target_language = "en";
    std::string mode = "fast";
    std::string microphone = "default";
};

struct WhisperConfig {
    std::string executable_path;
    std::string model_path;
    bool prefer_gpu = true;
};

struct TranslationConfig {
    std::string backend = "demo";
    std::string model_path;
};

struct AppConfig {
    HttpConfig http;
    SessionConfig session;
    WhisperConfig whisper;
    TranslationConfig translation;
    std::vector<std::string> glossary_paths;
    bool demo_mode = true;
};

AppConfig default_config();
AppConfig load_config(const std::filesystem::path& path);
void save_config(const AppConfig& config, const std::filesystem::path& path);
json::Value to_json(const AppConfig& config);

}  // namespace lst
