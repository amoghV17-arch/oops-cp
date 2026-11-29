#include "CliApp.hpp"
#include <iomanip>
#include <sstream>

using namespace std;

// OOP: Default Constructor
CliApp::CliApp()
{
}

void CliApp::handleLoadCsv()
{
    cout << "\nEnter CSV file path: ";
    string path;
    cin >> path;

    try
    {
        session.loadCsvFile(path);
        const Dataset& ds = session.getDataset();
        cout << "\n[SUCCESS] Loaded file: " << ds.getFileName();
        cout << " (" << ds.getRowCount() << " rows, " << ds.getColCount() << " cols)\n";

        cout << "\nColumns in dataset:\n";
        auto cols = ds.getColumns();
        for (const auto& c : cols)
        {
            cout << "  [" << c.index << "] " << setw(20) << left << c.name
                 << " Type: " << setw(10) << c.type
                 << " Missing: " << c.missing << "\n";
        }
    }
    catch (const DataException& e)
    {
        cout << "\n[DATA ERROR] " << e.what() << "\n";
    }
    catch (const exception& e)
    {
        cout << "\n[ERROR] " << e.what() << "\n";
    }
}

void CliApp::handleSelectColumns()
{
    if (!session.getHasDataset())
    {
        cout << "\n[ERROR] Please load a CSV dataset first.\n";
        return;
    }

    try
    {
        cout << "\nEnter target column name: ";
        string target;
        cin >> target;

        cout << "Enter feature column names separated by space (type 'END' to finish):\n";
        vector<string> features;
        string feat;
        while (cin >> feat && feat != "END")
        {
            features.push_back(feat);
        }

        SelectionResult sel = session.select(target, features);
        cout << "\n[SUCCESS] Columns selected successfully.";
        cout << "\nRows with missing target: " << sel.rowsWithMissingTarget;
        cout << "\nRows with missing features: " << sel.rowsWithMissingFeatures << "\n";

        if (!sel.skipped.empty())
        {
            cout << "\nSkipped columns:\n";
            for (const auto& sk : sel.skipped)
            {
                cout << "  - " << sk.first << ": " << sk.second << "\n";
            }
        }
    }
    catch (const DataException& e)
    {
        cout << "\n[DATA ERROR] " << e.what() << "\n";
    }
    catch (const exception& e)
    {
        cout << "\n[ERROR] " << e.what() << "\n";
    }
}

void CliApp::handleTrainModel()
{
    if (!session.getHasDataset())
    {
        cout << "\n[ERROR] Please load a dataset and select columns first.\n";
        return;
    }

    try
    {
        cout << "\nSelect model (simple / multiple): ";
        string modelType;
        cin >> modelType;

        string singleFeat = "";
        if (modelType == "simple")
        {
            cout << "Enter single feature name to use for simple regression (or press '-' to use first): ";
            cin >> singleFeat;
            if (singleFeat == "-") singleFeat = "";
        }

        cout << "Enter test ratio (e.g. 0.2): ";
        double testRatio = 0.2;
        cin >> testRatio;

        cout << "Enter random seed (e.g. 42): ";
        unsigned int seed = 42;
        cin >> seed;

        cout << "Missing value policy (drop / mean): ";
        string policy = "drop";
        cin >> policy;

        cout << "\nTraining model...\n";
        TrainResult res = session.train(modelType, singleFeat, testRatio, seed, policy);

        cout << "\n[SUCCESS] Model trained: " << res.modelName << "\n";
        cout << "Training rows: " << res.trainRows << ", Test rows: " << res.testRows << "\n";
        cout << "Intercept: " << setprecision(6) << res.intercept << "\n";
        cout << "Coefficients:\n";
        for (const auto& c : res.coefficients)
        {
            cout << "  " << setw(15) << left << c.name << ": " << c.value
                 << " (Standardized: " << c.standardized << ")\n";
        }

        cout << "\nTest Metrics:\n";
        cout << "  MAE:  " << res.testMetrics.mae << "\n";
        cout << "  MSE:  " << res.testMetrics.mse << "\n";
        cout << "  RMSE: " << res.testMetrics.rmse << "\n";
        cout << "  R2:   " << res.testMetrics.r2 << "\n";
    }
    catch (const MatrixException& e)
    {
        cout << "\n[MATRIX ERROR] " << e.what() << "\n";
    }
    catch (const ModelException& e)
    {
        cout << "\n[MODEL ERROR] " << e.what() << "\n";
    }
    catch (const DataException& e)
    {
        cout << "\n[DATA ERROR] " << e.what() << "\n";
    }
    catch (const exception& e)
    {
        cout << "\n[ERROR] " << e.what() << "\n";
    }
}

void CliApp::handleShowMetrics()
{
    if (!session.getHasModel())
    {
        cout << "\n[ERROR] No trained or loaded model found.\n";
        return;
    }

    const TrainResult& res = session.getLastTrainResult();
    cout << "\n--- Model Results ---\n";
    cout << "Model: " << res.modelName << "\n";
    cout << "Target: " << res.target << "\n";
    cout << "Intercept: " << res.intercept << "\n";
    for (const auto& c : res.coefficients)
    {
        cout << "  " << c.name << ": " << c.value << "\n";
    }
    cout << "Test MAE:  " << res.testMetrics.mae << "\n";
    cout << "Test MSE:  " << res.testMetrics.mse << "\n";
    cout << "Test RMSE: " << res.testMetrics.rmse << "\n";
    cout << "Test R2:   " << res.testMetrics.r2 << "\n";
}

