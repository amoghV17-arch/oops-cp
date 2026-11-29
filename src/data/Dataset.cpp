#include "Dataset.hpp"
#include <sstream>
#include <algorithm>
#include <random>
#include <set>
#include <cmath>

using namespace std;

// Helper: Trim whitespace
string Dataset::trim(const string& str)
{
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == string::npos)
    {
        return "";
    }
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

// Helper: Check if cell represents a missing value
bool Dataset::isMissingValue(const string& val)
{
    string s = trim(val);
    if (s.empty()) return true;
    if (s == "NA" || s == "N/A" || s == "n/a" || s == "na") return true;
    if (s == "NaN" || s == "nan" || s == "NAN") return true;
    if (s == "null" || s == "NULL") return true;
    if (s == "?") return true;
    return false;
}

// Helper: Parse double strictly
bool Dataset::parseNumber(const string& s, double& outVal)
{
    string str = trim(s);
    if (str.empty()) return false;
    char* end = nullptr;
    outVal = strtod(str.c_str(), &end);
    if (end == str.c_str() || *end != '\0')
    {
        return false;
    }
    return !std::isnan(outVal) && !std::isinf(outVal);
}

// Helper: Detect delimiter from the first line
char Dataset::detectDelimiter(const string& headerLine)
{
    int comma = 0;
    int semi = 0;
    int tab = 0;
    bool inQuotes = false;

    for (size_t i = 0; i < headerLine.size(); ++i)
    {
        char c = headerLine[i];
        if (c == '"')
        {
            inQuotes = !inQuotes;
        }
        else if (!inQuotes)
        {
            if (c == ',') comma++;
            else if (c == ';') semi++;
            else if (c == '\t') tab++;
        }
    }

    if (semi > comma && semi > tab) return ';';
    if (tab > comma && tab > semi) return '\t';
    return ',';
}

// OOP: Default Constructor
Dataset::Dataset()
{
    fileName = "";
    delimiter = ',';
    selectedTarget = "";
}

// OOP: Parameterized Constructor
Dataset::Dataset(const string& name)
{
    fileName = name;
    delimiter = ',';
    selectedTarget = "";
}

// OOP: Copy Constructor
Dataset::Dataset(const Dataset& other)
{
    fileName = other.fileName;
    delimiter = other.delimiter;
    header = other.header;
    rawData = other.rawData;
    loadWarnings = other.loadWarnings;
    selectedTarget = other.selectedTarget;
    selectedFeatures = other.selectedFeatures;
}

// OOP: Destructor
Dataset::~Dataset()
{
}

// Assignment Operator
Dataset& Dataset::operator=(const Dataset& other)
{
    if (this != &other)
    {
        fileName = other.fileName;
        delimiter = other.delimiter;
        header = other.header;
        rawData = other.rawData;
        loadWarnings = other.loadWarnings;
        selectedTarget = other.selectedTarget;
        selectedFeatures = other.selectedFeatures;
    }
    return *this;
}

// OOP: File Handling - using ifstream
void Dataset::loadFromFile(const string& filePath)
{
    ifstream fin(filePath.c_str(), ios::in | ios::binary);
    if (!fin.is_open())
    {
        throw DataException("Failed to open file: " + filePath);
    }
    ostringstream ss;
    ss << fin.rdbuf();
    fin.close();

    // Extract file name from path
    string name = filePath;
    size_t pos = name.find_last_of("/\\");
    if (pos != string::npos)
    {
        name = name.substr(pos + 1);
    }

    loadFromText(name, ss.str());
}

