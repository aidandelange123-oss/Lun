#include "lun_engine.h"
#include <iostream>
#include <random>
#include <algorithm>
#include <ctime>

namespace lun {

LunEngine::LunEngine() : running_(false) {
    ai_model_ = {0.05, 0.15, 0.02}; // Default AI model parameters
}

LunEngine::~LunEngine() {
    stop();
}

bool LunEngine::initialize(const LunConfig& config) {
    config_ = config;
    logMessage("INFO", "Lun Engine initialized in offline mode");
    logMessage("INFO", "Detection radius: " + std::to_string(config_.detection_radius_km) + " km");
    logMessage("INFO", "AI Prediction: " + std::string(config_.enable_ai_prediction ? "ENABLED" : "DISABLED"));
    logMessage("INFO", "Escape Routing: " + std::string(config_.enable_escape_routing ? "ENABLED" : "DISABLED"));
    return true;
}

void LunEngine::start() {
    if (running_.load()) return;
    
    running_ = true;
    logMessage("INFO", "Starting Lun Engine...");
    
    if (config_.simulation_enabled) {
        simulation_thread_ = std::thread(&LunEngine::simulationLoop, this);
        logMessage("INFO", "Simulation thread started");
    }
    
    processing_thread_ = std::thread(&LunEngine::processingLoop, this);
    logMessage("INFO", "Processing thread started");
    logMessage("INFO", "Lun Engine is now ACTIVE and monitoring for tornadoes");
}

void LunEngine::stop() {
    if (!running_.load()) return;
    
    running_ = false;
    cv_.notify_all();
    
    if (simulation_thread_.joinable()) {
        simulation_thread_.join();
    }
    if (processing_thread_.joinable()) {
        processing_thread_.join();
    }
    
    logMessage("INFO", "Lun Engine stopped");
}

std::vector<TornadoData> LunEngine::getActiveTornadoes() const {
    std::lock_guard<std::mutex> lock(tornado_mutex_);
    std::vector<TornadoData> result;
    
    auto now = std::chrono::system_clock::now();
    for (const auto& pair : active_tornadoes_) {
        if (pair.second.is_valid && pair.second.predicted_dissipation > now) {
            result.push_back(pair.second);
        }
    }
    
    return result;
}

TornadoData LunEngine::getTornadoById(const std::string& id) const {
    std::lock_guard<std::mutex> lock(tornado_mutex_);
    auto it = active_tornadoes_.find(id);
    if (it != active_tornadoes_.end() && it->second.is_valid) {
        return it->second;
    }
    return TornadoData();
}

void LunEngine::processSensorData(const SensorPacket& packet) {
    std::lock_guard<std::mutex> lock(sensor_mutex_);
    sensor_queue_.push(packet);
    cv_.notify_one();
}

std::vector<std::string> LunEngine::calculateEscapeRoutes(const TornadoData& tornado) const {
    if (!config_.enable_escape_routing) {
        return {"Escape routing disabled"};
    }
    return generateEscapeRoutesInternal(tornado);
}

std::chrono::seconds LunEngine::predictDissipationTime(const TornadoData& tornado) const {
    if (!config_.enable_ai_prediction) {
        return std::chrono::seconds(0);
    }
    return predictDissipationInternal(tornado);
}

// Private Methods

void LunEngine::simulationLoop() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> location_dis(0, 4);
    std::uniform_real_distribution<> lat_dis(25.0, 48.0);
    std::uniform_real_distribution<> lon_dis(-125.0, -70.0);
    std::uniform_real_distribution<> wind_dis(65.0, 250.0);
    std::uniform_real_distribution<> speed_dis(15.0, 60.0);
    std::uniform_real_distribution<> dir_dis(0.0, 360.0);
    std::uniform_real_distribution<> width_dis(100.0, 2000.0);
    
    const std::vector<std::string> locations = {
        "Oklahoma Panhandle", "Kansas Plains", "Texas Corridor", 
        "Nebraska Valley", "Mississippi Delta"
    };
    
