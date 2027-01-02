#include "../../include/cgi/CgiHandler.hpp"
#include "../../include/utils/Utils.hpp"

CgiHandler::CgiHandler()
{
    _pid = -1; // meaning no child process has been started
    _inputFd = -1;
    _outputFd = -1;
    _cancelRequested = false;
    _bytesWritten = 0;
    _startTime = 0;
}


CgiHandler::~CgiHandler()
{

    Utils::closeFd(_inputFd);
    Utils::closeFd(_outputFd);
}

pid_t CgiHandler::getPid() const { return _pid; }

int CgiHandler::getInputFd() const { return _inputFd; }

int CgiHandler::getOutputFd() const { return _outputFd; }

void CgiHandler::setInputBuffer(const std::string& body)
{
    _inputBuffer = body;
    _bytesWritten = 0;
}

const std::string& CgiHandler::getOutputBuffer() const
{
    return _outputBuffer;
}

bool CgiHandler::isTimedOut(int timeoutSeconds) const
{
    if(_startTime == 0)
        return false;
    return (std::time(NULL) - _startTime) >= timeoutSeconds;
}

bool CgiHandler::writeToStdin()
{
    if(_inputFd == -1)
        return true;
    
    if(_bytesWritten >= _inputBuffer.size())
    {
        Utils::closeFd(_inputFd);
        return true;
    }

    ssize_t remaining = _inputBuffer.size() - _bytesWritten;
    ssize_t written = write(_inputFd, _inputBuffer.c_str() + _bytesWritten, remaining);
    if(written > 0)
    {
        // static_cast used to prevent complie error, later I check wheter it is equal to -1 or not
        _bytesWritten += static_cast<size_t>(written);
        if(_bytesWritten >= _inputBuffer.size())
        {
            Utils::closeFd(_inputFd);
            return true;
        }
        return false;
    }
    // error: the script closed its stdin without reading everything, which is allowed.
    // Keeping the pipe would wake up poll() forever
    Utils::closeFd(_inputFd);
    return true;
}

bool CgiHandler::readFromStdout()
{
    if(_outputFd == -1)
        return true;
    
    char buffer[4096];
    ssize_t bytesRead = read(_outputFd, buffer, sizeof(buffer));
    if(bytesRead > 0)
    {
        _outputBuffer.append(buffer, static_cast<size_t>(bytesRead));
        return false;
    }

    // eof or read error
    Utils::closeFd(_outputFd);
    return true;
}


//if pipe calls succeed  we will have 4 new FDs
/*
cgiStdinPipe[0]	    CGI stdin read end	    Child	    read() through stdin
cgiStdinPipe[1]	    CGI stdin write end	    Parent	    write() request body
cgiStdoutPipe[0]	CGI stdout read end	    Parent	    read() CGI response
cgiStdoutPipe[1]	CGI stdout write end	Child	    write() through stdout
*/
bool CgiHandler::createPipes(int fd1[2], int fd2[2])
{
    if(pipe(fd1) == -1)
    {
        std::cerr << "pipe creation failed" << std::endl;
        return false;
    }

    if(pipe(fd2) == -1)
    {
        std::cerr << "pipe creation failed" << std::endl;
        close(fd1[0]);
        close(fd1[1]);
        return false;
    }
    return true;
}


ReapResult CgiHandler::reapChild()
{
    if(_pid <= 0)
        return REAP_ERROR;

    int status;
    pid_t result = waitpid(_pid, &status, WNOHANG);
    if(result > 0)
    {
        std::cout << "Child termination status collected" << std::endl;
        _pid = -1;
        if(WIFEXITED(status) == true)
            std::cout << "Child exit code: " << WEXITSTATUS(status) << std::endl;
        else if(WIFSIGNALED(status))
            std::cout << "Terminated by signal" << std::endl;

        return REAP_FINISHED;
    }
    else if(result == 0)
    {
        std::cout << "Child is still running" << std::endl;
        return REAP_RUNNING;
    }
    else 
    {
        std::cout << "Error" << std::endl;
        return REAP_ERROR;
    }
}


// SIGKILL because a script can ignore SIGTERM. The caller must still collect the
// child with waitpid(), see Server::reapKilledChildren
bool CgiHandler::terminateChild()
{
    if(_pid <= 0)
        return false;

    if(kill(_pid, SIGKILL) == -1)
        return false;
    _cancelRequested = true;
    return true;
}

