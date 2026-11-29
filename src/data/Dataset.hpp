#pragma once
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <utility>
#include "../matrix/Matrix.hpp"
#include "DataExceptions.hpp"

using namespace std;

// Column Metadata Structure
struct ColumnInfo
{
    int index;
    string name;
    string type;      // "numeric", "constant", "empty", "text"
    int missing;
    double min;
    double max;
    double mean;
};

// Selection Result Structure
struct SelectionResult
{
    int rowsWithMissingTarget;
    int rowsWithMissingFeatures;
    vector<string> warnings;
    vector<pair<string, string>> skipped; // name, reason
};

// Prepared Data Structure for model training
struct PreparedData
{
    Matrix<double> X_train;
    Matrix<double> y_train;
    Matrix<double> X_test;
    Matrix<double> y_test;
    int rowsUsed;
    int rowsDroppedMissingTarget;
    int rowsFilledMean;
    int trainRows;
    int testRows;
};

// OOP: Encapsulation - Dataset class manages CSV reading, validation and splitting
class Dataset
{
private:
    // OOP: Data members are private
    string fileName;
    char delimiter;
    vector<string> header;
    vector<vector<string>> rawData;
    vector<string> loadWarnings;

    string selectedTarget;
    vector<string> selectedFeatures;

    // Helper functions
    static bool isMissingValue(const string& val);
    static bool parseNumber(const string& s, double& outVal);
    static string trim(const string& str);
    static char detectDelimiter(const string& headerLine);

public:
    // OOP: Default Constructor
    Dataset();

    // OOP: Parameterized Constructor
    Dataset(const string& name);

    // OOP: Copy Constructor
    Dataset(const Dataset& other);

    // OOP: Destructor
    ~Dataset();

    // Assignment Operator
    Dataset& operator=(const Dataset& other);

    // OOP: File Handling - reads from file using ifstream
    void loadFromFile(const string& filePath);

    // In-memory loading and CSV parsing
    void loadFromText(const string& name, const string& text);

    // Getters
    string getFileName() const;
    char getDelimiter() const;
    size_t getRowCount() const;
    size_t getColCount() const;
    vector<string> getHeader() const;
    vector<string> getLoadWarnings() const;
    vector<vector<string>> getRawData() const;
    vector<vector<string>> getPreview(size_t limit = 20) const;
    vector<ColumnInfo> getColumns() const;

    string getSelectedTarget() const;
    vector<string> getSelectedFeatures() const;

    // OOP: Function Overloading for columnIndex
    int columnIndex(const string& name) const;
    string columnIndex(int index) const;

    // Feature and target selection
    SelectionResult selectColumns(const string& target, const vector<string>& features);

    // Data preparation with train/test split and missing value handling
    PreparedData prepare(const string& missingPolicy = "drop", double testRatio = 0.2, unsigned int seed = 42);
};