// CSV Parser
void Dataset::loadFromText(const string& name, const string& text)
{
    fileName = name;
    header.clear();
    rawData.clear();
    loadWarnings.clear();
    selectedTarget = "";
    selectedFeatures.clear();

    if (text.empty())
    {
        throw DataException("File is empty");
    }

    // Strip UTF-8 BOM if present
    string cleanText = text;
    if (cleanText.size() >= 3 &&
        static_cast<unsigned char>(cleanText[0]) == 0xEF &&
        static_cast<unsigned char>(cleanText[1]) == 0xBB &&
        static_cast<unsigned char>(cleanText[2]) == 0xBF)
    {
        cleanText = cleanText.substr(3);
    }

    // Detect delimiter from first non-empty line
    string firstLine = "";
    size_t firstNewline = cleanText.find_first_of("\r\n");
    if (firstNewline != string::npos)
    {
        firstLine = cleanText.substr(0, firstNewline);
    }
    else
    {
        firstLine = cleanText;
    }
    delimiter = detectDelimiter(firstLine);

    // Parse all rows handling quotes and escaped quotes
    vector<vector<string>> allRows;
    vector<string> currentRow;
    string currentCell = "";
    bool inQuotes = false;
    int currentLineNumber = 1;
    vector<int> rowLineNumbers;
    int rowStartLine = 1;

    for (size_t i = 0; i < cleanText.size(); ++i)
    {
        char c = cleanText[i];

        if (c == '\n')
        {
            currentLineNumber++;
        }

        if (inQuotes)
        {
            if (c == '"')
            {
                // Check for escaped quote ""
                if (i + 1 < cleanText.size() && cleanText[i + 1] == '"')
                {
                    currentCell += '"';
                    i++; // Skip the second quote
                }
                else
                {
                    inQuotes = false;
                }
            }
            else
            {
                currentCell += c;
            }
        }
        else
        {
            if (c == '"')
            {
                inQuotes = true;
            }
            else if (c == delimiter)
            {
                currentRow.push_back(trim(currentCell));
                currentCell = "";
            }
            else if (c == '\r')
            {
                // Skip \r; \n will finalize row or handle \r\n
                if (i + 1 < cleanText.size() && cleanText[i + 1] == '\n')
                {
                    // Let the '\n' in next iteration handle end of line
                    continue;
                }
                else
                {
                    // Standalone '\r'
                    currentRow.push_back(trim(currentCell));
                    currentCell = "";
                    if (!currentRow.empty())
                    {
                        // Check if row is not just empty
                        bool anyNonEmpty = false;
                        for (const auto& f : currentRow)
                        {
                            if (!f.empty()) { anyNonEmpty = true; break; }
                        }
                        if (anyNonEmpty)
                        {
                            allRows.push_back(currentRow);
                            rowLineNumbers.push_back(rowStartLine);
                        }
                    }
                    currentRow.clear();
                    rowStartLine = currentLineNumber + 1;
                }
            }
            else if (c == '\n')
            {
                currentRow.push_back(trim(currentCell));
                currentCell = "";
                if (!currentRow.empty())
                {
                    bool anyNonEmpty = false;
                    for (const auto& f : currentRow)
                    {
                        if (!f.empty()) { anyNonEmpty = true; break; }
                    }
                    if (anyNonEmpty)
                    {
                        allRows.push_back(currentRow);
                        rowLineNumbers.push_back(rowStartLine);
                    }
                }
                currentRow.clear();
                rowStartLine = currentLineNumber;
            }
            else
            {
                currentCell += c;
            }
        }
    }

    // Flush last cell and row if not empty
    if (!currentCell.empty() || !currentRow.empty())
    {
        currentRow.push_back(trim(currentCell));
        bool anyNonEmpty = false;
        for (const auto& f : currentRow)
        {
            if (!f.empty()) { anyNonEmpty = true; break; }
        }
        if (anyNonEmpty)
        {
            allRows.push_back(currentRow);
            rowLineNumbers.push_back(rowStartLine);
        }
    }

    if (allRows.empty())
    {
        throw DataException("CSV contains no valid data rows");
    }

    // Process header
    vector<string> rawHeader = allRows[0];
    vector<string> cleanHeader;
    set<string> seenNames;

    for (size_t j = 0; j < rawHeader.size(); ++j)
    {
        string name = rawHeader[j];
        if (name.empty())
        {
            name = "column_" + to_string(j + 1);
            loadWarnings.push_back("Empty column name at index " + to_string(j) + " renamed to '" + name + "'");
        }
        if (seenNames.count(name) > 0)
        {
            int suffix = 2;
            string candidate = name + "_" + to_string(suffix);
            while (seenNames.count(candidate) > 0)
            {
                suffix++;
                candidate = name + "_" + to_string(suffix);
            }
            loadWarnings.push_back("Duplicate column header '" + name + "' renamed to '" + candidate + "'");
            name = candidate;
        }
        seenNames.insert(name);
        cleanHeader.push_back(name);
    }
    header = cleanHeader;

    // Check data rows
    size_t expectedCols = header.size();
    for (size_t r = 1; r < allRows.size(); ++r)
    {
        if (allRows[r].size() != expectedCols)
        {
            int lineNum = rowLineNumbers[r];
            throw DataException("Ragged row at line " + to_string(lineNum) +
                                ": expected " + to_string(expectedCols) +
                                " columns, got " + to_string(allRows[r].size()));
        }
        rawData.push_back(allRows[r]);
    }
}

