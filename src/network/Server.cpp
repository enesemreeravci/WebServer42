#include "../../include/network/Server.hpp"
#include "../../include/cgi/CgiHandler.hpp"
#include "../../include/utils/Utils.hpp"
#include "HttpExceptions.hpp"

volatile sig_atomic_t g_running = 1;

Server::Server() {}
Server::~Server() 
{
    
    // clean up all cgi process
    std::map<int, Client>::iterator it;
    for(it = _clients.begin(); it != _clients.end(); ++it)
    {
        cleanupClientCgi(it->second, true);
    }
    _clients.clear();

    // clean up remaining fds
    for(size_t i = 0; i < _fds.size(); i++)
    {
        close(_fds[i].fd);
    }
    _fds.clear();
    _listenFds.clear();
    _listenFdToPort.clear();
}


bool Server::setupListeninSocket(int port)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1)
        return false;

    int opt = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1)
    {
        close(fd);
        return false;
    }

    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY); //or INADDR_LOOPBACK

    if (bind(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0 ||
        listen(fd, SOMAXCONN) < 0 ||
        (!Utils::setNonBlocking(fd)))
    {
        close(fd);
        return false;
    }

    _listenFds.push_back(fd);
    _listenFdToPort[fd] = port;

    struct pollfd pfd;
    pfd.fd = fd;
    pfd.events = POLLIN;
    pfd.revents = 0;
    _fds.push_back(pfd);
    return true;
}


bool Server::isListeninSocket(int fd) const
{
    for(size_t i = 0; i < _listenFds.size(); i++)
    {
        if(_listenFds[i] == fd)
            return true;
    }
    return false;
}

// handle incoming connections
void Server::acceptClient(int listenFd)
{
    int client_fd = accept(listenFd, NULL, NULL);
    if (client_fd == -1)
    {
        perror("Accept");
        return;
    }

    if (!Utils::setNonBlocking(client_fd))
    {
        close(client_fd);
        return;
    }

    Client client_obj(client_fd, _configs);
    client_obj.setServerPort(_listenFdToPort[listenFd]);
    client_obj.setParser();
    if (!_clients.insert(std::make_pair(client_fd, client_obj)).second)
    {
        close(client_fd);
        return;
    }

    pollfd client_pfd;
    client_pfd.fd = client_fd;
    client_pfd.events = POLLIN;
    client_pfd.revents = 0;
    _fds.push_back(client_pfd);

    std::cout << "New client has successfully connected, FD is: " << client_fd << std::endl;
}

static std::string getReasonPhrase(int code)
{
    switch (code)
    {
        case 200: return "OK";
        case 201: return "Created";
        case 204: return "No Content";
        case 301: return "Moved Permanently";
        case 302: return "Found";
        case 400: return "Bad Request";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 413: return "Payload Too Large";
        case 500: return "Internal Server Error";
        case 501: return "Not Implemented";
        default:  return "OK";
    }
}

std::string Server::buildHttpResponse(int statusCode, const std::string& body,
                                      const std::string& contentType,
                                      const std::string& extraHeaders) const
{
    std::ostringstream oss;
    oss << "HTTP/1.1 " << statusCode << " " << getReasonPhrase(statusCode) << "\r\n";
    if (!contentType.empty())
        oss << "Content-Type: " << contentType << "\r\n";
    oss << "Content-Length: " << body.size() << "\r\n";
    if (!extraHeaders.empty())
        oss << extraHeaders;
    oss << "Connection: close\r\n\r\n";
    oss << body;
    return oss.str();
}

std::string Server::handleStaticRequest(const HttpRequest& request, const int& port) const
{
    const std::string&  method = request.getMethod();
    const RouteResult&  route = request.getRoute();
    const ServerConfig& config = _router.matchServer(_configs, port, "");

    if (method == "GET")
    {
        std::cout << "\nGET received\n";
        struct stat st;
        if (stat(route.resolvedPath.c_str(), &st) != 0 || S_ISDIR(st.st_mode))
            throw (NotFoundException(config));
        std::ifstream file(route.resolvedPath.c_str(), std::ios::in | std::ios::binary);
        if (!file.is_open())
            throw (NotFoundException(config));
        HttpResponse res = HttpResponse(config, request, 200);
        return res.generateFormatedResponse();
    }
    else if (method == "POST")
    {
        std::ofstream file(route.resolvedPath.c_str(), std::ios::out | std::ios::binary);
        if (!file.is_open())
            throw InternalServerErrorException(config);
        std::string body = request.getBodyStr();
        file.write(body.c_str(), body.size());
        HttpResponse res = HttpResponse(config, request, 201);
        return res.generateFormatedResponse();
    }
    else if (method == "DELETE")
    {
        if (std::remove(route.resolvedPath.c_str()) != 0)
            throw (NotFoundException(config));
        HttpResponse res = HttpResponse(config, request, 204);
        return res.generateFormatedResponse();
    }
    throw(MethodNotAllowedException(config));
}

