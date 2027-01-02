#include "../../include/network/Server.hpp"
#include "../../include/cgi/CgiHandler.hpp"
#include "../../include/utils/Utils.hpp"
#include "../../include/http/StaticHandler.hpp"

static const int CGI_TIMEOUT = 10;    // seconds
static const int CLIENT_TIMEOUT = 30; // seconds without receiving or sending anything
static const int DRAIN_TIMEOUT = 3;   // seconds, see writeClient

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
    // they all received SIGKILL, so this does not wait
    for(size_t i = 0; i < _pendingReap.size(); ++i)
        waitpid(_pendingReap[i], NULL, 0);

    // clean up remaining fds
    for(size_t i = 0; i < _fds.size(); i++)
    {
        close(_fds[i].fd);
    }
    _fds.clear();
    _listenFds.clear();
    _listenFdToAddress.clear();

    
}


bool Server::setupListeninSocket(const std::string& host, int port)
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

    // converts "127.0.0.1" or "localhost" to an address
    struct addrinfo hints;
    struct addrinfo* addr = NULL;
    std::memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    int error = getaddrinfo(host.c_str(), Utils::toString(port).c_str(), &hints, &addr);
    if (error != 0)
    {
        std::cerr << host << ": " << gai_strerror(error) << std::endl;
        close(fd);
        return false;
    }
    int bound = bind(fd, addr->ai_addr, addr->ai_addrlen);
    freeaddrinfo(addr);

    if (bound < 0 || listen(fd, SOMAXCONN) < 0 ||
        !Utils::setNonBlocking(fd) || !Utils::setCloseOnExec(fd))
    {
        perror("bind/listen");
        close(fd);
        return false;
    }

    _listenFds.push_back(fd);
    _listenFdToAddress[fd] = std::make_pair(host, port);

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

    if (!Utils::setNonBlocking(client_fd) || !Utils::setCloseOnExec(client_fd))
    {
        close(client_fd);
        return;
    }

    Client client_obj(client_fd);
    const std::pair<std::string, int>& address = _listenFdToAddress[listenFd];
    client_obj.setListenAddress(address.first, address.second);

    // The parser stops at the largest limit of this address, the exact one is checked by the router
    size_t bodyLimit = 0;
    for(size_t i = 0; i < _configs.size(); ++i)
    {
        if(_configs[i].host == address.first && _configs[i].port == address.second)
            bodyLimit = std::max(bodyLimit, _configs[i].clientMaxBodySize);
    }
    client_obj.setBodyLimit(bodyLimit);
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
        case 303: return "See Other";
        case 307: return "Temporary Redirect";
        case 308: return "Permanent Redirect";
        case 408: return "Request Timeout";
        case 413: return "Payload Too Large";
        case 414: return "URI Too Long";
        case 431: return "Request Header Fields Too Large";
        case 500: return "Internal Server Error";
        case 501: return "Not Implemented";
        case 502: return "Bad Gateway";
        case 504: return "Gateway Timeout";
        case 505: return "HTTP Version Not Supported";
        default:  return "Unknown";
    }
}

std::string Server::buildHttpResponse(int statusCode, const std::string& body,
                                      const std::string& contentType,
                                      const std::string& extraHeaders) const
{
    std::ostringstream oss;
    oss << "HTTP/1.1 " << statusCode << " " << getReasonPhrase(statusCode) << "\r\n";
    if (statusCode != 204) // 204 never has a body
    {
        if (!contentType.empty())
            oss << "Content-Type: " << contentType << "\r\n";
        oss << "Content-Length: " << body.size() << "\r\n";
    }
    if (!extraHeaders.empty())
        oss << extraHeaders;
    oss << "Connection: close\r\n\r\n";
    oss << body;
    return oss.str();
}

// Uses the error_page of the config file, or a default page if there is none
std::string Server::buildErrorResponse(int statusCode, const ServerConfig& server,
                                       const std::string& extraHeaders) const
{
    std::string body;
    std::map<int, std::string>::const_iterator page = server.errorPages.find(statusCode);

    if (page == server.errorPages.end() || !Utils::readFile(server.root + page->second, body))
    {
        std::string title = Utils::toString(statusCode) + " " + getReasonPhrase(statusCode);
        body = "<!DOCTYPE html>\n<html><head><title>" + title + "</title></head>\n"
               "<body><h1>" + title + "</h1></body></html>\n";
    }
    return buildHttpResponse(statusCode, body, "text/html", extraHeaders);
}

