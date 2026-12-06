#include "../../include/config/Router.hpp"


Router::Router() {}

Router::~Router() {}

// /cgi/bin/test.py?user=enes
// so we just need to extract the path till '?'
std::string Router::extractPath(const std::string& target) const
{
    size_t questionMarkPos = target.find('?');

    if(questionMarkPos != std::string::npos)
        return target.substr(0, questionMarkPos);
    return target;
}

// Host: localhost:8080
// remove the :8080 and return the localhost which is servername
std::string Router::stripPort(const std::string& hostHeader) const
{
    size_t colonPos = hostHeader.find(':');

    if(colonPos != std::string::npos)  
        return hostHeader.substr(0, colonPos);
    return hostHeader;
}

bool Router::isMethodAllowed(const LocationConfig& loc, const std::string& method) const
{
    if(loc.allowedMethods.empty())
        return true;

    for(size_t i = 0; i < loc.allowedMethods.size(); ++i)
    {
        if(loc.allowedMethods[i] == method)
            return true;
    }
    return false;
}