bool CgiHandler::isCancelRequested() const
{
    if(_cancelRequested == true)
        return true;
    return false;
}

bool CgiHandler::isRunning() const
{
    if(_pid > 0)
        return true;    
    return false;
}

bool CgiHandler::startProcess(const std::string& scriptPath,
                              const std::string& interpreterPath,
                              const std::vector<std::string>& envVars)
{
    int fd1[2];
    int fd2[2];

    if (!createPipes(fd1, fd2))
        return false;

    pid_t c_pid = fork();
    if (c_pid == -1)
    {
        perror("fork");
        Utils::closeFd(fd1[0]);
        Utils::closeFd(fd1[1]);
        Utils::closeFd(fd2[0]);
        Utils::closeFd(fd2[1]);
        return false;
    }
    else if (c_pid == 0) // CHILD PROCESS
    {
        close(fd1[1]);
        close(fd2[0]);
        std::signal(SIGPIPE, SIG_DFL); // ignored in the server, the script expects the default

        if (dup2(fd1[0], STDIN_FILENO) == -1 || dup2(fd2[1], STDOUT_FILENO) == -1)
        {
            perror("dup2");
            close(fd1[0]);
            close(fd2[1]);
            _exit(1);
        }
        close(fd1[0]);
        close(fd2[1]);

        std::string dir = Utils::extractDirectory(scriptPath);
        std::string scriptFile = Utils::extractFilename(scriptPath);
        if (!dir.empty() && chdir(dir.c_str()) == -1)
        {
            perror("chdir");
            _exit(1);
        }

        std::vector<char*> envp;
        for (size_t i = 0; i < envVars.size(); ++i)
            envp.push_back(const_cast<char*>(envVars[i].c_str()));
        envp.push_back(NULL);

        std::vector<char*> argv;
        std::string execTarget;
        if (!interpreterPath.empty())
        {
            execTarget = interpreterPath;
            argv.push_back(const_cast<char*>(interpreterPath.c_str()));
            argv.push_back(const_cast<char*>(scriptFile.c_str()));
        }
        else
        {
            execTarget = scriptFile;
            argv.push_back(const_cast<char*>(scriptFile.c_str()));
        }
        argv.push_back(NULL);

        execve(execTarget.c_str(), &argv[0], &envp[0]);
        perror("execve");
        _exit(1);
    }
    else // PARENT PROCESS
    {
        _pid = c_pid;
        _startTime = std::time(NULL);
        _bytesWritten = 0;

        close(fd1[0]);
        close(fd2[1]);

        _outputFd = fd2[0];
        if (!Utils::setNonBlocking(_outputFd) || !Utils::setCloseOnExec(_outputFd))
        {
            close(fd1[1]);
            Utils::closeFd(_outputFd);
            return false;
        }

        if (_inputBuffer.empty())
        {
            close(fd1[1]);
            _inputFd = -1;
        }
        else
        {
            _inputFd = fd1[1];
            if (!Utils::setNonBlocking(_inputFd) || !Utils::setCloseOnExec(_inputFd))
            {
                Utils::closeFd(_inputFd);
                Utils::closeFd(_outputFd);
                return false;
            }
        }
    }
    return true;
}

