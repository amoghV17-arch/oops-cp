#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <mutex>
#include <memory>
#include <json.hpp>
#include "../session/Session.hpp"

using namespace std;

// Pure HTTP API Response Structure
struct ApiResponse
{
    int status;
    string body;
};

// OOP: Classes and Objects - ApiServer encapsulates Session and HTTP routing
class ApiServer
{
private:
    // OOP: Encapsulation - Session and Mutex are private
    Session session;
    mutable mutex sessionMutex;

    // Helper to format error JSON
    static ApiResponse errorResponse(int status, const string& code, const string& message);

    // Helper for safe JSON numbers (converts NaN / Inf to null)
    static nlohmann::json safeJsonNumber(double val);

public:
    // OOP: Default Constructor
    ApiServer();

    // OOP: Destructor
    ~ApiServer();

    // Pure Handlers (Can be invoked directly for unit testing without sockets)
    ApiResponse handleHealth() const;
    ApiResponse handleDatasetUpload(const string& requestBody);
    ApiResponse handleDatasetPreview(int limit = 20) const;
    ApiResponse handleDatasetColumns() const;
    ApiResponse handleDatasetSelect(const string& requestBody);
    ApiResponse handleModelTrain(const string& requestBody);
    ApiResponse handleModelResults() const;
    ApiResponse handleModelPredict(const string& requestBody) const;
    ApiResponse handleModelCompare(const string& requestBody);
    ApiResponse handleModelList() const;
    ApiResponse handleModelSave(const string& requestBody);
    ApiResponse handleModelLoad(const string& requestBody);

    // Start HTTP server binding to 127.0.0.1 and serving frontend static files
    void start(const string& host = "127.0.0.1", int port = 8080);
};