    while (running_.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(config_.update_interval_ms * 5));
        
        // Random chance to generate new tornado (30% chance per cycle)
        if (location_dis(gen) == 0) {
            TornadoData tornado = generateMockTornado();
            tornado.latitude = lat_dis(gen);
            tornado.longitude = lon_dis(gen);
            tornado.wind_speed_mph = wind_dis(gen);
            tornado.movement_speed_mph = speed_dis(gen);
            tornado.movement_direction_degrees = dir_dis(gen);
            tornado.width_meters = width_dis(gen);
            
            // Classify EF Scale
            double damage_indicator = wind_dis(gen) * 0.8;
            tornado.ef_rating = lun::classifyEFScale(tornado.wind_speed_mph, damage_indicator);
            
            // Generate escape routes
            tornado.escape_routes = generateEscapeRoutesInternal(tornado);
            
            // Predict dissipation
            auto dissipation_time = predictDissipationInternal(tornado);
            tornado.predicted_dissipation = std::chrono::system_clock::now() + dissipation_time;
            
            {
                std::lock_guard<std::mutex> lock(tornado_mutex_);
                active_tornadoes_[tornado.id] = tornado;
            }
            
            std::string loc_name = locations[location_dis(gen) % locations.size()];
            logMessage("DETECTION", "NEW TORNADO DETECTED: " + loc_name + 
                       " | " + efScaleToString(tornado.ef_rating) + 
                       " | Wind: " + std::to_string(static_cast<int>(tornado.wind_speed_mph)) + " mph");
            
            saveToDataLog(tornado);
        }
        
        // Update existing tornadoes
        {
            std::lock_guard<std::mutex> lock(tornado_mutex_);
            auto now = std::chrono::system_clock::now();
            std::vector<std::string> to_remove;
            
            for (auto& pair : active_tornadoes_) {
                if (pair.second.predicted_dissipation <= now) {
                    to_remove.push_back(pair.first);
                    logMessage("DISSIPATED", "Tornado " + pair.first.substr(0, 8) + "... has dissipated");
                } else {
                    updateTornadoPosition(pair.second);
                    // Recalculate escape routes as position changes
                    pair.second.escape_routes = generateEscapeRoutesInternal(pair.second);
                }
            }
            
            for (const auto& id : to_remove) {
                active_tornadoes_.erase(id);
            }
        }
    }
}

void LunEngine::processingLoop() {
    while (running_.load()) {
        SensorPacket packet;
        {
            std::unique_lock<std::mutex> lock(sensor_mutex_);
            cv_.wait(lock, [this] { 
                return !sensor_queue_.empty() || !running_.load(); 
            });
            
            if (!running_.load() && sensor_queue_.empty()) break;
            
            if (!sensor_queue_.empty()) {
                packet = sensor_queue_.front();
                sensor_queue_.pop();
            } else {
                continue;
            }
        }
        
        // Process sensor data (simplified for offline mode)
        // In real implementation, this would analyze radar/satellite data
        logMessage("SENSOR", "Processed sensor data from: " + packet.sensor_id);
    }
}

TornadoData LunEngine::generateMockTornado() {
    TornadoData tornado;
    tornado.id = generateUUID();
    tornado.detected_at = std::chrono::system_clock::now();
    tornado.last_update = tornado.detected_at;
    tornado.altitude_meters = 500.0 + (std::rand() % 2000);
    tornado.is_valid = true;
    tornado.path_history.clear();
    return tornado;
}

void LunEngine::updateTornadoPosition(TornadoData& tornado) {
    // Update position based on movement speed and direction
    double speed_fraction = tornado.movement_speed_mph / 3600.0; // miles per second
    double direction_rad = tornado.movement_direction_degrees * M_PI / 180.0;
    
    // Approximate degree change per mile
    double lat_change = (speed_fraction * cos(direction_rad)) / 69.0;
    double lon_change = (speed_fraction * sin(direction_rad)) / 54.0;
    
    tornado.latitude += lat_change;
    tornado.longitude += lon_change;
    tornado.last_update = std::chrono::system_clock::now();
    tornado.path_history.push_back({tornado.latitude, tornado.longitude});
    
    // Keep path history manageable
    if (tornado.path_history.size() > 100) {
        tornado.path_history.erase(tornado.path_history.begin());
    }
}

