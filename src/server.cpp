// server.cpp
#include "server.h"

#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  using socklen_t_ = int;
  using ssize_t_ = int;
  #define CLOSESOCK(s) closesocket(s)
#else
  #include <arpa/inet.h>
  #include <netinet/in.h>
  #include <sys/socket.h>
  #include <unistd.h>
  using socklen_t_ = socklen_t;
  using ssize_t_ = ssize_t;
  #define CLOSESOCK(s) ::close(s)
#endif

namespace tbye {

namespace {
std::string statusText(int code) {
    switch (code) {
        case 200: return "OK";
        case 201: return "Created";
        case 204: return "No Content";
        case 400: return "Bad Request";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 500: return "Internal Server Error";
        default:  return "OK";
    }
}

std::string mimeFor(const std::string& path) {
    auto endsWith = [&](const char* s){
        size_t n = std::strlen(s);
        return path.size() >= n && path.compare(path.size()-n, n, s) == 0;
    };
    if (endsWith(".html")) return "text/html; charset=utf-8";
    if (endsWith(".css"))  return "text/css; charset=utf-8";
    if (endsWith(".js"))   return "application/javascript; charset=utf-8";
    if (endsWith(".json")) return "application/json";
    if (endsWith(".svg"))  return "image/svg+xml";
    if (endsWith(".png"))  return "image/png";
    if (endsWith(".ico"))  return "image/x-icon";
    return "application/octet-stream";
}
} // namespace

HttpServer::HttpServer(int port) : port_(port), listenFd_(-1) {
#ifdef _WIN32
    initWinsock();
#endif
    listenFd_ = static_cast<int>(::socket(AF_INET, SOCK_STREAM, 0));
    if (listenFd_ < 0) throw std::runtime_error("Failed to create socket");

    int yes = 1;
    ::setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR,
                 reinterpret_cast<const char*>(&yes), sizeof(yes));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port_));
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (::bind(listenFd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0)
        throw std::runtime_error("Bind failed on port " + std::to_string(port_));
    if (::listen(listenFd_, 16) < 0)
        throw std::runtime_error("Listen failed");
}

HttpServer::~HttpServer() {
    if (listenFd_ >= 0) CLOSESOCK(listenFd_);
#ifdef _WIN32
    if (wsaInitialized_) WSACleanup();
#endif
}

#ifdef _WIN32
void HttpServer::initWinsock() {
    WSADATA d;
    if (WSAStartup(MAKEWORD(2,2), &d) != 0)
        throw std::runtime_error("WSAStartup failed");
    wsaInitialized_ = true;
}
#endif

void HttpServer::route(const std::string& method, const std::string& path, Handler h) {
    routes_[method + " " + path] = std::move(h);
}

void HttpServer::staticDir(const std::string& urlPrefix, const std::string& diskDir) {
    mounts_.push_back({urlPrefix, diskDir});
}

