/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ConfigParser.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/30 15:55:01 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/30 15:59:49 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CONFIG_PARSER_HPP
# define CONFIG_PARSER_HPP

# include <string>
# include <vector>
# include <cctype>
# include <fstream>
# include <sstream>
# include <stdexcept>
# include <sys/stat.h>
# include "ServerConfig.hpp"
# include "LocationConfig.hpp"


class ConfigParser
{
    private:
        void expectToken(const std::vector<std::string>& tokens, size_t& index, const std::string& expected);
        std::vector<std::string> parseDirectiveArgs(const std::vector<std::string>& tokens, size_t& index);
        LocationConfig parseLocationBlock(const std::vector<std::string>& tokens, size_t& index);
        ServerConfig parseServerBlock(const std::vector<std::string>& tokens, size_t& index);
        void validateConfigs(const std::vector<ServerConfig>& servers);
    public:
    ConfigParser();
    ~ConfigParser();
        std::vector<std::string> tokenize(const std::string& content);
        std::vector<ServerConfig> parseFile(const std::string& filePath);
        
    };

#endif