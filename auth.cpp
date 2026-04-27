/*
 * auth.cpp - Authentication handlers
 * POST /api/login    -> validate credentials, return user object
 * POST /api/register -> create new user account
 */
#include "server.h"
#include "utils.h"
#include <vector>
#include <string>

static const std::string USERS_FILE = "../data/users.dat";

HttpResponse handleLogin(const HttpRequest& req) {
    HttpResponse resp;
    std::string email    = jsonGet(req.body, "email");
    std::string password = jsonGet(req.body, "password");
    std::string role     = jsonGet(req.body, "role");

    if (email.empty() || password.empty()) {
        resp.status = 400;
        resp.body   = "{\"success\":false,\"message\":\"Email and password are required\"}";
        return resp;
    }

    std::string hashedPass = hashPassword(password);
    auto rows = readCSV(USERS_FILE);

    // Format: id|first_name|last_name|email|phone|password_hash|role|govt_id_type|govt_id_num|status|joined_date
    for (auto& row : rows) {
        if (row.size() < 11) continue;
        if (toLower(row[3]) == toLower(email) && row[5] == hashedPass && row[6] == role) {
            resp.status = 200;
            resp.body   = "{\"success\":true,\"user\":{"
                          "\"id\":\"" + row[0] + "\","
                          "\"first_name\":\"" + jsonEscape(row[1]) + "\","
                          "\"last_name\":\"" + jsonEscape(row[2]) + "\","
                          "\"email\":\"" + jsonEscape(row[3]) + "\","
                          "\"phone\":\"" + jsonEscape(row[4]) + "\","
                          "\"role\":\"" + row[6] + "\","
                          "\"status\":\"" + row[9] + "\""
                          "}}";
            return resp;
        }
    }

    resp.status = 401;
    resp.body   = "{\"success\":false,\"message\":\"Invalid email, password or role\"}";
    return resp;
}

HttpResponse handleRegister(const HttpRequest& req) {
    HttpResponse resp;
    std::string fname      = trim(jsonGet(req.body, "first_name"));
    std::string lname      = trim(jsonGet(req.body, "last_name"));
    std::string email      = trim(jsonGet(req.body, "email"));
    std::string phone      = trim(jsonGet(req.body, "phone"));
    std::string password   = jsonGet(req.body, "password");
    std::string role       = jsonGet(req.body, "role");
    std::string govtIdType = jsonGet(req.body, "govt_id_type");
    std::string govtIdNum  = jsonGet(req.body, "govt_id_num");

    if (fname.empty()||lname.empty()||email.empty()||password.empty()||role.empty()) {
        resp.status = 400;
        resp.body   = "{\"success\":false,\"message\":\"Required fields missing\"}";
        return resp;
    }

    if (role == "owner" && (govtIdType.empty() || govtIdNum.empty())) {
        resp.status = 400;
        resp.body   = "{\"success\":false,\"message\":\"Car owners must provide a government ID\"}";
        return resp;
    }

    // Check duplicate email
    auto rows = readCSV(USERS_FILE);
    for (auto& row : rows) {
        if (row.size() > 3 && toLower(row[3]) == toLower(email)) {
            resp.status = 409;
            resp.body   = "{\"success\":false,\"message\":\"An account with this email already exists\"}";
            return resp;
        }
    }

    int newId = (int)rows.size() + 1;
    std::string status = (role == "owner") ? "pending_verification" : "active";
    std::string hashedPass = hashPassword(password);

    std::vector<std::string> newRow = {
        std::to_string(newId), fname, lname, email, phone,
        hashedPass, role, govtIdType, govtIdNum, status, currentDate()
    };

    if (!appendCSV(USERS_FILE, newRow)) {
        resp.status = 500;
        resp.body   = "{\"success\":false,\"message\":\"Failed to create account. Check data directory.\"}";
        return resp;
    }

    resp.status = 201;
    resp.body   = "{\"success\":true,\"user\":{"
                  "\"id\":\"" + std::to_string(newId) + "\","
                  "\"first_name\":\"" + jsonEscape(fname) + "\","
                  "\"last_name\":\"" + jsonEscape(lname) + "\","
                  "\"email\":\"" + jsonEscape(email) + "\","
                  "\"phone\":\"" + jsonEscape(phone) + "\","
                  "\"role\":\"" + role + "\","
                  "\"status\":\"" + status + "\""
                  "}}";
    return resp;
}
