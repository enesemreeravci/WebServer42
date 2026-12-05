#include "../include/network/Server.hpp"
#include "../include/http/HttpRequest.hpp"
#include "../include/http/HttpParser.hpp"
#include <iostream>
#include "../include/config/ConfigParser.hpp"

int main()

{
 
    
    try
    {
        ConfigParser parser;
        std::vector<ServerConfig> configs = parser.parseFile("config/default.conf");
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        return 1;
    }
    // Server server;

    // if(!server.setupListeninSocket(8080))
    // {
    //     std::cerr << "Server initialiaztion failed" << std::endl;
    //     return 1;
    // }    

    // std::cout << "Server listenin on port 8080" << std::endl;

    // server.run();
    return 0;
}
