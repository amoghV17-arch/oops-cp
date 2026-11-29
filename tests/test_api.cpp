#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <json.hpp>
#include <filesystem>
#include "api/ApiServer.hpp"

using json = nlohmann::json;
using Catch::Approx;

TEST_CASE("ApiServer: Status codes and lifecycle checks", "[api]")
{
    ApiServer api;

    // Health returns 200
    ApiResponse h = api.handleHealth();
    REQUIRE(h.status == 200);

    // Preview before upload returns 409
    ApiResponse prev = api.handleDatasetPreview();
    REQUIRE(prev.status == 409);

    // Train before upload returns 409
    ApiResponse trNoDs = api.handleModelTrain("{\"model\":\"simple\"}");
    REQUIRE(trNoDs.status == 409);

    // Predict before training returns 409
    ApiResponse predNoMod = api.handleModelPredict("{\"values\":{\"x\":1}}");
    REQUIRE(predNoMod.status == 409);
}

TEST_CASE("ApiServer: Upload, Select, Train and Predict flow", "[api]")
{
    ApiServer api;

    // Upload broken JSON -> 400
    ApiResponse badUp = api.handleDatasetUpload("not json");
    REQUIRE(badUp.status == 400);

    // Missing field -> 400
    ApiResponse missingField = api.handleDatasetUpload("{\"fileName\":\"f.csv\"}");
    REQUIRE(missingField.status == 400);

    // Valid upload
    string csv = "x,y\n1,3\n2,5\n3,7\n4,9\n5,11\n6,13\n7,15\n8,17\n9,19\n10,21\n";
    json upReq;
    upReq["fileName"] = "test.csv";
    upReq["content"] = csv;
    ApiResponse up = api.handleDatasetUpload(upReq.dump());
    REQUIRE(up.status == 200);

    // Select unknown column -> 400
    json badSel;
    badSel["target"] = "unknown_target";
    badSel["features"] = json::array({"x"});
    ApiResponse selFail = api.handleDatasetSelect(badSel.dump());
    REQUIRE(selFail.status == 400);

    // Valid select
    json goodSel;
    goodSel["target"] = "y";
    goodSel["features"] = json::array({"x"});
    ApiResponse selOk = api.handleDatasetSelect(goodSel.dump());
    REQUIRE(selOk.status == 200);

    // Train simple model
    json trReq;
    trReq["model"] = "simple";
    trReq["feature"] = "x";
    trReq["testRatio"] = 0.2;
    trReq["seed"] = 42;
    trReq["missingPolicy"] = "drop";
    ApiResponse tr = api.handleModelTrain(trReq.dump());
    REQUIRE(tr.status == 200);
    json trJson = json::parse(tr.body);
    REQUIRE(trJson["metrics"]["test"]["r2"].get<double>() == Approx(1.0).margin(1e-7));

    // Predict
    json predReq;
    predReq["values"] = {{"x", 11.0}};
    ApiResponse pred = api.handleModelPredict(predReq.dump());
    REQUIRE(pred.status == 200);
    json predJson = json::parse(pred.body);
    REQUIRE(predJson["prediction"].get<double>() == Approx(23.0).margin(1e-7));

    // Missing feature in prediction -> 400
    json badPred;
    badPred["values"] = {{"wrong_feat", 11.0}};
    REQUIRE(api.handleModelPredict(badPred.dump()).status == 400);

    // Save with traversal -> 400
    REQUIRE(api.handleModelSave("{\"name\":\"../evil\"}").status == 400);

    // Save valid model
    ApiResponse saveRes = api.handleModelSave("{\"name\":\"api_test_model\"}");
    REQUIRE(saveRes.status == 200);

    // Load model
    ApiResponse loadRes = api.handleModelLoad("{\"name\":\"api_test_model\"}");
    REQUIRE(loadRes.status == 200);

    // Predict again gives identical result
    ApiResponse predAfter = api.handleModelPredict(predReq.dump());
    REQUIRE(predAfter.status == 200);
    json predAfterJson = json::parse(predAfter.body);
    REQUIRE(predAfterJson["prediction"].get<double>() == Approx(23.0).margin(1e-7));

    filesystem::remove("models/api_test_model.model");
}

TEST_CASE("ApiServer: Collinear columns return 422 SINGULAR_MATRIX", "[api]")
{
    ApiServer api;
    string collinearCsv = "f1,f2,target\n";
    for (int i = 0; i < 15; ++i)
    {
        collinearCsv += to_string(i + 1) + "," + to_string(2 * (i + 1)) + "," + to_string((i + 1) * 10) + "\n";
    }

    json upReq;
    upReq["fileName"] = "collinear.csv";
    upReq["content"] = collinearCsv;
    api.handleDatasetUpload(upReq.dump());

    json selReq;
    selReq["target"] = "target";
    selReq["features"] = json::array({"f1", "f2"});
    api.handleDatasetSelect(selReq.dump());

    json trReq;
    trReq["model"] = "multiple";
    trReq["testRatio"] = 0.2;
    trReq["seed"] = 42;
    trReq["missingPolicy"] = "drop";
    ApiResponse trResp = api.handleModelTrain(trReq.dump());

    REQUIRE(trResp.status == 422);
    json trJson = json::parse(trResp.body);
    REQUIRE(trJson["error"]["code"] == "SINGULAR_MATRIX");
}