std::vector<std::string> CgiHandler::buildEnv(const HttpRequest& request, const RouteResult& route)
{
    std::vector<std::string> env;

    // add the main env var such as
    env.push_back("GATEWAY_INTERFACE=CGI/1.1");
    env.push_back("SERVER_SOFTWARE=webserv/1.0");
    env.push_back("SERVER_PROTOCOL=" + (request.getVersion().empty() ? "HTTP/1.1" : request.getVersion()));
    env.push_back("REQUEST_METHOD=" + request.getMethod());

    const HttpRequestTarget& reqTarget = request.getTarget();
    const std::string& cleanPath = reqTarget.getPath();
    const std::string& queryString = reqTarget.getQuery();

    env.push_back("QUERY_STRING=" + queryString);
    env.push_back("SCRIPT_NAME=" + cleanPath);
    env.push_back("PATH_INFO=" + cleanPath);
    // the child does chdir() to the script directory, so the path must be relative to it
    env.push_back("SCRIPT_FILENAME=" + Utils::extractFilename(route.resolvedPath));
    env.push_back("REDIRECT_STATUS=200"); // php-cgi refuses to run without it

    // sever port and content_length
    
    
    // HERE I ASSUMED WE HAVE STILL SAME FUNCTION NAMES, LATER WE CAN UPDATE HERE BASED ON CURRENT FUNCTION NAMES
    // UPDATE : here i updated based on the current function names
    if(route.server)
    {
        std::string strPort =  Utils::toString(route.server->port);
        env.push_back("SERVER_PORT=" + strPort);
    }
    std::string bodyStr = request.getBodyStr();
    if (!bodyStr.empty())
    {
        std::string lenStr = Utils::toString(bodyStr.size());
        env.push_back("CONTENT_LENGTH=" + lenStr);
    }

    // all http headers will convert to HTTP_*

    const header_t& headers = request.getHeader();

    for(header_t::const_iterator it = headers.begin(); it != headers.end(); ++it)
    {
        if(it->second.empty())
            continue;

        // the parser splits values at ',' so join them again
        std::string value;
        for(std::list<std::string>::const_iterator part = it->second.begin(); part != it->second.end(); ++part)
            value += (part == it->second.begin() ? "" : ", ") + *part;
        std::string upperKey = it->first;

        for(size_t i = 0; i < upperKey.size(); ++i)
        {
            if(upperKey[i] == '-')
                upperKey[i] = '_';
            else
                upperKey[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(upperKey[i])));       
            
        }

        if(upperKey == "CONTENT_TYPE")
        {
            env.push_back("CONTENT_TYPE=" + value);
        }
        else if(upperKey == "CONTENT_LENGTH")
        {
            // we already did above so skip
            continue;
        }
        else
        {
            if(upperKey == "HOST")
            {
                env.push_back("SERVER_NAME=" + value.substr(0, value.find(':')));
            }
            env.push_back("HTTP_" + upperKey + "=" + value);
        }
    }
    
    return env;
}


// CGI output always has 2 parts separated by an empty line:
// 1. CGI Headers (Content-Type, optional Status, etc.)
// 2. Response Body
std::string CgiHandler::formatResponse(const std::string& cgiOutput)
{
    size_t sepPos = cgiOutput.find("\r\n\r\n");
    size_t sepLen = 4;

    // Fallback to LF-only separator if script printed "\n\n" instead of "\r\n\r\n"
    if (sepPos == std::string::npos)
    {
        sepPos = cgiOutput.find("\n\n");
        sepLen = 2;
    }

    // RFC 3875: If there is no header-body separator, the CGI output is invalid
    if (sepPos == std::string::npos)
    {
        return ""; // the server answers with its 502 page
    }

    std::string rawHeaders = cgiOutput.substr(0, sepPos);
    std::string body = cgiOutput.substr(sepPos + sepLen);

    std::string statusLine = "200 OK";
    bool hasContentLength = false;
    std::string cleanHeaders = "";

    // Parse rawHeaders line by line
    size_t start = 0;
    while (start < rawHeaders.size())
    {
        size_t end = rawHeaders.find('\n', start);
        std::string line;

        if (end == std::string::npos)
        {
            line = rawHeaders.substr(start);
            start = rawHeaders.size();
        }
        else
        {
            line = rawHeaders.substr(start, end - start);
            start = end + 1;
        }

        // Strip trailing '\r' if the line ended with CRLF
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);

        if (line.empty())
            continue;

        // Check if CGI script specified a custom "Status:" header (e.g., "Status: 404 Not Found")
        if (line.compare(0, 7, "Status:") == 0 || line.compare(0, 7, "status:") == 0)
        {
            size_t valStart = line.find_first_not_of(" \t", 7);
            if (valStart != std::string::npos)
                statusLine = line.substr(valStart);
            // Do not add "Status:" to HTTP response headers; it goes into the HTTP status line
        }
        else
        {
            if (line.compare(0, 15, "Content-Length:") == 0 || line.compare(0, 15, "content-length:") == 0)
                hasContentLength = true;

            cleanHeaders += line + "\r\n";
        }
    }

    // Add Content-Length if the CGI script did not provide one
    if (!hasContentLength)
        cleanHeaders += "Content-Length: " + Utils::toString(body.size()) + "\r\n";

    cleanHeaders += "Connection: close\r\n";

    return "HTTP/1.1 " + statusLine + "\r\n" + cleanHeaders + "\r\n" + body;
}