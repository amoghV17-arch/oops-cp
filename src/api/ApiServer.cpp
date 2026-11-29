#include <httplib.h>
#include "ApiServer.hpp"
#include <cmath>

using namespace std;
using json = nlohmann::json;

// Helper to strip UTF-8 BOM from HTTP JSON payloads
static inline string stripBom(const string& str)
{
    if (str.size() >= 3 &&
        static_cast<unsigned char>(str[0]) == 0xEF &&
        static_cast<unsigned char>(str[1]) == 0xBB &&
        static_cast<unsigned char>(str[2]) == 0xBF)
    {
        return str.substr(3);
    }
    return str;
}

// Format Error JSON
ApiResponse ApiServer::errorResponse(int status, const string& code, const string& message)
{
    json j;
    j["error"] = {
        {"code", code},
        {"message", message}
    };
    return { status, j.dump() };
}

// Convert NaN / Inf to null
json ApiServer::safeJsonNumber(double val)
{
    if (std::isnan(val) || std::isinf(val))
    {
        return nullptr;
    }
    return val;
}

// OOP: Default Constructor
ApiServer::ApiServer()
{
}

// OOP: Destructor
ApiServer::~ApiServer()
{
}

// Health Handler
ApiResponse ApiServer::handleHealth() const
{
    lock_guard<mutex> lock(sessionMutex);
    json j;
    j["status"] = "ok";
    j["version"] = "1.0.0";
    j["hasDataset"] = session.getHasDataset();
    j["hasModel"] = session.getHasModel();
    return { 200, j.dump() };
}

// Dataset Upload Handler
ApiResponse ApiServer::handleDatasetUpload(const string& requestBody)
{
    // Upload size limit 20MB
    if (requestBody.size() > 20 * 1024 * 1024)
    {
        return errorResponse(413, "PAYLOAD_TOO_LARGE", "Uploaded dataset exceeds 20 MB limit");
    }

    try
    {
        string cleanBody = stripBom(requestBody);
        json req = json::parse(cleanBody);

        if (!req.contains("fileName") || !req.contains("content"))
        {
            return errorResponse(400, "MISSING_FIELD", "Required fields: 'fileName' and 'content'");
        }
        if (!req["fileName"].is_string() || !req["content"].is_string())
        {
            return errorResponse(400, "INVALID_TYPE", "Fields 'fileName' and 'content' must be strings");
        }

        string fileName = req["fileName"].get<string>();
        string content = req["content"].get<string>();

        lock_guard<mutex> lock(sessionMutex);
        session.loadCsvText(fileName, content);
        const Dataset& ds = session.getDataset();

        json resp;
        resp["fileName"] = ds.getFileName();
        resp["rows"] = ds.getRowCount();
        resp["cols"] = ds.getColCount();
        resp["delimiter"] = string(1, ds.getDelimiter());

        json colArr = json::array();
        for (const auto& c : ds.getColumns())
        {
            json cj;
            cj["index"] = c.index;
            cj["name"] = c.name;
            cj["type"] = c.type;
            cj["missing"] = c.missing;
            cj["min"] = safeJsonNumber(c.min);
            cj["max"] = safeJsonNumber(c.max);
            cj["mean"] = safeJsonNumber(c.mean);
            colArr.push_back(cj);
        }
        resp["columns"] = colArr;

        json prevArr = json::array();
        for (const auto& row : ds.getPreview(20))
        {
            prevArr.push_back(row);
        }
        resp["preview"] = prevArr;

        return { 200, resp.dump() };
    }
    catch (const json::exception& e)
    {
        return errorResponse(400, "BAD_JSON", e.what());
    }
    catch (const DataException& e)
    {
        return errorResponse(400, "DATA_ERROR", e.what());
    }
    catch (const exception& e)
    {
        return errorResponse(500, "INTERNAL_ERROR", e.what());
    }
}

