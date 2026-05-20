# 🌪️ LUN - Advanced Tornado Detection System

## Overview
**LUN** is a complex, offline-capable tornado detection and tracking system built for professional storm chasers. It combines multiple programming paradigms (C++, C-compatible interfaces) with AI-powered prediction algorithms to provide real-time tornado monitoring, escape route calculation, and dissipation timing.

## Features

### Core Capabilities
- **Global Detection**: Detects tornadoes anywhere in the world (simulated in offline mode)
- **EF Scale Classification**: Real-time EF0-EF6 rating based on wind speed and damage indicators
- **Live Position Tracking**: Continuous updates of tornado coordinates, speed, and direction
- **AI-Powered Predictions**: Neural network and LSTM-based intensity and path forecasting
- **Escape Route Generation**: Three calculated escape routes (Alpha, Beta, Gamma) with safety ratings
- **Dissipation Timer**: Countdown until predicted tornado dissipation
- **Multi-Sensor Fusion**: Integrates radar, satellite, ground station, and drone swarm data
- **Offline Operation**: Fully functional without internet connectivity

### Technical Architecture
- **C++17 Core**: High-performance multithreaded engine
- **C-Compatible API**: External hardware integration via `extern "C"` interfaces
- **Modular Design**: Separated core, sensors, AI, and UI components
- **Real-time Processing**: Concurrent sensor data processing and tornado tracking
- **Data Logging**: Binary event storage for post-analysis

## Project Structure

```
lun/
├── CMakeLists.txt          # Build configuration
├── README.md               # This file
├── core/
│   ├── lun_core.h          # Core data structures and interfaces
│   ├── lun_core.cpp        # Utility functions implementation
│   ├── lun_engine.h        # Main engine class definition
│   └── lun_engine.cpp      # Engine implementation with simulation
├── sensors/
│   ├── sensor_interface.h  # Sensor module definitions
│   └── sensor_interface.cpp # Radar, satellite, ground, drone implementations
├── ai/
│   ├── ai_predictor.h      # AI/ML prediction models
│   └── ai_predictor.cpp    # Neural network, LSTM, ensemble predictor
├── cli/
│   └── main.cpp            # Terminal UI and main entry point
├── data/                   # Runtime data storage
│   ├── lun_system.log      # System logs
│   └── tornado_events.dat  # Binary event data
└── build/                  # Build artifacts (generated)
```

## Building from Source

### Prerequisites
- CMake 3.15 or higher
- C++17 compatible compiler (GCC 8+, Clang 7+, MSVC 2019+)
- POSIX threads (pthreads)
- Make or Ninja build system

### Build Instructions

```bash
# Navigate to LUN directory
cd lun

# Create build directory
mkdir -p build
cd build

# Configure with CMake
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
make -j$(nproc)

# Install (optional)
sudo make install
```

### Build Options

```bash
# Debug build
cmake .. -DCMAKE_BUILD_TYPE=Debug

# Custom install prefix
cmake .. -DCMAKE_INSTALL_PREFIX=/opt/lun

# Specific compiler
cmake .. -DCMAKE_CXX_COMPILER=g++-11
```

## Running LUN

### Start the System
```bash
cd build
./lun_system
```

### Controls
- **Ctrl+C**: Graceful shutdown
- The system automatically detects and tracks tornadoes
- UI refreshes every 5 seconds
- Sensor data collected every 10 seconds

## Output Display

The terminal UI shows:
1. **Active Tornadoes List**: EF rating, position, wind speed, direction, time remaining
2. **Escape Routes**: Three calculated safe evacuation paths
3. **AI Analysis**: 30-minute predictions for intensity, path, and dissipation probability
4. **Sensor Status**: Connected ground stations, network latency, active drones

## API Reference

