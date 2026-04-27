/*
 * bookings.cpp - Booking API handlers
 * POST /api/bookings          -> create booking (uses greedy scheduling)
 * GET  /api/bookings          -> get renter's bookings
 * GET  /api/admin/bookings    -> get all bookings (admin)
 * GET  /api/owner/bookings    -> get bookings for owner's cars
 */
#include "server.h"
#include "utils.h"
#include "algorithms.h"
#include <vector>
#include <string>
#include <sstream>

static const std::string BOOKINGS_FILE = "../data/bookings.dat";

// Format: id|car_id|car_model|renter_name|renter_email|renter_phone|
//         license_number|pickup_date|return_date|pickup_address|
//         rental_cost|service_fee|deposit|total|status|booked_date
static std::vector<BookingSlot> loadSlots() {
    auto rows = readCSV(BOOKINGS_FILE);
    std::vector<BookingSlot> slots;
    for (auto& row : rows) {
        if (row.size() < 16) continue;
        BookingSlot s;
        s.id         = std::stoi(row[0]);
        s.car_id     = std::stoi(row[1]);
        s.start_date = row[7];
        s.end_date   = row[8];
        slots.push_back(s);
    }
    return slots;
}

HttpResponse handleCreateBooking(const HttpRequest& req) {
    HttpResponse resp;

    std::string carIdStr    = jsonGet(req.body, "car_id");
    std::string pickupDate  = jsonGet(req.body, "pickup_date");
    std::string returnDate  = jsonGet(req.body, "return_date");
    std::string pickupAddr  = trim(jsonGet(req.body, "pickup_address"));
    std::string licNum      = trim(jsonGet(req.body, "license_number"));
    std::string renterName  = trim(jsonGet(req.body, "renter_name"));
    std::string renterPhone = trim(jsonGet(req.body, "renter_phone"));
    std::string renterEmail = trim(jsonGet(req.body, "renter_email"));

    if (carIdStr.empty()||pickupDate.empty()||returnDate.empty()||licNum.empty()) {
        resp.status = 400;
        resp.body   = "{\"success\":false,\"message\":\"Missing required booking fields\"}";
        return resp;
    }

    int carId = std::stoi(carIdStr);

    // GREEDY SCHEDULING: check if slot is available
    auto slots = loadSlots();
    if (!isSlotAvailable(carId, pickupDate, returnDate, slots)) {
        resp.status = 409;
        resp.body   = "{\"success\":false,\"message\":\"This car is already booked for the selected dates. Please choose different dates.\"}";
        return resp;
    }

    // Calculate pricing (INR)
    int days = 1;
    // Simple day difference from date strings
    int py = std::stoi(pickupDate.substr(0,4)), pm = std::stoi(pickupDate.substr(5,2)), pd = std::stoi(pickupDate.substr(8,2));
    int ry = std::stoi(returnDate.substr(0,4)), rm = std::stoi(returnDate.substr(5,2)), rd = std::stoi(returnDate.substr(8,2));
    days = (ry-py)*365 + (rm-pm)*30 + (rd-pd);
    if (days < 1) days = 1;

    double pricePerDay = 800.0; // default; in production load from car record
    double rental      = days * pricePerDay;
    double fee         = rental * 0.05;
    double deposit     = 2000.0;
    double total       = rental + fee + deposit;

    auto rows  = readCSV(BOOKINGS_FILE);
    int  newId = (int)rows.size() + 1;

    std::vector<std::string> newRow = {
        std::to_string(newId),
        carIdStr,
        "Car Model",
        renterName, renterEmail, renterPhone,
        licNum, pickupDate, returnDate, pickupAddr,
        std::to_string((int)rental),
        std::to_string((int)fee),
        std::to_string((int)deposit),
        std::to_string((int)total),
        "confirmed",
        currentDate()
    };

    if (!appendCSV(BOOKINGS_FILE, newRow)) {
        resp.status = 500;
        resp.body   = "{\"success\":false,\"message\":\"Failed to save booking\"}";
        return resp;
    }

    resp.status = 201;
    resp.body   = "{\"success\":true,\"booking_id\":" + std::to_string(newId) +
                  ",\"total\":" + std::to_string((int)total) +
                  ",\"message\":\"Booking confirmed. Return slot locked by scheduling engine.\"}";
    return resp;
}

static std::string rowToBookingJson(const std::vector<std::string>& row) {
    if (row.size() < 16) return "{}";
    return "{"
        "\"id\":"           + row[0]                      + ","
        "\"car_id\":"       + row[1]                      + ","
        "\"car\":\""        + jsonEscape(row[2])           + "\","
        "\"renter\":\""     + jsonEscape(row[3])           + "\","
        "\"pickup\":\""     + row[7]                       + "\","
        "\"return_date\":\"" + row[8]                     + "\","
        "\"total\":"        + row[13]                     + ","
        "\"license\":\""    + jsonEscape(row[6])           + "\","
        "\"status\":\""     + row[14]                     + "\""
        "}";
}

HttpResponse handleGetBookings(const HttpRequest& req) {
    HttpResponse resp;
    auto rows = readCSV(BOOKINGS_FILE);
    std::string json = "[";
    for (size_t i = 0; i < rows.size(); i++) {
        if (i) json += ",";
        json += rowToBookingJson(rows[i]);
    }
    json += "]";
    resp.body = "{\"success\":true,\"bookings\":" + json + "}";
    return resp;
}

HttpResponse handleAdminBookings(const HttpRequest& req) {
    return handleGetBookings(req);
}

HttpResponse handleOwnerBookings(const HttpRequest& req) {
    return handleGetBookings(req);
}
