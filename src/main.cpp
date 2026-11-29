#include <iostream>
#include <string>
#include "cli/CliApp.hpp"
#include "api/ApiServer.hpp"

using namespace std;

int main(int argc, char* argv[])
{
    bool runCli = false;
    int port = 8080;

    for (int i = 1; i < argc; ++i)
    {
        string arg = argv[i];
        if (arg == "--cli")
        {
            runCli = true;
            break;
        }
        else if (arg == "--serve")
        {
            if (i + 1 < argc && argv[i + 1][0] != '-')
            {
                try
                {
                    port = stoi(argv[i + 1]);
                    i++;
                }
                catch (...)
                {
                    cerr << "Invalid port number. Using default 8080." << endl;
                }
            }
        }
    }

    if (runCli)
    {
        CliApp app;
        app.run();
        return 0;
    }

    ApiServer server;
    server.start("127.0.0.1", port);
    return 0;
}
