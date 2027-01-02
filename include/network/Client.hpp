#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <string>
#include <cstddef>
#include <ctime>
#include "../http/HttpParser.hpp"
#include "../http/HttpRequest.hpp"


class CgiHandler;

class Client
{
    private:
        CgiHandler* _cgi;
        int _fd; // connected socket descriptor
        std::string _serverHost; // listen address the client connected to
        int _serverPort;
        std::string _inputBuffer; // stores recevied request bytes
        std::string _outputBuffer; // stores  response bytes waiting to be sent
        size_t _bytesSent; // tracks how much of the response has been transmitted
        bool _responseQueued;
        bool _requestComplete; // false = error response sent before the whole request was read
        bool _draining; // response sent, ignoring the rest of the request
        time_t _lastActivity;

        HttpParser  _parser;
        HttpRequest _request;       
    
    public:
        Client(int fd);
        ~Client();
        void appendInput(const char *data, size_t length);
        void setOutput(const std::string& response);
        void advanceSent(size_t bytes);

        int getClientFd() const;
        CgiHandler* getCgi() const;
        void setCgi(CgiHandler* cgi);
        const std::string& getOutputBuffer() const;
        size_t getBytesSent() const;
        bool hasPendingOutput() const;
        const std::string& getInputBuffer() const;
        bool isResponseQueued() const;
        void markResponseQueued();

        void markRequestComplete();
        bool isRequestComplete() const;
        void startDraining();
        bool isDraining() const;
        void touch(); // something was received or sent
        bool isIdle(int seconds) const;
        bool hasPartialRequest() const;

        void setListenAddress(const std::string& host, int port);
        void setBodyLimit(size_t limit);
        const std::string& getServerHost() const;
        int getServerPort() const;

        std::string&        getMutableInputBuffer();
        HttpParser&         getParser();
        HttpRequest&        getRequest();
        const HttpRequest&  getRequest() const;
};

#endif