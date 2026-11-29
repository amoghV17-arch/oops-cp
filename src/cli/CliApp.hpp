#pragma once
#include <iostream>
#include <string>
#include "../session/Session.hpp"

using namespace std;

// OOP: Classes and Objects - CliApp provides a terminal-based user interface
class CliApp
{
private:
    // OOP: Encapsulation - Session instance is private
    Session session;

    void handleLoadCsv();
    void handleSelectColumns();
    void handleTrainModel();
    void handleShowMetrics();
    void handlePredict();
    void handleCompare();
    void handleSaveModel();
    void handleLoadModel();
    void handleListModels();

public:
    // OOP: Default Constructor
    CliApp();

    // Main interaction loop
    void run();
};
