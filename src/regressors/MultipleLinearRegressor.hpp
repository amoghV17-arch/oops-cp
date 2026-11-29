#pragma once
#include "Regressor.hpp"

using namespace std;

// OOP: Inheritance - MultipleLinearRegressor derived publicly from Regressor
class MultipleLinearRegressor : public Regressor
{
public:
    // OOP: Default Constructor
    MultipleLinearRegressor();

    // OOP: Parameterized Constructor
    MultipleLinearRegressor(const vector<string>& features, const string& target);

    // OOP: Function Overloading - unhide base class vector overload
    using Regressor::predict;

    // OOP: Runtime Polymorphism - Overriding pure virtual fit()
    void fit(const Matrix<double>& X, const Matrix<double>& y) override;

    // OOP: Runtime Polymorphism - Overriding virtual predict()
    Matrix<double> predict(const Matrix<double>& X) const override;
};
