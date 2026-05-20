#include <iostream>
#include <iomanip>
#include <thread>
#include <chrono>
#include <csignal>
#include <atomic>

#include "core/lun_core.h"
#include "core/lun_engine.h"
#include "sensors/sensor_interface.h"
#include "ai/ai_predictor.h"

using namespace lun;

// Global flag for graceful shutdown
std::atomic<bool> g_running(true);

void signalHandler(int signum) {
    std::cout << "\n[LUN] Received interrupt signal " << signum << std::endl;
    g_running = false;
}

// Text-based UI for terminal display
class LunTerminalUI {
private:
    int screen_width_;
    int screen_height_;
    
public:
    LunTerminalUI() : screen_width_(120), screen_height_(30) {}
    
    void clearScreen() {
        std::cout << "\033[2J\033[H" << std::flush;
    }
    
    void printHeader() {
        std::cout << "╔════════════════════════════════════════════════════════════════════════════╗" << std::endl;
        std::cout << "║                         LUN TORNADO DETECTION SYSTEM                       ║" << std::endl;
        std::cout << "║                    Advanced Storm Chasing Assistant                        ║" << std::endl;
        std::cout << "║                         Version 2.5.1 (Offline Mode)                       ║" << std::endl;
        std::cout << "╚════════════════════════════════════════════════════════════════════════════╝" << std::endl;
    }
    
    void printTornadoStatus(const std::vector<TornadoData>& tornadoes) {
        std::cout << "\n┌──────────────────────────────────────────────────────────────────────────────┐" << std::endl;
        std::cout << "│ ACTIVE TORNADOES: " << std::setw(3) << tornadoes.size() 
                  << "                                                      │" << std::endl;
        std::cout << "├──────────────────────────────────────────────────────────────────────────────┤" << std::endl;
        
        int count = 0;
        for (const auto& tornado : tornadoes) {
            if (count >= 5) break; // Show max 5 at a time
            
            auto now = std::chrono::system_clock::now();
            auto time_left = std::chrono::duration_cast<std::chrono::minutes>(
                tornado.predicted_dissipation - now).count();
            
            std::string ef_str = efScaleToString(tornado.ef_rating);
            std::string color_code = "";
            
            // Color coding based on EF scale
            if (tornado.ef_rating >= EFScale::EF4) color_code = "\033[91m"; // Red
            else if (tornado.ef_rating >= EFScale::EF3) color_code = "\033[93m"; // Yellow
            else if (tornado.ef_rating >= EFScale::EF2) color_code = "\033[96m"; // Cyan
            else color_code = "\033[92m"; // Green
            
            std::cout << "│ " << color_code << "[" << ef_str << "] \033[0m";
            std::cout << std::fixed << std::setprecision(2);
            std::cout << "Pos: (" << tornado.latitude << ", " << tornado.longitude << ") ";
            std::cout << "Wind: " << std::setw(3) << static_cast<int>(tornado.wind_speed_mph) << "mph ";
            std::cout << "Dir: " << std::setw(3) << static_cast<int>(tornado.movement_direction_degrees) << "° ";
            std::cout << "Time Left: " << std::setw(2) << time_left << "min      │" << std::endl;
            
            count++;
        }
        
        std::cout << "└──────────────────────────────────────────────────────────────────────────────┘" << std::endl;
    }
    
    void printEscapeRoutes(const TornadoData& tornado) {
        std::cout << "\n┌──────────────────────────────────────────────────────────────────────────────┐" << std::endl;
        std::cout << "│ ESCAPE ROUTES FOR TORNADO " << tornado.id.substr(0, 8) << "...                      │" << std::endl;
        std::cout << "├──────────────────────────────────────────────────────────────────────────────┤" << std::endl;
        
        for (size_t i = 0; i < tornado.escape_routes.size() && i < 3; i++) {
            std::cout << "│ " << (i+1) << ". " << tornado.escape_routes[i];
            // Pad to fill line
            int padding = 76 - tornado.escape_routes[i].length();
            for (int j = 0; j < padding && j > 0; j++) std::cout << " ";
            std::cout << "│" << std::endl;
        }
        
        std::cout << "└──────────────────────────────────────────────────────────────────────────────┘" << std::endl;
    }
    