void CliApp::handlePredict()
{
    if (!session.getHasModel())
    {
        cout << "\n[ERROR] No trained or loaded model available for prediction.\n";
        return;
    }

    try
    {
        const Regressor* reg = session.getModel();
        auto feats = reg->getFeatureNames();
        vector<double> inputs;

        cout << "\nEnter feature values for prediction:\n";
        for (const string& f : feats)
        {
            cout << "  " << f << ": ";
            double v;
            cin >> v;
            inputs.push_back(v);
        }

        double pred = session.predict(inputs);
        cout << "\n[PREDICTION RESULT] Predicted " << reg->getTargetName() << ": " << setprecision(6) << pred << "\n";
    }
    catch (const ModelException& e)
    {
        cout << "\n[MODEL ERROR] " << e.what() << "\n";
    }
    catch (const exception& e)
    {
        cout << "\n[ERROR] " << e.what() << "\n";
    }
}

void CliApp::handleCompare()
{
    if (!session.getHasDataset())
    {
        cout << "\n[ERROR] Please load a dataset first.\n";
        return;
    }

    try
    {
        cout << "\nEnter single feature name to use for Simple Linear Regression: ";
        string sFeat;
        cin >> sFeat;

        cout << "Enter metric for comparison (rmse / mae / mse / r2) [default: rmse]: ";
        string metric;
        cin >> metric;

        CompareResult comp = session.compare(sFeat, metric);
        cout << "\n--- Model Comparison Summary ---\n";
        for (const auto& m : comp.models)
        {
            cout << "\nModel: " << m.model << " (Features: ";
            for (const auto& f : m.features) cout << f << " ";
            cout << ")\n";
            cout << "  MAE:  " << m.metrics.mae << "\n";
            cout << "  MSE:  " << m.metrics.mse << "\n";
            cout << "  RMSE: " << m.metrics.rmse << "\n";
            cout << "  R2:   " << m.metrics.r2 << "\n";
        }

        cout << "\n[WINNER] " << comp.winner.model << " model won on "
             << comp.winner.metric << " with margin: " << comp.winner.margin << "\n";
    }
    catch (const exception& e)
    {
        cout << "\n[ERROR] " << e.what() << "\n";
    }
}

void CliApp::handleSaveModel()
{
    if (!session.getHasModel())
    {
        cout << "\n[ERROR] No trained model to save.\n";
        return;
    }

    try
    {
        cout << "\nEnter model name (alphanumeric, '_' and '-'): ";
        string name;
        cin >> name;

        string savedFile = session.saveModel(name);
        cout << "\n[SUCCESS] Model successfully saved to models/" << savedFile << "\n";
    }
    catch (const ModelException& e)
    {
        cout << "\n[MODEL ERROR] " << e.what() << "\n";
    }
    catch (const exception& e)
    {
        cout << "\n[ERROR] " << e.what() << "\n";
    }
}

void CliApp::handleLoadModel()
{
    try
    {
        cout << "\nEnter model name to load: ";
        string name;
        cin >> name;

        SavedModelData data = session.loadModel(name);
        cout << "\n[SUCCESS] Model loaded successfully!\n";
        cout << "Type: " << data.modelType << "\n";
        cout << "Target: " << data.target << "\n";
        cout << "Features: ";
        for (const auto& f : data.features) cout << f << " ";
        cout << "\nIntercept: " << data.intercept << "\n";
        cout << "Saved Test RMSE: " << data.rmse << "\n";
    }
    catch (const ModelException& e)
    {
        cout << "\n[MODEL ERROR] " << e.what() << "\n";
    }
    catch (const exception& e)
    {
        cout << "\n[ERROR] " << e.what() << "\n";
    }
}

void CliApp::handleListModels()
{
    auto models = session.listModels();
    cout << "\nSaved models in models/:\n";
    if (models.empty())
    {
        cout << "  (none found)\n";
    }
    else
    {
        for (const auto& m : models)
        {
            cout << "  - " << m << "\n";
        }
    }
}

// Interactive command loop
void CliApp::run()
{
    cout << "========================================\n";
    cout << "    PredictLib Regression Terminal CLI   \n";
    cout << "========================================\n";

    int choice = 0;
    while (choice != 10)
    {
        cout << "\nMENU:\n";
        cout << "1. Load CSV dataset\n";
        cout << "2. Select target and features\n";
        cout << "3. Train regression model\n";
        cout << "4. Show model metrics and coefficients\n";
        cout << "5. Predict target for single observation\n";
        cout << "6. Compare Simple vs Multiple model\n";
        cout << "7. Save model to disk\n";
        cout << "8. Load model from disk\n";
        cout << "9. List saved models\n";
        cout << "10. Exit\n";
        cout << "Enter your choice (1-10): ";

        if (!(cin >> choice))
        {
            if (cin.eof())
            {
                break;
            }
            cin.clear();
            string discard;
            cin >> discard;
            continue;
        }

        switch (choice)
        {
            case 1: handleLoadCsv(); break;
            case 2: handleSelectColumns(); break;
            case 3: handleTrainModel(); break;
            case 4: handleShowMetrics(); break;
            case 5: handlePredict(); break;
            case 6: handleCompare(); break;
            case 7: handleSaveModel(); break;
            case 8: handleLoadModel(); break;
            case 9: handleListModels(); break;
            case 10: cout << "\nExiting PredictLib CLI. Goodbye!\n"; break;
            default: cout << "\nInvalid choice. Please select between 1 and 10.\n"; break;
        }
    }
}
