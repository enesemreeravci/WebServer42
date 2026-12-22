#ifndef SERVER_CONFIG_HPP
#define SERVER_CONFIG_HPP

#include <string>
#include <vector>
#include <map>

struct ServerConfig
{
    std::string host;
    int port;
    std::vector<std::string> serverNames;
    std::string root;
    std::string index;
    size_t clientMaxBodySize;
    std::map<int, std::string> errorPages; // 404 -> "/errors/404.html"
    std::vector<LocationConfig> locations;

    ServerConfig();

};

#endif