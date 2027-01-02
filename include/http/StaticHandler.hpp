#ifndef STATIC_HANDLER_HPP
#define STATIC_HANDLER_HPP

#include <string>
#include "HttpRequest.hpp"
#include "../config/Router.hpp"

struct StaticResult
{
    int statusCode; // 400 and above: the server builds the error page, body is not used
    std::string body;
    std::string contentType;
    std::string extraHeaders;

    StaticResult(int code = 200);
};

// Serves files from the disk
//   GET    -> file, directory listing (autoindex on) or redirect to "directory/"
//   POST   -> saves the body in upload_store
//   DELETE -> removes a file
namespace StaticHandler
{
    StaticResult handle(const HttpRequest& request, const RouteResult& route);
}

#endif
