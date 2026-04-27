/*
 * server.h - HTTP Server Header
 * Simple single-threaded HTTP/1.1 server using POSIX sockets
 */
#pragma once
#include <string>
#include <map>
#include <functional>
#include <vector>

struct HttpRequest {
    std::string method;
    std::string path;
    std::string body;
    std::map<std::string, std::string> headers;
    std::map<std::string, std::string> query;   // parsed query string params
};

struct HttpResponse {
    int         status  = 200;
    std::string body    = "";
    std::string content_type = "application/json";
};

using Handler = std::function<HttpResponse(const HttpRequest&)>;

struct Route {
    std::string method;
    std::string path;        // supports :param placeholders
    Handler     handler;
};

class HttpServer {
public:
    explicit HttpServer(int port);
    ~HttpServer();

    void addRoute(const std::string& method, const std::string& path, Handler handler);
    void run();
    void stop();

private:
    int                  port_;
    int                  server_fd_;
    bool                 running_;
    std::vector<Route>   routes_;

    void        handleClient(int client_fd);
    HttpRequest parseRequest(const std::string& raw);
    std::string buildResponse(const HttpResponse& resp);
    Handler     matchRoute(const std::string& method, const std::string& path,
                           std::map<std::string,std::string>& params);
    std::string urlDecode(const std::string& s);
    void        parseQueryString(const std::string& qs, std::map<std::string,std::string>& out);
};
