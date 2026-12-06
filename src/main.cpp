#include "../include/network/Server.hpp"
#include "../include/http/HttpRequest.hpp"
#include "../include/http/HttpParser.hpp"
#include "../include/config/ConfigParser.hpp"
#include <iostream>

int main(int argc, char **argv)
{
 
    if(argc > 2)
    {
        std::cerr << "Usage: ./webserv [config_file]" << std::endl;
        return 1;
    }
    std::string configPath = (argc == 2) ? argv[1] : "config/default.conf";
    try
    {
        Server server;
        ConfigParser parser;
        std::vector<ServerConfig> configs = parser.parseFile(configPath);
        std::vector<ServerConfig>::iterator it = configs.begin();

        if(!server.initServers(configs))
            return 1;
        while(it != configs.end())
        {
            std::cout << "Listening port is: " << it->port << std::endl;
            ++it;
        }
        server.run();

    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        return 1;
    }

    return 0;
}
