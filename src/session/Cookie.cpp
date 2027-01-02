#include "../../include/session/Cookie.hpp"
#include "../../include/utils/Utils.hpp"

static std::string trim(const std::string& str)
{
    size_t start = str.find_first_not_of(" \t");
    if(start == std::string::npos)
        return "";
    size_t end = str.find_last_not_of(" \t");
    return str.substr(start, end - start + 1);
}

// "a=1; b=2" -> adds a and b to the map
static void parseLine(const std::string& line, Cookie::cookies_t& cookies)
{
    size_t start = 0;

    while(start < line.size())
    {
        size_t end = line.find(';', start);
        if(end == std::string::npos)
            end = line.size();

        std::string pair = line.substr(start, end - start);
        size_t equal = pair.find('=');
        if(equal != std::string::npos)
        {
            std::string name = trim(pair.substr(0, equal));
            // insert() keeps the first value if the same name is sent twice
            if(!name.empty())
                cookies.insert(std::make_pair(name, trim(pair.substr(equal + 1))));
        }
        start = end + 1;
    }
}

Cookie::cookies_t Cookie::parse(const HttpRequest& request)
{
    cookies_t cookies;
    const header_t& headers = request.getHeader();

    // the parser stores header names in lowercase
    header_t::const_iterator it = headers.find("cookie");
    if(it == headers.end())
        return cookies;

    std::list<std::string>::const_iterator line;
    for(line = it->second.begin(); line != it->second.end(); ++line)
        parseLine(*line, cookies);
    return cookies;
}

std::string Cookie::build(const std::string& name, const std::string& value, int maxAge)
{
    // HttpOnly: JavaScript can not read the cookie
    // SameSite=Lax: other websites can not send it with their POST requests
    return "Set-Cookie: " + name + "=" + value
         + "; Path=/; Max-Age=" + Utils::toString(maxAge)
         + "; HttpOnly; SameSite=Lax\r\n";
}
