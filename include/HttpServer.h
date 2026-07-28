#pragma once

#include <string>
#include <functional>
#include <map>

// A request handler receives the URL path and parsed query params,
// and returns the response body (the server always sends it as JSON).
using RouteHandler = std::function<std::string(const std::string& path,
                                                const std::map<std::string, std::string>& params)>;

// A minimal, dependency-free HTTP/1.1 server built directly on POSIX
// sockets. Handles one GET request per connection, in its own thread,
// so multiple clients can be served concurrently. Not meant to replace
// a production HTTP stack (no keep-alive, no chunked encoding, no TLS) —
// it exists to expose SearchEngine over HTTP without pulling in a
// third-party library.
class HttpServer {
public:
    explicit HttpServer(int port);

    // Sets the single handler used for every request. The handler itself
    // is expected to route on `path` internally.
    void setHandler(RouteHandler handler);

    // Binds, listens, and blocks forever accepting connections
    // (each handled on its own detached thread). Returns false if the
    // socket could not be bound.
    bool run();

private:
    int port_;
    RouteHandler handler_;

    void handleConnection(int clientSocket);
    static std::map<std::string, std::string> parseQueryString(const std::string& query);
    static std::string urlDecode(const std::string& s);
};
