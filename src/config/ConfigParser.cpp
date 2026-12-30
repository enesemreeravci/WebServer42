/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ConfigParser.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/22 16:50:57 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/30 18:08:45 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

//Add a function that makes the uploads directory if it does not exist
#include "../../include/config/ConfigParser.hpp"

ConfigParser::ConfigParser() {}

ConfigParser::~ConfigParser() {}


std::vector<std::string> ConfigParser::tokenize(const std::string& content)
{
    std::vector<std::string> tokens;
    std::string current;

    for(size_t i = 0; i < content.size(); ++i)
    {
        if(content[i] == '#')
        {
            if(!current.empty())
            {
                tokens.push_back(current);
                current.clear();
            }
            while(i < content.size() && content[i] != '\n')
                ++i;
        }
        else if(std::isspace(static_cast<unsigned char>(content[i])))
        {
            if(!current.empty())
            {
                tokens.push_back(current);
                current.clear();
            }
        }
        else if(content[i] == '{' || content[i] == '}' || content[i] == ';')
        {
            if(!current.empty())
            {
                tokens.push_back(current);
                current.clear();
            }
            tokens.push_back(std::string(1, content[i]));
        }
        else
            current += content[i];
    }
    if(!current.empty())
        tokens.push_back(current);
    return tokens;
}


std::vector<ServerConfig> ConfigParser::parseFile(const std::string& filePath)
{
    std::ifstream file(filePath.c_str());

    if(!file.is_open())
        throw std::runtime_error("Could not open config file: " + filePath);
    
    std::stringstream buffer;

    buffer << file.rdbuf();

    std::string content = buffer.str();

    std::vector<std::string> tokens = tokenize(content);

    // after finishin server fix here
    //return std::vector<ServerConfig>();
    // fixed here

    size_t index  = 0;

    std::vector<ServerConfig> servers;
    while(index < tokens.size())
    {
        servers.push_back(parseServerBlock(tokens, index));
    }
    validateConfigs(servers);
    return servers;

}

void ConfigParser::expectToken(const std::vector<std::string>& tokens, size_t& index, const std::string& expected)
{
    if(index >= tokens.size())
    {
        throw std::runtime_error("Config error: unexpected end of file, expected '" + expected + "'");
    }

    if(tokens[index] != expected)
    {
        throw std::runtime_error("Config error: expcected '" + expected + "' , got '" + tokens[index]  + "'");
    }

    ++index;
}

std::vector<std::string> ConfigParser::parseDirectiveArgs(const std::vector<std::string>& tokens, size_t& index)
{
    std::vector<std::string> args;
    while(index < tokens.size() && tokens[index] != ";")
    {
        if(tokens[index] == "{" || tokens[index] == "}")
        {
            throw std::runtime_error("Config error: unexcpected '" + tokens[index] + "' before '; '");
        }
        args.push_back(tokens[index]);
        ++index;
    }
    expectToken(tokens, index, ";");

    if(args.empty())
    {
        throw std::runtime_error("Confif error: directive requires at least one argument");
    }
    return args;
}

// server { ... }
// God help me, what is happening here
ServerConfig ConfigParser::parseServerBlock(const std::vector<std::string>& tokens, size_t& index)
{
    ServerConfig server;    

    expectToken(tokens, index, "server");
    expectToken(tokens, index, "{");

    while(index < tokens.size() && tokens[index] != "}")
    {
        std::string directive = tokens[index];
        ++index;
        if(directive == "location")
        {
            LocationConfig loc = parseLocationBlock(tokens, index);
            server.locations.push_back(loc);
            continue;
        }
        else
        {
            std::vector<std::string> args = parseDirectiveArgs(tokens, index);

            if(directive == "listen")
            {
                if(args.size() != 1)
                    throw std::runtime_error("Config error: 'listen' ");
                size_t colonPos = args[0].find(':');
                std::string portStr;

                if(colonPos != std::string::npos)
                {
                    server.host = args[0].substr(0, colonPos);
                    portStr = args[0].substr(colonPos + 1);

                    if(server.host.empty())
                        throw std::runtime_error("Config error: serverpost");
                    if(portStr.empty())
                        throw std::runtime_error("Config error: portStr");
                }
                else
                {
                    portStr = args[0];
                }

                std::istringstream iss(portStr);
                iss >> server.port;
                if(iss.fail() || !iss.eof())
                    throw std::runtime_error("Config error: 'listen' iss error");

            }
            else if(directive == "server_name")
            {
                for(size_t i = 0; i < args.size(); ++i)
                {
                    server.serverNames.push_back((args[i]));
                }
            }
            else if(directive == "root")
            {
                if(args.size() != 1)
                    throw std::runtime_error("Config error: 'root'");
                server.root = args[0];
            }
            else if (directive == "index")
            {
                if(args.size() != 1)
                    throw std::runtime_error("Config error: 'index'");
                server.index = args[0];
            }
            else if(directive == "client_max_body_size")
            {
                if(args.size() != 1)
                    throw std::runtime_error("Config error: 'client_max_body_size'");
                std::istringstream iss(args[0]);

                iss >> server.clientMaxBodySize;
                if(iss.fail() || !iss.eof())
                    throw std::runtime_error("Config error: 'client_max_body_size' stringstrem");
                
            }
            else if(directive == "error_page")
            {
                if(args.size() < 2)
                    throw std::runtime_error("Config error: 'error_page' ");
                
                for(size_t i = 0; i < args.size() -1; ++i)
                {
                    int code;
                    std::istringstream iss(args[i]);
                    iss >> code;
                    if(iss.fail() || !iss.eof())
                        throw std::runtime_error("Config error: stringstrem error_page");
                    server.errorPages[code] = args.back();
                }
            }
            else
            {
                throw std::runtime_error("Config error: unknown directive '" +directive + "' in server block ");
            }
        
        }
    } 
    expectToken(tokens, index, "}");

    for(size_t i = 0; i < server.locations.size(); ++i)
    {
        if(server.locations[i].root.empty())
            server.locations[i].root = server.root;
        if(server.locations[i].index.empty())
            server.locations[i].index = server.index;
    }
    return server;
    
}

