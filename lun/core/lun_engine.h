#ifndef LUN_ENGINE_H
#define LUN_ENGINE_H

#include "lun_core.h"
#include <map>
#include <thread>
#include <condition_variable>
#include <queue>
#include <fstream>

namespace lun {

// Main Engine Implementation
class LunEngine : public LunCore {
private:
    LunConfig config_;
    std::atomic<bool> running_;
    mutable std::mutex tornado_mutex_;
    mutable std::mutex sensor_mutex_;
    std::map<std::string, TornadoData> active_tornadoes_;
    std::queue<SensorPacket> sensor_queue_;
    std::thread simulation_thread_;
    std::thread processing_thread_;
    std::condition_variable cv_;
    
    // AI Prediction Models (simplified for offline)
    struct PredictionModel {
        double wind_decay_rate;
        double path_deviation_factor;
        double dissipation_probability;
    };
    PredictionModel ai_model_;
    
    void simulationLoop();
    void processingLoop();
    TornadoData generateMockTornado();
    void updateTornadoPosition(TornadoData& tornado);
    std::vector<std::string> generateEscapeRoutesInternal(const TornadoData& tornado) const;
    std::chrono::seconds predictDissipationInternal(const TornadoData& tornado) const;
    void logMessage(const std::string& level, const std::string& message);
    void saveToDataLog(const TornadoData& tornado);

public:
    LunEngine();
    ~LunEngine() override;
    
    bool initialize(const LunConfig& config) override;
    void start() override;
    void stop() override;
    std::vector<TornadoData> getActiveTornadoes() const override;
    TornadoData getTornadoById(const std::string& id) const override;
    void processSensorData(const SensorPacket& packet) override;
    std::vector<std::string> calculateEscapeRoutes(const TornadoData& tornado) const override;
    std::chrono::seconds predictDissipationTime(const TornadoData& tornado) const override;
    bool isRunning() const override { return running_.load(); }
};

} // namespace lun

#endif // LUN_ENGINE_H
