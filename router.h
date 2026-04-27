/*
 * router.h - Route registration
 * All API routes mapped here. Static file routes are in main.cpp.
 */
#pragma once
#include "server.h"

// Auth
HttpResponse handleLogin(const HttpRequest&);
HttpResponse handleRegister(const HttpRequest&);

// Cars
HttpResponse handleGetCars(const HttpRequest&);
HttpResponse handleGetCar(const HttpRequest&);
HttpResponse handleAddCar(const HttpRequest&);
HttpResponse handleGetOwnerCars(const HttpRequest&);
HttpResponse handleDetectVehicle(const HttpRequest&);

// Bookings
HttpResponse handleCreateBooking(const HttpRequest&);
HttpResponse handleGetBookings(const HttpRequest&);
HttpResponse handleAdminBookings(const HttpRequest&);
HttpResponse handleOwnerBookings(const HttpRequest&);

// Reviews
HttpResponse handleGetReviews(const HttpRequest&);
HttpResponse handlePostReview(const HttpRequest&);

// Admin
HttpResponse handleAdminStats(const HttpRequest&);
HttpResponse handleGetOwners(const HttpRequest&);
HttpResponse handleUpdateOwner(const HttpRequest&);
HttpResponse handleGetUsers(const HttpRequest&);
HttpResponse handleSupportMessage(const HttpRequest&);

inline void registerRoutes(HttpServer& server) {
    // Auth routes
    server.addRoute("POST", "/api/login",    handleLogin);
    server.addRoute("POST", "/api/register", handleRegister);

    // Car routes
    server.addRoute("GET",  "/api/cars",           handleGetCars);
    server.addRoute("GET",  "/api/cars/:id",        handleGetCar);
    server.addRoute("POST", "/api/owner/cars",      handleAddCar);
    server.addRoute("GET",  "/api/owner/cars",      handleGetOwnerCars);
    server.addRoute("POST", "/api/detect-vehicle",  handleDetectVehicle);

    // Booking routes
    server.addRoute("POST", "/api/bookings",       handleCreateBooking);
    server.addRoute("GET",  "/api/bookings",       handleGetBookings);
    server.addRoute("GET",  "/api/admin/bookings", handleAdminBookings);
    server.addRoute("GET",  "/api/owner/bookings", handleOwnerBookings);

    // Review routes
    server.addRoute("GET",  "/api/reviews", handleGetReviews);
    server.addRoute("POST", "/api/reviews", handlePostReview);

    // Admin routes
    server.addRoute("GET",   "/api/admin/stats",       handleAdminStats);
    server.addRoute("GET",   "/api/admin/owners",      handleGetOwners);
    server.addRoute("PATCH", "/api/admin/owners/:id",  handleUpdateOwner);
    server.addRoute("GET",   "/api/admin/users",       handleGetUsers);
    server.addRoute("POST",  "/api/support",           handleSupportMessage);
}
