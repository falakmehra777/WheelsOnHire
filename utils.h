/*
 * utils.h - Utility functions
 * Fixed for MinGW GCC 6.x: added ctime, cstring includes
 */
#pragma once
#include <string>
#include <map>
#include <vector>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <ctime>
#include <cstring>

// ---------- JSON helpers ----------
inline std::string jsonEscape(const std::string& s) {
    std::string r;
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        if      (c == '"')  r += "\\\"";
        else if (c == '\\') r += "\\\\";
        else if (c == '\n') r += "\\n";
        else if (c == '\r') r += "\\r";
        else                r += c;
    }
    return r;
}

inline std::string jsonGet(const std::string& json, const std::string& key) {
    std::string search = "\"" + key + "\"";
    size_t pos = json.find(search);
    if (pos == std::string::npos) return "";
    pos = json.find(':', pos + search.size());
    if (pos == std::string::npos) return "";
    pos++;
    while (pos < json.size() && (json[pos]==' '||json[pos]=='\t')) pos++;
    if (pos >= json.size()) return "";
    if (json[pos] == '"') {
        pos++;
        std::string val;
        while (pos < json.size() && json[pos] != '"') {
            if (json[pos]=='\\' && pos+1<json.size()) { pos++; val+=json[pos]; }
            else val += json[pos];
            pos++;
        }
        return val;
    } else {
        size_t end = pos;
        while (end < json.size() && json[end]!=','&&json[end]!='}'&&json[end]!=']') end++;
        return json.substr(pos, end - pos);
    }
}

// ---------- File I/O ----------
inline std::vector<std::vector<std::string> > readCSV(const std::string& filepath, char delim='|') {
    std::vector<std::vector<std::string> > rows;
    std::ifstream file(filepath.c_str());
    if (!file.is_open()) return rows;
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0]=='#') continue;
        // strip trailing \r
        if (!line.empty() && line[line.size()-1]=='\r') line.erase(line.size()-1);
        std::vector<std::string> cols;
        std::istringstream ss(line);
        std::string col;
        while (std::getline(ss, col, delim)) cols.push_back(col);
        rows.push_back(cols);
    }
    return rows;
}

inline bool appendCSV(const std::string& filepath, const std::vector<std::string>& cols) {
    std::ofstream file(filepath.c_str(), std::ios::app);
    if (!file.is_open()) return false;
    for (size_t i = 0; i < cols.size(); i++) {
        if (i) file << '|';
        file << cols[i];
    }
    file << '\n';
    return true;
}

inline bool writeFile(const std::string& filepath, const std::string& content) {
    std::ofstream file(filepath.c_str());
    if (!file.is_open()) return false;
    file << content;
    return true;
}

inline std::string readFile(const std::string& filepath) {
    std::ifstream file(filepath.c_str());
    if (!file.is_open()) return "";
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

// ---------- String helpers ----------
inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    return s.substr(a, b - a + 1);
}

inline std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

inline int nextId(const std::string& filepath) {
    std::vector<std::vector<std::string> > rows = readCSV(filepath);
    return (int)rows.size() + 1;
}

// Simple hash - works on all compilers
inline std::string hashPassword(const std::string& pass) {
    unsigned int h = 5381;
    for (size_t i = 0; i < pass.size(); i++)
        h = ((h << 5) + h) + (unsigned char)pass[i];
    return std::to_string(h);
}

inline std::string currentDate() {
    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    char buf[11];
    strftime(buf, sizeof(buf), "%Y-%m-%d", t);
    return std::string(buf);
}
