// server.h - Tiny cross-platform HTTP server (POSIX sockets / Winsock).
#pragma once

#include <functional>
#include <map>
#include <string>
#include <vector>

namespace tbye {

struct HttpRequest {
    std::string method;
    std::string path;
    std::string query;
    std::string body;
    std::map<std::string, std::string> headers;
};

struct HttpResponse {
    int status = 200;
    std::string contentType = "text/plain";
    std::string body;
};

using Handler = std::function<HttpResponse(const HttpRequest&)>;

class HttpServer {
public:
    explicit HttpServer(int port);
    ~HttpServer();

    void route(const std::string& method, const std::string& path, Handler handler);
    void staticDir(const std::string& urlPrefix, const std::string& diskDir);
    void run();

    static std::string urlDecode(const std::string& s);

private:
    int port_;
    int listenFd_;
    bool wsaInitialized_ = false;

    struct StaticMount { std::string urlPrefix; std::string diskDir; };
    std::vector<StaticMount> mounts_;
    std::map<std::string, Handler> routes_;

    HttpResponse dispatch(const HttpRequest& req);
    HttpResponse serveFile(const std::string& diskPath);
    static HttpRequest parseRequest(const std::string& raw);
    static std::string buildResponse(const HttpResponse& res);

#ifdef _WIN32
    void initWinsock();
#endif
};

} // namespace tbye
