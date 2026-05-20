#include "lun_core.h"
#include <cmath>
#include <random>
#include <sstream>
#include <iomanip>
#include <algorithm>

namespace lun {

// Convert EF Scale to string
std::string efScaleToString(EFScale scale) {
    switch (scale) {
        case EFScale::EF0: return "EF0";
        case EFScale::EF1: return "EF1";
        case EFScale::EF2: return "EF2";
        case EFScale::EF3: return "EF3";
        case EFScale::EF4: return "EF4";
        case EFScale::EF5: return "EF5";
        case EFScale::EF6: return "EF6";
        default: return "Unknown";
    }
}

// Convert string to EF Scale
EFScale stringToEFScale(const std::string& str) {
    if (str == "EF0") return EFScale::EF0;
    if (str == "EF1") return EFScale::EF1;
    if (str == "EF2") return EFScale::EF2;
    if (str == "EF3") return EFScale::EF3;
    if (str == "EF4") return EFScale::EF4;
    if (str == "EF5") return EFScale::EF5;
    if (str == "EF6") return EFScale::EF6;
    return EFScale::EF0;
}

// Haversine formula for distance calculation (in kilometers)
double calculateDistance(double lat1, double lon1, double lat2, double lon2) {
    const double R = 6371.0; // Earth's radius in km
    double dLat = (lat2 - lat1) * M_PI / 180.0;
    double dLon = (lon2 - lon1) * M_PI / 180.0;
    double a = sin(dLat/2) * sin(dLat/2) +
               cos(lat1 * M_PI / 180.0) * cos(lat2 * M_PI / 180.0) *
               sin(dLon/2) * sin(dLon/2);
    double c = 2 * atan2(sqrt(a), sqrt(1-a));
    return R * c;
}

// Generate UUID
std::string generateUUID() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static std::uniform_int_distribution<> dis2(8, 11);
    
    std::stringstream ss;
    ss << std::hex;
    
    for (int i = 0; i < 8; i++) ss << dis(gen);
    ss << "-";
    for (int i = 0; i < 4; i++) ss << dis(gen);
    ss << "-4";
    for (int i = 0; i < 3; i++) ss << dis(gen);
    ss << "-" << dis2(gen);
    for (int i = 0; i < 3; i++) ss << dis(gen);
    ss << "-";
    for (int i = 0; i < 12; i++) ss << dis(gen);
    
    return ss.str();
}

// Get current timestamp
std::string getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t_now), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

// Classify EF Scale based on wind speed and damage indicators
EFScale classifyEFScale(double wind_speed, double damage_indicators) {
    // Combined metric: wind speed (70%) + damage indicators (30%)
    double combined = (wind_speed * 0.7) + (damage_indicators * 0.3);
    
    if (combined >= 200) return EFScale::EF5;
    if (combined >= 170) return EFScale::EF4;
    if (combined >= 140) return EFScale::EF3;
    if (combined >= 110) return EFScale::EF2;
    if (combined >= 85) return EFScale::EF1;
    return EFScale::EF0;
}

} // namespace lun
