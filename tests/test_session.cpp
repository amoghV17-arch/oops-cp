#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <fstream>
#include "session/Session.hpp"
#include "persistence/ModelExceptions.hpp"
#include "data/DataExceptions.hpp"

using Catch::Approx;

static string samplePath(const string& filename)
{
    ifstream f("sample_data/" + filename);
    if (f.good())
    {
        return "sample_data/" + filename;
    }
    return "../sample_data/" + filename;
}

TEST_CASE("Session: Flow with salary.csv", "[session]")
{
    Session s;
    REQUIRE(!s.getHasDataset());
    REQUIRE(!s.getHasModel());

    // Predict before training throws ModelException
    REQUIRE_THROWS_AS(s.predict(vector<double>{5.0}), ModelException);

    s.loadCsvFile(samplePath("salary.csv"));
    REQUIRE(s.getHasDataset());

    SelectionResult sel = s.select("Salary", {"YearsExperience"});
    REQUIRE(sel.skipped.empty());

    TrainResult tr = s.train("simple", "YearsExperience", 0.2, 42, "drop");
    REQUIRE(s.getHasModel());
    REQUIRE(tr.trainRows == 24);
    REQUIRE(tr.testRows == 6);
    REQUIRE(tr.testMetrics.r2 > 0.85);

    double pred = s.predict(vector<double>{5.0});
    REQUIRE(pred == Approx(72742.9).margin(1.0));
}

TEST_CASE("Session: Flow with housing_small.csv and model comparison", "[session]")
{
    Session s;
    s.loadCsvFile(samplePath("housing_small.csv"));
    s.select("price", {"size_sqft", "bedrooms", "age_years"});

    TrainResult tr = s.train("multiple", "", 0.2, 42, "drop");
    REQUIRE(tr.coefficients.size() == 3);
    REQUIRE(tr.testMetrics.r2 > 0.95);

    // Predict with map
    map<string, double> sample = {
        {"size_sqft", 2000.0},
        {"bedrooms", 3.0},
        {"age_years", 10.0}
    };
    double pred = s.predict(sample);
    REQUIRE(pred == Approx(413869.0).margin(1.0));

    // Missing feature in map throws ModelException
    map<string, double> incomplete = {
        {"size_sqft", 2000.0}
    };
    REQUIRE_THROWS_AS(s.predict(incomplete), ModelException);

    // Model comparison
    CompareResult comp = s.compare("size_sqft", "rmse", 0.2, 42, "drop");
    REQUIRE(comp.models.size() == 2);
    REQUIRE(comp.winner.model == "multiple");
    REQUIRE(comp.winner.metric == "rmse");
    REQUIRE(comp.winner.margin > 0.0);
}
