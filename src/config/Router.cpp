#include "../../include/config/Router.hpp"
#include "../../include/utils/Utils.hpp"
#include <cstdlib>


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


// "/uploads" location, "/uploads/a.txt" -> "/a.txt"
std::string Router::stripLocation(const LocationConfig& loc, const std::string& cleanPath) const
{
    if(loc.path.empty() || loc.path == "/")
        return cleanPath;
    size_t len = loc.path.size();
    if(loc.path[len - 1] == '/')
        --len; // keep the '/' at the beginning of the result
    return cleanPath.substr(len);
}

// Decodes %XX and resolves "." and "..". This must be done before choosing the location,
// otherwise "/uploads/../index.html" would use the rules of /uploads for another directory.
// Returns false if the path is not valid or goes above the root
bool Router::cleanUrlPath(const std::string& path, std::string& cleanPath) const
{
    std::string decoded;
    for(size_t i = 0; i < path.size(); ++i)
    {
        if(path[i] == '%' && i + 2 < path.size())
        {
            char c = static_cast<char>(std::strtol(path.substr(i + 1, 2).c_str(), NULL, 16));
            if(c == '\0')
                return false; // would cut the file name in C functions
            decoded += c;
            i += 2;
        }
        else
            decoded += path[i];
    }

    std::vector<std::string> parts;
    bool isDir = true; // ends with '/', "." or ".."
    size_t start = 0;
    while(start < decoded.size())
    {
        size_t end = decoded.find('/', start);
        bool last = (end == std::string::npos);
        if(last)
            end = decoded.size();
        std::string part = decoded.substr(start, end - start);

        isDir = !last || part == "." || part == "..";
        if(part == "..")
        {
            if(parts.empty())
                return false;
            parts.pop_back();
        }
        else if(!part.empty() && part != ".")
            parts.push_back(part);
        start = end + 1;
    }

    cleanPath = "";
    for(size_t i = 0; i < parts.size(); ++i)
        cleanPath += "/" + parts[i];
    if(isDir)
        cleanPath += "/";
    return true;
}


// loc.root = "./www" 
// cleanPath = "/cgi-bin/test.py"

// put them together and return -> "./www/cgi-bin/test.py"
std::string Router::buildFilePath(const LocationConfig& loc, const std::string& cleanPath) const
{
    std::string root = loc.root;
    // location /kapouet { root /tmp/www; } : /kapouet/pouic -> /tmp/www/pouic
    std::string path = loc.ownRoot ? stripLocation(loc, cleanPath) : cleanPath;

    if(!root.empty() && root[root.size() - 1] == '/')
    {
        root.erase(root.size() - 1); // delete the last slash
    }
    if(path.empty() || path[0] != '/')
        return root + "/" + path;
    return root + path;
}



// port = 8080, hostHeader = "site1.com:8080" -> host = "site1.com"
// Filter configs by port, match host against serverNames (fallback to first server on that port
const ServerConfig& Router::matchServer(const std::vector<ServerConfig>& configs, const std::string& listenHost,
                                        int port, const HttpRequest& request) const
{
    std::string host;
    const header_t& headers = request.getHeader();
    header_t::const_iterator it = headers.find("host"); // the parser stores names in lowercase
    if(it != headers.end() && !it->second.empty())
        host = stripPort(it->second.front()); // site1.com:8080 -> site1.com

    const ServerConfig* defaultServer = NULL;

    for(size_t i =0 ; i < configs.size(); ++i)
    {
        if(configs[i].port != port || configs[i].host != listenHost)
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


RouteResult Router::resolve(const ServerConfig& server, const HttpRequest& request) const
{
    RouteResult result;
    result.server = &server;

    std::string cleanPath;
    if(!cleanUrlPath(request.getTarget().getPath(), cleanPath))
    {
        result.statusCode = 400;
        return result;
    }
    const LocationConfig* matchedLoc = matchLocation(server, cleanPath);
    if (matchedLoc != NULL)
        result.fallbackLocation = *matchedLoc;
    if (result.fallbackLocation.root.empty())
        result.fallbackLocation.root = server.root;
    if (result.fallbackLocation.index.empty())
        result.fallbackLocation.index = server.index;

    const LocationConfig* loc = &result.fallbackLocation;
    result.location = loc;
    
    if(loc->redirectCode != 0)
    {
        result.statusCode = loc->redirectCode;
        return result;
    }
    if(!isMethodAllowed(*loc, request.getMethod()))
    {
        result.statusCode = 405;
        return result;
    }
    if(request.getBodyStr().size() > server.clientMaxBodySize)
    {
        result.statusCode = 413; 
        return result;
    }

    std::string targetPath = cleanPath;
    // for a directory use the index file, if there is one
    if(targetPath[targetPath.size() - 1] == '/' && !loc->index.empty()
        && request.getMethod() == "GET"
        && Utils::isRegularFile(buildFilePath(*loc, targetPath + loc->index)))
        targetPath += loc->index;

    result.relativePath = stripLocation(*loc, cleanPath);
    result.resolvedPath = buildFilePath(*loc, targetPath);
    for(size_t i = 0; i < loc->cgiExt.size(); ++i)
    {
        if(hasCgiExtension(targetPath, loc->cgiExt[i]))
        {
            result.isCgi = true;
            if(i < loc->cgiPass.size())
                result.cgiInterpreter = loc->cgiPass[i];
            break;
        }
    }
    return result;
}