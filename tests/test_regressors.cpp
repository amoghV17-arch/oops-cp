#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "regressors/Regressor.hpp"
#include "regressors/SimpleLinearRegressor.hpp"
#include "regressors/MultipleLinearRegressor.hpp"
#include "matrix/MatrixExceptions.hpp"
#include "persistence/ModelExceptions.hpp"

using Catch::Approx;

TEST_CASE("SimpleLinearRegressor: Recovers y = 2x + 1 exactly", "[regressors]")
{
    // Hand points:
    // x = 1 -> y = 3
    // x = 2 -> y = 5
    // x = 3 -> y = 7
    // x = 4 -> y = 9
    Matrix<double> X(4, 1);
    Matrix<double> y(4, 1);
    double xs[4] = {1.0, 2.0, 3.0, 4.0};
    double ys[4] = {3.0, 5.0, 7.0, 9.0};
    for (int i = 0; i < 4; ++i)
    {
        X(i, 0) = xs[i];
        y(i, 0) = ys[i];
    }

    SimpleLinearRegressor slr("feature_x", "target_y");
    slr.fit(X, y);

    REQUIRE(slr.isTrained());
    REQUIRE(slr.getIntercept() == Approx(1.0).margin(1e-9));
    REQUIRE(slr.getCoefficients().size() == 1);
    REQUIRE(slr.getCoefficients()[0] == Approx(2.0).margin(1e-9));

    // Matrix predict
    Matrix<double> preds = slr.predict(X);
    for (int i = 0; i < 4; ++i)
    {
        REQUIRE(preds(i, 0) == Approx(ys[i]).margin(1e-9));
    }

    // Row overload predict
    REQUIRE(slr.predict(vector<double>{5.0}) == Approx(11.0).margin(1e-9));
}

TEST_CASE("SimpleLinearRegressor: Zero variance x throws ModelException", "[regressors]")
{
    Matrix<double> X(4, 1, 3.0);
    Matrix<double> y(4, 1);
    y(0, 0) = 1.0; y(1, 0) = 2.0; y(2, 0) = 3.0; y(3, 0) = 4.0;

    SimpleLinearRegressor slr;
    REQUIRE_THROWS_AS(slr.fit(X, y), ModelException);
}

TEST_CASE("MultipleLinearRegressor: Recovers 3-feature weights", "[regressors]")
{
    // Known equation: y = 10.0 + 2.0*x1 - 3.0*x2 + 0.5*x3
    Matrix<double> X(5, 3);
    Matrix<double> y(5, 1);
    double data_x[5][3] = {
        {1.0, 2.0, 4.0},
        {2.0, 1.0, 6.0},
        {3.0, 4.0, 2.0},
        {4.0, 2.0, 8.0},
        {5.0, 3.0, 10.0}
    };

    for (int i = 0; i < 5; ++i)
    {
        double y_true = 10.0 + 2.0 * data_x[i][0] - 3.0 * data_x[i][1] + 0.5 * data_x[i][2];
        y(i, 0) = y_true;
        for (int j = 0; j < 3; ++j)
        {
            X(i, j) = data_x[i][j];
        }
    }

    MultipleLinearRegressor mlr({"x1", "x2", "x3"}, "y");
    mlr.fit(X, y);

    REQUIRE(mlr.isTrained());
    REQUIRE(mlr.getIntercept() == Approx(10.0).margin(1e-7));
    REQUIRE(mlr.getCoefficients().size() == 3);
    REQUIRE(mlr.getCoefficients()[0] == Approx(2.0).margin(1e-7));
    REQUIRE(mlr.getCoefficients()[1] == Approx(-3.0).margin(1e-7));
    REQUIRE(mlr.getCoefficients()[2] == Approx(0.5).margin(1e-7));

    // Single observation row prediction
    vector<double> sampleRow = {6.0, 2.0, 4.0};
    double expectedY = 10.0 + 2.0 * 6.0 - 3.0 * 2.0 + 0.5 * 4.0; // 10 + 12 - 6 + 2 = 18
    REQUIRE(mlr.predict(sampleRow) == Approx(expectedY).margin(1e-7));
}

TEST_CASE("MultipleLinearRegressor: Singular XtX throws MatrixException", "[regressors]")
{
    // Collinear feature columns (x2 = 2 * x1)
    Matrix<double> X(5, 2);
    Matrix<double> y(5, 1, 1.0);
    for (int i = 0; i < 5; ++i)
    {
        X(i, 0) = i + 1;
        X(i, 1) = 2 * (i + 1);
    }

    MultipleLinearRegressor mlr;
    REQUIRE_THROWS_AS(mlr.fit(X, y), MatrixException);
}

TEST_CASE("Runtime Polymorphism: Invoking both models via Regressor base pointer", "[regressors]")
{
    Matrix<double> X(4, 1);
    Matrix<double> y(4, 1);
    for (int i = 0; i < 4; ++i)
    {
        X(i, 0) = i + 1;
        y(i, 0) = 2 * (i + 1) + 1;
    }

    // OOP: Dynamic binding via Base class pointer
    Regressor* r1 = new SimpleLinearRegressor("x", "y");
    r1->fit(X, y);
    REQUIRE(r1->isTrained());
    REQUIRE(r1->getIntercept() == Approx(1.0).margin(1e-7));
    delete r1;

    Regressor* r2 = new MultipleLinearRegressor({"x"}, "y");
    r2->fit(X, y);
    REQUIRE(r2->isTrained());
    REQUIRE(r2->getIntercept() == Approx(1.0).margin(1e-7));
    delete r2;
}
