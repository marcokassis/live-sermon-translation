#include "app.hpp"
#include "config.hpp"

#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    try {
        std::string config_path = "config/app.config.json";
        int port_override = -1;
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--config" && i + 1 < argc) {
                config_path = argv[++i];
            } else if (arg == "--port" && i + 1 < argc) {
                port_override = std::stoi(argv[++i]);
            }
        }

        lst::AppConfig config = lst::load_config(config_path);
        if (port_override > 0) {
            config.http.port = port_override;
        }
        lst::App app(std::move(config), config_path);
        app.run();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "fatal: " << error.what() << "\n";
        return 1;
    }
}
