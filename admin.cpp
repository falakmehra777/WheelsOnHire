/*
 * admin.cpp - Admin API handlers
 * GET   /api/admin/stats       -> dashboard stats
 * GET   /api/admin/owners      -> all car owners list
 * PATCH /api/admin/owners/:id  -> update owner status (verify/reject)
 * GET   /api/admin/users       -> all users
 * POST  /api/support           -> save support message
 */
#include "server.h"
#include "utils.h"
#include <vector>
#include <string>
#include <sstream>

static const std::string USERS_FILE    = "../data/users.dat";
static const std::string CARS_FILE     = "../data/cars.dat";
static const std::string BOOKINGS_FILE = "../data/bookings.dat";
static const std::string SUPPORT_FILE  = "../data/support_messages.dat";

HttpResponse handleAdminStats(const HttpRequest& req) {
    HttpResponse resp;
    auto users    = readCSV(USERS_FILE);
    auto cars     = readCSV(CARS_FILE);
    auto bookings = readCSV(BOOKINGS_FILE);

    int totalUsers   = (int)users.size();
    int totalCars    = (int)cars.size();
    int activeBooks  = 0;
    int pendingOwners = 0;

    for (auto& b : bookings) {
        if (b.size() > 14 && b[14] == "confirmed") activeBooks++;
    }
    for (auto& u : users) {
        if (u.size() > 9 && u[9] == "pending_verification") pendingOwners++;
    }

    resp.body = "{"
        "\"success\":true,"
        "\"users\":"    + std::to_string(totalUsers)    + ","
        "\"cars\":"     + std::to_string(totalCars)     + ","
        "\"bookings\":" + std::to_string(activeBooks)   + ","
        "\"pending\":"  + std::to_string(pendingOwners) + ","
        "\"recent\":\"Platform running normally\""
        "}";
    return resp;
}

HttpResponse handleGetOwners(const HttpRequest& req) {
    HttpResponse resp;
    auto rows  = readCSV(USERS_FILE);
    auto carRows = readCSV(CARS_FILE);

    std::string json = "[";
    bool first = true;
    for (auto& row : rows) {
        if (row.size() < 11) continue;
        if (row[6] != "owner") continue;

        // Count cars for this owner
        int carCount = 0;
        for (auto& cr : carRows) {
            if (cr.size() > 2 && cr[2] == row[0]) carCount++;
        }

        if (!first) json += ",";
        json += "{"
            "\"id\":"          + row[0]              + ","
            "\"name\":\""      + jsonEscape(row[1])  + " " + jsonEscape(row[2]) + "\","
            "\"email\":\""     + jsonEscape(row[3])  + "\","
            "\"govt_id_type\":\"" + jsonEscape(row[7]) + "\","
            "\"govt_id_num\":\"" + jsonEscape(row[8]) + "\","
            "\"cars\":"        + std::to_string(carCount) + ","
            "\"status\":\""    + row[9]              + "\""
            "}";
        first = false;
    }
    json += "]";
    resp.body = "{\"success\":true,\"owners\":" + json + "}";
    return resp;
}

HttpResponse handleUpdateOwner(const HttpRequest& req) {
    HttpResponse resp;
    std::string idStr = req.query.count("id") ? req.query.at("id") : "";
    std::string newStatus = jsonGet(req.body, "status");

    if (idStr.empty() || newStatus.empty()) {
        resp.status = 400;
        resp.body   = "{\"success\":false,\"message\":\"Owner ID and status are required\"}";
        return resp;
    }

    auto rows = readCSV(USERS_FILE);
    std::string fileContent;
    bool found = false;

    for (auto& row : rows) {
        if (row.size() < 11) { fileContent += "\n"; continue; }
        if (row[0] == idStr && row[6] == "owner") {
            row[9] = newStatus; found = true;
        }
        for (size_t i = 0; i < row.size(); i++) {
            if (i) fileContent += "|";
            fileContent += row[i];
        }
        fileContent += "\n";
    }

    if (!found) {
        resp.status = 404;
        resp.body   = "{\"success\":false,\"message\":\"Owner not found\"}";
        return resp;
    }

    writeFile(USERS_FILE, fileContent);
    resp.body = "{\"success\":true,\"message\":\"Owner status updated to " + jsonEscape(newStatus) + "\"}";
    return resp;
}

HttpResponse handleGetUsers(const HttpRequest& req) {
    HttpResponse resp;
    auto rows = readCSV(USERS_FILE);
    std::string json = "[";
    bool first = true;
    for (auto& row : rows) {
        if (row.size() < 11) continue;
        if (!first) json += ",";
        json += "{"
            "\"id\":"      + row[0] + ","
            "\"name\":\""  + jsonEscape(row[1]) + " " + jsonEscape(row[2]) + "\","
            "\"email\":\"" + jsonEscape(row[3]) + "\","
            "\"role\":\""  + row[6] + "\","
            "\"phone\":\"" + jsonEscape(row[4]) + "\","
            "\"joined\":\"" + row[10] + "\","
            "\"status\":\"" + row[9] + "\""
            "}";
        first = false;
    }
    json += "]";
    resp.body = "{\"success\":true,\"users\":" + json + "}";
    return resp;
}

HttpResponse handleSupportMessage(const HttpRequest& req) {
    HttpResponse resp;
    std::string email   = trim(jsonGet(req.body, "email"));
    std::string subject = trim(jsonGet(req.body, "subject"));
    std::string message = trim(jsonGet(req.body, "message"));

    if (email.empty() || message.empty()) {
        resp.status = 400;
        resp.body   = "{\"success\":false,\"message\":\"Email and message are required\"}";
        return resp;
    }

    auto rows  = readCSV(SUPPORT_FILE);
    int  newId = (int)rows.size() + 1;
    std::vector<std::string> newRow = { std::to_string(newId), email, subject, message, "open", currentDate() };
    appendCSV(SUPPORT_FILE, newRow);

    resp.body = "{\"success\":true,\"message\":\"Support message received. We will reply within 24 hours.\",\"ticket_id\":" + std::to_string(newId) + "}";
    return resp;
}