std::vector<std::string> LunEngine::generateEscapeRoutesInternal(const TornadoData& tornado) const {
    std::vector<std::string> routes;
    
    // Calculate perpendicular directions to tornado movement
    double perpendicular_left = tornado.movement_direction_degrees - 90.0;
    double perpendicular_right = tornado.movement_direction_degrees + 90.0;
    double opposite = tornado.movement_direction_degrees + 180.0;
    
    if (perpendicular_left < 0) perpendicular_left += 360;
    if (perpendicular_right >= 360) perpendicular_right -= 360;
    if (opposite >= 360) opposite -= 360;
    
    // Route 1: Left perpendicular (safest usually)
    routes.push_back("ROUTE ALPHA (RECOMMENDED): Head " + std::to_string(static_cast<int>(perpendicular_left)) + 
                     "° at maximum safe speed. Maintain distance > " + 
                     std::to_string(static_cast<int>(tornado.width_meters * 10)) + " meters.");
    
    // Route 2: Right perpendicular
    routes.push_back("ROUTE BETA: Head " + std::to_string(static_cast<int>(perpendicular_right)) + 
                     "° if Alpha is blocked. Watch for debris field expansion.");
    
    // Route 3: Opposite direction (last resort)
    routes.push_back("ROUTE GAMMA (EMERGENCY): Move " + std::to_string(static_cast<int>(opposite)) + 
                     "° away from storm. Only use if perpendicular routes are impassable.");
    
    return routes;
}

std::chrono::seconds LunEngine::predictDissipationInternal(const TornadoData& tornado) const {
    // AI-based prediction using multiple factors
    double base_lifetime_seconds = 1800.0; // 30 minutes base
    
    // Adjust based on EF scale
    double ef_factor = 1.0 + (static_cast<int>(tornado.ef_rating) * 0.3);
    
    // Adjust based on wind speed stability (simulated)
    double wind_factor = 1.0 - (tornado.wind_speed_mph / 500.0);
    
    // Adjust based on movement speed (faster moving = shorter life typically)
    double speed_factor = 1.0 - (tornado.movement_speed_mph / 100.0);
    
    // Calculate remaining time
    double remaining_ratio = ai_model_.dissipation_probability * 
                             ef_factor * 
                             (1.0 + wind_factor) * 
                             (1.0 + speed_factor);
    
    int remaining_seconds = static_cast<int>(base_lifetime_seconds * remaining_ratio);
    if (remaining_seconds < 60) remaining_seconds = 60;
    if (remaining_seconds > 7200) remaining_seconds = 7200; // Max 2 hours
    
    return std::chrono::seconds(remaining_seconds);
}

void LunEngine::logMessage(const std::string& level, const std::string& message) {
    std::string timestamp = getCurrentTimestamp();
    std::cout << "[" << timestamp << "] [" << level << "] " << message << std::endl;
    
    // Also write to log file
    std::ofstream log_file(config_.data_directory + "/lun_system.log", std::ios::app);
    if (log_file.is_open()) {
        log_file << "[" << timestamp << "] [" << level << "] " << message << std::endl;
        log_file.close();
    }
}

void LunEngine::saveToDataLog(const TornadoData& tornado) {
    std::ofstream data_file(config_.data_directory + "/tornado_events.dat", std::ios::binary | std::ios::app);
    if (data_file.is_open()) {
        // Write binary data for efficient storage
        data_file.write(reinterpret_cast<const char*>(&tornado), sizeof(TornadoData));
        data_file.close();
    }
}

// Factory method implementation
std::unique_ptr<LunCore> LunCore::create() {
    return std::make_unique<LunEngine>();
}

} // namespace lun
