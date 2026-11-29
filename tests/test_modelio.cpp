#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <fstream>
#include <filesystem>
#include "persistence/ModelIO.hpp"
#include "regressors/MultipleLinearRegressor.hpp"
#include "persistence/ModelExceptions.hpp"

using Catch::Approx;

TEST_CASE("ModelIO: Name validation rejects traversal and invalid characters", "[modelio]")
{
    REQUIRE(!ModelIO::isValidModelName("../evil"));
    REQUIRE(!ModelIO::isValidModelName("model/name"));
    REQUIRE(!ModelIO::isValidModelName("model name"));
    REQUIRE(!ModelIO::isValidModelName(""));
    REQUIRE(ModelIO::isValidModelName("valid_model-1"));
}

TEST_CASE("ModelIO: Save and Load round trip with 17-digit precision", "[modelio]")
{
    MultipleLinearRegressor mlr({"f1", "f2"}, "target");
    Matrix<double> X(4, 2);
    Matrix<double> y(4, 1);
    for (int i = 0; i < 4; ++i)
    {
        X(i, 0) = i + 1;
        X(i, 1) = (i * i) + 2.0;
        y(i, 0) = 5.0 + 2.5 * X(i, 0) - 1.25 * X(i, 1);
    }
    mlr.fit(X, y);

    double predBefore = mlr.predict(vector<double>{3.0, 9.0});

    string modelName = "test_roundtrip_model";
    ModelIO::save(modelName, mlr, 10, 2, 0.1, 0.01, 0.1, 0.99);

    SavedModelData loaded = ModelIO::load(modelName);
    REQUIRE(loaded.modelType == "multiple");
    REQUIRE(loaded.target == "target");
    REQUIRE(loaded.features.size() == 2);
    REQUIRE(loaded.coefficients.size() == 2);
    REQUIRE(loaded.intercept == Approx(mlr.getIntercept()).margin(1e-15));
    REQUIRE(loaded.coefficients[0] == Approx(mlr.getCoefficients()[0]).margin(1e-15));

    MultipleLinearRegressor mlrReloaded(loaded.features, loaded.target);
    mlrReloaded.setIntercept(loaded.intercept);
    mlrReloaded.setCoefficients(loaded.coefficients);
    mlrReloaded.setTrained(true);

    double predAfter = mlrReloaded.predict(vector<double>{3.0, 9.0});
    REQUIRE(predBefore == Approx(predAfter).margin(1e-15));

    // Cleanup
    filesystem::remove("models/" + modelName + ".model");
}

TEST_CASE("ModelIO: Loading damaged model throws ModelException", "[modelio]")
{
    // Write invalid file missing header
    filesystem::create_directories("models");
    string damagedPath = "models/damaged.model";
    ofstream fout(damagedPath);
    fout << "NOT_A_PREDICTLIB_FILE\n";
    fout.close();

    REQUIRE_THROWS_AS(ModelIO::load("damaged"), ModelException);

    filesystem::remove(damagedPath);
}