// location /path { ... }
// Add here client body max size as a directive 
LocationConfig ConfigParser::parseLocationBlock(const std::vector<std::string>& tokens, size_t& index)
{
    LocationConfig loc;
    
    if(index >= tokens.size())
        throw std::runtime_error("Config error: expected path after 'location'");
    if(tokens[index] == "{" || tokens[index] == "}" || tokens[index] == ";")
        throw std::runtime_error("Config error: expcected proper path");
    
    loc.path = tokens[index];
    ++index;
    expectToken(tokens, index, "{"); // we kinda validating and expecting the opening '{'

    while(index < tokens.size() && tokens[index] != "}")
    {
        std::string directive = tokens[index];
        ++index;

        std::vector<std::string> args = parseDirectiveArgs(tokens, index);

        if(directive == "root")
        {
            if(args.size() != 1)
                throw std::runtime_error("Config error: 'root' expects 1 argument");
            loc.root = args[0];
        }
        else if(directive == "index")
        {
            if(args.size() != 1)
                throw std::runtime_error("Config error: 'index' expects 1 argument");
            loc.index = args[0];
        }
        else if(directive == "allowed_methods")
        {
            for(size_t i = 0; i < args.size(); ++i)
            {
                if(args[i] != "GET" && args[i] != "POST" && args[i] != "DELETE")
                    throw std::runtime_error("Config error: 'allowed_methods' not matched");
                loc.allowedMethods.push_back(args[i]);
            }
        }
        else if(directive == "autoindex")
        {
            if((args.size() != 1) || (args[0] != "on" && args[0] != "off"))
                throw std::runtime_error("Config error: 'autoindex' is not on/off");
            loc.autoindex = (args[0] == "on");
        }
        else if(directive == "upload_store")
        {
            if(args.size() != 1)
                throw std::runtime_error("Config error: 'upload_store'");
            loc.uploadStore = args[0];
            //const
        }
        else if(directive == "cgi_ext")
        {
            if(args.size() != 1)
                throw std::runtime_error("Config error: 'cgi_ext'");
            loc.cgiExt = args[0];
        }
        else if(directive == "cgi_pass")
        {
            if(args.size() != 1)
                throw std::runtime_error("Config error: 'cgi_pass'");
            loc.cgiPass = args[0];
        }
        else if(directive == "return")
        {
            if(args.size() != 2)
                throw std::runtime_error("COnfig error: 'return' 301 /new-url");
            std::istringstream iss(args[0]);
            iss >> loc.redirectCode;
            if(iss.fail() || !iss.eof())    
                throw std::runtime_error("COnfig error: 'return' fail / eof");
            loc.redirectUrl = args[1];
        }
        else
        {
            throw std::runtime_error("Config error: unknown directive '" + directive + "' in location block");
        }
    }
    expectToken(tokens, index, "}");
    return loc;
} 

void ConfigParser::validateConfigs(const std::vector<ServerConfig>& servers)
{
    if (servers.empty())
        throw std::runtime_error("Config error: no server blocks found");

    for (size_t i = 0; i < servers.size(); ++i)
    {
        if (servers[i].port <= 0 || servers[i].port > 65535)
            throw std::runtime_error("Config error: invalid port number");

        for (size_t j = 0; j < servers[i].locations.size(); ++j)
        {
            for (size_t k = j + 1; k < servers[i].locations.size(); ++k)
            {
                if (servers[i].locations[j].path == servers[i].locations[k].path)
                    throw std::runtime_error("Config error: duplicate location path '" + servers[i].locations[j].path + "'");
            }
        }

        for (size_t j = i + 1; j < servers.size(); ++j)
        {
            if (servers[i].host == servers[j].host && servers[i].port == servers[j].port)
            {
                if (servers[i].serverNames.empty() && servers[j].serverNames.empty())
                    throw std::runtime_error("Config error: duplicate server on same host:port");

                for (size_t a = 0; a < servers[i].serverNames.size(); ++a)
                {
                    for (size_t b = 0; b < servers[j].serverNames.size(); ++b)
                    {
                        if (servers[i].serverNames[a] == servers[j].serverNames[b])
                            throw std::runtime_error("Config error: duplicate server_name '" + servers[i].serverNames[a] + "' on same host:port");
                    }
                }
            }
        }
    }
}