//handle existing clients   
bool Server::readClient(size_t index)
{
    char buffer[1024];
    int client_fd = _fds[index].fd; // gets the client's fd from _fds
    std::map<int, Client>::iterator it; 

    it = _clients.find(client_fd); // it points to the matching map entry if exists
    if(it == _clients.end()) // if it is not found return false
        return false;

    ssize_t bytesReceived = recv(_fds[index].fd, buffer, sizeof(buffer), 0);
    
    if (bytesReceived > 0)
    {
        Client& client = it->second;
        int     port = client.getServerPort();
        client.appendInput(buffer, bytesReceived);

        if (client.isResponseQueued() || client.getCgi() != NULL)
            return true;

        bool isComplete = false;
        try
        {
            HttpParser& parser = client.getParser();
            HttpRequest& request = client.getRequest();
            std::string& rawInput = client.getMutableInputBuffer();

            int emptyPasses = 0;
            while (!isComplete)
            {
                size_t beforeSize = rawInput.size();
                isComplete = parser.parseHttpMessage(rawInput, request);
                if (!isComplete && rawInput.size() == beforeSize)
                {
                    if(++emptyPasses >= 2)
                    break;
                } 
                else
                {
                    emptyPasses = 0;
                }
            }
        }
        catch (const HttpParser::parserException& e)
        {
            std::string errResp = buildHttpResponse(400, std::string("400 Bad Request: ") + e.what());
            if (queueResponse(index, errResp))
                client.markResponseQueued();
            return true;
        }

        if (!isComplete)
            return true;

        const HttpRequest& request = client.getRequest();
        const RouteResult route = request.getRoute();

        if (route.statusCode != 0)
        {
            const ServerConfig& config = _router.matchServer(_configs, port, "");
            HttpResponse res = HttpResponse(config, request, route.statusCode);
            
            if (route.statusCode == 301 && route.location){
                std::list<std::string> value;
                value.push_back(route.location->redirectUrl);
                std::cout << value.front() << '\n';
                res.replaceHeader("Location", value);
            }
            
            std::string resp = res.generateFormatedResponse();
            if (queueResponse(index, resp))
                client.markResponseQueued();
            return true;
        }

        if (route.isCgi)
        {
            std::string interpreter = (route.location) ? route.location->cgiPass : "";
            std::vector<std::string> envVars = CgiHandler::buildEnv(request, route);
            std::string reqBody = request.getBodyStr();

            if (!startCgiForClient(client_fd, route.resolvedPath, interpreter, envVars, reqBody))
            {
                std::string errResp = buildHttpResponse(500, "500 Internal Server Error");
                if (queueResponse(index, errResp))
                    client.markResponseQueued();
            }
            return true;
        }

        std::string staticResp;
        try{
            staticResp = handleStaticRequest(request, port);
        }
        catch(const NotFoundException& e){
            staticResp = e.getResponse().generateFormatedResponse();
        }
        catch(const InternalServerErrorException& e){
            staticResp = e.getResponse().generateFormatedResponse();
        }
        catch(const MethodNotAllowedException& e){
            staticResp = e.getResponse().generateFormatedResponse();
        }
        if (queueResponse(index, staticResp))
            client.markResponseQueued();
        return true;
    }
    else if(bytesReceived == 0)
    {
        std::cout << "Client disconnected, FD: " << _fds[index].fd << std::endl;
        return false;
    }
    else 
    {
        perror("Recv");
        return false;
    }
}

void Server::removeClient(size_t index)
{
    int client_fd = _fds[index].fd;
    std::cout << "Server closing client Fd: " << client_fd << std::endl;

    std::map<int, Client>::iterator it = _clients.find(client_fd);

    if(it != _clients.end())
    {
        cleanupClientCgi(it->second, true);
        _clients.erase(it);
    }
    removePollFd(client_fd);
    close(client_fd);
}

