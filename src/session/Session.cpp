#include "Session.hpp"
#include <cmath>
#include <algorithm>

using namespace std;

// Standard deviation helper
double Session::computeStdDev(const vector<double>& values, double meanVal)
{
    if (values.size() <= 1)
    {
        return 0.0;
    }
    double sumSq = 0.0;
    for (double v : values)
    {
        double diff = v - meanVal;
        sumSq += diff * diff;
    }
    return std::sqrt(sumSq / static_cast<double>(values.size() - 1));
}

// OOP: Default Constructor
Session::Session()
{
    hasDataset = false;
    hasModel = false;
    hasPreparedData = false;
}

// Load CSV text
void Session::loadCsvText(const string& fileName, const string& text)
{
    dataset.loadFromText(fileName, text);
    hasDataset = true;
    hasPreparedData = false;
}

// Load CSV file
void Session::loadCsvFile(const string& filePath)
{
    dataset.loadFromFile(filePath);
    hasDataset = true;
    hasPreparedData = false;
}

// Select Target and Features
SelectionResult Session::select(const string& target, const vector<string>& features)
{
    if (!hasDataset)
    {
        throw DataException("No dataset loaded in session");
    }
    SelectionResult res = dataset.selectColumns(target, features);
    hasPreparedData = false;
    return res;
}