// Getters
string Dataset::getFileName() const { return fileName; }
char Dataset::getDelimiter() const { return delimiter; }
size_t Dataset::getRowCount() const { return rawData.size(); }
size_t Dataset::getColCount() const { return header.size(); }
vector<string> Dataset::getHeader() const { return header; }
vector<string> Dataset::getLoadWarnings() const { return loadWarnings; }
vector<vector<string>> Dataset::getRawData() const { return rawData; }

vector<vector<string>> Dataset::getPreview(size_t limit) const
{
    vector<vector<string>> preview;
    size_t count = min(limit, rawData.size());
    for (size_t i = 0; i < count; ++i)
    {
        preview.push_back(rawData[i]);
    }
    return preview;
}

// Overloaded columnIndex methods
int Dataset::columnIndex(const string& name) const
{
    for (size_t i = 0; i < header.size(); ++i)
    {
        if (header[i] == name)
        {
            return static_cast<int>(i);
        }
    }
    return -1;
}

string Dataset::columnIndex(int index) const
{
    if (index >= 0 && static_cast<size_t>(index) < header.size())
    {
        return header[index];
    }
    return "";
}

// Compute ColumnInfo for each column
vector<ColumnInfo> Dataset::getColumns() const
{
    vector<ColumnInfo> cols;
    size_t numCols = header.size();
    size_t numRows = rawData.size();

    for (size_t j = 0; j < numCols; ++j)
    {
        ColumnInfo info;
        info.index = static_cast<int>(j);
        info.name = header[j];
        info.missing = 0;
        info.min = 0.0;
        info.max = 0.0;
        info.mean = 0.0;

        int validCount = 0;
        bool allNumeric = true;
        set<double> distinctNumericVals;
        double minVal = 1e300;
        double maxVal = -1e300;
        double sumVal = 0.0;

        for (size_t i = 0; i < numRows; ++i)
        {
            const string& cell = rawData[i][j];
            if (isMissingValue(cell))
            {
                info.missing++;
            }
            else
            {
                double num;
                if (parseNumber(cell, num))
                {
                    validCount++;
                    sumVal += num;
                    if (num < minVal) minVal = num;
                    if (num > maxVal) maxVal = num;
                    distinctNumericVals.insert(num);
                }
                else
                {
                    allNumeric = false;
                }
            }
        }

        if (info.missing == static_cast<int>(numRows))
        {
            info.type = "empty";
        }
        else if (allNumeric)
        {
            if (distinctNumericVals.size() <= 1)
            {
                info.type = "constant";
            }
            else
            {
                info.type = "numeric";
            }
            if (validCount > 0)
            {
                info.min = minVal;
                info.max = maxVal;
                info.mean = sumVal / static_cast<double>(validCount);
            }
        }
        else
        {
            info.type = "text";
        }

        cols.push_back(info);
    }

    return cols;
}

string Dataset::getSelectedTarget() const { return selectedTarget; }
vector<string> Dataset::getSelectedFeatures() const { return selectedFeatures; }

// Select Target and Features
SelectionResult Dataset::selectColumns(const string& target, const vector<string>& features)
{
    SelectionResult result;
    result.rowsWithMissingTarget = 0;
    result.rowsWithMissingFeatures = 0;

    int tIdx = columnIndex(target);
    if (tIdx < 0)
    {
        throw DataException("Target column '" + target + "' does not exist");
    }

    vector<ColumnInfo> colInfos = getColumns();
    if (colInfos[tIdx].type != "numeric")
    {
        throw DataException("Target column '" + target + "' must be numeric (found: " + colInfos[tIdx].type + ")");
    }

    selectedFeatures.clear();

    for (const string& feat : features)
    {
        if (feat == target)
        {
            result.skipped.push_back({feat, "Target cannot also be a feature"});
            continue;
        }

        int fIdx = columnIndex(feat);
        if (fIdx < 0)
        {
            result.skipped.push_back({feat, "Column does not exist"});
            continue;
        }

        const ColumnInfo& info = colInfos[fIdx];
        if (info.type != "numeric")
        {
            if (info.type == "constant")
            {
                result.skipped.push_back({feat, "Column has constant value"});
            }
            else
            {
                result.skipped.push_back({feat, "Column is not numeric (type: " + info.type + ")"});
            }
            continue;
        }

        selectedFeatures.push_back(feat);
    }

    if (selectedFeatures.empty())
    {
        throw DataException("No valid numeric feature columns selected");
    }

    selectedTarget = target;

    // Count missing target and feature rows
    vector<int> featIndices;
    for (const string& f : selectedFeatures)
    {
        featIndices.push_back(columnIndex(f));
    }

    for (size_t i = 0; i < rawData.size(); ++i)
    {
        if (isMissingValue(rawData[i][tIdx]))
        {
            result.rowsWithMissingTarget++;
        }
        else
        {
            bool hasMissingFeat = false;
            for (int fIdx : featIndices)
            {
                if (isMissingValue(rawData[i][fIdx]))
                {
                    hasMissingFeat = true;
                    break;
                }
            }
            if (hasMissingFeat)
            {
                result.rowsWithMissingFeatures++;
            }
        }
    }

    return result;
}

