#include "ModelIO.hpp"
#include <sstream>
#include <iomanip>
#include <cmath>
#include <filesystem>
#include <algorithm>

using namespace std;

// Check valid model name: alphanumeric, '_', '-'
bool ModelIO::isValidModelName(const string& name)
{
    if (name.empty())
    {
        return false;
    }
    for (char c : name)
    {
        if (!isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '-')
        {
            return false;
        }
    }
    return true;
}

// OOP: File Handling - Writing model file with ofstream
void ModelIO::save(const string& name,
                   const Regressor& reg,
                   int trainRows,
                   int testRows,
                   double mae,
                   double mse,
                   double rmse,
                   double r2)
{
    if (!isValidModelName(name))
    {
        throw ModelException("Invalid model name: '" + name + "'. Only alphanumeric, '_' and '-' allowed");
    }

    if (!reg.isTrained())
    {
        throw ModelException("Cannot save untrained model");
    }

    // Ensure models directory exists
    filesystem::create_directories("models");

    string filePath = "models/" + name + ".model";
    ofstream fout(filePath.c_str());
    if (!fout.is_open())
    {
        throw ModelException("Failed to open file for writing: " + filePath);
    }

    string typeStr = (reg.getModelName() == "SimpleLinearRegressor") ? "simple" : "multiple";

    fout << "PREDICTLIB_MODEL 1\n";
    fout << "type: " << typeStr << "\n";
    fout << "target: " << reg.getTargetName() << "\n";
    fout << "features: " << reg.getFeatureNames().size() << "\n";
    for (const string& feat : reg.getFeatureNames())
    {
        fout << feat << "\n";
    }

    fout << setprecision(17);
    fout << "intercept: " << reg.getIntercept() << "\n";
    fout << "coefficients:\n";
    for (double c : reg.getCoefficients())
    {
        fout << c << "\n";
    }

    fout << "train_rows: " << trainRows << "\n";
    fout << "test_rows: " << testRows << "\n";
    fout << "metrics_test: " << mae << " " << mse << " " << rmse << " " << r2 << "\n";

    fout.close();
}

// OOP: File Handling - Reading model file with ifstream
SavedModelData ModelIO::load(const string& name)
{
    if (!isValidModelName(name))
    {
        throw ModelException("Invalid model name: '" + name + "'. Only alphanumeric, '_' and '-' allowed");
    }

    string filePath = "models/" + name + ".model";
    ifstream fin(filePath.c_str());
    if (!fin.is_open())
    {
        throw ModelException("Model file not found: " + filePath);
    }

    SavedModelData data;
    string line;

    // Line 1: Header verification
    if (!getline(fin, line) || line != "PREDICTLIB_MODEL 1")
    {
        throw ModelException("Invalid model file header in: " + filePath);
    }

    // Line 2: type
    if (!getline(fin, line) || line.rfind("type: ", 0) != 0)
    {
        throw ModelException("Missing or invalid type line in: " + filePath);
    }
    data.modelType = line.substr(6);
    if (data.modelType != "simple" && data.modelType != "multiple")
    {
        throw ModelException("Unknown model type '" + data.modelType + "' in: " + filePath);
    }

    // Line 3: target
    if (!getline(fin, line) || line.rfind("target: ", 0) != 0)
    {
        throw ModelException("Missing or invalid target line in: " + filePath);
    }
    data.target = line.substr(8);

    // Line 4: features count
    if (!getline(fin, line) || line.rfind("features: ", 0) != 0)
    {
        throw ModelException("Missing or invalid features count line in: " + filePath);
    }
    int numFeatures = 0;
    try
    {
        numFeatures = stoi(line.substr(10));
    }
    catch (...)
    {
        throw ModelException("Malformed features count in: " + filePath);
    }

    if (numFeatures <= 0)
    {
        throw ModelException("Feature count must be positive in: " + filePath);
    }
    if (data.modelType == "simple" && numFeatures != 1)
    {
        throw ModelException("Simple model must have exactly 1 feature in: " + filePath);
    }

    // Feature names
    for (int i = 0; i < numFeatures; ++i)
    {
        if (!getline(fin, line) || line.empty())
        {
            throw ModelException("Missing feature name in: " + filePath);
        }
        data.features.push_back(line);
    }

    // Intercept line
    if (!getline(fin, line) || line.rfind("intercept: ", 0) != 0)
    {
        throw ModelException("Missing or invalid intercept line in: " + filePath);
    }
    try
    {
        data.intercept = stod(line.substr(11));
    }
    catch (...)
    {
        throw ModelException("Malformed intercept value in: " + filePath);
    }
    if (std::isnan(data.intercept) || std::isinf(data.intercept))
    {
        throw ModelException("Intercept must be finite in: " + filePath);
    }

    // Coefficients header
    if (!getline(fin, line) || line != "coefficients:")
    {
        throw ModelException("Missing 'coefficients:' section in: " + filePath);
    }

    // Read coefficients
    for (int i = 0; i < numFeatures; ++i)
    {
        if (!getline(fin, line))
        {
            throw ModelException("Unexpected end of file while reading coefficients in: " + filePath);
        }
        double cVal;
        try
        {
            cVal = stod(line);
        }
        catch (...)
        {
            throw ModelException("Malformed coefficient value in: " + filePath);
        }
        if (std::isnan(cVal) || std::isinf(cVal))
        {
            throw ModelException("Coefficient value must be finite in: " + filePath);
        }
        data.coefficients.push_back(cVal);
    }

    // Train rows
    if (!getline(fin, line) || line.rfind("train_rows: ", 0) != 0)
    {
        throw ModelException("Missing train_rows in: " + filePath);
    }
    data.trainRows = stoi(line.substr(12));

    // Test rows
    if (!getline(fin, line) || line.rfind("test_rows: ", 0) != 0)
    {
        throw ModelException("Missing test_rows in: " + filePath);
    }
    data.testRows = stoi(line.substr(11));

    // Metrics test line
    if (!getline(fin, line) || line.rfind("metrics_test: ", 0) != 0)
    {
        throw ModelException("Missing metrics_test in: " + filePath);
    }
    istringstream mss(line.substr(14));
    mss >> data.mae >> data.mse >> data.rmse >> data.r2;

    fin.close();
    return data;
}

// List model files in models/ directory
vector<string> ModelIO::listModels()
{
    vector<string> modelNames;
    if (!filesystem::exists("models"))
    {
        return modelNames;
    }

    for (const auto& entry : filesystem::directory_iterator("models"))
    {
        if (entry.is_regular_file() && entry.path().extension() == ".model")
        {
            modelNames.push_back(entry.path().stem().string());
        }
    }
    sort(modelNames.begin(), modelNames.end());
    return modelNames;
}
