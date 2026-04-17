#include "config.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace lst {

namespace {

std::string read_text(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("failed to open config: " + path.string());
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

std::string string_field(const json::Value::Object& object, const std::string& key, const std::string& fallback) {
    auto it = object.find(key);
    if (it == object.end() || !it->second.is_string()) {
        return fallback;
    }
    return it->second.as_string();
}

bool bool_field(const json::Value::Object& object, const std::string& key, bool fallback) {
    auto it = object.find(key);
    if (it == object.end() || !it->second.is_bool()) {
        return fallback;
    }
    return it->second.as_bool();
}

int int_field(const json::Value::Object& object, const std::string& key, int fallback) {
    auto it = object.find(key);
    if (it == object.end() || !it->second.is_number()) {
        return fallback;
    }
    return static_cast<int>(it->second.as_number());
}

}  // namespace

AppConfig default_config() {
    return AppConfig{};
}

AppConfig load_config(const std::filesystem::path& path) {
    AppConfig config = default_config();
    if (!std::filesystem::exists(path)) {
        return config;
    }

    json::Value root = json::parse(read_text(path));
    if (!root.is_object()) {
        throw std::runtime_error("config root must be a JSON object");
    }

    const auto& object = root.as_object();

    if (const json::Value* http = root.find("http"); http && http->is_object()) {
        config.http.host = string_field(http->as_object(), "host", config.http.host);
        config.http.port = int_field(http->as_object(), "port", config.http.port);
    }

    if (const json::Value* session = root.find("session"); session && session->is_object()) {
        config.session.source_language = string_field(session->as_object(), "source_language", config.session.source_language);
        config.session.target_language = string_field(session->as_object(), "target_language", config.session.target_language);
        config.session.mode = string_field(session->as_object(), "mode", config.session.mode);
        config.session.microphone = string_field(session->as_object(), "microphone", config.session.microphone);
    }

    if (const json::Value* whisper = root.find("whisper"); whisper && whisper->is_object()) {
        config.whisper.executable_path = string_field(whisper->as_object(), "executable_path", config.whisper.executable_path);
        config.whisper.model_path = string_field(whisper->as_object(), "model_path", config.whisper.model_path);
        config.whisper.prefer_gpu = bool_field(whisper->as_object(), "prefer_gpu", config.whisper.prefer_gpu);
    }

    if (const json::Value* translation = root.find("translation"); translation && translation->is_object()) {
        config.translation.backend = string_field(translation->as_object(), "backend", config.translation.backend);
        config.translation.model_path = string_field(translation->as_object(), "model_path", config.translation.model_path);
    }

    if (const json::Value* glossary = root.find("glossary_paths"); glossary && glossary->is_array()) {
        config.glossary_paths.clear();
        for (const auto& item : glossary->as_array()) {
            if (item.is_string()) {
                config.glossary_paths.push_back(item.as_string());
            }
        }
    }

    config.demo_mode = bool_field(object, "demo_mode", config.demo_mode);
    return config;
}

void save_config(const AppConfig& config, const std::filesystem::path& path) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("failed to write config: " + path.string());
    }
    output << to_json(config).stringify(0) << "\n";
}

json::Value to_json(const AppConfig& config) {
    json::Value::Object root;
    root["demo_mode"] = config.demo_mode;
    root["http"] = json::Value::Object{
        {"host", config.http.host},
        {"port", config.http.port},
    };
    root["session"] = json::Value::Object{
        {"source_language", config.session.source_language},
        {"target_language", config.session.target_language},
        {"mode", config.session.mode},
        {"microphone", config.session.microphone},
    };
    root["whisper"] = json::Value::Object{
        {"executable_path", config.whisper.executable_path},
        {"model_path", config.whisper.model_path},
        {"prefer_gpu", config.whisper.prefer_gpu},
    };
    root["translation"] = json::Value::Object{
        {"backend", config.translation.backend},
        {"model_path", config.translation.model_path},
    };

    json::Value::Array glossary;
    for (const auto& path : config.glossary_paths) {
        glossary.emplace_back(path);
    }
    root["glossary_paths"] = glossary;

    return root;
}

}  // namespace lst
