/*
 * algorithms.h - Core Algorithms Header
 * Dijkstra's shortest path, Greedy interval scheduling,
 * Binary search, Merge sort
 */
#pragma once
#include <vector>
#include <string>
#include <map>

// ---------- Graph node for Dijkstra ----------
struct Location {
    std::string name;
    double lat;
    double lon;
};

struct Edge {
    int    to;
    double weight; // road distance in km
};

// ---------- Booking slot for Greedy Scheduling ----------
struct BookingSlot {
    int    id;
    int    car_id;
    std::string start_date; // YYYY-MM-DD
    std::string end_date;   // YYYY-MM-DD
};

// ---------- Car for sorting ----------
struct CarRecord {
    int    id;
    std::string model;
    std::string owner;
    std::string fuel;
    std::string transmission;
    std::string condition;
    int    year;
    double price;
    double distance;
    double rating;
};

// ---- Dijkstra's shortest path algorithm ----
// Returns shortest distance from src to all other nodes
// Used to calculate road distance from renter to car owner
std::vector<double> dijkstra(const std::vector<std::vector<Edge>>& graph, int src);

// Calculate approximate road distance between two lat/lon points (Dehradun road network)
double roadDistance(double lat1, double lon1, double lat2, double lon2);

// Find nearest car locations using Dijkstra on the Dehradun node graph
std::vector<std::pair<int,double>> nearestCars(
    double userLat, double userLon,
    const std::vector<CarRecord>& cars
);

// ---- Greedy Interval Scheduling ----
// Returns true if a new booking slot [start, end] is conflict-free for a car
bool isSlotAvailable(int car_id, const std::string& start, const std::string& end,
                     const std::vector<BookingSlot>& existing);

// Select maximum non-overlapping bookings (greedy scheduling)
std::vector<BookingSlot> greedySchedule(std::vector<BookingSlot> slots);

// ---- Merge Sort (for car listing by price/rating/year) ----
void mergeSort(std::vector<CarRecord>& cars, const std::string& sortBy, bool ascending = true);

// ---- Binary Search ----
// Search sorted car list by model name prefix
int binarySearchCar(const std::vector<CarRecord>& cars, const std::string& model);

// ---- Vehicle Detection (feature matching placeholder) ----
std::string detectVehicleModel(const std::string& imagePath);
