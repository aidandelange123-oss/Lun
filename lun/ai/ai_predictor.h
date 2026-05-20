#ifndef LUN_AI_PREDICTOR_H
#define LUN_AI_PREDICTOR_H

#include "lun_core.h"
#include <vector>
#include <map>
#include <deque>

namespace lun {
namespace ai {

// Neural Network Layer (Simplified for offline use)
struct NeuralLayer {
    std::vector<std::vector<double>> weights;
    std::vector<double> biases;
    std::string activation_type; // "relu", "sigmoid", "tanh"
    
    NeuralLayer() {}
    NeuralLayer(int input_size, int output_size, const std::string& activation);
    std::vector<double> forward(const std::vector<double>& input) const;
};

// LSTM Cell for Time Series Prediction
struct LSTMCell {
    std::vector<double> Wf, Wi, Wc, Wo; // Weight matrices
    std::vector<double> bf, bi, bc, bo; // Bias vectors
    
    LSTMCell() {}
    LSTMCell(int input_size, int hidden_size);
    std::pair<std::vector<double>, std::vector<double>> 
    step(const std::vector<double>& input, 
         const std::vector<double>& hidden, 
         const std::vector<double>& cell_state) const;
};

// Tornado Prediction Model
class TornadoPredictor {
private:
    std::vector<NeuralLayer> nn_layers_;
    std::vector<LSTMCell> lstm_cells_;
    bool trained_;
    std::string model_version_;
    
    // Historical data for pattern matching
    std::deque<std::vector<double>> historical_patterns_;
    std::map<std::string, double> pattern_weights_;
    
public:
    TornadoPredictor();
    ~TornadoPredictor();
    
    bool loadModel(const std::string& model_path);
    bool trainOnHistoricalData(const std::vector<TornadoData>& historical_tornadoes);
    
    // Prediction methods
    double predictIntensity(const TornadoData& current, int minutes_ahead) const;
    std::pair<double, double> predictPath(const TornadoData& current, int minutes_ahead) const;
    double predictDissipationProbability(const TornadoData& current) const;
    EFScale predictEFScaleEvolution(const TornadoData& current, int minutes_ahead) const;
    
    // Pattern recognition
    bool detectHookEcho(const std::vector<SensorPacket>& radar_data) const;
    bool detectMesocyclone(const std::vector<SensorPacket>& radar_data) const;
    double calculateTornadoProbability(const std::vector<SensorPacket>& sensor_fusion) const;
    
    // Model info
    std::string getModelVersion() const { return model_version_; }
    bool isTrained() const { return trained_; }
    void exportModel(const std::string& path) const;
};

// Ensemble Prediction System
class EnsemblePredictor {
private:
    std::vector<TornadoPredictor> models_;
    std::vector<double> model_weights_;
    
public:
    EnsemblePredictor();
    ~EnsemblePredictor();
    
    void addModel(TornadoPredictor model, double weight);
    std::vector<double> getEnsemblePrediction(const TornadoData& current, int minutes_ahead) const;
    double getConfidenceInterval() const;
};

// Machine Learning Utilities
class MLUtils {
public:
    static std::vector<double> normalize(const std::vector<double>& data);
    static std::vector<double> denormalize(const std::vector<double>& normalized, 
                                           const std::vector<double>& min_vals,
                                           const std::vector<double>& max_vals);
    static double sigmoid(double x);
    static double relu(double x);
    static double tanh_activation(double x);
    static std::vector<double> softmax(const std::vector<double>& x);
};

} // namespace ai
} // namespace lun

#endif // LUN_AI_PREDICTOR_H
