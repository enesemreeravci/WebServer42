#ifndef UTILS_HPP
#define UTILS_HPP

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <iostream>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>


namespace Utils
{
    bool setNonBlocking(int fd);
    bool setCloseOnExec(int fd); // the fd is closed automatically in CGI children

    void closeFd(int& fd); 

    std::string extractDirectory(const std::string& path);
    std::string extractFilename(const std::string& path);
    std::string toString(int value);

    bool isDirectory(const std::string& path);
    bool isRegularFile(const std::string& path);
    bool readFile(const std::string& path, std::string& content);
    // add other helper here for http and configs and routers
}

#endif