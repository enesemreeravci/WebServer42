#ifndef ROUTER_HPP
# define ROUTER_HPP

# include <vector>
# include <string>
# include "ServerConfig.hpp"
# include "LocationConfig.hpp"
# include "HttpRequestTarget.hpp"

class HttpRequest;

struct RouteResult
{
    const ServerConfig* server;
    const LocationConfig* location;
    LocationConfig fallbackLocation;
    int statusCode;
    // 0 = OK/proceed; TODO: align with HttpResponse status enum once finalized
    bool isCgi;
    std::string resolvedPath;

    RouteResult() : server(NULL), location(NULL), statusCode(0), isCgi(false) {}
    RouteResult(const RouteResult& other);
    RouteResult& operator=(const RouteResult& other);
};

class Router
{
    private:
        //std::string extractPath(const std::string& target) const;
        std::string stripPort(const std::string& hostHeader) const;
        bool  isMethodAllowed(const LocationConfig& loc, const std::string& method) const;
        bool  hasCgiExtension(const std::string& path, const std::string& ext) const;
        std::string buildFilePath(const LocationConfig& loc, const std::string& cleanPath) const;
        const LocationConfig* matchLocation(const ServerConfig& server, const std::string& cleanPath) const;
        void  setFallbackLocation(RouteResult& result, const HttpRequest& request) const;
        void  decodePath(std::string& path);
    public:

        Router();
        ~Router();
        
        const ServerConfig& matchServer(const std::vector<ServerConfig>& configs, int port, const std::string& hostHeader) const;
        bool resolve(const std::vector<ServerConfig>& configs, int port, HttpRequest& request);

};

#endif