// Train Model (Simple or Multiple)
TrainResult Session::train(const string& modelType,
                           const string& singleFeature,
                           double testRatio,
                           unsigned int seed,
                           const string& missingPolicy)
{
    if (!hasDataset)
    {
        throw DataException("No dataset loaded in session");
    }

    // Step 1: Prepare the dataset split
    preparedData = dataset.prepare(missingPolicy, testRatio, seed);
    hasPreparedData = true;

    vector<string> allFeatures = dataset.getSelectedFeatures();
    string targetName = dataset.getSelectedTarget();

    Matrix<double> X_train_used;
    Matrix<double> X_test_used;
    vector<string> featuresUsed;

    // OOP: Polymorphic creation - only place that inspects modelType
    if (modelType == "simple")
    {
        string feat = singleFeature;
        if (feat.empty())
        {
            if (allFeatures.size() > 1)
            {
                throw ModelException("Feature must be specified for simple linear regression when multiple features are selected");
            }
            feat = allFeatures[0];
        }

        // Find index of chosen feature
        int fCol = -1;
        for (size_t j = 0; j < allFeatures.size(); ++j)
        {
            if (allFeatures[j] == feat)
            {
                fCol = static_cast<int>(j);
                break;
            }
        }
        if (fCol < 0)
        {
            throw ModelException("Selected feature '" + feat + "' was not found among selected features");
        }

        featuresUsed = { feat };

        // Build single-column training and testing feature matrices
        X_train_used = Matrix<double>(preparedData.trainRows, 1);
        for (int i = 0; i < preparedData.trainRows; ++i)
        {
            X_train_used(i, 0) = preparedData.X_train(i, fCol);
        }

        X_test_used = Matrix<double>(preparedData.testRows, 1);
        for (int i = 0; i < preparedData.testRows; ++i)
        {
            X_test_used(i, 0) = preparedData.X_test(i, fCol);
        }

        // Create polymorphic object
        model = make_unique<SimpleLinearRegressor>(feat, targetName);
    }
    else if (modelType == "multiple")
    {
        featuresUsed = allFeatures;
        X_train_used = preparedData.X_train;
        X_test_used = preparedData.X_test;

        // Create polymorphic object
        model = make_unique<MultipleLinearRegressor>(allFeatures, targetName);
    }
    else
    {
        throw ModelException("Unknown model type: '" + modelType + "'");
    }

    // OOP: Runtime Polymorphism - calling fit() through Regressor pointer
    model->fit(X_train_used, preparedData.y_train);
    hasModel = true;

    // OOP: Runtime Polymorphism - calling predict() through Regressor pointer
    Matrix<double> trainPred = model->predict(X_train_used);
    Matrix<double> testPred = model->predict(X_test_used);

    // Compute evaluation metrics
    MetricScores trainMetrics;
    trainMetrics.mae = Metrics::meanAbsoluteError(preparedData.y_train, trainPred);
    trainMetrics.mse = Metrics::meanSquaredError(preparedData.y_train, trainPred);
    trainMetrics.rmse = Metrics::rootMeanSquaredError(preparedData.y_train, trainPred);
    trainMetrics.r2 = Metrics::r2Score(preparedData.y_train, trainPred);

    MetricScores testMetrics;
    testMetrics.mae = Metrics::meanAbsoluteError(preparedData.y_test, testPred);
    testMetrics.mse = Metrics::meanSquaredError(preparedData.y_test, testPred);
    testMetrics.rmse = Metrics::rootMeanSquaredError(preparedData.y_test, testPred);
    testMetrics.r2 = Metrics::r2Score(preparedData.y_test, testPred);

    // Compute residuals on test set
    vector<double> residuals;
    for (int i = 0; i < preparedData.testRows; ++i)
    {
        residuals.push_back(preparedData.y_test(i, 0) - testPred(i, 0));
    }

    // Compute standardized coefficients
    vector<double> y_train_vals;
    for (int i = 0; i < preparedData.trainRows; ++i)
    {
        y_train_vals.push_back(preparedData.y_train(i, 0));
    }
    double y_mean = mean(y_train_vals);
    double sy = computeStdDev(y_train_vals, y_mean);

    vector<CoefficientInfo> coefInfos;
    for (size_t j = 0; j < featuresUsed.size(); ++j)
    {
        CoefficientInfo cinfo;
        cinfo.name = featuresUsed[j];
        cinfo.value = model->getCoefficients()[j];

        vector<double> xj_vals;
        for (int i = 0; i < preparedData.trainRows; ++i)
        {
            xj_vals.push_back(X_train_used(i, j));
        }
        double xj_mean = mean(xj_vals);
        double sxj = computeStdDev(xj_vals, xj_mean);

        if (sy > 1e-12)
        {
            cinfo.standardized = cinfo.value * (sxj / sy);
        }
        else
        {
            cinfo.standardized = 0.0;
        }
        coefInfos.push_back(cinfo);
    }

    // Residual histogram (10 bins)
    HistogramData hist;
    if (!residuals.empty())
    {
        double minR = *min_element(residuals.begin(), residuals.end());
        double maxR = *max_element(residuals.begin(), residuals.end());
        if (std::abs(maxR - minR) < 1e-9)
        {
            minR -= 1.0;
            maxR += 1.0;
        }
        double binWidth = (maxR - minR) / 10.0;
        for (int b = 0; b <= 10; ++b)
        {
            hist.edges.push_back(minR + b * binWidth);
        }
        hist.counts.assign(10, 0);
        for (double r : residuals)
        {
            int binIdx = static_cast<int>((r - minR) / binWidth);
            if (binIdx < 0) binIdx = 0;
            if (binIdx >= 10) binIdx = 9;
            hist.counts[binIdx]++;
        }
    }

    // Sampling points for visualization (cap at 2000 points)
    ScatterPoints pts;
    int maxPts = 2000;
    int pointsShown = min(preparedData.testRows, maxPts);
    double step = static_cast<double>(preparedData.testRows) / static_cast<double>(pointsShown);

    for (int k = 0; k < pointsShown; ++k)
    {
        int idx = static_cast<int>(k * step);
        if (idx >= preparedData.testRows) idx = preparedData.testRows - 1;
        pts.actual.push_back(preparedData.y_test(idx, 0));
        pts.predicted.push_back(testPred(idx, 0));
        if (modelType == "simple")
        {
            pts.x.push_back(X_test_used(idx, 0));
        }
    }

    // Simple linear regression line endpoints
    LineData line;
    if (modelType == "simple" && preparedData.testRows > 0)
    {
        double minX = X_test_used(0, 0);
        double maxX = X_test_used(0, 0);
        for (int i = 1; i < preparedData.testRows; ++i)
        {
            double v = X_test_used(i, 0);
            if (v < minX) minX = v;
            if (v > maxX) maxX = v;
        }
        line.x = { minX, maxX };
        line.y = { model->getIntercept() + model->getCoefficients()[0] * minX,
                   model->getIntercept() + model->getCoefficients()[0] * maxX };
    }

    // Populate TrainResult
    TrainResult result;
    result.model = modelType;
    result.modelName = model->getModelName();
    result.fileName = dataset.getFileName();
    result.target = targetName;
    result.features = featuresUsed;
    result.rowsUsed = preparedData.rowsUsed;
    result.rowsDroppedMissingTarget = preparedData.rowsDroppedMissingTarget;
    result.rowsFilledMean = preparedData.rowsFilledMean;
    result.trainRows = preparedData.trainRows;
    result.testRows = preparedData.testRows;
    result.intercept = model->getIntercept();
    result.coefficients = coefInfos;
    result.testMetrics = testMetrics;
    result.trainMetrics = trainMetrics;
    result.points = pts;
    result.line = line;
    result.residuals = residuals;
    result.histogram = hist;
    result.pointsShown = pointsShown;

    if (pointsShown < preparedData.testRows)
    {
        result.notes.push_back("Points shown on scatter plots sampled to " +
                              to_string(pointsShown) + " of " +
                              to_string(preparedData.testRows) + " test points");
    }

    lastTrainResult = result;
    return result;
}