const ServerConfig& Server::getClientServer(const Client& client) const
{
    return _router.matchServer(_configs, client.getServerHost(), client.getServerPort(), client.getRequest());
}

void Server::queueError(size_t index, Client& client, int statusCode, const std::string& extraHeaders)
{
    if (queueResponse(index, buildErrorResponse(statusCode, getClientServer(client), extraHeaders)))
        client.markResponseQueued();
}

// The request is complete: find out what it asks for and answer, or start the CGI
void Server::routeRequest(size_t index, Client& client)
{
    const HttpRequest& request = client.getRequest();
    RouteResult route = _router.resolve(getClientServer(client), request);

    if (route.statusCode >= 400)
    {
        std::string extraHeaders;
        if (route.statusCode == 405) // the client must be told what is allowed
        {
            const std::vector<std::string>& methods = route.location->allowedMethods;
            extraHeaders = "Allow: ";
            for (size_t i = 0; i < methods.size(); ++i)
                extraHeaders += (i == 0 ? "" : ", ") + methods[i];
            extraHeaders += "\r\n";
        }
        queueError(index, client, route.statusCode, extraHeaders);
        return;
    }

    std::string response;
    if (route.statusCode != 0) // "return" in the config file
    {
        std::string body = Utils::toString(route.statusCode) + " " + getReasonPhrase(route.statusCode);
        response = buildHttpResponse(route.statusCode, body, "text/plain",
                                     "Location: " + route.location->redirectUrl + "\r\n");
    }
    else if (route.location->session)
    {
        SessionResponse session = _sessionHandler.handle(request);
        response = buildHttpResponse(session.statusCode, session.body, "application/json", session.extraHeaders);
    }
    else if (route.isCgi && request.getMethod() != "DELETE")
    {
        if (!Utils::isRegularFile(route.resolvedPath))
            queueError(index, client, 404);
        else if (!startCgiForClient(client.getClientFd(), route.resolvedPath, route.cgiInterpreter,
                                    CgiHandler::buildEnv(request, route), request.getBodyStr()))
            queueError(index, client, 500);
        return;
    }
    else
    {
        StaticResult result = StaticHandler::handle(request, route);
        if (result.statusCode >= 400)
        {
            queueError(index, client, result.statusCode);
            return;
        }
        response = buildHttpResponse(result.statusCode, result.body, result.contentType, result.extraHeaders);
    }

    if (queueResponse(index, response))
        client.markResponseQueued();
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

        // already answering: read and forget, there is one request per connection
        if (client.isResponseQueued() || client.getCgi() != NULL)
            return true;
        client.touch();
        client.appendInput(buffer, bytesReceived);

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
            std::cerr << "Parsing error: " << e.what() << std::endl;
            queueError(index, client, e.getStatusCode());
            return true;
        }

        if (isComplete)
        {
            client.markRequestComplete();
            routeRequest(index, client);
        }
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
        client.touch();
        if(!client.hasPendingOutput()) // if it returns false. all response bytes have been sent
        {
            if(client.isRequestComplete())
                return false; // everything is done, close the connection

            // The client is still sending (for example a body that is too large). Closing now
            // could destroy our response before it is read, so ignore its data for a moment
            _fds[index].events &= ~POLLOUT;
            client.startDraining();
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
        
        if(cgi->isTimedOut(CGI_TIMEOUT))
        {
            cleanupClientCgi(client, true);

            client.touch();
            client.setOutput(buildErrorResponse(504, getClientServer(client)));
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
                if(status == REAP_FINISHED)
                    response = CgiHandler::formatResponse(cgiOutput);
                if(response.empty())
                    response = buildErrorResponse(502, getClientServer(client));

                client.touch();
                client.setOutput(response);
                client.markResponseQueued();
                enableClientPollout(clientFd);
            }
        }
    }
}

// collects the killed children, otherwise they stay as zombies
void Server::reapKilledChildren()
{
    for(size_t i = 0; i < _pendingReap.size(); )
    {
        if(waitpid(_pendingReap[i], NULL, WNOHANG) == 0)
            ++i; // not finished yet, try again in the next loop
        else
            _pendingReap.erase(_pendingReap.begin() + i);
    }
}

