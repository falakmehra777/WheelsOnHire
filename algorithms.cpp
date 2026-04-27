/*
 * algorithms.cpp - Fixed for MinGW GCC 6.x on Windows
 * Changes: removed structured bindings, added M_PI define, fixed push syntax
 */
#define _USE_MATH_DEFINES
#include "algorithms.h"
#include <queue>
#include <limits>
#include <cmath>
#include <algorithm>
#include <iostream>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ============================================================
// 1. DIJKSTRA'S SHORTEST PATH  O((V+E) log V)
// ============================================================
std::vector<double> dijkstra(const std::vector<std::vector<Edge> >& graph, int src) {
    int n = (int)graph.size();
    const double INF = std::numeric_limits<double>::infinity();
    std::vector<double> dist(n, INF);
    dist[src] = 0.0;

    typedef std::pair<double,int> pdi;
    std::priority_queue<pdi, std::vector<pdi>, std::greater<pdi> > pq;
    pq.push(std::make_pair(0.0, src));

    while (!pq.empty()) {
        double d = pq.top().first;
        int    u = pq.top().second;
        pq.pop();

        if (d > dist[u]) continue;

        for (size_t i = 0; i < graph[u].size(); i++) {
            const Edge& edge = graph[u][i];
            double nd = dist[u] + edge.weight;
            if (nd < dist[edge.to]) {
                dist[edge.to] = nd;
                pq.push(std::make_pair(nd, edge.to));
            }
        }
    }
    return dist;
}

static double haversine(double lat1, double lon1, double lat2, double lon2) {
    const double R = 6371.0;
    double dlat = (lat2 - lat1) * M_PI / 180.0;
    double dlon = (lon2 - lon1) * M_PI / 180.0;
    double a = sin(dlat/2)*sin(dlat/2) +
               cos(lat1*M_PI/180.0)*cos(lat2*M_PI/180.0)*
               sin(dlon/2)*sin(dlon/2);
    double c = 2.0 * atan2(sqrt(a), sqrt(1.0-a));
    return R * c;
}

double roadDistance(double lat1, double lon1, double lat2, double lon2) {
    return haversine(lat1, lon1, lat2, lon2) * 1.3;
}

static std::vector<std::vector<Edge> > buildDehradunGraph() {
    int N = 16;
    std::vector<std::vector<Edge> > g(N);
    #define AE(u,v,w) { Edge e1; e1.to=v; e1.weight=w; g[u].push_back(e1); \
                         Edge e2; e2.to=u; e2.weight=w; g[v].push_back(e2); }
    AE(0,1,3.2) AE(0,3,1.5) AE(0,15,2.1)
    AE(1,4,6.5) AE(1,9,8.0) AE(1,6,4.3)
    AE(2,3,2.0) AE(2,12,4.1) AE(2,13,5.5)
    AE(3,14,1.8) AE(3,15,2.5) AE(4,5,3.0)
    AE(5,10,2.2) AE(6,7,3.1) AE(7,8,4.0)
    AE(8,11,3.8) AE(9,4,5.5) AE(10,11,2.9)
    AE(11,13,4.5) AE(12,13,3.0) AE(14,15,1.2)
    #undef AE
    return g;
}

