#include "sensor_interface.h"
#include <random>
#include <chrono>
#include <iostream>
#include <cmath>

namespace lun {
namespace sensors {

// Radar Sensor Implementation
RadarSensor::RadarSensor(int id, double lat, double lon)
    : sensor_id_(id), latitude_(lat), longitude_(lon), active_(false) {}

RadarSensor::~RadarSensor() {
    if (active_) {
        std::cout << "[RADAR-" << sensor_id_ << "] Shutting down..." << std::endl;
    }
}

bool RadarSensor::initialize() {
    std::cout << "[RADAR-" << sensor_id_ << "] Initializing at (" 
              << latitude_ << ", " << longitude_ << ")" << std::endl;
    active_ = true;
    return true;
}

SensorPacket RadarSensor::captureData() {
    SensorPacket packet;
    packet.sensor_id = "RADAR-" + std::to_string(sensor_id_);
    packet.type = "RADAR";
    packet.latitude = latitude_ + (std::rand() % 100) / 1000.0;
    packet.longitude = longitude_ + (std::rand() % 100) / 1000.0;
    packet.timestamp = std::chrono::system_clock::now();
    
    // Simulate radar readings
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<> dbz_dis(20.0, 75.0);
    std::uniform_real_distribution<> rot_dis(-30.0, 30.0);
    
    packet.reflectivity_dbz = dbz_dis(gen);
    packet.rotation_velocity = rot_dis(gen);
    packet.velocity = std::abs(packet.rotation_velocity) * 2.5;
    packet.direction = std::fmod(360.0 + rot_dis(gen), 360.0);
    
    // Generate some raw binary data (simulated)
    packet.raw_data.resize(256);
    for (auto& byte : packet.raw_data) {
        byte = static_cast<uint8_t>(std::rand() % 256);
    }
    
    return packet;
}

void RadarSensor::setCalibration(double offset_dbz) {
    std::cout << "[RADAR-" << sensor_id_ << "] Calibration offset: " 
              << offset_dbz << " dBZ" << std::endl;
}

// Satellite Receiver Implementation
SatelliteReceiver::SatelliteReceiver(const std::string& name, double orbital_pos)
    : satellite_name_(name), orbital_position_(orbital_pos), locked_(false) {}

SatelliteReceiver::~SatelliteReceiver() {
    if (locked_) {
        releaseLock();
    }
}

bool SatelliteReceiver::acquireLock() {
    std::cout << "[SATELLITE-" << satellite_name_ << "] Acquiring lock at orbital position "
              << orbital_position_ << "°" << std::endl;
    locked_ = true;
    return true;
}

SensorPacket SatelliteReceiver::downloadImagery() {
    if (!locked_) {
        std::cerr << "[SATELLITE-" << satellite_name_ << "] Error: No lock acquired!" << std::endl;
        return SensorPacket();
    }
    
    SensorPacket packet;
    packet.sensor_id = "SAT-" + satellite_name_;
    packet.type = "SATELLITE";
    packet.latitude = orbital_position_ / 10.0; // Simplified conversion
    packet.longitude = -orbital_position_ / 5.0;
    packet.timestamp = std::chrono::system_clock::now();
    packet.reflectivity_dbz = 45.0 + (std::rand() % 30);
    packet.rotation_velocity = (std::rand() % 40) - 20;
    packet.velocity = 5.0 + (std::rand() % 10);
    packet.direction = std::rand() % 360;
    
    // Satellite imagery data (simulated)
    packet.raw_data.resize(1024);
    for (auto& byte : packet.raw_data) {
        byte = static_cast<uint8_t>(std::rand() % 256);
    }
    
    return packet;
}

void SatelliteReceiver::releaseLock() {
    std::cout << "[SATELLITE-" << satellite_name_ << "] Releasing lock" << std::endl;
    locked_ = false;
}

// Ground Station Implementation
GroundStation::GroundStation() : network_latency_ms_(0) {}

GroundStation::~GroundStation() {
    if (!connected_stations_.empty()) {
        std::cout << "[GROUND] Disconnecting from " 
                  << connected_stations_.size() << " stations" << std::endl;
    }
}

bool GroundStation::connectToNetwork(const std::vector<std::string>& stations) {
    connected_stations_ = stations;
    network_latency_ms_ = 15.0 + (std::rand() % 50);
    std::cout << "[GROUND] Connected to " << stations.size() 
              << " ground stations (latency: " << network_latency_ms_ << "ms)" << std::endl;
    return true;
}

std::vector<SensorPacket> GroundStation::receiveFromNetwork() {
    std::vector<SensorPacket> packets;
    
    for (const auto& station : connected_stations_) {
        if (std::rand() % 3 == 0) { // 33% chance of data from each station
            SensorPacket packet;
            packet.sensor_id = "GROUND-" + station;
            packet.type = "GROUND";
            packet.latitude = 35.0 + (std::rand() % 1000) / 100.0;
            packet.longitude = -95.0 + (std::rand() % 1000) / 100.0;
            packet.timestamp = std::chrono::system_clock::now();
            packet.reflectivity_dbz = 30.0 + (std::rand() % 40);
            packet.rotation_velocity = (std::rand() % 20) - 10;
            packet.velocity = 10.0 + (std::rand() % 20);
            packet.direction = std::rand() % 360;
            
            packets.push_back(packet);
        }
    }
    
    return packets;
}

// Drone Swarm Implementation
DroneSwarm::DroneSwarm(int count) 
    : drone_count_(count), swarm_active_(false) {
    for (int i = 0; i < drone_count_ && i < 10; i++) {
        drone_altitudes_[i] = 500.0 + (i * 100);
    }
}

DroneSwarm::~DroneSwarm() {
    if (swarm_active_) {
        recallSwarm();
    }
}

bool DroneSwarm::deploySwarm(double base_lat, double base_lon) {
    std::cout << "[DRONE] Deploying swarm of " << drone_count_ 
              << " drones at (" << base_lat << ", " << base_lon << ")" << std::endl;
    swarm_active_ = true;
    return true;
}

std::vector<SensorPacket> DroneSwarm::collectSwarmData() {
    std::vector<SensorPacket> packets;
    
    if (!swarm_active_) {
        return packets;
    }
    
    for (int i = 0; i < drone_count_ && i < 10; i++) {
        if (std::rand() % 4 != 0) { // 75% success rate per drone
            SensorPacket packet;
            packet.sensor_id = "DRONE-" + std::to_string(i);
            packet.type = "DRONE";
            packet.latitude = 36.0 + (i * 0.1) + (std::rand() % 50) / 1000.0;
            packet.longitude = -96.0 + (i * 0.1) + (std::rand() % 50) / 1000.0;
            packet.timestamp = std::chrono::system_clock::now();
            packet.reflectivity_dbz = 35.0 + (std::rand() % 35);
            packet.rotation_velocity = (std::rand() % 25) - 12;
            packet.velocity = 8.0 + (std::rand() % 15);
            packet.direction = std::rand() % 360;
            
            // Drone-specific altitude data encoded in raw data
            packet.raw_data.resize(64);
            std::memcpy(packet.raw_data.data(), &drone_altitudes_[i], sizeof(double));
            
            packets.push_back(packet);
        }
    }
    
    return packets;
}

void DroneSwarm::recallSwarm() {
    std::cout << "[DRONE] Recalling all drones" << std::endl;
    swarm_active_ = false;
}

int DroneSwarm::getActiveDroneCount() const {
    if (!swarm_active_) return 0;
    return drone_count_;
}

// C-compatible interface implementations
extern "C" {

void* lun_sensor_create_radar(int id, double lat, double lon) {
    return new RadarSensor(id, lat, lon);
}

void lun_sensor_destroy(void* sensor) {
    delete static_cast<RadarSensor*>(sensor);
}

SensorPacket* lun_sensor_capture(void* sensor) {
    RadarSensor* rs = static_cast<RadarSensor*>(sensor);
    SensorPacket* packet = new SensorPacket(rs->captureData());
    return packet;
}

void lun_sensor_free_packet(SensorPacket* packet) {
    delete packet;
}

} // extern "C"

} // namespace sensors
} // namespace lun
