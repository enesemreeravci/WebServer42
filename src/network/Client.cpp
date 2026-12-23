#include "../../include/network/Client.hpp"

Client::Client(int fd, const std::vector<ServerConfig>& configs)
    : _cgi(NULL)
    , _fd(fd)
    , _serverPort(0)
    , _bytesSent(0)
    , _responseQueued(false)
    , _configs(configs)
    , _parser(HttpParser(configs, 0))
    , _request(static_cast<unsigned int>(fd))
{}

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

void Client::reset()
{
    _inputBuffer.clear();
    _outputBuffer.clear();
    _bytesSent = 0;
    _responseQueued = false;
    _parser = HttpParser(_configs, _serverPort);
    _request = HttpRequest(static_cast<unsigned int>(_fd));
}

void Client::setServerPort(int port)
{
    _serverPort = port;
}

void Client::setParser(){
    _parser = HttpParser(_configs, _serverPort);
}
int Client::getServerPort() const { return _serverPort; }