#ifndef SERVER_HPP
#define SERVER_HPP

#include "Client.hpp"
#include "../config/ServerConfig.hpp"
#include "../config/Router.hpp"
#include "../session/SessionHandler.hpp"
#include <sys/types.h>
#include <sys/socket.h>
#include <iostream>
#include <unistd.h>
#include <cstdio>
#include <netinet/in.h>
#include <netdb.h>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <vector>
#include <cstddef>
#include <map>
#include <string>
#include <cerrno>
#include <algorithm>
#include <csignal>


class CgiHandler;
class Client;

extern volatile sig_atomic_t g_running;

class Server
{
    private:

        std::vector<int> _listenFds;
        std::vector<struct pollfd> _fds;
        std::map<int, Client> _clients;

        // CGI pipe descriptors and their directions.
        std::map<int, int> _cgiToClientFd;
        // CGI children that still need to be reaped.
        std::vector<pid_t> _pendingReap;

        void acceptClient(int listenFd);
        bool readClient(size_t index);
        void removeClient(size_t index);
        bool writeClient(size_t index);
        bool queueResponse(size_t index, const std::string& response);

        void checkPendingCgi();
        void reapKilledChildren();
        void checkTimeouts();
        void handleEvents();

        const ServerConfig& getClientServer(const Client& client) const;
        void routeRequest(size_t index, Client& client);
        void queueError(size_t index, Client& client, int statusCode, const std::string& extraHeaders = "");
        std::string buildErrorResponse(int statusCode, const ServerConfig& server,
                                       const std::string& extraHeaders = "") const;

        void removePollFd(int fd);
        void enableClientPollout(int clientFd);

        bool isListeninSocket(int fd) const;
        bool startCgiForClient(int clientFd, const std::string& scriptPath,
                                             const std::string& interpreterPath,
                                             const std::vector<std::string>& envVars,
                                             const std::string& requestBody);

        void registerCgiPipe(int pipeFd, int clientFd, short events);

        void cleanupClientCgi(Client& client, bool terminate);
        
        bool HandleCgiPipeEvent(size_t index);
        bool HandleClientEvent(size_t index);
    
        std::vector<ServerConfig> _configs; // to store the all parsed server blocks
        Router _router;
        SessionHandler _sessionHandler;
        std::map<int, std::pair<std::string, int> > _listenFdToAddress; // listening socket fd -> host and port
        std::string buildHttpResponse(int statusCode, const std::string& body,
                                      const std::string& contentType = "text/plain",
                                      const std::string& extraHeaders = "") const;
        void handleSignal(int sig);
    public:
        Server();
        ~Server();

        bool setupListeninSocket(const std::string& host, int port);
        void run();

        bool initServers(const std::vector<ServerConfig>& configs);
};

#endif