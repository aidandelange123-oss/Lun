#ifndef LUN_SENSOR_H
#define LUN_SENSOR_H

#include "lun_core.h"
#include <array>
#include <cstring>

namespace lun {
namespace sensors {

// Radar Sensor Module (C-style interface for hardware compatibility)
class RadarSensor {
private:
    int sensor_id_;
    double latitude_;
    double longitude_;
    bool active_;
    
public:
    RadarSensor(int id, double lat, double lon);
    ~RadarSensor();
    
    bool initialize();
    SensorPacket captureData();
    void setCalibration(double offset_dbz);
    bool isActive() const { return active_; }
    int getSensorId() const { return sensor_id_; }
};

// Satellite Data Receiver
class SatelliteReceiver {
private:
    std::string satellite_name_;
    double orbital_position_;
    bool locked_;
    
public:
    SatelliteReceiver(const std::string& name, double orbital_pos);
    ~SatelliteReceiver();
    
    bool acquireLock();
    SensorPacket downloadImagery();
    void releaseLock();
    bool isLocked() const { return locked_; }
};

// Ground Station Network
class GroundStation {
private:
    std::vector<std::string> connected_stations_;
    double network_latency_ms_;
    
public:
    GroundStation();
    ~GroundStation();
    
    bool connectToNetwork(const std::vector<std::string>& stations);
    std::vector<SensorPacket> receiveFromNetwork();
    double getNetworkLatency() const { return network_latency_ms_; }
    int getConnectedStationCount() const { return connected_stations_.size(); }
};

// Drone Swarm Interface
class DroneSwarm {
private:
    int drone_count_;
    std::array<double, 10> drone_altitudes_;
    bool swarm_active_;
    
public:
    DroneSwarm(int count = 5);
    ~DroneSwarm();
    
    bool deploySwarm(double base_lat, double base_lon);
    std::vector<SensorPacket> collectSwarmData();
    void recallSwarm();
    bool isSwarmActive() const { return swarm_active_; }
    int getActiveDroneCount() const;
};

// C-compatible interface for external systems
extern "C" {
    void* lun_sensor_create_radar(int id, double lat, double lon);
    void lun_sensor_destroy(void* sensor);
    SensorPacket* lun_sensor_capture(void* sensor);
    void lun_sensor_free_packet(SensorPacket* packet);
}

} // namespace sensors
} // namespace lun

#endif // LUN_SENSOR_H