// Dataset Preview Handler
ApiResponse ApiServer::handleDatasetPreview(int limit) const
{
    lock_guard<mutex> lock(sessionMutex);
    if (!session.getHasDataset())
    {
        return errorResponse(409, "NO_DATASET", "No dataset uploaded yet");
    }

    const Dataset& ds = session.getDataset();
    json resp;
    resp["header"] = ds.getHeader();

    json rowsArr = json::array();
    for (const auto& r : ds.getPreview(static_cast<size_t>(max(1, limit))))
    {
        rowsArr.push_back(r);
    }
    resp["rows"] = rowsArr;

    return { 200, resp.dump() };
}

// Dataset Columns Handler
ApiResponse ApiServer::handleDatasetColumns() const
{
    lock_guard<mutex> lock(sessionMutex);
    if (!session.getHasDataset())
    {
        return errorResponse(409, "NO_DATASET", "No dataset uploaded yet");
    }

    const Dataset& ds = session.getDataset();
    json colArr = json::array();
    for (const auto& c : ds.getColumns())
    {
        json cj;
        cj["index"] = c.index;
        cj["name"] = c.name;
        cj["type"] = c.type;
        cj["missing"] = c.missing;
        cj["min"] = safeJsonNumber(c.min);
        cj["max"] = safeJsonNumber(c.max);
        cj["mean"] = safeJsonNumber(c.mean);
        colArr.push_back(cj);
    }

    return { 200, colArr.dump() };
}

// Dataset Select Handler
ApiResponse ApiServer::handleDatasetSelect(const string& requestBody)
{
    json req;
    try
    {
        req = json::parse(stripBom(requestBody));
    }
    catch (...)
    {
        return errorResponse(400, "BAD_JSON", "Malformed JSON in request body");
    }

    if (!req.contains("target") || !req.contains("features") || !req["features"].is_array())
    {
        return errorResponse(400, "MISSING_FIELD", "Required fields: 'target' (string) and 'features' (array)");
    }

    string target = req["target"].get<string>();
    vector<string> features = req["features"].get<vector<string>>();

    lock_guard<mutex> lock(sessionMutex);
    if (!session.getHasDataset())
    {
        return errorResponse(409, "NO_DATASET", "No dataset uploaded yet");
    }

    try
    {
        SelectionResult sel = session.select(target, features);
        json resp;
        resp["rowsWithMissingTarget"] = sel.rowsWithMissingTarget;
        resp["rowsWithMissingFeatures"] = sel.rowsWithMissingFeatures;
        resp["warnings"] = sel.warnings;

        json skippedArr = json::array();
        for (const auto& sk : sel.skipped)
        {
            skippedArr.push_back({
                {"name", sk.first},
                {"reason", sk.second}
            });
        }
        resp["skipped"] = skippedArr;

        return { 200, resp.dump() };
    }
    catch (const DataException& e)
    {
        return errorResponse(400, "DATA_ERROR", e.what());
    }
    catch (const exception& e)
    {
        return errorResponse(500, "INTERNAL_ERROR", e.what());
    }
}

