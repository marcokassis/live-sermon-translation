#pragma once

#include "config.hpp"
#include "http_server.hpp"
#include "session.hpp"

#include <filesystem>
#include <memory>

namespace lst {

class App {
public:
    App(AppConfig config, std::filesystem::path config_path);
    void run();

private:
    HttpResponse handle_request(const HttpRequest& request);

    AppConfig config_;
    std::filesystem::path config_path_;
    std::unique_ptr<SessionManager> session_;
    std::unique_ptr<HttpServer> server_;
};

}  // namespace lst
