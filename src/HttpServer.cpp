#include "HttpServer.h"

#include <iostream>
#include <sstream>
#include <cstring>
#include <thread>

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

HttpServer::HttpServer(int port) : port_(port) {}

void HttpServer::setHandler(RouteHandler handler) {
    handler_ = std::move(handler);
}

std::string HttpServer::urlDecode(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size()) {
            int value = 0;
            std::istringstream hex(s.substr(i + 1, 2));
            if (hex >> std::hex >> value) {
                out += static_cast<char>(value);
                i += 2;
            } else {
                out += s[i];
            }
        } else if (s[i] == '+') {
            out += ' ';
        } else {
            out += s[i];
        }
    }
    return out;
}

std::map<std::string, std::string> HttpServer::parseQueryString(const std::string& query) {
    std::map<std::string, std::string> params;
    std::istringstream stream(query);
    std::string pair;
    while (std::getline(stream, pair, '&')) {
        auto eq = pair.find('=');
        if (eq == std::string::npos) continue;
        std::string key = urlDecode(pair.substr(0, eq));
        std::string value = urlDecode(pair.substr(eq + 1));
        params[key] = value;
    }
    return params;
}

void HttpServer::handleConnection(int clientSocket) {
    char buffer[8192] = {0};
    ssize_t bytesRead = read(clientSocket, buffer, sizeof(buffer) - 1);

    std::string responseBody = R"({"error":"bad request"})";
    int statusCode = 400;

    if (bytesRead > 0) {
        std::string request(buffer);
        std::istringstream requestStream(request);
        std::string method, target, httpVersion;
        requestStream >> method >> target >> httpVersion;

        if (method == "GET" && !target.empty()) {
            std::string path = target;
            std::string query;
            auto qPos = target.find('?');
            if (qPos != std::string::npos) {
                path = target.substr(0, qPos);
                query = target.substr(qPos + 1);
            }

            auto params = parseQueryString(query);

            if (handler_) {
                try {
                    responseBody = handler_(path, params);
                    statusCode = 200;
                } catch (const std::exception& e) {
                    responseBody = std::string(R"({"error":")") + e.what() + "\"}";
                    statusCode = 500;
                }
            } else {
                responseBody = R"({"error":"no handler configured"})";
                statusCode = 500;
            }
        } else {
            responseBody = R"({"error":"only GET is supported"})";
            statusCode = 405;
        }
    }

    const char* statusText = (statusCode == 200) ? "OK"
                            : (statusCode == 400) ? "Bad Request"
                            : (statusCode == 405) ? "Method Not Allowed"
                            : "Internal Server Error";

    std::ostringstream response;
    response << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n"
             << "Content-Type: application/json\r\n"
             << "Access-Control-Allow-Origin: *\r\n"
             << "Content-Length: " << responseBody.size() << "\r\n"
             << "Connection: close\r\n"
             << "\r\n"
             << responseBody;

    std::string responseStr = response.str();
    ssize_t written = write(clientSocket, responseStr.c_str(), responseStr.size());
    (void)written; // best-effort write; nothing more we can do if the client disconnected mid-response
    close(clientSocket);
}

bool HttpServer::run() {
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        std::cerr << "Failed to create socket.\n";
        return false;
    }

    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(static_cast<uint16_t>(port_));

    if (bind(serverSocket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        std::cerr << "Failed to bind to port " << port_ << ".\n";
        close(serverSocket);
        return false;
    }

    if (listen(serverSocket, 32) < 0) {
        std::cerr << "Failed to listen on port " << port_ << ".\n";
        close(serverSocket);
        return false;
    }

    std::cout << "HttpServer listening on port " << port_ << "...\n";

    while (true) {
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);
        int clientSocket = accept(serverSocket, reinterpret_cast<sockaddr*>(&clientAddr), &clientLen);
        if (clientSocket < 0) continue;

        // One detached thread per connection — fine for a portfolio-scale demo;
        // a production server would use a thread pool or async I/O instead.
        std::thread(&HttpServer::handleConnection, this, clientSocket).detach();
    }

    close(serverSocket); // unreachable in the current infinite loop, kept for completeness
    return true;
}