// Model Train Handler
ApiResponse ApiServer::handleModelTrain(const string& requestBody)
{
    json req;
    try
    {
        req = json::parse(stripBom(requestBody));
    }
    catch (...)
    {
        return errorResponse(400, "BAD_JSON", "Malformed JSON in request body");
    }

    if (!req.contains("model"))
    {
        return errorResponse(400, "MISSING_FIELD", "Field 'model' is required ('simple' or 'multiple')");
    }

    string modelType = req["model"].get<string>();
    string singleFeat = req.value("feature", "");
    double testRatio = req.value("testRatio", 0.2);
    unsigned int seed = req.value("seed", 42u);
    string missingPolicy = req.value("missingPolicy", "drop");

    lock_guard<mutex> lock(sessionMutex);
    if (!session.getHasDataset())
    {
        return errorResponse(409, "NO_DATASET", "No dataset uploaded yet");
    }

    try
    {
        TrainResult tr = session.train(modelType, singleFeat, testRatio, seed, missingPolicy);

        json resp;
        resp["model"] = tr.model;
        resp["modelName"] = tr.modelName;
        resp["fileName"] = tr.fileName;
        resp["target"] = tr.target;
        resp["features"] = tr.features;
        resp["rowsUsed"] = tr.rowsUsed;
        resp["rowsDroppedMissingTarget"] = tr.rowsDroppedMissingTarget;
        resp["rowsFilledMean"] = tr.rowsFilledMean;
        resp["trainRows"] = tr.trainRows;
        resp["testRows"] = tr.testRows;
        resp["intercept"] = safeJsonNumber(tr.intercept);

        json coefs = json::array();
        for (const auto& c : tr.coefficients)
        {
            coefs.push_back({
                {"name", c.name},
                {"value", safeJsonNumber(c.value)},
                {"standardized", safeJsonNumber(c.standardized)}
            });
        }
        resp["coefficients"] = coefs;

        resp["metrics"]["test"] = {
            {"mae", safeJsonNumber(tr.testMetrics.mae)},
            {"mse", safeJsonNumber(tr.testMetrics.mse)},
            {"rmse", safeJsonNumber(tr.testMetrics.rmse)},
            {"r2", safeJsonNumber(tr.testMetrics.r2)}
        };

        resp["metrics"]["train"] = {
            {"mae", safeJsonNumber(tr.trainMetrics.mae)},
            {"mse", safeJsonNumber(tr.trainMetrics.mse)},
            {"rmse", safeJsonNumber(tr.trainMetrics.rmse)},
            {"r2", safeJsonNumber(tr.trainMetrics.r2)}
        };

        json pts;
        pts["actual"] = tr.points.actual;
        pts["predicted"] = tr.points.predicted;
        if (tr.model == "simple")
        {
            pts["x"] = tr.points.x;
        }
        resp["points"] = pts;

        if (tr.model == "simple")
        {
            resp["line"] = {
                {"x", tr.line.x},
                {"y", tr.line.y}
            };
        }

        resp["residuals"] = tr.residuals;
        resp["histogram"] = {
            {"edges", tr.histogram.edges},
            {"counts", tr.histogram.counts}
        };

        resp["pointsShown"] = tr.pointsShown;
        resp["notes"] = tr.notes;

        return { 200, resp.dump() };
    }
    catch (const MatrixException& e)
    {
        return errorResponse(422, "SINGULAR_MATRIX", "Singular matrix encountered. Feature columns may be duplicate or perfectly correlated: " + string(e.what()));
    }
    catch (const DataException& e)
    {
        string msg = e.what();
        int st = (msg.find("fewer than") != string::npos || msg.find("Insufficient") != string::npos) ? 422 : 400;
        return errorResponse(st, "DATA_ERROR", msg);
    }
    catch (const ModelException& e)
    {
        return errorResponse(400, "MODEL_ERROR", e.what());
    }
    catch (const exception& e)
    {
        return errorResponse(500, "INTERNAL_ERROR", e.what());
    }
}

// Model Results Handler
ApiResponse ApiServer::handleModelResults() const
{
    lock_guard<mutex> lock(sessionMutex);
    if (!session.getHasModel())
    {
        return errorResponse(409, "NO_MODEL", "No trained model available yet");
    }

    const TrainResult& tr = session.getLastTrainResult();
    json resp;
    resp["model"] = tr.model;
    resp["modelName"] = tr.modelName;
    resp["fileName"] = tr.fileName;
    resp["target"] = tr.target;
    resp["features"] = tr.features;
    resp["rowsUsed"] = tr.rowsUsed;
    resp["rowsDroppedMissingTarget"] = tr.rowsDroppedMissingTarget;
    resp["rowsFilledMean"] = tr.rowsFilledMean;
    resp["trainRows"] = tr.trainRows;
    resp["testRows"] = tr.testRows;
    resp["intercept"] = safeJsonNumber(tr.intercept);

    json coefs = json::array();
    for (const auto& c : tr.coefficients)
    {
        coefs.push_back({
            {"name", c.name},
            {"value", safeJsonNumber(c.value)},
            {"standardized", safeJsonNumber(c.standardized)}
        });
    }
    resp["coefficients"] = coefs;

    resp["metrics"]["test"] = {
        {"mae", safeJsonNumber(tr.testMetrics.mae)},
        {"mse", safeJsonNumber(tr.testMetrics.mse)},
        {"rmse", safeJsonNumber(tr.testMetrics.rmse)},
        {"r2", safeJsonNumber(tr.testMetrics.r2)}
    };

    resp["metrics"]["train"] = {
        {"mae", safeJsonNumber(tr.trainMetrics.mae)},
        {"mse", safeJsonNumber(tr.trainMetrics.mse)},
        {"rmse", safeJsonNumber(tr.trainMetrics.rmse)},
        {"r2", safeJsonNumber(tr.trainMetrics.r2)}
    };

    json pts;
    pts["actual"] = tr.points.actual;
    pts["predicted"] = tr.points.predicted;
    if (tr.model == "simple")
    {
        pts["x"] = tr.points.x;
    }
    resp["points"] = pts;

    if (tr.model == "simple")
    {
        resp["line"] = {
            {"x", tr.line.x},
            {"y", tr.line.y}
        };
    }

    resp["residuals"] = tr.residuals;
    resp["histogram"] = {
        {"edges", tr.histogram.edges},
        {"counts", tr.histogram.counts}
    };

    resp["pointsShown"] = tr.pointsShown;
    resp["notes"] = tr.notes;

    return { 200, resp.dump() };
}

