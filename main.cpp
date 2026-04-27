/*
 * main.cpp - WheelsOnHire Backend Entry Point
 * Serves both API routes AND static frontend files
 * so everything runs from one server on port 8080
 */
#include "server.h"
#include "router.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <map>

#ifdef _WIN32
#include <windows.h>
#define SLEEP(ms) Sleep(ms)
#else
#include <signal.h>
#endif

// ---- Static file server ----
// Serves frontend files from ../frontend/ directory

static std::string getMimeType(const std::string& path) {
    if (path.size() >= 5 && path.substr(path.size()-5) == ".html") return "text/html";
    if (path.size() >= 4 && path.substr(path.size()-4) == ".css")  return "text/css";
    if (path.size() >= 3 && path.substr(path.size()-3) == ".js")   return "application/javascript";
    if (path.size() >= 4 && path.substr(path.size()-4) == ".png")  return "image/png";
    if (path.size() >= 4 && path.substr(path.size()-4) == ".jpg")  return "image/jpeg";
    if (path.size() >= 4 && path.substr(path.size()-4) == ".ico")  return "image/x-icon";
    return "text/plain";
}

static HttpResponse serveStaticFile(const std::string& filePath) {
    HttpResponse resp;
    std::ifstream file(filePath.c_str(), std::ios::binary);
    if (!file.is_open()) {
        resp.status = 404;
        resp.body   = "<h1>404 - File not found</h1>";
        resp.content_type = "text/html";
        return resp;
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    resp.status       = 200;
    resp.body         = ss.str();
    resp.content_type = getMimeType(filePath);
    return resp;
}

static HttpResponse handleStaticFile(const HttpRequest& req) {
    // Map URL path to filesystem path
    // e.g. GET /home.html  ->  ../frontend/home.html
    //      GET /css/style.css -> ../frontend/css/style.css
    std::string urlPath = req.path;

    // Root -> redirect to home.html
    if (urlPath == "/" || urlPath.empty())
        urlPath = "/home.html";

    // Prevent directory traversal attacks
    if (urlPath.find("..") != std::string::npos) {
        HttpResponse r; r.status=403; r.body="Forbidden"; return r;
    }

    std::string filePath = "../frontend" + urlPath;
    return serveStaticFile(filePath);
}

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "  WheelsOnHire Backend Server v1.0"      << std::endl;
    std::cout << "  Dehradun Car Rental Platform"          << std::endl;
    std::cout << "========================================" << std::endl;

    HttpServer server(8080);

    // Register all API routes first
    registerRoutes(server);

    // Register static file routes for all frontend pages
    // This allows opening http://localhost:8080 directly in browser
    server.addRoute("GET", "/",                  handleStaticFile);
    server.addRoute("GET", "/home.html",         handleStaticFile);
    server.addRoute("GET", "/login.html",        handleStaticFile);
    server.addRoute("GET", "/search.html",       handleStaticFile);
    server.addRoute("GET", "/booking.html",      handleStaticFile);
    server.addRoute("GET", "/review.html",       handleStaticFile);
    server.addRoute("GET", "/admin.html",        handleStaticFile);
    server.addRoute("GET", "/help.html",         handleStaticFile);
    server.addRoute("GET", "/css/style.css",     handleStaticFile);

    std::cout << "[Server] Listening on http://localhost:8080" << std::endl;
    std::cout << "[Server] Open http://localhost:8080 in your browser" << std::endl;
    std::cout << "[Server] Press Ctrl+C to stop" << std::endl;

    server.run();
    return 0;
}
