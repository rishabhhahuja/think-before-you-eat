// main.cpp - Entry point. Wires together the game and HTTP server.
//
//   GET  /api/state          -> current game state JSON
//   POST /api/game-state     -> {"direction":"UP|DOWN|LEFT|RIGHT","tick":true}
//                                advances the game and returns the new state
//   GET  /api/next-move?...  -> ?from=R,C&to=R,C&algo=bfs|dfs|dijkstra|greedy
//   POST /api/cheat-input    -> {"code":"GODMODE"}
//   GET  /api/leaderboard    -> sorted leaderboard
//   POST /api/submit-score   -> {"name":"Naman"}
//   POST /api/reset          -> reset the game
//
// Plus static file serving from ./frontend/.

#include "bfs.h"
#include "dfs.h"
#include "dijkstra.h"
#include "game.h"
#include "greedy.h"
#include "server.h"
#include "strmatch.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

// Tiny JSON helpers ---------------------------------------------------------
std::string jsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 2);
    for (char ch : s) {
        unsigned char c = static_cast<unsigned char>(ch);
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) { char buf[8]; std::snprintf(buf, sizeof(buf), "\\u%04x", c); out += buf; }
                else out.push_back(static_cast<char>(c));
        }
    }
    return out;
}

// Extracts the value of a JSON string field naively. Good enough for our
// well-controlled requests from the JS client.
std::string jsonStringField(const std::string& body, const std::string& key) {
    std::string needle = "\"" + key + "\"";
    auto p = body.find(needle);
    if (p == std::string::npos) return "";
    p = body.find(':', p);
    if (p == std::string::npos) return "";
    p = body.find('"', p);
    if (p == std::string::npos) return "";
    auto end = p + 1;
    std::string out;
    while (end < body.size() && body[end] != '"') {
        if (body[end] == '\\' && end + 1 < body.size()) { out.push_back(body[end+1]); end += 2; }
        else { out.push_back(body[end]); ++end; }
    }
    return out;
}

bool jsonBoolField(const std::string& body, const std::string& key, bool def = false) {
    std::string needle = "\"" + key + "\"";
    auto p = body.find(needle);
    if (p == std::string::npos) return def;
    p = body.find(':', p);
    if (p == std::string::npos) return def;
    auto v = body.substr(p + 1, 8);
    if (v.find("true") != std::string::npos) return true;
    if (v.find("false") != std::string::npos) return false;
    return def;
}

std::string queryParam(const std::string& q, const std::string& key) {
    std::istringstream iss(q);
    std::string token;
    while (std::getline(iss, token, '&')) {
        auto eq = token.find('=');
        if (eq == std::string::npos) continue;
        if (token.substr(0, eq) == key) return token.substr(eq + 1);
    }
    return "";
}

tbye::Direction parseDir(const std::string& s) {
    if (s == "UP")    return tbye::Direction::UP;
    if (s == "DOWN")  return tbye::Direction::DOWN;
    if (s == "LEFT")  return tbye::Direction::LEFT;
    if (s == "RIGHT") return tbye::Direction::RIGHT;
    return tbye::Direction::NONE;
}

const char* dirName(tbye::Direction d) {
    switch (d) {
        case tbye::Direction::UP: return "UP";
        case tbye::Direction::DOWN: return "DOWN";
        case tbye::Direction::LEFT: return "LEFT";
        case tbye::Direction::RIGHT: return "RIGHT";
        default: return "NONE";
    }
}

