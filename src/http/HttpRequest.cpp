#include "HttpRequest.hpp"

// we dont need to initilaze string or map
// both types have default constructors that automatically create empty objects
HttpRequest::HttpRequest(unsigned int instance)
    : HttpMessage(instance)
    {}

HttpRequest::~HttpRequest(){}

const std::string& HttpRequest::getMethod() const { return _method; }
const std::string& HttpRequest::getTarget() const { return _target; }
const std::string& HttpRequest::getVersion() const { return _version; }

void HttpRequest::setMethod(const std::string& method)
{
        _method = method;
}

void HttpRequest::setTarget(const std::string& target)
{
    _target = target;
}

void HttpRequest::setVersion(const std::string& version)
{
    _version = version;
}

void HttpRequest::setStartLine(){
	_start_line = _method + " " + _target + " " + _version;
}

std::ostream& operator<<(std::ostream& os, const HttpRequest& req){
    os << req.getStartLine() << '\n'
       << req.getHeaderStr()
       << req.getBody() << '\n';
    return os;
}
