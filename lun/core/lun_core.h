#ifndef LUN_CORE_H
#define LUN_CORE_H

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <mutex>
#include <atomic>

namespace lun {

// Enhanced Fujita Scale
enum class EFScale {
    EF0 = 0,  // Light damage
    EF1 = 1,  // Moderate damage
    EF2 = 2,  // Considerable damage
    EF3 = 3,  // Severe damage
    EF4 = 4,  // Devastating damage
    EF5 = 5,  // Incredible damage
    EF6 = 6   // Theoretical maximum (inconceivable damage)
};

// Tornado State Structure
struct TornadoData {
    std::string id;
    double latitude;
    double longitude;
    double altitude_meters;
    double wind_speed_mph;
    double movement_speed_mph;
    double movement_direction_degrees;
    double width_meters;
    EFScale ef_rating;
    std::chrono::system_clock::time_point detected_at;
    std::chrono::system_clock::time_point last_update;
    std::chrono::system_clock::time_point predicted_dissipation;
    std::vector<std::pair<double, double>> path_history;
    std::vector<std::string> escape_routes;
    bool is_valid;
    
    TornadoData() : latitude(0), longitude(0), altitude_meters(0),
                    wind_speed_mph(0), movement_speed_mph(0),
                    movement_direction_degrees(0), width_meters(0),
                    ef_rating(EFScale::EF0), is_valid(false) {}
};

// Sensor Data Packet
struct SensorPacket {
    std::string sensor_id;
    std::string type; // RADAR, SATELLITE, GROUND, DRONE
    double latitude;
    double longitude;
    double velocity;
    double direction;
    double reflectivity_dbz;
    double rotation_velocity;
    std::chrono::system_clock::time_point timestamp;
    std::vector<uint8_t> raw_data;
};

// Configuration
struct LunConfig {
    bool offline_mode;
    bool simulation_enabled;
    int update_interval_ms;
    double detection_radius_km;
    std::string data_directory;
    std::string log_level;
    int max_concurrent_threads;
    bool enable_ai_prediction;
    bool enable_escape_routing;
    
    LunConfig() : offline_mode(true), simulation_enabled(true),
                  update_interval_ms(1000), detection_radius_km(500.0),
                  data_directory("./data"), log_level("INFO"),
                  max_concurrent_threads(8), enable_ai_prediction(true),
                  enable_escape_routing(true) {}
};

// Core Engine Interface
class LunCore {
public:
    virtual ~LunCore() = default;
    
    virtual bool initialize(const LunConfig& config) = 0;
    virtual void start() = 0;
    virtual void stop() = 0;
    virtual std::vector<TornadoData> getActiveTornadoes() const = 0;
    virtual TornadoData getTornadoById(const std::string& id) const = 0;
    virtual void processSensorData(const SensorPacket& packet) = 0;
    virtual std::vector<std::string> calculateEscapeRoutes(const TornadoData& tornado) const = 0;
    virtual std::chrono::seconds predictDissipationTime(const TornadoData& tornado) const = 0;
    virtual bool isRunning() const = 0;
    
    static std::unique_ptr<LunCore> create();
};

// Utility Functions (not part of interface)
std::string efScaleToString(EFScale scale);
EFScale stringToEFScale(const std::string& str);
double calculateDistance(double lat1, double lon1, double lat2, double lon2);
std::string generateUUID();
std::string getCurrentTimestamp();
EFScale classifyEFScale(double wind_speed, double damage_indicators);

} // namespace lun

#endif // LUN_CORE_H
