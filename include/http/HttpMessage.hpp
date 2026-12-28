/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpMessage.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/17 15:12:34 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/28 17:55:10 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPMESSAGE_HPP
# define HTTPMESSAGE_HPP
# include <map>
# include <list>
# include <vector>
# include <string>
# include <iostream>
# include <sstream>
# include <fstream>
# include <unistd.h>
# include <cerrno>
# include <fcntl.h>
# include <sys/stat.h>
# include <exception>

struct ServerConfig;

typedef std::map<std::string, std::list<std::string> > header_t;

class HttpMessage{
	protected:
		std::string			_start_line;
		header_t			_header;
		std::string			_body;
		int					_body_fd;
		unsigned int		_instance;
		header_t			_trailer;
		ServerConfig const* _selected_config;
		
		HttpMessage();
		HttpMessage(unsigned int instance);
		HttpMessage(const HttpMessage& other);
	public:
		HttpMessage& operator=(const HttpMessage& other);
		virtual ~HttpMessage();

		const std::string&	getStartLine() const;
		header_t& 			getHeader();
		const header_t&		getHeader() const;
		const std::string	getHeaderStr() const;
		const std::string	getFormatedHeaderStr() const;
        const std::string	getBody() const;
		const int&			getBodyFd() const;
		const unsigned int&	getInstance() const;
		const header_t&		getTrailer() const;
		const ServerConfig& getSelectedConfig() const;

		virtual void	setStartLine() = 0;
		void			addHeader(const std::string& key, const std::list<std::string>& value);
		void			replaceHeader(const std::string& key, const std::list<std::string>& value);
		void 			appendBody(const std::string& str);
		void			openBodyFd();
		void 			clearBody();
		std::string 	getBodyStr() const;
		void			setSelectedConfig(const ServerConfig& config);
};
#endif