// A client that stops sending or reading must not stay connected forever
void Server::checkTimeouts()
{
    for(size_t i = 0; i < _fds.size(); )
    {
        std::map<int, Client>::iterator it = _clients.find(_fds[i].fd);
        if(it == _clients.end() || it->second.getCgi() != NULL) // CGI has its own timeout
        {
            ++i;
            continue;
        }

        Client& client = it->second;
        if(!client.isIdle(client.isDraining() ? DRAIN_TIMEOUT : CLIENT_TIMEOUT))
            ++i;
        else if(!client.isResponseQueued() && client.hasPartialRequest())
        {
            client.touch();
            queueError(i, client, 408);
            ++i;
        }
        else
            removeClient(i);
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

    if(terminate && cgi->isRunning())
    {
        cgi->terminateChild();
        _pendingReap.push_back(cgi->getPid());
    }
    delete cgi;
    client.setCgi(NULL);
    
}

bool Server::HandleCgiPipeEvent(size_t index)
{
    int currentFd = _fds[index].fd;
    short revents = _fds[index].revents;

    int clientFd = _cgiToClientFd[currentFd];
    std::map<int, Client>::iterator clientIt = _clients.find(clientFd);
    CgiHandler* cgi = (clientIt != _clients.end()) ? clientIt->second.getCgi() : NULL;

    if (cgi == NULL)
    {
        removePollFd(currentFd);
        return true;
    }

    if ((revents & (POLLOUT | POLLERR)) && currentFd == cgi->getInputFd())
    {
        if (cgi->writeToStdin())
        {
            removePollFd(currentFd);
            return true;
        }
    }

    if ((revents & (POLLIN | POLLHUP | POLLERR)) && currentFd == cgi->getOutputFd())
    {
        if (cgi->readFromStdout())
        {
            removePollFd(currentFd);
            return true;
        }
    }

    return false;
}

bool Server::HandleClientEvent(size_t index)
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

// Every entry that poll() reported. Handlers may remove entries: the current one (then they
// return true and the next entry is now at the same index) or later ones, so the size is
// checked every time. New entries have revents == 0 and wait for the next poll()
void Server::handleEvents()
{
    for (size_t i = 0; i < _fds.size(); )
    {
        int currentFd = _fds[i].fd;
        bool removed = false;

        if (_fds[i].revents != 0)
        {
            try
            {
                if (_cgiToClientFd.find(currentFd) != _cgiToClientFd.end())
                    removed = HandleCgiPipeEvent(i);
                else if (isListeninSocket(currentFd))
                    acceptClient(currentFd);
                else if (_clients.find(currentFd) != _clients.end())
                    removed = HandleClientEvent(i);
            }
            catch (const std::exception& e) // for example out of memory: lose one client, not the server
            {
                std::cerr << "Request failed: " << e.what() << std::endl;
                if (_clients.find(currentFd) != _clients.end())
                {
                    removeClient(i);
                    removed = true;
                }
            }
        }
        if (!removed)
            ++i;
    }
}

void Server::run()
{
    while (g_running)
    {
        // -1 happens when a signal interrupts poll(), g_running decides if we stop
        if (poll(&_fds[0], _fds.size(), 100) == -1)
            continue;

        handleEvents();
        try
        {
            checkPendingCgi();
            reapKilledChildren();
            checkTimeouts();
        }
        catch (const std::exception& e)
        {
            std::cerr << "Server error: " << e.what() << std::endl;
        }
    }
}

bool Server::initServers(const std::vector<ServerConfig>& configs)
{
    _configs = configs;
    std::vector<std::pair<std::string, int> > bound;

    for(size_t i = 0; i < _configs.size(); ++i)
    {
        std::pair<std::string, int> address(_configs[i].host, _configs[i].port);
        if (std::find(bound.begin(), bound.end(), address) != bound.end())
            continue; // several server_name on the same host:port share one socket

        if(!setupListeninSocket(address.first, address.second))
        {
            std::cerr << "Can not listen on " << address.first << ":" << address.second << std::endl;
            return false;
        }
        bound.push_back(address);
    }
    return true;
}
