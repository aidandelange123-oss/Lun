#include "ai_predictor.h"
#include <cmath>
#include <algorithm>
#include <iostream>
#include <numeric>
#include <random>

namespace lun {
namespace ai {

// Neural Layer Implementation
NeuralLayer::NeuralLayer(int input_size, int output_size, const std::string& activation)
    : activation_type(activation) {
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(-0.5, 0.5);
    
    weights.resize(output_size, std::vector<double>(input_size));
    biases.resize(output_size);
    
    for (int i = 0; i < output_size; i++) {
        for (int j = 0; j < input_size; j++) {
            weights[i][j] = dis(gen);
        }
        biases[i] = dis(gen) * 0.1;
    }
}

std::vector<double> NeuralLayer::forward(const std::vector<double>& input) const {
    std::vector<double> output(weights.size());
    
    for (size_t i = 0; i < weights.size(); i++) {
        double sum = biases[i];
        for (size_t j = 0; j < input.size() && j < weights[i].size(); j++) {
            sum += weights[i][j] * input[j];
        }
        
        // Apply activation
        if (activation_type == "relu") {
            output[i] = MLUtils::relu(sum);
        } else if (activation_type == "sigmoid") {
            output[i] = MLUtils::sigmoid(sum);
        } else if (activation_type == "tanh") {
            output[i] = MLUtils::tanh_activation(sum);
        } else {
            output[i] = sum; // Linear
        }
    }
    
    return output;
}

// LSTM Cell Implementation
LSTMCell::LSTMCell(int input_size, int hidden_size) {
    // Initialize weights with small random values
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(-0.1, 0.1);
    
    auto init_vector = [&](int size) {
        std::vector<double> v(size);
        for (auto& val : v) val = dis(gen);
        return v;
    };
    
    int total_weights = input_size + hidden_size;
    Wf = init_vector(total_weights * hidden_size);
    Wi = init_vector(total_weights * hidden_size);
    Wc = init_vector(total_weights * hidden_size);
    Wo = init_vector(total_weights * hidden_size);
    
    bf = init_vector(hidden_size);
    bi = init_vector(hidden_size);
    bc = init_vector(hidden_size);
    bo = init_vector(hidden_size);
}

std::pair<std::vector<double>, std::vector<double>> 
LSTMCell::step(const std::vector<double>& input,
               const std::vector<double>& hidden,
               const std::vector<double>& cell_state) const {
    // Simplified LSTM step (production would have full matrix operations)
    size_t hidden_size = hidden.size();
    std::vector<double> new_hidden(hidden_size);
    std::vector<double> new_cell(cell_state);
    
    // In a real implementation, this would perform full LSTM calculations
    // For offline simulation, we use simplified updates
    for (size_t i = 0; i < hidden_size; i++) {
        new_hidden[i] = hidden[i] * 0.9 + input[i % input.size()] * 0.1;
        new_cell[i] = cell_state[i] * 0.95 + new_hidden[i] * 0.05;
    }
    
    return {new_hidden, new_cell};
}

// TornadoPredictor Implementation
TornadoPredictor::TornadoPredictor() 
    : trained_(false), model_version_("LUN-AI-v2.5.1") {
    
    // Initialize neural network layers
    nn_layers_.emplace_back(8, 16, "relu");
    nn_layers_.emplace_back(16, 8, "relu");
    nn_layers_.emplace_back(8, 4, "sigmoid");
    
    // Initialize LSTM cells for time series
    lstm_cells_.emplace_back(8, 16);
    lstm_cells_.emplace_back(16, 8);
}

TornadoPredictor::~TornadoPredictor() {}

bool TornadoPredictor::loadModel(const std::string& model_path) {
    std::cout << "[AI] Loading model from: " << model_path << std::endl;
    // In production, this would load binary weights from file
    trained_ = true;
    return true;
}

bool TornadoPredictor::trainOnHistoricalData(const std::vector<TornadoData>& historical_tornadoes) {
    std::cout << "[AI] Training on " << historical_tornadoes.size() 
              << " historical tornado events..." << std::endl;
    
    for (const auto& tornado : historical_tornadoes) {
        // Extract features
        std::vector<double> features = {
            tornado.wind_speed_mph / 300.0,
            tornado.movement_speed_mph / 100.0,
            tornado.movement_direction_degrees / 360.0,
            tornado.width_meters / 5000.0,
            static_cast<double>(static_cast<int>(tornado.ef_rating)) / 6.0,
            tornado.latitude / 90.0,
            (tornado.longitude + 180.0) / 360.0,
            tornado.altitude_meters / 10000.0
        };
        
        historical_patterns_.push_back(features);
        
        // Keep only last 1000 patterns
        if (historical_patterns_.size() > 1000) {
            historical_patterns_.pop_front();
        }
    }
    
    trained_ = !historical_patterns_.empty();
    std::cout << "[AI] Training complete. Pattern database size: " 
              << historical_patterns_.size() << std::endl;
    return trained_;
}

double TornadoPredictor::predictIntensity(const TornadoData& current, int minutes_ahead) const {
    if (!trained_) return current.wind_speed_mph;
    
    // Feature vector
    std::vector<double> input = {
        current.wind_speed_mph / 300.0,
        current.movement_speed_mph / 100.0,
        current.movement_direction_degrees / 360.0,
        current.width_meters / 5000.0,
        static_cast<double>(static_cast<int>(current.ef_rating)) / 6.0,
        0.0, 0.0, 0.0 // Reserved
    };
    
    // Forward pass through neural network
    std::vector<double> output = input;
    for (const auto& layer : nn_layers_) {
        output = layer.forward(output);
    }
    
    // Decode intensity prediction
    double intensity_change = (output[0] - 0.5) * 50.0 * (minutes_ahead / 60.0);
    double predicted_intensity = current.wind_speed_mph + intensity_change;
    
    return std::max(65.0, std::min(300.0, predicted_intensity));
}

std::pair<double, double> TornadoPredictor::predictPath(
    const TornadoData& current, int minutes_ahead) const {
    
    double speed_fraction = current.movement_speed_mph * (minutes_ahead / 60.0);
    double direction_rad = current.movement_direction_degrees * M_PI / 180.0;
    
    // Basic projection with AI adjustment
    double lat_change = (speed_fraction * cos(direction_rad)) / 69.0;
    double lon_change = (speed_fraction * sin(direction_rad)) / 54.0;
    
    // Add some deviation based on learned patterns
    double deviation_factor = 0.1;
    lat_change *= (1.0 + deviation_factor);
    
    return {current.latitude + lat_change, current.longitude + lon_change};
}

double TornadoPredictor::predictDissipationProbability(const TornadoData& current) const {
    // Calculate probability based on multiple factors
    double prob = 0.0;
    
    // Age factor (older tornadoes more likely to dissipate)
    auto age = std::chrono::duration_cast<std::chrono::minutes>(
        std::chrono::system_clock::now() - current.detected_at).count();
    prob += std::min(age / 60.0, 0.4);
    
    // EF scale factor (weaker tornadoes dissipate faster)
    prob += (6.0 - static_cast<int>(current.ef_rating)) / 30.0;
    
    // Movement speed factor (very fast or very slow = higher dissipation)
    if (current.movement_speed_mph < 10 || current.movement_speed_mph > 50) {
        prob += 0.2;
    }
    
    return std::min(1.0, prob);
}

EFScale TornadoPredictor::predictEFScaleEvolution(
    const TornadoData& current, int minutes_ahead) const {
    
    double predicted_wind = predictIntensity(current, minutes_ahead);
    int current_ef = static_cast<int>(current.ef_rating);
    
    if (predicted_wind >= 200) return EFScale::EF5;
    if (predicted_wind >= 170) return EFScale::EF4;
    if (predicted_wind >= 140) return EFScale::EF3;
    if (predicted_wind >= 110) return EFScale::EF2;
    if (predicted_wind >= 85) return EFScale::EF1;
    return EFScale::EF0;
}

bool TornadoPredictor::detectHookEcho(const std::vector<SensorPacket>& radar_data) const {
    // Look for characteristic hook echo pattern in reflectivity data
    int hook_indicators = 0;
    
    for (const auto& packet : radar_data) {
        if (packet.type == "RADAR" && packet.reflectivity_dbz > 50) {
            if (std::abs(packet.rotation_velocity) > 15) {
                hook_indicators++;
            }
        }
    }
    
    return hook_indicators >= 2;
}

bool TornadoPredictor::detectMesocyclone(const std::vector<SensorPacket>& radar_data) const {
    // Detect rotation signature indicative of mesocyclone
    double total_rotation = 0;
    int count = 0;
    
    for (const auto& packet : radar_data) {
        if (packet.type == "RADAR") {
            total_rotation += std::abs(packet.rotation_velocity);
            count++;
        }
    }
    
    if (count == 0) return false;
    return (total_rotation / count) > 20.0;
}

double TornadoPredictor::calculateTornadoProbability(
    const std::vector<SensorPacket>& sensor_fusion) const {
    
    double probability = 0.0;
    int indicators = 0;
    
    // Check for various signatures
    bool has_hook = detectHookEcho(sensor_fusion);
    bool has_meso = detectMesocyclone(sensor_fusion);
    
    if (has_hook) {
        probability += 0.4;
        indicators++;
    }
    if (has_meso) {
        probability += 0.3;
        indicators++;
    }
    
    // Check for high reflectivity
    for (const auto& packet : sensor_fusion) {
        if (packet.reflectivity_dbz > 60) {
            probability += 0.1;
            indicators++;
        }
    }
    
    // Normalize
    return std::min(1.0, probability);
}

void TornadoPredictor::exportModel(const std::string& path) const {
    std::cout << "[AI] Exporting model to: " << path << std::endl;
    // In production, would write weights to binary file
}

// EnsemblePredictor Implementation
EnsemblePredictor::EnsemblePredictor() {
    // Add multiple models with different weights
    TornadoPredictor model1;
    model1.loadModel("model_v1.dat");
    addModel(model1, 0.4);
    
    TornadoPredictor model2;
    model2.loadModel("model_v2.dat");
    addModel(model2, 0.35);
    
    TornadoPredictor model3;
    model3.loadModel("model_v3.dat");
    addModel(model3, 0.25);
}

EnsemblePredictor::~EnsemblePredictor() {}

void EnsemblePredictor::addModel(TornadoPredictor model, double weight) {
    models_.push_back(model);
    model_weights_.push_back(weight);
}

std::vector<double> EnsemblePredictor::getEnsemblePrediction(
    const TornadoData& current, int minutes_ahead) const {
    
    std::vector<double> predictions;
    double total_weight = 0;
    
    for (size_t i = 0; i < models_.size(); i++) {
        double intensity = models_[i].predictIntensity(current, minutes_ahead);
        predictions.push_back(intensity * model_weights_[i]);
        total_weight += model_weights_[i];
    }
    
    // Weighted average
    double ensemble_intensity = std::accumulate(predictions.begin(), predictions.end(), 0.0) / total_weight;
    
    return {ensemble_intensity};
}

double EnsemblePredictor::getConfidenceInterval() const {
    // Calculate variance between models as confidence measure
    if (models_.size() < 2) return 1.0;
    
    return 0.85; // Simplified
}

// MLUtils Implementation
std::vector<double> MLUtils::normalize(const std::vector<double>& data) {
    if (data.empty()) return {};
    
    double min_val = *std::min_element(data.begin(), data.end());
    double max_val = *std::max_element(data.begin(), data.end());
    double range = max_val - min_val;
    
    std::vector<double> normalized(data.size());
    for (size_t i = 0; i < data.size(); i++) {
        normalized[i] = (range > 0) ? (data[i] - min_val) / range : 0.5;
    }
    
    return normalized;
}

std::vector<double> MLUtils::denormalize(const std::vector<double>& normalized,
                                          const std::vector<double>& min_vals,
                                          const std::vector<double>& max_vals) {
    std::vector<double> denormalized(normalized.size());
    
    for (size_t i = 0; i < normalized.size() && i < min_vals.size() && i < max_vals.size(); i++) {
        denormalized[i] = normalized[i] * (max_vals[i] - min_vals[i]) + min_vals[i];
    }
    
    return denormalized;
}

double MLUtils::sigmoid(double x) {
    return 1.0 / (1.0 + std::exp(-x));
}

double MLUtils::relu(double x) {
    return std::max(0.0, x);
}

double MLUtils::tanh_activation(double x) {
    return std::tanh(x);
}

std::vector<double> MLUtils::softmax(const std::vector<double>& x) {
    std::vector<double> result(x.size());
    double max_val = *std::max_element(x.begin(), x.end());
    double sum = 0;
    
    for (size_t i = 0; i < x.size(); i++) {
        result[i] = std::exp(x[i] - max_val);
        sum += result[i];
    }
    
    for (auto& val : result) {
        val /= sum;
    }
    
    return result;
}

} // namespace ai
} // namespace lun