// Single observation prediction (vector)
double Session::predict(const vector<double>& values) const
{
    if (!hasModel || !model || !model->isTrained())
    {
        throw ModelException("No trained model available in session");
    }
    return model->predict(values);
}

// Single observation prediction (map)
double Session::predict(const map<string, double>& values) const
{
    if (!hasModel || !model || !model->isTrained())
    {
        throw ModelException("No trained model available in session");
    }

    vector<double> row;
    for (const string& feat : model->getFeatureNames())
    {
        auto it = values.find(feat);
        if (it == values.end())
        {
            throw ModelException("Missing value for feature: '" + feat + "'");
        }
        row.push_back(it->second);
    }
    return model->predict(row);
}

// Model comparison
CompareResult Session::compare(const string& simpleFeature,
                              const string& metric,
                              double testRatio,
                              unsigned int seed,
                              const string& missingPolicy)
{
    if (!hasDataset)
    {
        throw DataException("No dataset loaded in session");
    }

    // Prepare split once so both models use identical training/testing rows
    PreparedData prep = dataset.prepare(missingPolicy, testRatio, seed);

    vector<string> allFeatures = dataset.getSelectedFeatures();
    string targetName = dataset.getSelectedTarget();

    // 1. Train Simple Linear Regressor on simpleFeature
    int fCol = -1;
    for (size_t j = 0; j < allFeatures.size(); ++j)
    {
        if (allFeatures[j] == simpleFeature)
        {
            fCol = static_cast<int>(j);
            break;
        }
    }
    if (fCol < 0)
    {
        throw ModelException("Feature '" + simpleFeature + "' not found among selected features");
    }

    Matrix<double> X_train_s(prep.trainRows, 1);
    Matrix<double> X_test_s(prep.testRows, 1);
    for (int i = 0; i < prep.trainRows; ++i)
    {
        X_train_s(i, 0) = prep.X_train(i, fCol);
    }
    for (int i = 0; i < prep.testRows; ++i)
    {
        X_test_s(i, 0) = prep.X_test(i, fCol);
    }

    SimpleLinearRegressor slr(simpleFeature, targetName);
    slr.fit(X_train_s, prep.y_train);
    Matrix<double> slrPred = slr.predict(X_test_s);

    MetricScores sMetrics;
    sMetrics.mae = Metrics::meanAbsoluteError(prep.y_test, slrPred);
    sMetrics.mse = Metrics::meanSquaredError(prep.y_test, slrPred);
    sMetrics.rmse = Metrics::rootMeanSquaredError(prep.y_test, slrPred);
    sMetrics.r2 = Metrics::r2Score(prep.y_test, slrPred);

    // 2. Train Multiple Linear Regressor on all features
    MultipleLinearRegressor mlr(allFeatures, targetName);
    mlr.fit(prep.X_train, prep.y_train);
    Matrix<double> mlrPred = mlr.predict(prep.X_test);

    MetricScores mMetrics;
    mMetrics.mae = Metrics::meanAbsoluteError(prep.y_test, mlrPred);
    mMetrics.mse = Metrics::meanSquaredError(prep.y_test, mlrPred);
    mMetrics.rmse = Metrics::rootMeanSquaredError(prep.y_test, mlrPred);
    mMetrics.r2 = Metrics::r2Score(prep.y_test, mlrPred);

    // Determine winner
    string winnerModel = "multiple";
    double sVal = 0.0;
    double mVal = 0.0;

    if (metric == "mae")
    {
        sVal = sMetrics.mae;
        mVal = mMetrics.mae;
        winnerModel = (sVal < mVal) ? "simple" : "multiple";
    }
    else if (metric == "mse")
    {
        sVal = sMetrics.mse;
        mVal = mMetrics.mse;
        winnerModel = (sVal < mVal) ? "simple" : "multiple";
    }
    else if (metric == "r2")
    {
        sVal = sMetrics.r2;
        mVal = mMetrics.r2;
        winnerModel = (sVal > mVal) ? "simple" : "multiple";
    }
    else // default rmse
    {
        sVal = sMetrics.rmse;
        mVal = mMetrics.rmse;
        winnerModel = (sVal < mVal) ? "simple" : "multiple";
    }

    double margin = std::abs(sVal - mVal);

    CompareResult comp;
    comp.rows = prep.rowsUsed;
    comp.trainRows = prep.trainRows;
    comp.testRows = prep.testRows;
    comp.models = {
        { "simple", { simpleFeature }, sMetrics },
        { "multiple", allFeatures, mMetrics }
    };
    comp.winner = { winnerModel, metric, margin };

    return comp;
}