// Prepare Train and Test splits with Missing Value policy
PreparedData Dataset::prepare(const string& missingPolicy, double testRatio, unsigned int seed)
{
    if (selectedTarget.empty() || selectedFeatures.empty())
    {
        throw DataException("Target and features must be selected before calling prepare()");
    }

    if (testRatio < 0.1 || testRatio > 0.5)
    {
        throw DataException("Test ratio must be between 0.1 and 0.5");
    }

    int tIdx = columnIndex(selectedTarget);
    vector<int> fIndices;
    for (const string& f : selectedFeatures)
    {
        fIndices.push_back(columnIndex(f));
    }

    // Step 1: Drop rows with missing target
    vector<size_t> validTargetRows;
    int rowsDroppedMissingTarget = 0;

    for (size_t i = 0; i < rawData.size(); ++i)
    {
        if (isMissingValue(rawData[i][tIdx]))
        {
            rowsDroppedMissingTarget++;
        }
        else
        {
            validTargetRows.push_back(i);
        }
    }

    if (validTargetRows.size() < 10)
    {
        throw DataException("Dataset has fewer than 10 usable rows (" + to_string(validTargetRows.size()) + ")");
    }

    // Step 2: Shuffle row indices with mt19937(seed)
    mt19937 g(seed);
    shuffle(validTargetRows.begin(), validTargetRows.end(), g);

    // Step 3: Split into train and test
    size_t totalUsable = validTargetRows.size();
    size_t testCount = static_cast<size_t>(round(static_cast<double>(totalUsable) * testRatio));
    if (testCount < 2)
    {
        testCount = 2;
    }
    size_t trainCount = totalUsable - testCount;

    if (trainCount <= selectedFeatures.size() + 1)
    {
        throw DataException("Insufficient training rows (" + to_string(trainCount) +
                            ") for " + to_string(selectedFeatures.size()) + " features");
    }

    vector<size_t> trainIndices(validTargetRows.begin(), validTargetRows.begin() + trainCount);
    vector<size_t> testIndices(validTargetRows.begin() + trainCount, validTargetRows.end());

    int rowsFilledMean = 0;
    vector<size_t> finalTrainIndices;
    vector<size_t> finalTestIndices;
    vector<vector<double>> trainXValues;
    vector<double> trainYValues;
    vector<vector<double>> testXValues;
    vector<double> testYValues;

    if (missingPolicy == "drop")
    {
        for (size_t rowIdx : trainIndices)
        {
            bool hasMissing = false;
            for (int fIdx : fIndices)
            {
                if (isMissingValue(rawData[rowIdx][fIdx]))
                {
                    hasMissing = true;
                    break;
                }
            }
            if (!hasMissing)
            {
                finalTrainIndices.push_back(rowIdx);
            }
        }

        for (size_t rowIdx : testIndices)
        {
            bool hasMissing = false;
            for (int fIdx : fIndices)
            {
                if (isMissingValue(rawData[rowIdx][fIdx]))
                {
                    hasMissing = true;
                    break;
                }
            }
            if (!hasMissing)
            {
                finalTestIndices.push_back(rowIdx);
            }
        }

        if (finalTrainIndices.size() <= selectedFeatures.size() + 1)
        {
            throw DataException("After dropping missing feature rows, insufficient training rows (" +
                                to_string(finalTrainIndices.size()) + ")");
        }
        if (finalTestIndices.size() < 2)
        {
            throw DataException("After dropping missing feature rows, insufficient test rows (" +
                                to_string(finalTestIndices.size()) + ")");
        }

        // Fill numeric values
        for (size_t r : finalTrainIndices)
        {
            vector<double> rowFeats;
            for (int fIdx : fIndices)
            {
                double v;
                parseNumber(rawData[r][fIdx], v);
                rowFeats.push_back(v);
            }
            trainXValues.push_back(rowFeats);
            double yVal;
            parseNumber(rawData[r][tIdx], yVal);
            trainYValues.push_back(yVal);
        }

        for (size_t r : finalTestIndices)
        {
            vector<double> rowFeats;
            for (int fIdx : fIndices)
            {
                double v;
                parseNumber(rawData[r][fIdx], v);
                rowFeats.push_back(v);
            }
            testXValues.push_back(rowFeats);
            double yVal;
            parseNumber(rawData[r][tIdx], yVal);
            testYValues.push_back(yVal);
        }
    }
    else // policy == "mean"
    {
        // Compute mean of each feature from TRAINING rows only
        vector<double> trainFeatureMeans(selectedFeatures.size(), 0.0);
        for (size_t j = 0; j < fIndices.size(); ++j)
        {
            int fIdx = fIndices[j];
            double sum = 0.0;
            int count = 0;
            for (size_t rowIdx : trainIndices)
            {
                if (!isMissingValue(rawData[rowIdx][fIdx]))
                {
                    double v;
                    if (parseNumber(rawData[rowIdx][fIdx], v))
                    {
                        sum += v;
                        count++;
                    }
                }
            }
            if (count == 0)
            {
                throw DataException("All training rows missing for feature '" + selectedFeatures[j] + "'");
            }
            trainFeatureMeans[j] = sum / static_cast<double>(count);
        }

        // Populate train rows, filling missing with trainFeatureMeans
        for (size_t rowIdx : trainIndices)
        {
            bool filledInThisRow = false;
            vector<double> rowFeats;
            for (size_t j = 0; j < fIndices.size(); ++j)
            {
                int fIdx = fIndices[j];
                if (isMissingValue(rawData[rowIdx][fIdx]))
                {
                    rowFeats.push_back(trainFeatureMeans[j]);
                    filledInThisRow = true;
                }
                else
                {
                    double v;
                    parseNumber(rawData[rowIdx][fIdx], v);
                    rowFeats.push_back(v);
                }
            }
            if (filledInThisRow)
            {
                rowsFilledMean++;
            }
            trainXValues.push_back(rowFeats);
            double yVal;
            parseNumber(rawData[rowIdx][tIdx], yVal);
            trainYValues.push_back(yVal);
        }

        // Populate test rows, filling missing with the SAME training feature means
        for (size_t rowIdx : testIndices)
        {
            bool filledInThisRow = false;
            vector<double> rowFeats;
            for (size_t j = 0; j < fIndices.size(); ++j)
            {
                int fIdx = fIndices[j];
                if (isMissingValue(rawData[rowIdx][fIdx]))
                {
                    rowFeats.push_back(trainFeatureMeans[j]);
                    filledInThisRow = true;
                }
                else
                {
                    double v;
                    parseNumber(rawData[rowIdx][fIdx], v);
                    rowFeats.push_back(v);
                }
            }
            if (filledInThisRow)
            {
                rowsFilledMean++;
            }
            testXValues.push_back(rowFeats);
            double yVal;
            parseNumber(rawData[rowIdx][tIdx], yVal);
            testYValues.push_back(yVal);
        }
    }

    size_t finalTrainCount = trainXValues.size();
    size_t finalTestCount = testXValues.size();
    size_t numFeats = selectedFeatures.size();

    PreparedData prep;
    prep.X_train = Matrix<double>(finalTrainCount, numFeats);
    prep.y_train = Matrix<double>(finalTrainCount, 1);
    prep.X_test = Matrix<double>(finalTestCount, numFeats);
    prep.y_test = Matrix<double>(finalTestCount, 1);

    for (size_t i = 0; i < finalTrainCount; ++i)
    {
        prep.y_train(i, 0) = trainYValues[i];
        for (size_t j = 0; j < numFeats; ++j)
        {
            prep.X_train(i, j) = trainXValues[i][j];
        }
    }

    for (size_t i = 0; i < finalTestCount; ++i)
    {
        prep.y_test(i, 0) = testYValues[i];
        for (size_t j = 0; j < numFeats; ++j)
        {
            prep.X_test(i, j) = testXValues[i][j];
        }
    }

    prep.rowsUsed = static_cast<int>(finalTrainCount + finalTestCount);
    prep.rowsDroppedMissingTarget = rowsDroppedMissingTarget;
    prep.rowsFilledMean = rowsFilledMean;
    prep.trainRows = static_cast<int>(finalTrainCount);
    prep.testRows = static_cast<int>(finalTestCount);

    return prep;
}
