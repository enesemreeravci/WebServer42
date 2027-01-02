#include "../../include/network/Client.hpp"

Client::Client(int fd)
    : _cgi(NULL), _fd(fd), _serverPort(0), _bytesSent(0), _responseQueued(false),
      _requestComplete(false), _draining(false), _lastActivity(std::time(NULL)),
      _parser(), _request(static_cast<unsigned int>(fd)) {}

Client::~Client()
{

}

int Client::getClientFd() const { return _fd; }

CgiHandler* Client::getCgi() const
{
    return _cgi;
}

void Client::setCgi(CgiHandler* cgi)
{
    _cgi = cgi;
}

const std::string& Client::getOutputBuffer() const { return _outputBuffer; }

size_t Client::getBytesSent() const { return _bytesSent; }

bool Client::isResponseQueued() const { return _responseQueued; }

void Client::markResponseQueued() 
{
    _responseQueued = true;
}

bool Client::hasPendingOutput() const 
{
    // if the buffer contains more btes than we have already sent
    // means there is still data waiting
    if(_outputBuffer.size() > getBytesSent())
    {
        return true;
    }
    return false;
}

const std::string& Client::getInputBuffer() const { return _inputBuffer; }

// we append data because TCP may deliver one HTTP request thorugh multiple recv() class
void Client::appendInput(const char *data, size_t length)
{
    _inputBuffer.append(data, length);
}

// stores a new response and resets the number of bytes already sent
void Client::setOutput(const std::string &response)
{
    _outputBuffer = response;
    _bytesSent = 0;
}

// updates sending progress after bytes have been succesfully transmitted
void Client::advanceSent(size_t bytes)
{
    _bytesSent += bytes;
}

std::string& Client::getMutableInputBuffer() { return _inputBuffer; }
HttpParser& Client::getParser() { return _parser; }
HttpRequest& Client::getRequest() {return _request; }
const HttpRequest& Client::getRequest() const {return _request; }

void Client::markRequestComplete() { _requestComplete = true; }
bool Client::isRequestComplete() const { return _requestComplete; }

void Client::startDraining()
{
    _draining = true;
    touch(); // the drain time starts now
}

bool Client::isDraining() const { return _draining; }

void Client::touch() { _lastActivity = std::time(NULL); }

bool Client::isIdle(int seconds) const
{
    return (std::time(NULL) - _lastActivity) >= seconds;
}

bool Client::hasPartialRequest() const
{
    return !_requestComplete && (!_inputBuffer.empty() || !_request.getMethod().empty());
}

void Client::setListenAddress(const std::string& host, int port)
{
    _serverHost = host;
    _serverPort = port;
}

void Client::setBodyLimit(size_t limit)
{
    _parser = HttpParser(8162, 8162, limit, limit);
}

const std::string& Client::getServerHost() const { return _serverHost; }

int Client::getServerPort() const { return _serverPort; }