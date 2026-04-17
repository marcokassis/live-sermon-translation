#include "app.hpp"

#include "json.hpp"
#include "web_assets.hpp"

#include <filesystem>

namespace lst {

namespace {

std::string json_response(const json::Value& value) {
    return value.stringify(0);
}

SessionConfig config_from_request(const HttpRequest& request, const SessionConfig& fallback) {
    SessionConfig session = fallback;
    json::Value root = json::parse(request.body);
    if (!root.is_object()) {
        return session;
    }
    const auto& object = root.as_object();
    if (auto it = object.find("source_language"); it != object.end() && it->second.is_string()) {
        session.source_language = it->second.as_string();
    }
    if (auto it = object.find("target_language"); it != object.end() && it->second.is_string()) {
        session.target_language = it->second.as_string();
    }
    if (auto it = object.find("mode"); it != object.end() && it->second.is_string()) {
        session.mode = it->second.as_string();
    }
    if (auto it = object.find("microphone"); it != object.end() && it->second.is_string()) {
        session.microphone = it->second.as_string();
    }
    return session;
}

json::Value snapshot_to_json(const CaptionSnapshot& snapshot, const std::string& microphone) {
    json::Value::Array lines;
    for (const auto& line : snapshot.projection_lines) {
        lines.emplace_back(line);
    }
    return json::Value::Object{
        {"running", snapshot.running},
        {"source_language", snapshot.source_language},
        {"target_language", snapshot.target_language},
        {"mode", snapshot.mode},
        {"microphone", microphone},
        {"transcription_backend", snapshot.transcription_backend},
        {"translation_backend", snapshot.translation_backend},
        {"latest_transcript", snapshot.latest_transcript},
        {"latest_translation", snapshot.latest_translation},
        {"projection_lines", lines},
    };
}

}  // namespace

App::App(AppConfig config, std::filesystem::path config_path)
    : config_(std::move(config)),
      config_path_(std::move(config_path)) {
    Glossary glossary;
    for (const auto& path : config_.glossary_paths) {
        if (std::filesystem::exists(path)) {
            glossary.load_file(path);
        }
    }
    session_ = std::make_unique<SessionManager>(config_, std::move(glossary));
}

void App::run() {
    server_ = std::make_unique<HttpServer>(
        config_.http.host,
        config_.http.port,
        [this](const HttpRequest& request) { return handle_request(request); });
    server_->run();
}

HttpResponse App::handle_request(const HttpRequest& request) {
    if (request.method == "GET" && request.path == "/") {
        return HttpResponse{200, "text/html; charset=utf-8", std::string(web_assets::operator_html())};
    }
    if (request.method == "GET" && request.path == "/projection") {
        return HttpResponse{200, "text/html; charset=utf-8", std::string(web_assets::projection_html())};
    }
    if (request.method == "GET" && request.path == "/api/status") {
        return HttpResponse{
            200,
            "application/json; charset=utf-8",
            json_response(snapshot_to_json(session_->snapshot(), session_->config().session.microphone))
        };
    }
    if (request.method == "POST" && request.path == "/api/start") {
        session_->start();
        return HttpResponse{200, "application/json; charset=utf-8", "{\"ok\":true}"};
    }
    if (request.method == "POST" && request.path == "/api/stop") {
        session_->stop();
        return HttpResponse{200, "application/json; charset=utf-8", "{\"ok\":true}"};
    }
    if (request.method == "POST" && request.path == "/api/settings") {
        session_->update_session_config(config_from_request(request, session_->config().session));
        save_config(session_->config(), config_path_);
        return HttpResponse{200, "application/json; charset=utf-8", "{\"ok\":true}"};
    }
    if (request.method == "POST" && request.path == "/api/demo/phrase") {
        json::Value root = json::parse(request.body);
        if (root.is_object()) {
            auto it = root.as_object().find("text");
            if (it != root.as_object().end() && it->second.is_string()) {
                session_->submit_demo_phrase(it->second.as_string());
            }
        }
        return HttpResponse{200, "application/json; charset=utf-8", "{\"ok\":true}"};
    }
    if (request.path.rfind("/api/", 0) == 0) {
        return HttpResponse{404, "application/json; charset=utf-8", "{\"error\":\"not found\"}"};
    }
    return HttpResponse{404, "text/plain; charset=utf-8", "not found"};
}

}  // namespace lst
