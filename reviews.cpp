/*
 * reviews.cpp - Review and Rating API handlers
 * GET  /api/reviews?car_id=X  -> get reviews for a car
 * POST /api/reviews            -> submit a review
 */
#include "server.h"
#include "utils.h"
#include <vector>
#include <string>
#include <numeric>

static const std::string REVIEWS_FILE = "../data/reviews.dat";
static const std::string CARS_FILE    = "../data/cars.dat";

// Format: id|car_id|reviewer_name|rating|review_text|date

HttpResponse handleGetReviews(const HttpRequest& req) {
    HttpResponse resp;

    std::string carIdStr;
    auto it = req.query.find("car_id");
    if (it != req.query.end()) carIdStr = it->second;

    auto rows = readCSV(REVIEWS_FILE);
    std::string json = "[";
    bool first = true;
    double ratingSum = 0; int count = 0;

    for (auto& row : rows) {
        if (row.size() < 6) continue;
        if (!carIdStr.empty() && row[1] != carIdStr) continue;

        if (!first) json += ",";
        json += "{"
            "\"id\":"      + row[0] + ","
            "\"car_id\":"  + row[1] + ","
            "\"name\":\""  + jsonEscape(row[2]) + "\","
            "\"rating\":"  + row[3] + ","
            "\"text\":\""  + jsonEscape(row[4]) + "\","
            "\"date\":\""  + row[5] + "\""
            "}";
        ratingSum += std::stod(row[3]);
        count++;
        first = false;
    }
    json += "]";

    double avg = count > 0 ? ratingSum / count : 0.0;
    std::string avgStr = std::to_string(avg).substr(0, 3);

    // Get car name
    std::string carName = "Car";
    auto carRows = readCSV(CARS_FILE);
    for (auto& cr : carRows) {
        if (!cr.empty() && !carIdStr.empty() && cr[0] == carIdStr) {
            carName = cr[1]; break;
        }
    }

    resp.body = "{\"success\":true,"
                "\"car_name\":\"" + jsonEscape(carName) + "\","
                "\"average_rating\":" + avgStr + ","
                "\"total_reviews\":" + std::to_string(count) + ","
                "\"reviews\":" + json + "}";
    return resp;
}

HttpResponse handlePostReview(const HttpRequest& req) {
    HttpResponse resp;

    std::string carId  = jsonGet(req.body, "car_id");
    std::string name   = trim(jsonGet(req.body, "name"));
    std::string rating = jsonGet(req.body, "rating");
    std::string text   = trim(jsonGet(req.body, "text"));

    if (carId.empty() || name.empty() || rating.empty() || text.empty()) {
        resp.status = 400;
        resp.body   = "{\"success\":false,\"message\":\"All review fields are required\"}";
        return resp;
    }

    int r = std::stoi(rating);
    if (r < 1 || r > 5) {
        resp.status = 400;
        resp.body   = "{\"success\":false,\"message\":\"Rating must be between 1 and 5\"}";
        return resp;
    }

    auto rows  = readCSV(REVIEWS_FILE);
    int  newId = (int)rows.size() + 1;

    std::vector<std::string> newRow = {
        std::to_string(newId), carId, name, rating, text, currentDate()
    };

    if (!appendCSV(REVIEWS_FILE, newRow)) {
        resp.status = 500;
        resp.body   = "{\"success\":false,\"message\":\"Failed to save review\"}";
        return resp;
    }

    resp.status = 201;
    resp.body   = "{\"success\":true,\"message\":\"Review submitted successfully\",\"review_id\":" + std::to_string(newId) + "}";
    return resp;
}