std::string HttpServer::urlDecode(const std::string& s) {
    std::string out; out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size()) {
            char hex[3] = { s[i+1], s[i+2], 0 };
            out.push_back(static_cast<char>(std::strtol(hex, nullptr, 16)));
            i += 2;
        } else if (s[i] == '+') {
            out.push_back(' ');
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

HttpRequest HttpServer::parseRequest(const std::string& raw) {
    HttpRequest req;
    auto headerEnd = raw.find("\r\n\r\n");
    std::string headPart = (headerEnd == std::string::npos) ? raw : raw.substr(0, headerEnd);
    req.body = (headerEnd == std::string::npos) ? "" : raw.substr(headerEnd + 4);

    std::istringstream hs(headPart);
    std::string line;
    if (std::getline(hs, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream ls(line);
        std::string fullPath;
        ls >> req.method >> fullPath;
        auto qpos = fullPath.find('?');
        if (qpos == std::string::npos) {
            req.path = fullPath;
        } else {
            req.path = fullPath.substr(0, qpos);
            req.query = fullPath.substr(qpos + 1);
        }
    }
    while (std::getline(hs, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) break;
        auto colon = line.find(':');
        if (colon == std::string::npos) continue;
        std::string k = line.substr(0, colon);
        std::string v = line.substr(colon + 1);
        while (!v.empty() && (v.front() == ' ' || v.front() == '\t')) v.erase(v.begin());
        req.headers[k] = v;
    }
    return req;
}

std::string HttpServer::buildResponse(const HttpResponse& res) {
    std::ostringstream oss;
    oss << "HTTP/1.1 " << res.status << " " << statusText(res.status) << "\r\n";
    oss << "Content-Type: " << res.contentType << "\r\n";
    oss << "Content-Length: " << res.body.size() << "\r\n";
    oss << "Access-Control-Allow-Origin: *\r\n";
    oss << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n";
    oss << "Access-Control-Allow-Headers: Content-Type\r\n";
    oss << "Cache-Control: no-store\r\n";
    oss << "Connection: close\r\n";
    oss << "\r\n";
    oss << res.body;
    return oss.str();
}

HttpResponse HttpServer::serveFile(const std::string& diskPath) {
    std::ifstream f(diskPath, std::ios::binary);
    if (!f) {
        return {404, "text/plain", "Not Found: " + diskPath};
    }
    std::ostringstream ss;
    ss << f.rdbuf();
    HttpResponse r;
    r.status = 200;
    r.contentType = mimeFor(diskPath);
    r.body = ss.str();
    return r;
}

HttpResponse HttpServer::dispatch(const HttpRequest& req) {
    if (req.method == "OPTIONS") {
        return {204, "text/plain", ""};
    }

    auto key = req.method + " " + req.path;
    auto it = routes_.find(key);
    if (it != routes_.end()) {
        try {
            return it->second(req);
        } catch (const std::exception& e) {
            return {500, "text/plain", std::string("Server error: ") + e.what()};
        }
    }

    // Static mounts
    for (const auto& m : mounts_) {
        if (req.path.compare(0, m.urlPrefix.size(), m.urlPrefix) == 0) {
            std::string sub = req.path.substr(m.urlPrefix.size());
            if (sub.empty() || sub == "/") sub = "/index.html";
            if (sub.find("..") != std::string::npos) return {400, "text/plain", "Bad path"};
            std::string disk = m.diskDir + sub;
            return serveFile(disk);
        }
    }

    if (req.path == "/") return serveFile("frontend/index.html");

    return {404, "text/plain", "Not Found"};
}

void HttpServer::run() {
    std::cout << "Listening on http://localhost:" << port_ << std::endl;
    while (true) {
        sockaddr_in cli{};
        socklen_t_ clilen = sizeof(cli);
        int conn = static_cast<int>(::accept(listenFd_, reinterpret_cast<sockaddr*>(&cli), &clilen));
        if (conn < 0) continue;

        std::string buf;
        char tmp[4096];
        ssize_t_ got = 0;
        // Read until we have headers
        while (true) {
            got = ::recv(conn, tmp, sizeof(tmp), 0);
            if (got <= 0) break;
            buf.append(tmp, tmp + got);
            if (buf.find("\r\n\r\n") != std::string::npos) break;
            if (buf.size() > 1 << 20) break; // 1 MiB cap on headers
        }

        // If POST, ensure we got the entire body via Content-Length
        if (!buf.empty()) {
            auto headerEnd = buf.find("\r\n\r\n");
            if (headerEnd != std::string::npos) {
                // find Content-Length (case-insensitive)
                std::string head = buf.substr(0, headerEnd);
                std::string lower; lower.reserve(head.size());
                for (char c : head) lower.push_back(static_cast<char>(::tolower(c)));
                auto p = lower.find("content-length:");
                if (p != std::string::npos) {
                    auto eol = lower.find("\r\n", p);
                    std::string cl = lower.substr(p + 15, eol - p - 15);
                    long need = std::strtol(cl.c_str(), nullptr, 10);
                    long have = static_cast<long>(buf.size() - headerEnd - 4);
                    while (have < need) {
                        got = ::recv(conn, tmp, sizeof(tmp), 0);
                        if (got <= 0) break;
                        buf.append(tmp, tmp + got);
                        have += got;
                    }
                }
            }
        }

        HttpRequest req = parseRequest(buf);
        HttpResponse res;
        {
            // (single-threaded)
            res = dispatch(req);
        }
        std::string out = buildResponse(res);
        ::send(conn, out.data(), static_cast<int>(out.size()), 0);
        CLOSESOCK(conn);
    }
}

} // namespace tbye