### Core Interface (`LunCore`)
```cpp
// Create instance
auto core = LunCore::create();

// Initialize
core->initialize(config);

// Start/Stop
core->start();
core->stop();

// Get tornado data
auto tornadoes = core->getActiveTornadoes();
auto tornado = core->getTornadoById(id);

// Process sensor data
core->processSensorData(packet);

// Calculate escape routes
auto routes = core->calculateEscapeRoutes(tornado);

// Predict dissipation
auto time_left = core->predictDissipationTime(tornado);
```

### Sensor Interface (C-compatible)
```c
// Create radar sensor
void* radar = lun_sensor_create_radar(1, 35.5, -97.5);

// Capture data
SensorPacket* packet = lun_sensor_capture(radar);

// Cleanup
lun_sensor_free_packet(packet);
lun_sensor_destroy(radar);
```

### AI Predictor
```cpp
ai::TornadoPredictor predictor;
predictor.loadModel("models/tornado_v2.dat");

// Predictions
double intensity = predictor.predictIntensity(tornado, 30); // 30 minutes ahead
auto path = predictor.predictPath(tornado, 30);
double prob = predictor.predictDissipationProbability(tornado);
EFScale future_ef = predictor.predictEFScaleEvolution(tornado, 30);

// Pattern detection
bool has_hook = predictor.detectHookEcho(radar_data);
bool has_meso = predictor.detectMesocyclone(radar_data);
double tornado_prob = predictor.calculateTornadoProbability(sensor_fusion);
```

## Configuration

### LunConfig Structure
```cpp
LunConfig config;
config.offline_mode = true;           // Offline operation
config.simulation_enabled = true;     // Enable mock tornado generation
config.update_interval_ms = 1000;     // Update frequency
config.detection_radius_km = 500.0;   // Detection range
config.data_directory = "./data";     // Data storage path
config.enable_ai_prediction = true;   // AI predictions on/off
config.enable_escape_routing = true;  // Escape route calculation
```

## Data Formats

### TornadoData Structure
- `id`: Unique UUID identifier
- `latitude/longitude`: Current position
- `wind_speed_mph`: Maximum wind speed
- `movement_speed_mph`: Storm movement speed
- `movement_direction_degrees`: Movement direction (0-360°)
- `width_meters`: Tornado width
- `ef_rating`: Enhanced Fujita scale (EF0-EF6)
- `escape_routes`: Vector of three escape route strings
- `predicted_dissipation`: Timestamp of expected dissipation
- `path_history`: Historical position track

### Log Files
- `lun_system.log`: Human-readable system events
- `tornado_events.dat`: Binary tornado event data for analysis

## Integration Guide

### Adding Real Sensor Data
Replace the simulation loop in `lun_engine.cpp` with actual sensor readings:

```cpp
// Example: Connect to NWS radar feed
void LunEngine::processRealRadarData() {
    // Connect to radar API
    // Parse NEXRAD data
    // Create SensorPacket objects
    // Call processSensorData()
}
```

### Hardware Integration
Use the C-compatible interface for external devices:

```c
#include "sensor_interface.h"

int main() {
    void* radar = lun_sensor_create_radar(1, lat, lon);
    // Interface with hardware
    lun_sensor_destroy(radar);
    return 0;
}
```

## Safety Disclaimer

⚠️ **IMPORTANT**: This system is a tool for storm chasers and meteorological professionals. 
- Always follow National Weather Service warnings
- Never rely solely on automated systems for safety decisions
- Maintain situational awareness at all times
- Have multiple escape routes planned
- This software does not replace official weather services

## Version History

### v2.5.1 (Current)
- Multi-threaded tornado tracking engine
- AI-powered intensity and path prediction
- Neural network and LSTM models
- Multi-sensor fusion (radar, satellite, ground, drone)
- C-compatible hardware interface
- Offline simulation mode
- Real-time escape route calculation
- EF0-EF6 classification support

## License

Proprietary - For authorized storm chasing operations only.

## Support

For technical support and integration assistance, contact the LUN development team.

---

**LUN System** - Advanced Tornado Detection for Professional Storm Chasers
*"Seeing the unseen, predicting the unpredictable"*
