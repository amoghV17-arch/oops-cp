#pragma once
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include "../regressors/Regressor.hpp"
#include "../metrics/Metrics.hpp"
#include "ModelExceptions.hpp"

using namespace std;

// Saved Model Metadata Structure
struct SavedModelData
{
    string modelType; // "simple" or "multiple"
    string target;
    vector<string> features;
    double intercept;
    vector<double> coefficients;
    int trainRows;
    int testRows;
    double mae;
    double mse;
    double rmse;
    double r2;
};

// OOP: File Handling and Model Persistence using ifstream and ofstream
class ModelIO
{
public:
    // Model name validation
    static bool isValidModelName(const string& name);

    // Save model to file in models/ directory
    static void save(const string& name,
                     const Regressor& reg,
                     int trainRows,
                     int testRows,
                     double mae,
                     double mse,
                     double rmse,
                     double r2);

    // Load model from file in models/ directory
    static SavedModelData load(const string& name);

    // List all available model names in models/ directory
    static vector<string> listModels();
};