std::string serializeState(const tbye::Game& game) {
    const auto& s = game.state();
    const auto& maze = game.maze();
    std::ostringstream oss;
    oss << "{";
    oss << "\"score\":"       << s.score << ",";
    oss << "\"lives\":"       << s.lives << ",";
    oss << "\"tick\":"        << s.tick << ",";
    oss << "\"pelletsEaten\":"<< s.pelletsEaten << ",";
    oss << "\"totalPellets\":"<< s.totalPellets << ",";
    oss << "\"gameOver\":"    << (s.gameOver ? "true" : "false") << ",";
    oss << "\"win\":"         << (s.win ? "true" : "false") << ",";
    oss << "\"powerups\":{";
    oss <<   "\"speed\":"      << s.speedTicks << ",";
    oss <<   "\"freeze\":"     << s.freezeTicks << ",";
    oss <<   "\"multiplier\":" << s.multiplierTicks << ",";
    oss <<   "\"godmode\":"    << s.godmodeTicks << ",";
    oss <<   "\"frightened\":" << s.frightenedTicks;
    oss << "},";
    oss << "\"player\":{\"r\":" << maze.row(s.player) << ",\"c\":" << maze.col(s.player)
        << ",\"dir\":\"" << dirName(s.currentDir) << "\"},";
    oss << "\"currentAlgorithm\":\"" << jsonEscape(s.currentAlgorithm) << "\",";

    oss << "\"ghosts\":[";
    for (size_t i = 0; i < s.ghosts.size(); ++i) {
        const auto& g = s.ghosts[i];
        if (i) oss << ",";
        oss << "{";
        oss << "\"id\":" << g.id << ",";
        oss << "\"kind\":\"" << tbye::Game::algorithmFor(g.kind) << "\",";
        oss << "\"r\":" << maze.row(g.cell) << ",\"c\":" << maze.col(g.cell) << ",";
        oss << "\"frightened\":" << (g.frightened && s.frightenedActive ? "true" : "false") << ",";
        oss << "\"path\":[";
        for (size_t j = 0; j < g.lastPath.size(); ++j) {
            if (j) oss << ",";
            oss << "[" << maze.row(g.lastPath[j]) << "," << maze.col(g.lastPath[j]) << "]";
        }
        oss << "],";
        oss << "\"visited\":[";
        for (size_t j = 0; j < g.visitedOrder.size(); ++j) {
            if (j) oss << ",";
            oss << "[" << maze.row(g.visitedOrder[j]) << "," << maze.col(g.visitedOrder[j]) << "]";
        }
        oss << "]";
        oss << "}";
    }
    oss << "],";

    // include the mutable maze (so eaten pellets disappear)
    oss << "\"maze\":\"" << jsonEscape(maze.encodeLayout()) << "\",";
    oss << "\"rows\":" << maze.rows() << ",\"cols\":" << maze.cols();
    oss << "}";
    return oss.str();
}

std::string serializeLeaderboard(const tbye::Game& game) {
    const auto& lb = game.leaderboard();
    std::ostringstream oss;
    oss << "{\"leaderboard\":[";
    for (size_t i = 0; i < lb.size(); ++i) {
        if (i) oss << ",";
        oss << "{\"name\":\"" << jsonEscape(lb[i].name) << "\","
            << "\"score\":" << lb[i].score << ","
            << "\"pellets\":" << lb[i].pelletsEaten << "}";
    }
    oss << "]}";
    return oss.str();
}

} // namespace

