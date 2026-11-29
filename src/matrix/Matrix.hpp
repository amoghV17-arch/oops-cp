#pragma once
#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>
#include "MatrixExceptions.hpp"

using namespace std;

// OOP: Template Class for generic Matrix calculations
template <class T>
class Matrix
{
private:
    // OOP: Encapsulation, data members are private
    size_t rows;
    size_t cols;
    vector<vector<T>> data;

public:
    // OOP: Default Constructor
    Matrix()
    {
        rows = 0;
        cols = 0;
    }

    // OOP: Parameterized Constructor
    Matrix(size_t r, size_t c, T initialValue = T())
    {
        rows = r;
        cols = c;
        data.assign(rows, vector<T>(cols, initialValue));
    }

    // OOP: Explicit Copy Constructor (deep copy)
    Matrix(const Matrix<T>& other)
    {
        rows = other.rows;
        cols = other.cols;
        data = other.data;
    }

    // OOP: Destructor
    ~Matrix()
    {
        // vector cleans up its own memory
    }

    // Assignment Operator
    Matrix<T>& operator=(const Matrix<T>& other)
    {
        if (this != &other)
        {
            rows = other.rows;
            cols = other.cols;
            data = other.data;
        }
        return *this;
    }

    // Getters
    size_t getRows() const
    {
        return rows;
    }

    size_t getCols() const
    {
        return cols;
    }

    // OOP: Function Overloading / Operator Overloading for element access
    T& operator()(size_t r, size_t c)
    {
        if (r >= rows || c >= cols)
        {
            throw MatrixException("Matrix index out of bounds");
        }
        return data[r][c];
    }

    const T& operator()(size_t r, size_t c) const
    {
        if (r >= rows || c >= cols)
        {
            throw MatrixException("Matrix index out of bounds");
        }
        return data[r][c];
    }

    // Operator + (Matrix addition)
    Matrix<T> operator+(const Matrix<T>& other) const
    {
        if (rows != other.rows || cols != other.cols)
        {
            throw MatrixException("Dimension mismatch in matrix addition");
        }
        Matrix<T> result(rows, cols);
        for (size_t i = 0; i < rows; ++i)
        {
            for (size_t j = 0; j < cols; ++j)
            {
                result.data[i][j] = data[i][j] + other.data[i][j];
            }
        }
        return result;
    }

    // Operator - (Matrix subtraction)
    Matrix<T> operator-(const Matrix<T>& other) const
    {
        if (rows != other.rows || cols != other.cols)
        {
            throw MatrixException("Dimension mismatch in matrix subtraction");
        }
        Matrix<T> result(rows, cols);
        for (size_t i = 0; i < rows; ++i)
        {
            for (size_t j = 0; j < cols; ++j)
            {
                result.data[i][j] = data[i][j] - other.data[i][j];
            }
        }
        return result;
    }

    // Operator * (Matrix multiplication)
    Matrix<T> operator*(const Matrix<T>& other) const
    {
        if (cols != other.rows)
        {
            throw MatrixException("Dimension mismatch in matrix multiplication");
        }
        Matrix<T> result(rows, other.cols, T());
        for (size_t i = 0; i < rows; ++i)
        {
            for (size_t k = 0; k < cols; ++k)
            {
                for (size_t j = 0; j < other.cols; ++j)
                {
                    result.data[i][j] += data[i][k] * other.data[k][j];
                }
            }
        }
        return result;
    }

    // Operator * (Matrix times scalar)
    Matrix<T> operator*(T scalar) const
    {
        Matrix<T> result(rows, cols);
        for (size_t i = 0; i < rows; ++i)
        {
            for (size_t j = 0; j < cols; ++j)
            {
                result.data[i][j] = data[i][j] * scalar;
            }
        }
        return result;
    }

    // Matrix transpose
    Matrix<T> transpose() const
    {
        Matrix<T> result(cols, rows);
        for (size_t i = 0; i < rows; ++i)
        {
            for (size_t j = 0; j < cols; ++j)
            {
                result.data[j][i] = data[i][j];
            }
        }
        return result;
    }

    // Static function to generate identity matrix
    static Matrix<T> identity(size_t n)
    {
        Matrix<T> result(n, n, T());
        for (size_t i = 0; i < n; ++i)
        {
            result.data[i][i] = static_cast<T>(1);
        }
        return result;
    }

    // Matrix inversion using Gauss-Jordan with partial pivoting
    Matrix<T> inverse() const
    {
        if (rows != cols)
        {
            throw MatrixException("Cannot invert non-square matrix");
        }
        if (rows == 0)
        {
            throw MatrixException("Cannot invert empty matrix");
        }

        // Find largest absolute entry in matrix to scale pivot threshold
        double max_entry = 0.0;
        for (size_t i = 0; i < rows; ++i)
        {
            for (size_t j = 0; j < cols; ++j)
            {
                double val = std::abs(static_cast<double>(data[i][j]));
                if (val > max_entry)
                {
                    max_entry = val;
                }
            }
        }

        if (max_entry == 0.0)
        {
            throw MatrixException("Cannot invert zero matrix");
        }

        const double threshold = max_entry * 1e-12;

        // Create working copies of this matrix and identity
        Matrix<T> a = *this;
        Matrix<T> inv = Matrix<T>::identity(rows);

        for (size_t col = 0; col < rows; ++col)
        {
            // Find pivot row with maximum absolute value in current column
            size_t pivot_row = col;
            double max_val = std::abs(static_cast<double>(a.data[col][col]));
            for (size_t r = col + 1; r < rows; ++r)
            {
                double val = std::abs(static_cast<double>(a.data[r][col]));
                if (val > max_val)
                {
                    max_val = val;
                    pivot_row = r;
                }
            }

            // Pivot check
            if (max_val < threshold)
            {
                throw MatrixException("Singular matrix: pivot too small or zero");
            }

            // Swap current row with pivot row if necessary
            if (pivot_row != col)
            {
                swap(a.data[col], a.data[pivot_row]);
                swap(inv.data[col], inv.data[pivot_row]);
            }

            // Normalize the pivot row
            T pivot = a.data[col][col];
            for (size_t j = 0; j < cols; ++j)
            {
                a.data[col][j] /= pivot;
                inv.data[col][j] /= pivot;
            }

            // Eliminate column entries in all other rows
            for (size_t r = 0; r < rows; ++r)
            {
                if (r != col)
                {
                    T factor = a.data[r][col];
                    if (factor != T())
                    {
                        for (size_t j = 0; j < cols; ++j)
                        {
                            a.data[r][j] -= factor * a.data[col][j];
                            inv.data[r][j] -= factor * inv.data[col][j];
                        }
                    }
                }
            }
        }

        return inv;
    }

    // Display helper (classic college OOP style)
    void display() const
    {
        for (size_t i = 0; i < rows; ++i)
        {
            for (size_t j = 0; j < cols; ++j)
            {
                cout << setw(10) << data[i][j] << " ";
            }
            cout << "\n";
        }
    }
};