// Save model
string Session::saveModel(const string& name)
{
    if (!hasModel || !model || !model->isTrained())
    {
        throw ModelException("No trained model available to save");
    }
    ModelIO::save(name,
                  *model,
                  lastTrainResult.trainRows,
                  lastTrainResult.testRows,
                  lastTrainResult.testMetrics.mae,
                  lastTrainResult.testMetrics.mse,
                  lastTrainResult.testMetrics.rmse,
                  lastTrainResult.testMetrics.r2);
    return name + ".model";
}

// Load model
SavedModelData Session::loadModel(const string& name)
{
    SavedModelData data = ModelIO::load(name);

    if (data.modelType == "simple")
    {
        model = make_unique<SimpleLinearRegressor>(data.features[0], data.target);
    }
    else
    {
        model = make_unique<MultipleLinearRegressor>(data.features, data.target);
    }

    model->setIntercept(data.intercept);
    model->setCoefficients(data.coefficients);
    model->setTrained(true);
    hasModel = true;

    // Reset last result with loaded model metadata
    lastTrainResult = TrainResult();
    lastTrainResult.model = data.modelType;
    lastTrainResult.modelName = model->getModelName();
    lastTrainResult.target = data.target;
    lastTrainResult.features = data.features;
    lastTrainResult.trainRows = data.trainRows;
    lastTrainResult.testRows = data.testRows;
    lastTrainResult.intercept = data.intercept;
    lastTrainResult.testMetrics = { data.mae, data.mse, data.rmse, data.r2 };
    for (size_t j = 0; j < data.features.size(); ++j)
    {
        lastTrainResult.coefficients.push_back({ data.features[j], data.coefficients[j], 0.0 });
    }

    return data;
}

// List models
vector<string> Session::listModels() const
{
    return ModelIO::listModels();
}

// Status queries
bool Session::getHasDataset() const { return hasDataset; }
bool Session::getHasModel() const { return hasModel; }
const Dataset& Session::getDataset() const { return dataset; }
const TrainResult& Session::getLastTrainResult() const { return lastTrainResult; }
const Regressor* Session::getModel() const { return model.get(); }
