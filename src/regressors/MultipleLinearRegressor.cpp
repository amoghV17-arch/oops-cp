#include "MultipleLinearRegressor.hpp"

using namespace std;

// OOP: Default Constructor
MultipleLinearRegressor::MultipleLinearRegressor()
    : Regressor("MultipleLinearRegressor")
{
}

// OOP: Parameterized Constructor
MultipleLinearRegressor::MultipleLinearRegressor(const vector<string>& features, const string& target)
    : Regressor("MultipleLinearRegressor")
{
    featureNames = features;
    targetName = target;
}

// OOP: Runtime Polymorphism - Overriding fit
void MultipleLinearRegressor::fit(const Matrix<double>& X, const Matrix<double>& y)
{
    if (X.getRows() != y.getRows())
    {
        throw ModelException("Row count mismatch between X and y in MultipleLinearRegressor::fit");
    }
    if (X.getRows() == 0 || X.getCols() == 0)
    {
        throw ModelException("Cannot fit MultipleLinearRegressor on empty data");
    }

    size_t n = X.getRows();
    size_t k = X.getCols();

    // Step 1: Add a column of ones to X for the intercept (design matrix X_aug)
    Matrix<double> X_aug(n, k + 1);
    for (size_t i = 0; i < n; ++i)
    {
        X_aug(i, 0) = 1.0;
        for (size_t j = 0; j < k; ++j)
        {
            X_aug(i, j + 1) = X(i, j);
        }
    }

    // Step 2: Transpose X_aug to get Xt
    Matrix<double> Xt = X_aug.transpose();

    // Step 3: Compute XtX = Xt * X_aug
    Matrix<double> XtX = Xt * X_aug;

    // Step 4: Compute inverse of XtX using Gauss-Jordan with partial pivoting
    Matrix<double> XtX_inv = XtX.inverse();

    // Step 5: Compute Xty = Xt * y
    Matrix<double> Xty = Xt * y;

    // Step 6: Multiply (XtX)^-1 * Xty to find theta, then read off intercept and coefficients
    Matrix<double> theta = XtX_inv * Xty;

    intercept = theta(0, 0);
    coefficients.resize(k);
    for (size_t j = 0; j < k; ++j)
    {
        coefficients[j] = theta(j + 1, 0);
    }
    trained = true;
}

// OOP: Runtime Polymorphism - Overriding predict
Matrix<double> MultipleLinearRegressor::predict(const Matrix<double>& X) const
{
    if (!trained)
    {
        throw ModelException("Model is not trained yet");
    }
    if (X.getCols() != coefficients.size())
    {
        throw ModelException("Feature count mismatch during prediction");
    }

    size_t n = X.getRows();
    size_t k = coefficients.size();
    Matrix<double> y_pred(n, 1);
    for (size_t i = 0; i < n; ++i)
    {
        double val = intercept;
        for (size_t j = 0; j < k; ++j)
        {
            val += coefficients[j] * X(i, j);
        }
        y_pred(i, 0) = val;
    }
    return y_pred;
}