static int nearestNode(double lat, double lon) {
    static const double nodeLat[] = {30.3165,30.3280,30.2965,30.3200,30.3780,
        30.3070,30.3450,30.3380,30.3290,30.3550,30.3020,30.2850,30.2770,
        30.2680,30.3220,30.3175};
    static const double nodeLon[] = {78.0322,78.0603,78.0026,78.0400,78.0730,
        78.0280,78.0543,78.0710,78.0820,78.0648,78.0210,78.0175,78.0680,
        78.0540,78.0470,78.0422};
    int best = 0;
    double bestD = 1e18;
    for (int i = 0; i < 16; i++) {
        double d = haversine(lat, lon, nodeLat[i], nodeLon[i]);
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

std::vector<std::pair<int,double> > nearestCars(
    double userLat, double userLon,
    const std::vector<CarRecord>& cars)
{
    std::vector<std::vector<Edge> > graph = buildDehradunGraph();
    int src = nearestNode(userLat, userLon);
    std::vector<double> dist = dijkstra(graph, src);
    (void)dist;

    std::vector<std::pair<int,double> > result;
    for (size_t i = 0; i < cars.size(); i++) {
        result.push_back(std::make_pair(cars[i].id, cars[i].distance));
    }
    std::sort(result.begin(), result.end(),
        [](const std::pair<int,double>& a, const std::pair<int,double>& b){
            return a.second < b.second;
        });
    return result;
}

// ============================================================
// 2. GREEDY INTERVAL SCHEDULING  O(n log n)
// ============================================================
static int dateToInt(const std::string& d) {
    if (d.size() < 10) return 0;
    int y   = std::stoi(d.substr(0,4));
    int m   = std::stoi(d.substr(5,2));
    int day = std::stoi(d.substr(8,2));
    static const int dpm[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    int total = (y - 2020) * 365;
    for (int i = 1; i < m; i++) total += dpm[i];
    total += day;
    return total;
}

bool isSlotAvailable(int car_id, const std::string& start,
                     const std::string& end,
                     const std::vector<BookingSlot>& existing) {
    int s = dateToInt(start);
    int e = dateToInt(end);
    for (size_t i = 0; i < existing.size(); i++) {
        if (existing[i].car_id != car_id) continue;
        int es = dateToInt(existing[i].start_date);
        int ee = dateToInt(existing[i].end_date);
        if (!(e < es || s > ee)) return false;
    }
    return true;
}

std::vector<BookingSlot> greedySchedule(std::vector<BookingSlot> slots) {
    std::sort(slots.begin(), slots.end(),
        [](const BookingSlot& a, const BookingSlot& b){
            return a.end_date < b.end_date;
        });
    std::vector<BookingSlot> selected;
    std::string lastEnd = "";
    for (size_t i = 0; i < slots.size(); i++) {
        if (lastEnd.empty() || slots[i].start_date > lastEnd) {
            selected.push_back(slots[i]);
            lastEnd = slots[i].end_date;
        }
    }
    return selected;
}

// ============================================================
// 3. MERGE SORT  O(n log n)
// ============================================================
static double getKey(const CarRecord& c, const std::string& key) {
    if (key == "price")    return c.price;
    if (key == "rating")   return c.rating;
    if (key == "distance") return c.distance;
    if (key == "year")     return (double)c.year;
    return c.price;
}

static void merge(std::vector<CarRecord>& arr, int l, int m, int r,
                  const std::string& key, bool asc) {
    std::vector<CarRecord> left(arr.begin()+l,  arr.begin()+m+1);
    std::vector<CarRecord> right(arr.begin()+m+1, arr.begin()+r+1);
    size_t i=0, j=0; int k=l;
    while (i < left.size() && j < right.size()) {
        bool cmp = asc ? (getKey(left[i],key) <= getKey(right[j],key))
                       : (getKey(left[i],key) >= getKey(right[j],key));
        arr[k++] = cmp ? left[i++] : right[j++];
    }
    while (i < left.size())  arr[k++] = left[i++];
    while (j < right.size()) arr[k++] = right[j++];
}

static void mergeSortHelper(std::vector<CarRecord>& arr, int l, int r,
                             const std::string& key, bool asc) {
    if (l >= r) return;
    int mid = l + (r-l)/2;
    mergeSortHelper(arr, l, mid,   key, asc);
    mergeSortHelper(arr, mid+1, r, key, asc);
    merge(arr, l, mid, r, key, asc);
}

void mergeSort(std::vector<CarRecord>& cars, const std::string& sortBy, bool ascending) {
    if (cars.empty()) return;
    mergeSortHelper(cars, 0, (int)cars.size()-1, sortBy, ascending);
}

// ============================================================
// 4. BINARY SEARCH  O(log n)
// ============================================================
int binarySearchCar(const std::vector<CarRecord>& cars, const std::string& model) {
    int lo = 0, hi = (int)cars.size() - 1;
    std::string target = model;
    std::transform(target.begin(), target.end(), target.begin(), ::tolower);
    while (lo <= hi) {
        int mid = lo + (hi-lo)/2;
        std::string midModel = cars[mid].model;
        std::transform(midModel.begin(), midModel.end(), midModel.begin(), ::tolower);
        if (midModel.find(target) != std::string::npos) return mid;
        if (midModel < target) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

// ============================================================
// 5. VEHICLE DETECTION (keyword matching)
// ============================================================
std::string detectVehicleModel(const std::string& imagePath) {
    static const char* keys[]   = {"swift","baleno","city","i20","creta",
                                   "innova","nexon","xuv","polo","verna", NULL};
    static const char* models[] = {"Maruti Swift","Maruti Baleno","Honda City",
                                   "Hyundai i20","Hyundai Creta","Toyota Innova",
                                   "Tata Nexon","Mahindra XUV","Volkswagen Polo",
                                   "Hyundai Verna"};
    std::string lower = imagePath;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    for (int i = 0; keys[i] != NULL; i++) {
        if (lower.find(keys[i]) != std::string::npos)
            return std::string(models[i]);
    }
    return "Unknown model";
}
