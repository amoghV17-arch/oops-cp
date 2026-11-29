#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <cmath>
#include "metrics/Metrics.hpp"

using Catch::Approx;

TEST_CASE("Metrics: 4-point hand calculated metrics", "[metrics]")
{
    // Hand values:
    // y_true = [2, 4, 6, 8]
    // y_pred = [1, 5, 7, 6]
    // diff   = [1, -1, -1, 2]
    // |diff| = [1,  1,  1, 2] -> sum = 5.0 -> MAE = 5 / 4 = 1.25
    // diff^2 = [1,  1,  1, 4] -> sum = 7.0 -> MSE = 7 / 4 = 1.75
    // RMSE   = sqrt(1.75) = 1.3228756555...
    // mean(y) = (2+4+6+8)/4 = 5.0
    // ss_tot = (2-5)^2 + (4-5)^2 + (6-5)^2 + (8-5)^2 = 9 + 1 + 1 + 9 = 20.0
    // ss_res = 7.0
    // R2 = 1.0 - 7.0/20.0 = 1.0 - 0.35 = 0.65
    vector<double> y_true = {2.0, 4.0, 6.0, 8.0};
    vector<double> y_pred = {1.0, 5.0, 7.0, 6.0};

    REQUIRE(Metrics::meanAbsoluteError(y_true, y_pred) == Approx(1.25).margin(1e-9));
    REQUIRE(Metrics::meanSquaredError(y_true, y_pred) == Approx(1.75).margin(1e-9));
    REQUIRE(Metrics::rootMeanSquaredError(y_true, y_pred) == Approx(std::sqrt(1.75)).margin(1e-9));
    REQUIRE(Metrics::r2Score(y_true, y_pred) == Approx(0.65).margin(1e-9));

    // Matrix overload check
    Matrix<double> my_true(4, 1);
    Matrix<double> my_pred(4, 1);
    for (int i = 0; i < 4; ++i)
    {
        my_true(i, 0) = y_true[i];
        my_pred(i, 0) = y_pred[i];
    }

    REQUIRE(Metrics::meanAbsoluteError(my_true, my_pred) == Approx(1.25).margin(1e-9));
    REQUIRE(Metrics::meanSquaredError(my_true, my_pred) == Approx(1.75).margin(1e-9));
    REQUIRE(Metrics::rootMeanSquaredError(my_true, my_pred) == Approx(std::sqrt(1.75)).margin(1e-9));
    REQUIRE(Metrics::r2Score(my_true, my_pred) == Approx(0.65).margin(1e-9));
}

TEST_CASE("Metrics: Zero variance target produces NaN for R2", "[metrics]")
{
    vector<double> y_const = {5.0, 5.0, 5.0, 5.0};
    vector<double> y_pred = {4.0, 5.0, 6.0, 5.0};

    double r2 = Metrics::r2Score(y_const, y_pred);
    REQUIRE(std::isnan(r2));
}

TEST_CASE("Metrics: Template function mean<T>", "[metrics]")
{
    vector<int> ints = {2, 4, 6, 8};
    REQUIRE(mean(ints) == Approx(5.0));

    vector<double> doubles = {1.5, 2.5, 3.5};
    REQUIRE(mean(doubles) == Approx(2.5));
}
