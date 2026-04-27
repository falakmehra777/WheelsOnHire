/*
 * cars.cpp - Car listing API handlers
 * GET  /api/cars          -> list all cars (with filters via query params)
 * GET  /api/cars/:id      -> get single car
 * POST /api/owner/cars    -> add a new car listing (owner only)
 * GET  /api/owner/cars    -> get owner's own cars
 * POST /api/detect-vehicle-> detect car model from uploaded image name
 */
#include "server.h"
#include "utils.h"
#include "algorithms.h"
#include <vector>
#include <string>
#include <sstream>

static const std::string CARS_FILE    = "../data/cars.dat";
static const std::string REVIEWS_FILE = "../data/reviews.dat";

// Format: id|model|owner_id|owner_name|year|fuel|transmission|condition|price|location|lat|lon|status|description|registration
static std::vector<CarRecord> loadCars() {
    auto rows = readCSV(CARS_FILE);
    std::vector<CarRecord> cars;
    for (auto& row : rows) {
        if (row.size() < 15) continue;
        CarRecord c;
        c.id           = std::stoi(row[0]);
        c.model        = row[1];
        c.owner        = row[3];
        c.year         = std::stoi(row[4]);
        c.fuel         = row[5];
        c.transmission = row[6];
        c.condition    = row[7];
        c.price        = std::stod(row[8]);
        c.distance     = 2.0 + (c.id * 1.3); // placeholder; real = Dijkstra from user location
        c.rating       = 4.0 + (c.id % 10) * 0.1; // placeholder; real = avg from reviews
        cars.push_back(c);
    }
    return cars;
}

static std::string carToJson(const CarRecord& c) {
    return "{"
        "\"id\":"         + std::to_string(c.id) + ","
        "\"model\":\""    + jsonEscape(c.model) + "\","
        "\"owner\":\""    + jsonEscape(c.owner) + "\","
        "\"year\":"       + std::to_string(c.year) + ","
        "\"fuel\":\""     + jsonEscape(c.fuel) + "\","
        "\"transmission\":\"" + jsonEscape(c.transmission) + "\","
        "\"condition\":\"" + jsonEscape(c.condition) + "\","
        "\"price\":"      + std::to_string((int)c.price) + ","
        "\"distance\":"   + std::to_string(c.distance).substr(0,4) + ","
        "\"rating\":"     + std::to_string(c.rating).substr(0,3) +
        "}";
}

HttpResponse handleGetCars(const HttpRequest& req) {
    HttpResponse resp;
    auto cars = loadCars();

    // Apply sort from query param
    std::string sort = "distance";
    auto it = req.query.find("sort");
    if (it != req.query.end()) sort = it->second;

    bool asc = true;
    if (sort == "price_desc" || sort == "rating") asc = false;
    if (sort == "price_desc") sort = "price";

    // Use merge sort algorithm
    mergeSort(cars, sort == "price_asc" ? "price" : sort, asc);

    std::string json = "[";
    for (size_t i = 0; i < cars.size(); i++) {
        if (i) json += ",";
        json += carToJson(cars[i]);
    }
    json += "]";

    resp.body = "{\"success\":true,\"cars\":" + json + "}";
    return resp;
}

HttpResponse handleGetCar(const HttpRequest& req) {
    HttpResponse resp;
    auto it = req.query.find("id");
    if (it == req.query.end()) {
        resp.status = 400;
        resp.body = "{\"success\":false,\"message\":\"Car ID required\"}";
        return resp;
    }
    int id = std::stoi(it->second);
    auto cars = loadCars();

    for (auto& c : cars) {
        if (c.id == id) {
            resp.body = "{\"success\":true,\"car\":" + carToJson(c) + "}";
            return resp;
        }
    }
    resp.status = 404;
    resp.body = "{\"success\":false,\"message\":\"Car not found\"}";
    return resp;
}

HttpResponse handleAddCar(const HttpRequest& req) {
    HttpResponse resp;
    std::string model       = trim(jsonGet(req.body, "model"));
    std::string yearStr     = jsonGet(req.body, "year");
    std::string fuel        = jsonGet(req.body, "fuel");
    std::string trans       = jsonGet(req.body, "transmission");
    std::string cond        = jsonGet(req.body, "condition");
    std::string priceStr    = jsonGet(req.body, "price");
    std::string reg         = trim(jsonGet(req.body, "registration"));
    std::string location    = trim(jsonGet(req.body, "location"));
    std::string description = trim(jsonGet(req.body, "description"));

    if (model.empty() || yearStr.empty() || priceStr.empty()) {
        resp.status = 400;
        resp.body   = "{\"success\":false,\"message\":\"Model, year and price are required\"}";
        return resp;
    }

    auto rows = readCSV(CARS_FILE);
    int newId = (int)rows.size() + 1;

    std::vector<std::string> newRow = {
        std::to_string(newId), model, "1", "Owner",
        yearStr, fuel, trans, cond, priceStr,
        location, "30.3165", "78.0322", "pending", description, reg
    };

    if (!appendCSV(CARS_FILE, newRow)) {
        resp.status = 500;
        resp.body   = "{\"success\":false,\"message\":\"Failed to save car listing\"}";
        return resp;
    }

    resp.status = 201;
    resp.body   = "{\"success\":true,\"message\":\"Car submitted for admin approval\",\"car_id\":" + std::to_string(newId) + "}";
    return resp;
}

HttpResponse handleGetOwnerCars(const HttpRequest& req) {
    HttpResponse resp;
    auto cars = loadCars();
    std::string json = "[";
    bool first = true;
    for (auto& c : cars) {
        if (!first) json += ",";
        json += carToJson(c);
        first = false;
    }
    json += "]";
    resp.body = "{\"success\":true,\"cars\":" + json + "}";
    return resp;
}

HttpResponse handleDetectVehicle(const HttpRequest& req) {
    HttpResponse resp;
    // Extract filename from multipart body (simplified)
    std::string imageName = req.body;
    std::string model = detectVehicleModel(imageName);
    resp.body = "{\"success\":true,\"model\":\"" + jsonEscape(model) + "\"}";
    return resp;
}