// Model Predict Handler
ApiResponse ApiServer::handleModelPredict(const string& requestBody) const
{
    json req;
    try
    {
        req = json::parse(stripBom(requestBody));
    }
    catch (...)
    {
        return errorResponse(400, "BAD_JSON", "Malformed JSON in request body");
    }

    if (!req.contains("values") || !req["values"].is_object())
    {
        return errorResponse(400, "MISSING_FIELD", "Required field 'values' (object mapping feature names to numbers)");
    }

    map<string, double> valMap;
    for (auto it = req["values"].begin(); it != req["values"].end(); ++it)
    {
        if (!it.value().is_number())
        {
            return errorResponse(400, "INVALID_VALUE", "Feature value for '" + it.key() + "' must be a valid finite number");
        }
        double val = it.value().get<double>();
        if (std::isnan(val) || std::isinf(val))
        {
            return errorResponse(400, "INVALID_VALUE", "Feature value for '" + it.key() + "' cannot be NaN or Infinite");
        }
        valMap[it.key()] = val;
    }

    lock_guard<mutex> lock(sessionMutex);
    if (!session.getHasModel())
    {
        return errorResponse(409, "NO_MODEL", "No trained model available yet");
    }

    try
    {
        double pred = session.predict(valMap);
        json resp;
        resp["prediction"] = safeJsonNumber(pred);
        resp["inputs"] = req["values"];
        return { 200, resp.dump() };
    }
    catch (const ModelException& e)
    {
        return errorResponse(400, "PREDICT_ERROR", e.what());
    }
    catch (const exception& e)
    {
        return errorResponse(500, "INTERNAL_ERROR", e.what());
    }
}