    void printAIAnalysis(const ai::TornadoPredictor& predictor, const TornadoData& tornado) {
        std::cout << "\n┌──────────────────────────────────────────────────────────────────────────────┐" << std::endl;
        std::cout << "│ AI PREDICTION ANALYSIS                                                     │" << std::endl;
        std::cout << "├──────────────────────────────────────────────────────────────────────────────┤" << std::endl;
        
        double intensity_30min = predictor.predictIntensity(tornado, 30);
        auto path_30min = predictor.predictPath(tornado, 30);
        double dissipation_prob = predictor.predictDissipationProbability(tornado);
        EFScale future_ef = predictor.predictEFScaleEvolution(tornado, 30);
        
        std::cout << "│ Predicted Intensity (30 min): " << std::setw(3) << static_cast<int>(intensity_30min) << " mph                     │" << std::endl;
        std::cout << "│ Predicted EF Scale (30 min):  " << efScaleToString(future_ef) << "                                │" << std::endl;
        std::cout << "│ Predicted Position (30 min):  (" << std::fixed << std::setprecision(2) 
                  << path_30min.first << ", " << path_30min.second << ")                   │" << std::endl;
        std::cout << "│ Dissipation Probability:      " << std::setw(5) << std::setprecision(1) 
                  << (dissipation_prob * 100) << "%                            │" << std::endl;
        std::cout << "│ Model Version:                " << predictor.getModelVersion() << "                    │" << std::endl;
        std::cout << "└──────────────────────────────────────────────────────────────────────────────┘" << std::endl;
    }
    
    void printSensorStatus(const sensors::GroundStation& ground, 
                          const sensors::DroneSwarm& drones) {
        std::cout << "\n┌──────────────────────────────────────────────────────────────────────────────┐" << std::endl;
        std::cout << "│ SENSOR NETWORK STATUS                                                      │" << std::endl;
        std::cout << "├──────────────────────────────────────────────────────────────────────────────┤" << std::endl;
        std::cout << "│ Ground Stations Connected: " << std::setw(3) << ground.getConnectedStationCount() 
                  << "                                              │" << std::endl;
        std::cout << "│ Network Latency:           " << std::setw(5) << std::setprecision(1) 
                  << ground.getNetworkLatency() << " ms                                     │" << std::endl;
        std::cout << "│ Active Drones:             " << std::setw(3) << drones.getActiveDroneCount() 
                  << "                                              │" << std::endl;
        std::cout << "└──────────────────────────────────────────────────────────────────────────────┘" << std::endl;
    }
    
    void printFooter() {
        std::cout << "\nPress Ctrl+C to stop | Data updates every 5 seconds | Offline Mode Active" << std::endl;
    }
};

int main(int argc, char* argv[]) {
    // Set up signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    std::cout << "[LUN] Initializing Tornado Detection System..." << std::endl;
    
    // Initialize configuration
    LunConfig config;
    config.offline_mode = true;
    config.simulation_enabled = true;
    config.update_interval_ms = 1000;
    config.detection_radius_km = 500.0;
    config.data_directory = "./data";
    config.enable_ai_prediction = true;
    config.enable_escape_routing = true;
    
    // Create core engine
    auto core = LunCore::create();
    if (!core->initialize(config)) {
        std::cerr << "[LUN] Failed to initialize core engine!" << std::endl;
        return 1;
    }
    
    // Initialize sensors
    sensors::GroundStation ground_station;
    ground_station.connectToNetwork({"OKC-01", "TUL-02", "ICT-03", "DDC-04"});
    
    sensors::DroneSwarm drone_swarm(5);
    drone_swarm.deploySwarm(36.0, -96.0);
    
    // Initialize AI predictor
    ai::TornadoPredictor predictor;
    predictor.loadModel("models/tornado_v2.dat");
    
    // Start the engine
    core->start();
    
    // Initialize UI
    LunTerminalUI ui;
    ui.clearScreen();
    ui.printHeader();
    
    // Main loop
    int iteration = 0;
    while (g_running.load() && core->isRunning()) {
        auto tornadoes = core->getActiveTornadoes();
        
        // Update UI
        if (iteration % 5 == 0) {
            ui.clearScreen();
            ui.printHeader();
            ui.printTornadoStatus(tornadoes);
            
            if (!tornadoes.empty()) {
                ui.printEscapeRoutes(tornadoes[0]);
                ui.printAIAnalysis(predictor, tornadoes[0]);
            }
            
            ui.printSensorStatus(ground_station, drone_swarm);
            ui.printFooter();
        }
        
        // Collect sensor data periodically
        if (iteration % 10 == 0) {
            auto sensor_packets = ground_station.receiveFromNetwork();
            for (const auto& packet : sensor_packets) {
                core->processSensorData(packet);
            }
            
            auto drone_data = drone_swarm.collectSwarmData();
            for (const auto& packet : drone_data) {
                core->processSensorData(packet);
            }
        }
        
        std::this_thread::sleep_for(std::chrono::seconds(1));
        iteration++;
    }
    
    // Cleanup
    std::cout << "\n[LUN] Shutting down gracefully..." << std::endl;
    drone_swarm.recallSwarm();
    core->stop();
    
    std::cout << "[LUN] System stopped. Goodbye." << std::endl;
    return 0;
}