bool Server::queueResponse(size_t index, const std::string& response)
{
    int client_fd  = _fds[index].fd;

    std::map<int, Client>::iterator it;
    it = _clients.find(client_fd);
    if(it == _clients.end()) return false;

    Client& client = it->second;

    if(client.hasPendingOutput() == true)
        return false;

    if(response.empty())
        return false;
    client.setOutput(response);
    _fds[index].events |= POLLOUT; // enabling POLLOUT
    return true;
}

bool Server::writeClient(size_t index)
{
    int client_fd = _fds[index].fd;

    std::map<int, Client>::iterator it;
    
    it = _clients.find(client_fd);
    if(it == _clients.end())
        return false;

    Client& client = it->second;
    if(client.hasPendingOutput() == false)
        return true;
    const std::string& response = client.getOutputBuffer();
    size_t bytesSent = client.getBytesSent();

    size_t remainingBytes;
    remainingBytes = response.size() - bytesSent;

    ssize_t bytesWritten;                                                   //prevent sigpipe 
    bytesWritten = send(client_fd, response.c_str() + bytesSent, remainingBytes, MSG_NOSIGNAL);
    
    if(bytesWritten > 0)
    {
        client.advanceSent(bytesWritten);
        if(!client.hasPendingOutput()) // if it returns false. all response bytes have been sent
        {
            _fds[index].events &= ~POLLOUT; // if no bytes remain, events &= ~pollout stops monitoring this cleitn for write readiness
            client.reset();
            return true; // keep the connection open 
        }  
        return true;
    }
    else if (bytesWritten == 0)
    {
       // std::cout << "do nothing";
        return true;
    }
    else 
    {
        perror("send");
        return false;
    }
}

// add a cgi fd to both type and _fds
// so the event loop knows its type and can monitor it

void Server::registerCgiPipe(int pipeFd, int clientFd, short events)
{
    if(pipeFd == -1)
        return;

    struct pollfd pfd;
    pfd.fd = pipeFd;
    pfd.events = events;
    pfd.revents = 0;

    _fds.push_back(pfd);

    _cgiToClientFd[pipeFd] = clientFd;
}

void Server::enableClientPollout(int clientFd)
{
    for(size_t i = 0; i < _fds.size(); ++i)
    {
        if(_fds[i].fd == clientFd)
        {
            _fds[i].events |= POLLOUT;
            break;
        }
    }
}

void Server::checkPendingCgi()
{
    std::map<int, Client>::iterator it;
    
    for(it = _clients.begin(); it != _clients.end(); ++it)
    {
        int clientFd = it->first;
        Client& client = it->second;
        CgiHandler* cgi = client.getCgi();
        if(cgi == NULL)
            continue;
        
        if(cgi->isTimedOut(10)) // timeout check, 10 sec
        {
            cleanupClientCgi(client, true);

            std::string timeoutReap = 
                "HTTP/1.1 504 Gateway Timeout\r\n"
                "Content-Type: text/plain\r\n"
                "Content-Length: 19\r\n\r\n"
                "504 Gateway Timeout";

            client.setOutput(timeoutReap);
            client.markResponseQueued();
            enableClientPollout(clientFd);
            continue;
        }

        // if output pipe has closed, EOF
        if(cgi->getOutputFd() == -1)
        {
            ReapResult status = cgi->reapChild();
            if(status == REAP_FINISHED || status == REAP_ERROR)
            {
                std::string cgiOutput = cgi->getOutputBuffer(); // copy the ouput
                cleanupClientCgi(client, false); // clean and termiante it

                std::string response;
                if(status == REAP_ERROR)
                {
                    response =
                    "HTTP/1.1 502 Bad Gateway\r\n"
                    "Content-Type: text/plain\r\n"
                    "Content-Length: 15\r\n\r\n"
                    "502 Bad Gateway";
                }
                else
                {
                    response =  CgiHandler::formatResponse(cgiOutput);
                }
            
                client.setOutput(response);
                client.markResponseQueued();
                enableClientPollout(clientFd);
            }
        }
    }
}
void Server::removePollFd(int fd)
{
    _cgiToClientFd.erase(fd);
    for(size_t i = 0; i < _fds.size(); i++)
    {
        if(_fds[i].fd == fd)
        {
            _fds.erase(_fds.begin() + i);
            break;
        } 
    }
}