// Model Compare Handler
ApiResponse ApiServer::handleModelCompare(const string& requestBody)
{
    json req;
    try
    {
        req = json::parse(stripBom(requestBody));
    }
    catch (...)
    {
        return errorResponse(400, "BAD_JSON", "Malformed JSON in request body");
    }

    string simpleFeat = req.value("simpleFeature", "");
    string metric = req.value("metric", "rmse");
    double testRatio = req.value("testRatio", 0.2);
    unsigned int seed = req.value("seed", 42u);
    string missingPolicy = req.value("missingPolicy", "drop");

    lock_guard<mutex> lock(sessionMutex);
    if (!session.getHasDataset())
    {
        return errorResponse(409, "NO_DATASET", "No dataset uploaded yet");
    }

    try
    {
        if (simpleFeat.empty())
        {
            auto feats = session.getDataset().getSelectedFeatures();
            if (feats.empty())
            {
                return errorResponse(400, "NO_FEATURES", "No features selected in dataset");
            }
            simpleFeat = feats[0];
        }

        CompareResult comp = session.compare(simpleFeat, metric, testRatio, seed, missingPolicy);
        json resp;
        resp["rows"] = comp.rows;
        resp["trainRows"] = comp.trainRows;
        resp["testRows"] = comp.testRows;

        json mArr = json::array();
        for (const auto& m : comp.models)
        {
            mArr.push_back({
                {"model", m.model},
                {"features", m.features},
                {"metrics", {
                    {"mae", safeJsonNumber(m.metrics.mae)},
                    {"mse", safeJsonNumber(m.metrics.mse)},
                    {"rmse", safeJsonNumber(m.metrics.rmse)},
                    {"r2", safeJsonNumber(m.metrics.r2)}
                }}
            });
        }
        resp["models"] = mArr;

        resp["winner"] = {
            {"model", comp.winner.model},
            {"metric", comp.winner.metric},
            {"margin", safeJsonNumber(comp.winner.margin)}
        };

        return { 200, resp.dump() };
    }
    catch (const MatrixException& e)
    {
        return errorResponse(422, "SINGULAR_MATRIX", string(e.what()));
    }
    catch (const DataException& e)
    {
        return errorResponse(400, "DATA_ERROR", e.what());
    }
    catch (const ModelException& e)
    {
        return errorResponse(400, "MODEL_ERROR", e.what());
    }
    catch (const exception& e)
    {
        return errorResponse(500, "INTERNAL_ERROR", e.what());
    }
}

// Model List Handler
ApiResponse ApiServer::handleModelList() const
{
    lock_guard<mutex> lock(sessionMutex);
    vector<string> models = session.listModels();
    json resp;
    resp["models"] = models;
    return { 200, resp.dump() };
}

// Model Save Handler
ApiResponse ApiServer::handleModelSave(const string& requestBody)
{
    json req;
    try
    {
        req = json::parse(stripBom(requestBody));
    }
    catch (...)
    {
        return errorResponse(400, "BAD_JSON", "Malformed JSON in request body");
    }

    if (!req.contains("name"))
    {
        return errorResponse(400, "MISSING_FIELD", "Field 'name' is required");
    }

    string name = req["name"].get<string>();

    lock_guard<mutex> lock(sessionMutex);
    if (!session.getHasModel())
    {
        return errorResponse(409, "NO_MODEL", "No trained model available to save");
    }

    try
    {
        string filename = session.saveModel(name);
        json resp;
        resp["file"] = filename;
        return { 200, resp.dump() };
    }
    catch (const ModelException& e)
    {
        return errorResponse(400, "INVALID_NAME", e.what());
    }
    catch (const exception& e)
    {
        return errorResponse(500, "INTERNAL_ERROR", e.what());
    }
}

// Model Load Handler
ApiResponse ApiServer::handleModelLoad(const string& requestBody)
{
    json req;
    try
    {
        req = json::parse(stripBom(requestBody));
    }
    catch (...)
    {
        return errorResponse(400, "BAD_JSON", "Malformed JSON in request body");
    }

    if (!req.contains("name"))
    {
        return errorResponse(400, "MISSING_FIELD", "Field 'name' is required");
    }

    string name = req["name"].get<string>();

    lock_guard<mutex> lock(sessionMutex);
    try
    {
        SavedModelData data = session.loadModel(name);
        json resp;
        resp["model"] = data.modelType;
        resp["target"] = data.target;
        resp["features"] = data.features;
        resp["intercept"] = safeJsonNumber(data.intercept);

        json coefs = json::array();
        for (size_t i = 0; i < data.features.size(); ++i)
        {
            coefs.push_back({
                {"name", data.features[i]},
                {"value", safeJsonNumber(data.coefficients[i])}
            });
        }
        resp["coefficients"] = coefs;

        resp["savedMetrics"] = {
            {"mae", safeJsonNumber(data.mae)},
            {"mse", safeJsonNumber(data.mse)},
            {"rmse", safeJsonNumber(data.rmse)},
            {"r2", safeJsonNumber(data.r2)}
        };

        return { 200, resp.dump() };
    }
    catch (const ModelException& e)
    {
        string msg = e.what();
        if (msg.find("not found") != string::npos)
        {
            return errorResponse(404, "MODEL_NOT_FOUND", msg);
        }
        return errorResponse(400, "LOAD_ERROR", msg);
    }
    catch (const exception& e)
    {
        return errorResponse(500, "INTERNAL_ERROR", e.what());
    }
}

