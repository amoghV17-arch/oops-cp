#pragma once
#include "Regressor.hpp"

using namespace std;

// OOP: Inheritance - SimpleLinearRegressor derived publicly from Regressor
class SimpleLinearRegressor : public Regressor
{
public:
    // OOP: Default Constructor
    SimpleLinearRegressor();

    // OOP: Parameterized Constructor
    SimpleLinearRegressor(const string& feature, const string& target);

    // OOP: Runtime Polymorphism - Overriding pure virtual fit()
    void fit(const Matrix<double>& X, const Matrix<double>& y) override;

    // OOP: Runtime Polymorphism - Overriding virtual predict()
    Matrix<double> predict(const Matrix<double>& X) const override;
};
