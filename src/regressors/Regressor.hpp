#pragma once
#include <iostream>
#include <string>
#include <vector>
#include "../matrix/Matrix.hpp"
#include "../persistence/ModelExceptions.hpp"

using namespace std;

// OOP: Inheritance - Base Class for all regressors
class Regressor
{
protected:
    // OOP: Protected data members accessible by derived classes
    string modelName;
    vector<string> featureNames;
    string targetName;
    double intercept;
    vector<double> coefficients;
    bool trained;

public:
    // OOP: Default Constructor
    Regressor()
    {
        modelName = "Regressor";
        targetName = "";
        intercept = 0.0;
        trained = false;
    }

    // OOP: Parameterized Constructor
    Regressor(const string& name)
    {
        modelName = name;
        targetName = "";
        intercept = 0.0;
        trained = false;
    }

    // OOP: Virtual Destructor for safe polymorphic deletion
    virtual ~Regressor()
    {
    }

    // OOP: Runtime Polymorphism - Pure virtual function
    virtual void fit(const Matrix<double>& X, const Matrix<double>& y) = 0;

    // OOP: Runtime Polymorphism - Virtual function overridden in derived classes
    virtual Matrix<double> predict(const Matrix<double>& X) const = 0;

    // OOP: Function Overloading - Non-virtual overload for a single row prediction
    double predict(const vector<double>& row) const
    {
        if (!trained)
        {
            throw ModelException("Model is not trained yet");
        }
        if (row.size() != coefficients.size())
        {
            throw ModelException("Feature count mismatch during prediction");
        }
        double result = intercept;
        for (size_t i = 0; i < coefficients.size(); ++i)
        {
            result += coefficients[i] * row[i];
        }
        return result;
    }

    // Getters
    string getModelName() const
    {
        return modelName;
    }

    vector<string> getFeatureNames() const
    {
        return featureNames;
    }

    string getTargetName() const
    {
        return targetName;
    }

    double getIntercept() const
    {
        return intercept;
    }

    vector<double> getCoefficients() const
    {
        return coefficients;
    }

    bool isTrained() const
    {
        return trained;
    }

    // Setters (used during model loading)
    void setModelName(const string& name)
    {
        modelName = name;
    }

    void setFeatureNames(const vector<string>& names)
    {
        featureNames = names;
    }

    void setTargetName(const string& name)
    {
        targetName = name;
    }

    void setIntercept(double val)
    {
        intercept = val;
    }

    void setCoefficients(const vector<double>& coefs)
    {
        coefficients = coefs;
    }

    void setTrained(bool val)
    {
        trained = val;
    }
};
