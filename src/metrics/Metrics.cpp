#include "Metrics.hpp"

using namespace std;

// Mean Absolute Error on Matrix
double Metrics::meanAbsoluteError(const Matrix<double>& y_true, const Matrix<double>& y_pred)
{
    if (y_true.getRows() != y_pred.getRows() || y_true.getCols() != y_pred.getCols())
    {
        throw ModelException("Dimension mismatch in Metrics::meanAbsoluteError");
    }
    size_t n = y_true.getRows();
    if (n == 0)
    {
        return 0.0;
    }
    double total = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        total += std::abs(y_true(i, 0) - y_pred(i, 0));
    }
    return total / static_cast<double>(n);
}

// Mean Squared Error on Matrix
double Metrics::meanSquaredError(const Matrix<double>& y_true, const Matrix<double>& y_pred)
{
    if (y_true.getRows() != y_pred.getRows() || y_true.getCols() != y_pred.getCols())
    {
        throw ModelException("Dimension mismatch in Metrics::meanSquaredError");
    }
    size_t n = y_true.getRows();
    if (n == 0)
    {
        return 0.0;
    }
    double total = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        double diff = y_true(i, 0) - y_pred(i, 0);
        total += diff * diff;
    }
    return total / static_cast<double>(n);
}

// Root Mean Squared Error on Matrix
double Metrics::rootMeanSquaredError(const Matrix<double>& y_true, const Matrix<double>& y_pred)
{
    return std::sqrt(meanSquaredError(y_true, y_pred));
}

// R2 Score on Matrix
double Metrics::r2Score(const Matrix<double>& y_true, const Matrix<double>& y_pred)
{
    if (y_true.getRows() != y_pred.getRows() || y_true.getCols() != y_pred.getCols())
    {
        throw ModelException("Dimension mismatch in Metrics::r2Score");
    }
    size_t n = y_true.getRows();
    if (n == 0)
    {
        return 0.0;
    }

    // Calculate mean of y_true
    double sum_y = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        sum_y += y_true(i, 0);
    }
    double mean_y = sum_y / static_cast<double>(n);

    double ss_tot = 0.0;
    double ss_res = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        double diff_tot = y_true(i, 0) - mean_y;
        double diff_res = y_true(i, 0) - y_pred(i, 0);
        ss_tot += diff_tot * diff_tot;
        ss_res += diff_res * diff_res;
    }

    // Zero-variance target returns NaN
    if (std::abs(ss_tot) < 1e-15)
    {
        return std::numeric_limits<double>::quiet_NaN();
    }

    return 1.0 - (ss_res / ss_tot);
}

// Mean Absolute Error on vector
double Metrics::meanAbsoluteError(const vector<double>& y_true, const vector<double>& y_pred)
{
    if (y_true.size() != y_pred.size())
    {
        throw ModelException("Size mismatch in Metrics::meanAbsoluteError");
    }
    size_t n = y_true.size();
    if (n == 0)
    {
        return 0.0;
    }
    double total = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        total += std::abs(y_true[i] - y_pred[i]);
    }
    return total / static_cast<double>(n);
}

// Mean Squared Error on vector
double Metrics::meanSquaredError(const vector<double>& y_true, const vector<double>& y_pred)
{
    if (y_true.size() != y_pred.size())
    {
        throw ModelException("Size mismatch in Metrics::meanSquaredError");
    }
    size_t n = y_true.size();
    if (n == 0)
    {
        return 0.0;
    }
    double total = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        double diff = y_true[i] - y_pred[i];
        total += diff * diff;
    }
    return total / static_cast<double>(n);
}

// Root Mean Squared Error on vector
double Metrics::rootMeanSquaredError(const vector<double>& y_true, const vector<double>& y_pred)
{
    return std::sqrt(meanSquaredError(y_true, y_pred));
}

// R2 Score on vector
double Metrics::r2Score(const vector<double>& y_true, const vector<double>& y_pred)
{
    if (y_true.size() != y_pred.size())
    {
        throw ModelException("Size mismatch in Metrics::r2Score");
    }
    size_t n = y_true.size();
    if (n == 0)
    {
        return 0.0;
    }

    double mean_y = mean(y_true);

    double ss_tot = 0.0;
    double ss_res = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        double diff_tot = y_true[i] - mean_y;
        double diff_res = y_true[i] - y_pred[i];
        ss_tot += diff_tot * diff_tot;
        ss_res += diff_res * diff_res;
    }

    if (std::abs(ss_tot) < 1e-15)
    {
        return std::numeric_limits<double>::quiet_NaN();
    }

    return 1.0 - (ss_res / ss_tot);
}
