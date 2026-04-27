/*
 * server.cpp - HTTP Server
 * Cross-platform: Winsock2 on Windows, POSIX on Linux/macOS
 * Fixed for MinGW GCC 6.x
 */
#include "server.h"
#include <iostream>
#include <sstream>
#include <cstring>
#include <cstdlib>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
    #endif
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    typedef int socklen_t;
    #define CLOSE_SOCK closesocket
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
    #include <arpa/inet.h>
    #define CLOSE_SOCK close
    typedef int SOCKET;
#endif

HttpServer::HttpServer(int port) : port_(port), server_fd_(-1), running_(false) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2,2), &wsa) != 0)
        std::cerr << "[Server] WSAStartup failed\n";
#endif
}

HttpServer::~HttpServer() {
    stop();
#ifdef _WIN32
    WSACleanup();
#endif
}

void HttpServer::addRoute(const std::string& method,
                          const std::string& path, Handler handler) {
    Route r;
    r.method  = method;
    r.path    = path;
    r.handler = handler;
    routes_.push_back(r);
}

void HttpServer::stop() {
    running_ = false;
    if (server_fd_ >= 0) {
        CLOSE_SOCK(server_fd_);
        server_fd_ = -1;
    }
}

void HttpServer::run() {
    server_fd_ = (int)socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ < 0) { std::cerr << "[Server] socket() failed\n"; return; }

    int opt = 1;
    setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR,
               (const char*)&opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port        = htons((unsigned short)port_);

    if (bind(server_fd_, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        std::cerr << "[Server] bind() failed - port " << port_
                  << " may be in use. Try restarting.\n";
        return;
    }
    if (listen(server_fd_, 16) < 0) {
        std::cerr << "[Server] listen() failed\n"; return;
    }

    running_ = true;
    while (running_) {
        struct sockaddr_in client_addr;
        memset(&client_addr, 0, sizeof(client_addr));
        socklen_t client_len = sizeof(client_addr);
        int client_fd = (int)accept(server_fd_,
            (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) {
            if (running_) std::cerr << "[Server] accept() failed\n";
            continue;
        }
        handleClient(client_fd);
        CLOSE_SOCK(client_fd);
    }
}

void HttpServer::handleClient(int client_fd) {
    char buffer[16384];
    memset(buffer, 0, sizeof(buffer));
    int n = recv(client_fd, buffer, sizeof(buffer)-1, 0);
    if (n <= 0) return;

    std::string raw(buffer, n);
    HttpRequest req = parseRequest(raw);

    HttpResponse resp;
    std::map<std::string,std::string> params;

    if (req.method == "OPTIONS") {
        resp.status = 204;
        resp.body   = "";
    } else {
        Handler h = matchRoute(req.method, req.path, params);
        if (h) {
            for (std::map<std::string,std::string>::iterator it = params.begin();
                 it != params.end(); ++it)
                req.query[it->first] = it->second;
            try { resp = h(req); }
            catch (const std::exception& e) {
                resp.status = 500;
                resp.body   = "{\"success\":false,\"message\":\"Internal server error\"}";
            }
        } else {
            resp.status = 404;
            resp.body   = "{\"success\":false,\"message\":\"Endpoint not found\"}";
        }
    }

    std::string response = buildResponse(resp);
    send(client_fd, response.c_str(), (int)response.size(), 0);
}

HttpRequest HttpServer::parseRequest(const std::string& raw) {
    HttpRequest req;
    std::istringstream ss(raw);
    std::string line;

    if (std::getline(ss, line)) {
        if (!line.empty() && line[line.size()-1] == '\r')
            line.erase(line.size()-1);
        std::istringstream ls(line);
        std::string version;
        ls >> req.method >> req.path >> version;
    }

    size_t qpos = req.path.find('?');
    if (qpos != std::string::npos) {
        parseQueryString(req.path.substr(qpos+1), req.query);
        req.path = req.path.substr(0, qpos);
    }

    bool inBody = false;
    std::string body;
    while (std::getline(ss, line)) {
        if (!line.empty() && line[line.size()-1] == '\r')
            line.erase(line.size()-1);
        if (line.empty()) { inBody = true; continue; }
        if (!inBody) {
            size_t colon = line.find(':');
            if (colon != std::string::npos)
                req.headers[line.substr(0, colon)] = line.substr(colon+2);
        } else {
            body += line + "\n";
        }
    }
    req.body = body;
    return req;
}

std::string HttpServer::buildResponse(const HttpResponse& resp) {
    std::string st;
    switch(resp.status) {
        case 200: st="OK"; break;
        case 201: st="Created"; break;
        case 204: st="No Content"; break;
        case 400: st="Bad Request"; break;
        case 401: st="Unauthorized"; break;
        case 404: st="Not Found"; break;
        case 409: st="Conflict"; break;
        default:  st="Internal Server Error"; break;
    }
    std::string r = "HTTP/1.1 " + std::to_string(resp.status) + " " + st + "\r\n";
    r += "Content-Type: " + resp.content_type + "; charset=utf-8\r\n";
    r += "Access-Control-Allow-Origin: *\r\n";
    r += "Access-Control-Allow-Methods: GET, POST, PUT, PATCH, DELETE, OPTIONS\r\n";
    r += "Access-Control-Allow-Headers: Content-Type, Authorization\r\n";
    r += "Content-Length: " + std::to_string(resp.body.size()) + "\r\n";
    r += "Connection: close\r\n\r\n";
    r += resp.body;
    return r;
}

Handler HttpServer::matchRoute(const std::string& method,
                                const std::string& path,
                                std::map<std::string,std::string>& params) {
    for (size_t ri = 0; ri < routes_.size(); ri++) {
        const Route& route = routes_[ri];
        if (route.method != method) continue;

        std::vector<std::string> rp, pp;
        std::istringstream rs(route.path), ps(path);
        std::string seg;
        while (std::getline(rs, seg, '/')) if (!seg.empty()) rp.push_back(seg);
        while (std::getline(ps, seg, '/')) if (!seg.empty()) pp.push_back(seg);
        if (rp.size() != pp.size()) continue;

        bool match = true;
        std::map<std::string,std::string> tmp;
        for (size_t i = 0; i < rp.size(); i++) {
            if (rp[i][0] == ':') tmp[rp[i].substr(1)] = pp[i];
            else if (rp[i] != pp[i]) { match = false; break; }
        }
        if (match) { params = tmp; return route.handler; }
    }
    return NULL;
}

std::string HttpServer::urlDecode(const std::string& s) {
    std::string r;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i]=='%' && i+2<s.size()) {
            r += (char)std::strtol(s.substr(i+1,2).c_str(), NULL, 16);
            i += 2;
        } else if (s[i]=='+') r += ' ';
        else r += s[i];
    }
    return r;
}

void HttpServer::parseQueryString(const std::string& qs,
                                   std::map<std::string,std::string>& out) {
    std::istringstream ss(qs);
    std::string pair;
    while (std::getline(ss, pair, '&')) {
        size_t eq = pair.find('=');
        if (eq != std::string::npos)
            out[urlDecode(pair.substr(0,eq))] = urlDecode(pair.substr(eq+1));
    }
}
