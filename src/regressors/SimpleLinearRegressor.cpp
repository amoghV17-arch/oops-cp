#include "SimpleLinearRegressor.hpp"
#include <cmath>

using namespace std;

// OOP: Default Constructor
SimpleLinearRegressor::SimpleLinearRegressor()
    : Regressor("SimpleLinearRegressor")
{
}

// OOP: Parameterized Constructor
SimpleLinearRegressor::SimpleLinearRegressor(const string& feature, const string& target)
    : Regressor("SimpleLinearRegressor")
{
    featureNames = { feature };
    targetName = target;
}

// OOP: Runtime Polymorphism - Overriding fit
void SimpleLinearRegressor::fit(const Matrix<double>& X, const Matrix<double>& y)
{
    if (X.getCols() != 1)
    {
        throw ModelException("SimpleLinearRegressor requires exactly 1 feature column");
    }
    if (X.getRows() != y.getRows())
    {
        throw ModelException("Row count mismatch between X and y in SimpleLinearRegressor::fit");
    }
    if (X.getRows() == 0)
    {
        throw ModelException("Cannot fit SimpleLinearRegressor on empty data");
    }

    size_t n = X.getRows();

    // Compute mean of X and y
    double sum_x = 0.0;
    double sum_y = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        sum_x += X(i, 0);
        sum_y += y(i, 0);
    }
    double mean_x = sum_x / static_cast<double>(n);
    double mean_y = sum_y / static_cast<double>(n);

    // Compute variance of X and covariance of X and y
    double var_x = 0.0;
    double cov_xy = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        double diff_x = X(i, 0) - mean_x;
        double diff_y = y(i, 0) - mean_y;
        var_x += diff_x * diff_x;
        cov_xy += diff_x * diff_y;
    }

    if (std::abs(var_x) < 1e-15)
    {
        throw ModelException("Cannot fit simple linear regression: all x values are equal");
    }

    double slope = cov_xy / var_x;
    intercept = mean_y - slope * mean_x;
    coefficients = { slope };
    trained = true;
}

// OOP: Runtime Polymorphism - Overriding predict
Matrix<double> SimpleLinearRegressor::predict(const Matrix<double>& X) const
{
    if (!trained)
    {
        throw ModelException("Model is not trained yet");
    }
    if (X.getCols() != 1)
    {
        throw ModelException("SimpleLinearRegressor expects 1 feature column in predict");
    }

    size_t n = X.getRows();
    Matrix<double> y_pred(n, 1);
    for (size_t i = 0; i < n; ++i)
    {
        y_pred(i, 0) = intercept + coefficients[0] * X(i, 0);
    }
    return y_pred;
}