int main(int argc, char** argv) {
    int port = 8080;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            port = std::atoi(argv[++i]);
        }
    }

    tbye::Game game;
    tbye::HttpServer server(port);
    server.staticDir("/frontend", "frontend");

    // Index routes -> serve frontend/index.html
    server.route("GET", "/", [](const tbye::HttpRequest&) {
        std::ifstream f("frontend/index.html", std::ios::binary);
        std::ostringstream ss; ss << f.rdbuf();
        tbye::HttpResponse r; r.status = 200; r.contentType = "text/html; charset=utf-8";
        r.body = ss.str();
        if (r.body.empty()) { r.status = 404; r.body = "frontend/index.html not found"; r.contentType="text/plain"; }
        return r;
    });

    server.route("GET", "/api/state", [&](const tbye::HttpRequest&) {
        return tbye::HttpResponse{200, "application/json", serializeState(game)};
    });

    // POST /api/game-state -> body: {"direction":"UP","tick":true}
    server.route("POST", "/api/game-state", [&](const tbye::HttpRequest& req) {
        std::string dirStr = jsonStringField(req.body, "direction");
        bool advance = jsonBoolField(req.body, "tick", true);
        if (!dirStr.empty()) {
            game.setDesiredDirection(parseDir(dirStr));
        }
        if (advance) game.tick();
        return tbye::HttpResponse{200, "application/json", serializeState(game)};
    });

    // GET /api/next-move?from=R,C&to=R,C&algo=bfs
    server.route("GET", "/api/next-move", [&](const tbye::HttpRequest& req) {
        auto fromStr = tbye::HttpServer::urlDecode(queryParam(req.query, "from"));
        auto toStr   = tbye::HttpServer::urlDecode(queryParam(req.query, "to"));
        auto algo    = queryParam(req.query, "algo");
        int fromR=0, fromC=0, toR=0, toC=0;
        std::sscanf(fromStr.c_str(), "%d,%d", &fromR, &fromC);
        std::sscanf(toStr.c_str(),   "%d,%d", &toR,   &toC);
        const auto& maze = game.maze();
        if (!maze.inBounds(fromR,fromC) || !maze.inBounds(toR,toC)) {
            return tbye::HttpResponse{400, "application/json", "{\"error\":\"out of bounds\"}"};
        }
        int src = maze.idx(fromR, fromC);
        int dst = maze.idx(toR,   toC);
        std::vector<int> path;
        std::vector<int> visited;
        std::string algoUsed = "BFS";
        if (algo == "dfs") {
            visited = tbye::dfsExploration(maze, src, 80);
            path = visited.empty() ? std::vector<int>{src} : std::vector<int>{src, visited.front()};
            algoUsed = "DFS";
        } else if (algo == "dijkstra") {
            auto r = tbye::dijkstraShortestPath(maze, src, dst);
            path = r.path;
            visited = r.visitedOrder;
            algoUsed = "Dijkstra";
        } else if (algo == "greedy") {
            int n = tbye::greedyNextStep(maze, src, dst, src);
            path = {src, n};
            visited = {src};
            algoUsed = "Greedy";
        } else {
            auto r = tbye::bfsShortestPath(maze, src, dst);
            path = r.path;
            visited = r.visitedOrder;
            algoUsed = "BFS";
        }
        std::ostringstream oss;
        oss << "{\"algorithm\":\"" << algoUsed << "\",\"path\":[";
        for (size_t i = 0; i < path.size(); ++i) {
            if (i) oss << ",";
            oss << "[" << maze.row(path[i]) << "," << maze.col(path[i]) << "]";
        }
        oss << "],\"visited\":[";
        for (size_t i = 0; i < visited.size(); ++i) {
            if (i) oss << ",";
            oss << "[" << maze.row(visited[i]) << "," << maze.col(visited[i]) << "]";
        }
        std::string nextMove = "NONE";
        if (path.size() >= 2) {
            std::pair<int,int> _drdc = tbye::Maze::dirBetween(path[0], path[1], maze.cols()); int dr = _drdc.first; int dc = _drdc.second;
            if (dr == -1) nextMove = "UP";
            else if (dr == 1) nextMove = "DOWN";
            else if (dc == -1) nextMove = "LEFT";
            else if (dc == 1) nextMove = "RIGHT";
        }
        oss << "],\"nextMove\":\"" << nextMove << "\"}";
        return tbye::HttpResponse{200, "application/json", oss.str()};
    });

    // POST /api/cheat-input -> {"code":"...."}
    server.route("POST", "/api/cheat-input", [&](const tbye::HttpRequest& req) {
        std::string code = jsonStringField(req.body, "code");
        std::string effect = tbye::detectCheat(code);
        bool ok = false;
        if (!effect.empty()) ok = game.applyCheat(effect);
        std::ostringstream oss;
        oss << "{\"ok\":" << (ok ? "true" : "false")
            << ",\"effect\":\"" << jsonEscape(effect) << "\","
            << "\"input\":\""    << jsonEscape(code)    << "\"}";
        return tbye::HttpResponse{200, "application/json", oss.str()};
    });

    server.route("GET", "/api/leaderboard", [&](const tbye::HttpRequest&) {
        return tbye::HttpResponse{200, "application/json", serializeLeaderboard(game)};
    });

    server.route("POST", "/api/submit-score", [&](const tbye::HttpRequest& req) {
        std::string name = jsonStringField(req.body, "name");
        if (name.empty()) name = "Anonymous";
        game.submitScore(name);
        return tbye::HttpResponse{200, "application/json", serializeLeaderboard(game)};
    });

    server.route("POST", "/api/reset", [&](const tbye::HttpRequest&) {
        game.reset();
        return tbye::HttpResponse{200, "application/json", serializeState(game)};
    });

    // DP suggestion endpoint (bonus)
    server.route("GET", "/api/suggest-powerups", [&](const tbye::HttpRequest& req) {
        int budget = 60;
        auto bs = queryParam(req.query, "budget");
        if (!bs.empty()) budget = std::atoi(bs.c_str());
        auto k = game.suggestPowerUps(budget);
        std::ostringstream oss;
        oss << "{\"value\":" << k.bestValue << ",\"items\":[";
        for (size_t i = 0; i < k.chosen.size(); ++i) {
            if (i) oss << ",";
            oss << "{\"name\":\"" << k.chosen[i].name << "\",\"cost\":" << k.chosen[i].cost
                << ",\"value\":" << k.chosen[i].value << "}";
        }
        oss << "]}";
        return tbye::HttpResponse{200, "application/json", oss.str()};
    });

    std::cout << "[tbye] Think Before You Eat - listening on port " << port << "\n"
              << "  Open http://localhost:" << port << "/ in your browser." << std::endl;
    server.run();
    return 0;
}
