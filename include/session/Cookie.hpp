#ifndef COOKIE_HPP
#define COOKIE_HPP

#include <string>
#include <map>
#include "../http/HttpRequest.hpp"

// Reading the "Cookie:" request header and building "Set-Cookie:" response headers
namespace Cookie
{
    typedef std::map<std::string, std::string> cookies_t;

    // "Cookie: a=1; b=2" -> { a: "1", b: "2" }
    cookies_t parse(const HttpRequest& request);

    // Returns a complete header line ending with \r\n.
    // maxAge is in seconds, 0 tells the browser to delete the cookie
    std::string build(const std::string& name, const std::string& value, int maxAge);
}

#endif
