#include "../../include/http/StaticHandler.hpp"
#include "../../include/utils/Utils.hpp"
#include <dirent.h>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <vector>

StaticResult::StaticResult(int code)
    : statusCode(code), body(""), contentType("text/plain"), extraHeaders("") {}

static std::string getContentType(const std::string& path)
{
    static const char* const types[][2] = {
        {".html", "text/html"}, {".htm", "text/html"}, {".css", "text/css"},
        {".js", "text/javascript"}, {".json", "application/json"}, {".txt", "text/plain"},
        {".xml", "application/xml"}, {".png", "image/png"}, {".jpg", "image/jpeg"},
        {".jpeg", "image/jpeg"}, {".gif", "image/gif"}, {".svg", "image/svg+xml"},
        {".webp", "image/webp"}, {".ico", "image/x-icon"}, {".pdf", "application/pdf"},
        {".mp3", "audio/mpeg"}, {".mp4", "video/mp4"}, {".woff", "font/woff"},
        {".woff2", "font/woff2"}, {".zip", "application/zip"}
    };
    std::string name = Utils::extractFilename(path);
    size_t dot = name.rfind('.');

    if(dot != std::string::npos)
    {
        std::string ext = name.substr(dot);
        for(size_t i = 0; i < ext.size(); ++i)
            ext[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(ext[i])));
        for(size_t i = 0; i < sizeof(types) / sizeof(types[0]); ++i)
        {
            if(ext == types[i][0])
                return types[i][1];
        }
    }
    return "application/octet-stream"; // unknown, the browser downloads it
}

// a file name must not be able to add its own HTML tags to the listing
static std::string escapeHtml(const std::string& text)
{
    std::string out;
    for(size_t i = 0; i < text.size(); ++i)
    {
        if(text[i] == '&') out += "&amp;";
        else if(text[i] == '<') out += "&lt;";
        else if(text[i] == '>') out += "&gt;";
        else if(text[i] == '"') out += "&quot;";
        else out += text[i];
    }
    return out;
}

// "my file.txt" -> "my%20file.txt"
static std::string encodeUrl(const std::string& text)
{
    const char* hex = "0123456789ABCDEF";
    std::string out;
    for(size_t i = 0; i < text.size(); ++i)
    {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if(std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~')
            out += text[i];
        else
        {
            out += '%';
            out += hex[c / 16];
            out += hex[c % 16];
        }
    }
    return out;
}

static StaticResult listDirectory(const std::string& dirPath, const std::string& urlPath)
{
    DIR* dir = opendir(dirPath.c_str());
    if(dir == NULL)
        return StaticResult(403);

    std::vector<std::string> names;
    struct dirent* entry;
    while((entry = readdir(dir)) != NULL)
    {
        std::string name = entry->d_name;
        if(name == ".")
            continue;
        if(Utils::isDirectory(dirPath + "/" + name))
            name += "/";
        names.push_back(name);
    }
    closedir(dir);
    std::sort(names.begin(), names.end());

    std::string title = "Index of " + escapeHtml(urlPath);
    StaticResult result;
    result.contentType = "text/html";
    result.body = "<!DOCTYPE html>\n<html><head><meta charset=\"UTF-8\"><title>" + title
                + "</title></head>\n<body><h1>" + title + "</h1><ul>\n";
    for(size_t i = 0; i < names.size(); ++i)
    {
        std::string link = names[i];
        bool isDir = link[link.size() - 1] == '/';
        if(isDir)
            link.erase(link.size() - 1);
        link = encodeUrl(link) + (isDir ? "/" : "");
        result.body += "<li><a href=\"" + link + "\">" + escapeHtml(names[i]) + "</a></li>\n";
    }
    result.body += "</ul></body></html>\n";
    return result;
}

static StaticResult getFile(const HttpRequest& request, const RouteResult& route)
{
    const std::string& path = route.resolvedPath;

    if(Utils::isDirectory(path))
    {
        const std::string& urlPath = request.getTarget().getPath();

        // without the last '/' the relative links of the page would be wrong
        if(urlPath.empty() || urlPath[urlPath.size() - 1] != '/')
        {
            const std::string& query = request.getTarget().getQuery();
            StaticResult redirect(301);
            redirect.extraHeaders = "Location: " + urlPath + "/"
                                  + (query.empty() ? "" : "?" + query) + "\r\n";
            return redirect;
        }
        if(route.location->autoindex)
            return listDirectory(path, urlPath);
        return StaticResult(403);
    }

    struct stat st;
    if(stat(path.c_str(), &st) != 0)
        return StaticResult(404);

    StaticResult result;
    if(!Utils::readFile(path, result.body))
        return StaticResult(403);
    result.contentType = getContentType(path);
    return result;
}

static StaticResult uploadFile(const HttpRequest& request, const RouteResult& route)
{
    const std::string& store = route.location->uploadStore;
    if(store.empty())
        return StaticResult(403); // uploading is not authorized in this location

    const std::string& name = route.relativePath; // starts with '/'
    if(name.size() < 2 || name[name.size() - 1] == '/')
        return StaticResult(400); // no file name

    std::string path = store + name;
    struct stat st;
    bool exists = (stat(path.c_str(), &st) == 0);
    if(exists && !S_ISREG(st.st_mode))
        return StaticResult(403);
    if(!Utils::isDirectory(Utils::extractDirectory(path)))
        return StaticResult(404);

    std::ofstream file(path.c_str(), std::ios::out | std::ios::binary);
    if(!file.is_open())
        return StaticResult(403);

    std::string body = request.getBodyStr();
    file.write(body.data(), static_cast<std::streamsize>(body.size()));
    file.close();
    if(file.fail()) // for example the disk is full
        return StaticResult(500);

    StaticResult result(exists ? 200 : 201);
    result.body = exists ? "File replaced\n" : "File created\n";
    return result;
}

static StaticResult deleteFile(const RouteResult& route)
{
    struct stat st;
    if(stat(route.resolvedPath.c_str(), &st) != 0)
        return StaticResult(404);
    if(!S_ISREG(st.st_mode) || std::remove(route.resolvedPath.c_str()) != 0)
        return StaticResult(403);
    return StaticResult(204);
}

StaticResult StaticHandler::handle(const HttpRequest& request, const RouteResult& route)
{
    if(request.getMethod() == "GET")
        return getFile(request, route);
    if(request.getMethod() == "POST")
        return uploadFile(request, route);
    if(request.getMethod() == "DELETE")
        return deleteFile(route);
    return StaticResult(405);
}
