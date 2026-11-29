#pragma once
#include <iostream>
#include <vector>
#include <cmath>
#include <limits>
#include "../matrix/Matrix.hpp"
#include "../persistence/ModelExceptions.hpp"

using namespace std;

// OOP: Function Template for calculating arithmetic mean of any numeric container/vector
template <class T>
double mean(const vector<T>& values)
{
    if (values.empty())
    {
        return 0.0;
    }
    double total = 0.0;
    for (size_t i = 0; i < values.size(); ++i)
    {
        total += static_cast<double>(values[i]);
    }
    return total / static_cast<double>(values.size());
}

// OOP: Class for Model Evaluation Metrics
class Metrics
{
public:
    // OOP: Function Overloading - calculating metrics on Matrix objects
    static double meanAbsoluteError(const Matrix<double>& y_true, const Matrix<double>& y_pred);
    static double meanSquaredError(const Matrix<double>& y_true, const Matrix<double>& y_pred);
    static double rootMeanSquaredError(const Matrix<double>& y_true, const Matrix<double>& y_pred);
    static double r2Score(const Matrix<double>& y_true, const Matrix<double>& y_pred);

    // OOP: Function Overloading - calculating metrics on vector<double>
    static double meanAbsoluteError(const vector<double>& y_true, const vector<double>& y_pred);
    static double meanSquaredError(const vector<double>& y_true, const vector<double>& y_pred);
    static double rootMeanSquaredError(const vector<double>& y_true, const vector<double>& y_pred);
    static double r2Score(const vector<double>& y_true, const vector<double>& y_pred);
};
