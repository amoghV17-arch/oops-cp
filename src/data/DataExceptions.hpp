#pragma once
#include <iostream>
#include <string>
#include <stdexcept>

using namespace std;

// OOP: Exception Handling, custom exception derived from runtime_error
class DataException : public runtime_error
{
public:
    explicit DataException(const string& message)
        : runtime_error(message)
    {
    }
};