// Start HTTP Server
void ApiServer::start(const string& host, int port)
{
    httplib::Server svr;

    // Static files mount
    svr.set_mount_point("/", "./frontend");

    // Route GET /api/health
    svr.Get("/api/health", [this](const httplib::Request&, httplib::Response& res) {
        ApiResponse r = handleHealth();
        res.status = r.status;
        res.set_content(r.body, "application/json");
    });

    // Route POST /api/dataset/upload
    svr.Post("/api/dataset/upload", [this](const httplib::Request& req, httplib::Response& res) {
        ApiResponse r = handleDatasetUpload(req.body);
        res.status = r.status;
        res.set_content(r.body, "application/json");
    });

    // Route GET /api/dataset/preview
    svr.Get("/api/dataset/preview", [this](const httplib::Request& req, httplib::Response& res) {
        int limit = 20;
        if (req.has_param("limit"))
        {
            try { limit = stoi(req.get_param_value("limit")); } catch (...) {}
        }
        ApiResponse r = handleDatasetPreview(limit);
        res.status = r.status;
        res.set_content(r.body, "application/json");
    });

    // Route GET /api/dataset/columns
    svr.Get("/api/dataset/columns", [this](const httplib::Request&, httplib::Response& res) {
        ApiResponse r = handleDatasetColumns();
        res.status = r.status;
        res.set_content(r.body, "application/json");
    });

    // Route POST /api/dataset/select
    svr.Post("/api/dataset/select", [this](const httplib::Request& req, httplib::Response& res) {
        ApiResponse r = handleDatasetSelect(req.body);
        res.status = r.status;
        res.set_content(r.body, "application/json");
    });

    // Route POST /api/model/train
    svr.Post("/api/model/train", [this](const httplib::Request& req, httplib::Response& res) {
        ApiResponse r = handleModelTrain(req.body);
        res.status = r.status;
        res.set_content(r.body, "application/json");
    });

    // Route GET /api/model/results
    svr.Get("/api/model/results", [this](const httplib::Request&, httplib::Response& res) {
        ApiResponse r = handleModelResults();
        res.status = r.status;
        res.set_content(r.body, "application/json");
    });

    // Route POST /api/model/predict
    svr.Post("/api/model/predict", [this](const httplib::Request& req, httplib::Response& res) {
        ApiResponse r = handleModelPredict(req.body);
        res.status = r.status;
        res.set_content(r.body, "application/json");
    });

    // Route POST /api/model/compare
    svr.Post("/api/model/compare", [this](const httplib::Request& req, httplib::Response& res) {
        ApiResponse r = handleModelCompare(req.body);
        res.status = r.status;
        res.set_content(r.body, "application/json");
    });

    // Route GET /api/model/list
    svr.Get("/api/model/list", [this](const httplib::Request&, httplib::Response& res) {
        ApiResponse r = handleModelList();
        res.status = r.status;
        res.set_content(r.body, "application/json");
    });

    // Route POST /api/model/save
    svr.Post("/api/model/save", [this](const httplib::Request& req, httplib::Response& res) {
        ApiResponse r = handleModelSave(req.body);
        res.status = r.status;
        res.set_content(r.body, "application/json");
    });

    // Route POST /api/model/load
    svr.Post("/api/model/load", [this](const httplib::Request& req, httplib::Response& res) {
        ApiResponse r = handleModelLoad(req.body);
        res.status = r.status;
        res.set_content(r.body, "application/json");
    });

    cout << "\n======================================================\n";
    cout << "  PredictLib server running at http://" << host << ":" << port << "\n";
    cout << "  Serving web dashboard from ./frontend\n";
    cout << "  Press Ctrl+C to stop.\n";
    cout << "======================================================\n" << endl;

    svr.listen(host.c_str(), port);
}
