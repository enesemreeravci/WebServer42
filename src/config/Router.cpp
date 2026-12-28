#include "Router.hpp"
#include "HttpExceptions.hpp"


Router::Router() {}

Router::~Router() {}

RouteResult::RouteResult(const RouteResult& other)
    : server(other.server)
    , location(NULL)
    , fallbackLocation(other.fallbackLocation)
    , statusCode(other.statusCode)
    , isCgi(other.isCgi)
    , resolvedPath(other.resolvedPath)
{
    location = (other.location == &other.fallbackLocation)
        ? &fallbackLocation
        : other.location;
}

RouteResult& RouteResult::operator=(const RouteResult& other)
{
    if (this != &other)
    {
        const bool usesFallback = other.location == &other.fallbackLocation;
        server = other.server;
        fallbackLocation = other.fallbackLocation;
        statusCode = other.statusCode;
        isCgi = other.isCgi;
        resolvedPath = other.resolvedPath;
        location = usesFallback ? &fallbackLocation : other.location;
    }
    return *this;
}

// /cgi/bin/test.py?user=enes
// so we just need to extract the path till '?'
/*std::string Router::extractPath(const std::string& target) const
{
    size_t questionMarkPos = target.find('?');

    if(questionMarkPos != std::string::npos)
        return target.substr(0, questionMarkPos);
    return target;
}*/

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

// ex : path = /cgi-bin/test.py
// make sure path ending with .py
bool Router::hasCgiExtension(const std::string& path, const std::string& ext) const
{
    if(ext.empty() || path.size() < ext.size())
        return false;
    if(path.substr(path.size() - ext.size()) == ext)
        return true;
    return false;
}


// loc.root = "./www" 
// cleanPath = "/cgi-bin/test.py"

// put them together and return -> "./www/cgi-bin/test.py"
std::string Router::buildFilePath(const LocationConfig& loc, const std::string& cleanPath) const
{
    std::string root = loc.root;

    if(!root.empty() && root[root.size() - 1] == '/')
    {
        root.erase(root.size() - 1); // delete the last slash
    }
    if(cleanPath.empty() || cleanPath[0] != '/')
        return root + "/" + cleanPath;
    return root + cleanPath;
}



// port = 8080, hostHeader = "site1.com:8080" -> host = "site1.com"
// Filter configs by port, match host against serverNames (fallback to first server on that port
const ServerConfig& Router::matchServer(const std::vector<ServerConfig>& configs, int port, const std::string& hostHeader) const
{
    std::string host = stripPort(hostHeader); // site1.com:8080 -> site1.com

    const ServerConfig* defaultServer = NULL;

    for(size_t i =0 ; i < configs.size(); ++i)
    {
        if(configs[i].port != port)
            continue;
        if(defaultServer == NULL)
            defaultServer = &configs[i];
        if(!host.empty())
        {
            for(size_t j = 0 ; j < configs[i].serverNames.size(); ++j)
            {
                if(configs[i].serverNames[j] == host)
                    return configs[i];
            }
        }
    }
    if(defaultServer != NULL)
        return *defaultServer;
    return configs[0];
}

// locations: ["/", "/cgi-bin"], cleanPath = "/cgi-bin/test.py"
// Longest prefix match with boundary check -> returns "/cgi-bin" (or NULL if no match)
const LocationConfig* Router::matchLocation(const ServerConfig& server, const std::string& cleanPath) const
{
    const LocationConfig* bestMatch = NULL;
    size_t bestLen = 0;

    for(size_t i =0 ; i < server.locations.size(); ++i)
    {
        const std::string& locPath = server.locations[i].path;

        if(locPath.empty()) 
            continue;
        if(((cleanPath.size() >= locPath.size()) &&
            (cleanPath.substr(0, locPath.size()) == locPath)
         && (locPath == "/" || cleanPath.size() == locPath.size() || cleanPath[locPath.size()] == '/')))
        {
            if(locPath.size() > bestLen)
            {
                bestLen = locPath.size();
                bestMatch = &server.locations[i];
            }
        }
    }
    return bestMatch;   
}

void Router::setFallbackLocation(RouteResult& result, const HttpRequest& request) const{
    const HttpRequestTarget& reqTarget = request.getTarget();
    std::string cleanPath = reqTarget.getPath();
    const ServerConfig& server = *result.server;

    if (cleanPath.empty())
        cleanPath = reqTarget.getPath();
    const LocationConfig* matchedLoc = matchLocation(server, cleanPath);
    if (matchedLoc != NULL)
        result.fallbackLocation = *matchedLoc;
    if (result.fallbackLocation.root.empty())
        result.fallbackLocation.root = server.root;
    if (result.fallbackLocation.index.empty())
        result.fallbackLocation.index = server.index;
}

//path before resolve needs normalization and percent decoding (done)
//What is fallback (read)
//Map error pages to responses from server config
//Check 
bool Router::resolve(const std::vector<ServerConfig>& configs, int port, HttpRequest& request)
{
    RouteResult result;
    // map these status codes (301, 302, 405, 413) to HttpResponse's status type.

    const header_t& headers = request.getHeader();
    std::string hostHeader = "";

    header_t::const_iterator it = headers.find("host");

    if(it != headers.end() && !it->second.empty())
        hostHeader = it->second.front();

    const ServerConfig& server = matchServer(configs, port, hostHeader);
    result.server = &server;
    setFallbackLocation(result, request);
    const LocationConfig* loc = &result.fallbackLocation;
    result.location = loc;
    
    if(loc->redirectCode != 0){
        result.statusCode = loc->redirectCode;
        request.setRoute(result);
        return true;
    }
    if(!isMethodAllowed(*loc, request.getMethod())){
        throw(MethodNotAllowedException(server));
    }

    std::string targetPath = request.getTarget().getPath();
    if (!targetPath.empty() && targetPath[targetPath.size() - 1] == '/' && !loc->index.empty())
        targetPath += loc->index;

    result.resolvedPath = buildFilePath(*loc, targetPath);
    result.isCgi = hasCgiExtension(targetPath, loc->cgiExt);
    request.setRoute(result);
    return true;
}