void Server::cleanupClientCgi(Client& client, bool terminate)
{
    CgiHandler* cgi = client.getCgi();

    if(cgi == NULL)
        return;

    if(cgi->getInputFd() != -1)
        removePollFd(cgi->getInputFd());
    if(cgi->getOutputFd() != -1)
        removePollFd(cgi->getOutputFd());

    if(terminate)
        cgi->terminateChild();
    delete cgi;
    client.setCgi(NULL);
    
}

bool Server::HandleCgiPipeEvent(size_t index, size_t& monitoredCount)
{
    int currentFd = _fds[index].fd;
    short revents = _fds[index].revents;

    int clientFd = _cgiToClientFd[currentFd];
    std::map<int, Client>::iterator clientIt = _clients.find(clientFd);
    CgiHandler* cgi = (clientIt != _clients.end()) ? clientIt->second.getCgi() : NULL;

    if (cgi == NULL)
    {
        removePollFd(currentFd);
        --monitoredCount;
        return true;
    }

    if ((revents & POLLOUT) && currentFd == cgi->getInputFd())
    {
        if (cgi->writeToStdin())
        {
            removePollFd(currentFd);
            --monitoredCount;
            return true;
        }
    }

    if ((revents & (POLLIN | POLLHUP | POLLERR)) && currentFd == cgi->getOutputFd())
    {
        if (cgi->readFromStdout())
        {
            removePollFd(currentFd);
            --monitoredCount;
            return true;
        }
    }

    return false;
}

bool Server::HandleClientEvent(size_t index, size_t& monitoredCount)
{
    short revents = _fds[index].revents;
    bool shouldRemoveClient = false;

    if (revents & POLLIN)
    {
        if (!readClient(index))
            shouldRemoveClient = true;
    }

    if ((revents & POLLOUT) && !shouldRemoveClient)
    {
        if (!writeClient(index))
            shouldRemoveClient = true;
    }

    if ((revents & (POLLERR | POLLHUP | POLLNVAL)) && !(revents & POLLIN))
    {
        shouldRemoveClient = true;
    }

    if (shouldRemoveClient)
    {
        removeClient(index);
        --monitoredCount;
        return true;
    }

    return false;
}

bool Server::startCgiForClient(int clientFd, const std::string& scriptPath,
                                             const std::string& interpreterPath,
                                             const std::vector<std::string>& envVars,
                                             const std::string& requestBody)
{

    std::map<int, Client>::iterator it = _clients.find(clientFd);
    if(it == _clients.end())
        return false;
    Client& client = it->second;

    if(client.getCgi() != NULL)
        return false;    // already there is active cgi client

    CgiHandler* cgi = new CgiHandler();
    cgi->setInputBuffer(requestBody);

    if(!cgi->startProcess(scriptPath, interpreterPath, envVars))
    {
        delete cgi;
        return false;
    }

    client.setCgi(cgi);

    registerCgiPipe(cgi->getInputFd(), clientFd, POLLOUT);
    registerCgiPipe(cgi->getOutputFd(), clientFd, POLLIN);
    return true;
}

void Server::run()
{
    while (g_running)
    {
        int readyFds = poll(&_fds[0], _fds.size(), 100);

        if (readyFds == -1)
        {
            perror("POLL");
            return;
        }

        checkPendingCgi();

        size_t monitoredCount = _fds.size();

        for (size_t i = 0; i < monitoredCount; )
        {
            int currentFd = _fds[i].fd;

            if (_cgiToClientFd.find(currentFd) != _cgiToClientFd.end())
            {
                if (HandleCgiPipeEvent(i, monitoredCount))
                    continue;
            }
            else if ((_fds[i].revents & POLLIN) && isListeninSocket(currentFd))
            {
                acceptClient(currentFd);
            }
            else if (_clients.find(currentFd) != _clients.end())
            {
                if (HandleClientEvent(i, monitoredCount))
                    continue;
            }
            ++i;
        }
    }
}

bool Server::initServers(const std::vector<ServerConfig>& configs)
{
    _configs = configs;
    std::vector<int> boundPorts;
    std::vector<ServerConfig>::iterator it = _configs.begin();


    while(it != _configs.end())
    {
        int port = it->port;
        if (std::find(boundPorts.begin(), boundPorts.end(), port) == boundPorts.end())
        {
            if(setupListeninSocket(port) == false)
                return false;
            boundPorts.push_back(port);
        }
        ++it;
    }
    return true;
}