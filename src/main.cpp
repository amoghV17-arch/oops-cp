#include <iostream>
#include <string>
#include "cli/CliApp.hpp"

using namespace std;

int main(int argc, char* argv[])
{
    bool runCli = false;
    for (int i = 1; i < argc; ++i)
    {
        string arg = argv[i];
        if (arg == "--cli")
        {
            runCli = true;
            break;
        }
    }

    if (runCli)
    {
        CliApp app;
        app.run();
        return 0;
    }

    cout << "PredictLib C++17 Regression Engine\n";
    cout << "Usage:\n";
    cout << "  predictlib --cli           Run interactive terminal CLI\n";
    cout << "  predictlib --serve [port]  Start HTTP web server\n";
    return 0;
}
