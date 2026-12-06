#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <string>
#include <cstddef>


class CgiHandler;

class Client
{
    private:
        CgiHandler* _cgi;
        int _fd; // connected socket descriptor
        int _serverPort;
        std::string _inputBuffer; // stores recevied request bytes
        std::string _outputBuffer; // stores  response bytes waiting to be sent
        size_t _bytesSent; // tracks how much of the response has been transmitted
        bool _responseQueued;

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
        void reset();

        void setServerPort(int port);
        int getServerPort() const;
};

#endif