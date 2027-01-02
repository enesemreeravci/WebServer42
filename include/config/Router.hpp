#ifndef ROUTER_HPP
#define ROUTER_HPP

#include "ServerConfig.hpp"
#include "../http/HttpRequest.hpp"
#include "../http/HttpRequestTarget.hpp"
#include <vector>
#include <string>

struct RouteResult
{
    const ServerConfig* server;
    const LocationConfig* location;
    LocationConfig fallbackLocation;
    int statusCode;
    // 0 = OK/proceed; TODO: align with HttpResponse status enum once finalized
    bool isCgi;
    std::string cgiInterpreter; // cgi_pass that belongs to the matched extension
    std::string resolvedPath; // file on the disk
    std::string relativePath; // URL path after the location, "/uploads/a.txt" -> "/a.txt"

    RouteResult() : server(NULL), location(NULL), statusCode(0), isCgi(false) {}
};

class Router
{
    private:
        std::string extractPath(const std::string& target) const;
        std::string stripPort(const std::string& hostHeader) const;
        bool isMethodAllowed(const LocationConfig& loc, const std::string& method) const;
        bool hasCgiExtension(const std::string& path, const std::string& ext) const;
        std::string buildFilePath(const LocationConfig& loc, const std::string& cleanPath) const;
        std::string stripLocation(const LocationConfig& loc, const std::string& cleanPath) const;
        bool cleanUrlPath(const std::string& path, std::string& cleanPath) const;
        const LocationConfig* matchLocation(const ServerConfig& server, const std::string& cleanPath) const;
    
    public:

        Router();
        ~Router();

        // server block for this host:port and "Host:" header, the first one on that host:port is the default
        const ServerConfig& matchServer(const std::vector<ServerConfig>& configs, const std::string& host,
                                        int port, const HttpRequest& request) const;
        RouteResult resolve(const ServerConfig& server, const HttpRequest& request) const;

};

#endif