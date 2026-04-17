#include "http_server.hpp"

#include <array>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
using SocketHandle = SOCKET;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using SocketHandle = int;
#endif

namespace lst {

namespace {

void close_socket(SocketHandle socket_fd) {
#ifdef _WIN32
    closesocket(socket_fd);
#else
    close(socket_fd);
#endif
}

std::string reason_phrase(int status) {
    switch (status) {
        case 200: return "OK";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 500: return "Internal Server Error";
        default: return "OK";
    }
}

std::string last_socket_error() {
#ifdef _WIN32
    return std::to_string(WSAGetLastError());
#else
    return std::strerror(errno);
#endif
}

HttpRequest parse_request(const std::string& raw) {
    HttpRequest request;
    std::istringstream stream(raw);
    std::string first_line;
    std::getline(stream, first_line);
    if (!first_line.empty() && first_line.back() == '\r') {
        first_line.pop_back();
    }
    std::istringstream first_line_stream(first_line);
    first_line_stream >> request.method >> request.path;

    auto separator = raw.find("\r\n\r\n");
    if (separator != std::string::npos) {
        request.body = raw.substr(separator + 4);
    }
    return request;
}

std::string serialize_response(const HttpResponse& response) {
    std::ostringstream out;
    out << "HTTP/1.1 " << response.status << ' ' << reason_phrase(response.status) << "\r\n";
    out << "Content-Type: " << response.content_type << "\r\n";
    out << "Content-Length: " << response.body.size() << "\r\n";
    out << "Connection: close\r\n\r\n";
    out << response.body;
    return out.str();
}

}  // namespace

HttpServer::HttpServer(std::string host, int port, HttpHandler handler)
    : host_(std::move(host)), port_(port), handler_(std::move(handler)) {}

HttpServer::~HttpServer() {
    stop();
}

void HttpServer::run() {
#ifdef _WIN32
    WSADATA wsa_data;
    WSAStartup(MAKEWORD(2, 2), &wsa_data);
#endif

    server_fd_ = static_cast<int>(socket(AF_INET, SOCK_STREAM, 0));
    if (server_fd_ < 0) {
        throw std::runtime_error("failed to create socket: " + last_socket_error());
    }

    int reuse = 1;
    setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<uint16_t>(port_));
    address.sin_addr.s_addr = inet_addr(host_.c_str());

    if (bind(server_fd_, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        throw std::runtime_error("failed to bind HTTP socket: " + last_socket_error());
    }
    if (listen(server_fd_, 16) < 0) {
        throw std::runtime_error("failed to listen on HTTP socket: " + last_socket_error());
    }

    running_ = true;
    std::cout << "listening on http://" << host_ << ":" << port_ << "\n";

    while (running_) {
        sockaddr_in client_address{};
        socklen_t client_size = sizeof(client_address);
        SocketHandle client_fd = accept(server_fd_, reinterpret_cast<sockaddr*>(&client_address), &client_size);
        if (client_fd < 0) {
            if (running_) {
                std::cerr << "failed to accept connection\n";
            }
            continue;
        }

        std::array<char, 16384> buffer{};
        int bytes = recv(client_fd, buffer.data(), static_cast<int>(buffer.size()), 0);
        if (bytes > 0) {
            HttpRequest request = parse_request(std::string(buffer.data(), static_cast<std::size_t>(bytes)));
            HttpResponse response;
            try {
                response = handler_(request);
            } catch (const std::exception& error) {
                response.status = 500;
                response.content_type = "application/json; charset=utf-8";
                response.body = "{\"error\":\"" + std::string(error.what()) + "\"}";
            }
            const std::string raw_response = serialize_response(response);
            send(client_fd, raw_response.c_str(), static_cast<int>(raw_response.size()), 0);
        }
        close_socket(client_fd);
    }
}

void HttpServer::stop() {
    running_ = false;
    if (server_fd_ >= 0) {
        close_socket(server_fd_);
        server_fd_ = -1;
    }
#ifdef _WIN32
    WSACleanup();
#endif
}

}  // namespace lst
