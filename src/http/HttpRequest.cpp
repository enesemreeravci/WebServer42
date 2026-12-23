#include "HttpRequest.hpp"

// we dont need to initilaze string or map
// both types have default constructors that automatically create empty objects
HttpRequest::HttpRequest(unsigned int instance)
    : HttpMessage(instance)
    {}

HttpRequest::~HttpRequest(){}

const std::string& HttpRequest::getMethod() const { return _method; }
const HttpRequestTarget& HttpRequest::getTarget() const { return _target; }
const std::string& HttpRequest::getVersion() const { return _version; }
const RouteResult& HttpRequest::getRoute() const { return _route; }

void HttpRequest::setMethod(const std::string& method)
{
        _method = method;
}

void HttpRequest::setTarget(std::map<std::string, std::string>& parsed_target){
    std::string scheme = parsed_target["scheme"];
    std::string host = parsed_target["host"];
    std::string port = parsed_target["port"];
    std::string path = parsed_target["path"];
    std::string query = parsed_target["query"];
    std::string target = parsed_target["target"];

    _target.setScheme(scheme);
    _target.setHost(host);
    _target.setPort(port);
    _target.setPath(path);
    _target.setQuery(query);
    _target.setTarget(target);
}

void HttpRequest::setVersion(const std::string& version)
{
    _version = version;
}

void HttpRequest::setRoute(const RouteResult& route){
    _route = route;
}

void HttpRequest::setStartLine(){
	_start_line = _method + " " + _target.getTarget() + " " + _version;
}

std::ostream& operator<<(std::ostream& os, const HttpRequest& req){
    os << req.getStartLine() << '\n'
       << req.getHeaderStr();
    os << req.getBodyStr();
    os << '\n';
    return os;
}
