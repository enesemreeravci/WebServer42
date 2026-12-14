/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpMessage.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/17 15:12:34 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/14 16:34:06 by akonstan         ###   ########.fr       */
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

typedef std::map<std::string, std::list<std::string> > header_t;
typedef std::vector<unsigned char> body_t;

class HttpMessage{
	protected:
		std::string		_start_line;
		header_t		_header;
		body_t			_body;
		int				_body_fd;
		unsigned int	_instance;
		header_t		_trailer;
		
		HttpMessage(unsigned int instance);
		HttpMessage(const HttpMessage& other);
	public:
		HttpMessage& operator=(const HttpMessage& other);
		virtual ~HttpMessage();

		const std::string&	getStartLine() const;
		header_t&			getHeader();
		const std::string	getHeaderStr() const;
        const body_t		getBody() const;
		const int&			getBodyFd() const;
		const unsigned int&	getInstance() const;
		const header_t&		getTrailer() const;

		virtual void	setStartLine() = 0;
		void			addHeader(const std::string& key, const std::list<std::string>& value);
		void 			appendBody(const body_t& str);
		void			openBodyFd();
		void 			clearBody();
		std::string 	getBodyStr() const;
};
#endif