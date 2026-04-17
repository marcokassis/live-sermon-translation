#pragma once

#include <functional>
#include <string>
#include <unordered_map>

namespace lst {

struct HttpRequest {
    std::string method;
    std::string path;
    std::string body;
};

struct HttpResponse {
    int status = 200;
    std::string content_type = "text/plain; charset=utf-8";
    std::string body;
};

using HttpHandler = std::function<HttpResponse(const HttpRequest&)>;

class HttpServer {
public:
    HttpServer(std::string host, int port, HttpHandler handler);
    ~HttpServer();

    void run();
    void stop();

private:
    std::string host_;
    int port_;
    HttpHandler handler_;
    bool running_ = false;
    int server_fd_ = -1;
};

}  // namespace lst
