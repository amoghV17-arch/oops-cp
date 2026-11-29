#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <map>
#include "../data/Dataset.hpp"
#include "../regressors/Regressor.hpp"
#include "../regressors/SimpleLinearRegressor.hpp"
#include "../regressors/MultipleLinearRegressor.hpp"
#include "../metrics/Metrics.hpp"
#include "../persistence/ModelIO.hpp"

using namespace std;

// Metric Scores
struct MetricScores
{
    double mae;
    double mse;
    double rmse;
    double r2;
};

// Coefficient Information
struct CoefficientInfo
{
    string name;
    double value;
    double standardized;
};

// Histogram data for residuals
struct HistogramData
{
    vector<double> edges;
    vector<int> counts;
};

// Regression line coordinates (Simple linear regression only)
struct LineData
{
    vector<double> x;
    vector<double> y;
};

// Actual vs Predicted points for charts
struct ScatterPoints
{
    vector<double> actual;
    vector<double> predicted;
    vector<double> x; // provided for simple linear regression
};

// Comprehensive Training Result
struct TrainResult
{
    string model; // "simple" or "multiple"
    string modelName;
    string fileName;
    string target;
    vector<string> features;
    int rowsUsed;
    int rowsDroppedMissingTarget;
    int rowsFilledMean;
    int trainRows;
    int testRows;
    double intercept;
    vector<CoefficientInfo> coefficients;
    MetricScores testMetrics;
    MetricScores trainMetrics;
    ScatterPoints points;
    LineData line;
    vector<double> residuals;
    HistogramData histogram;
    int pointsShown;
    vector<string> notes;
};

// Comparison Item
struct ModelComparisonItem
{
    string model;
    vector<string> features;
    MetricScores metrics;
};

// Winner Information
struct WinnerInfo
{
    string model;
    string metric;
    double margin;
};

// Comparison Result
struct CompareResult
{
    int rows;
    int trainRows;
    int testRows;
    vector<ModelComparisonItem> models;
    WinnerInfo winner;
};

// OOP: Encapsulation - Session class coordinates dataset, split, model fitting and predictions
class Session
{
private:
    // OOP: Data members are private
    Dataset dataset;
    PreparedData preparedData;
    // OOP: unique_ptr owns the Regressor polymorphic instance
    unique_ptr<Regressor> model;
    TrainResult lastTrainResult;

    bool hasDataset;
    bool hasModel;
    bool hasPreparedData;

    // Standard deviation helper
    static double computeStdDev(const vector<double>& values, double meanVal);

public:
    // OOP: Default Constructor
    Session();

    // Dataset operations
    void loadCsvText(const string& fileName, const string& text);
    void loadCsvFile(const string& filePath);
    SelectionResult select(const string& target, const vector<string>& features);

    // Training operation
    TrainResult train(const string& modelType,
                      const string& singleFeature = "",
                      double testRatio = 0.2,
                      unsigned int seed = 42,
                      const string& missingPolicy = "drop");

    // Single observation prediction
    double predict(const vector<double>& values) const;
    double predict(const map<string, double>& values) const;

    // Model comparison
    CompareResult compare(const string& simpleFeature,
                          const string& metric = "rmse",
                          double testRatio = 0.2,
                          unsigned int seed = 42,
                          const string& missingPolicy = "drop");

    // Model persistence
    string saveModel(const string& name);
    SavedModelData loadModel(const string& name);
    vector<string> listModels() const;

    // Status queries
    bool getHasDataset() const;
    bool getHasModel() const;
    const Dataset& getDataset() const;
    const TrainResult& getLastTrainResult() const;
    const Regressor* getModel() const;
};
