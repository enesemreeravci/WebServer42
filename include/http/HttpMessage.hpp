/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpMessage.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/17 15:12:34 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/05 21:10:39 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPMESSAGE_HPP
# define HTTPMESSAGE_HPP
# include <map>
# include <list>
# include <string>

typedef std::map<std::string, std::list<std::string> > header_t;

class HttpMessage{
	protected:
		std::string	_start_line;
		header_t _header;
		std::string	_body;
		header_t _trailer;
		
		HttpMessage();
		HttpMessage(const HttpMessage& other);
	public:
		HttpMessage& operator=(const HttpMessage& other);
		virtual ~HttpMessage();

		const std::string& getStartLine() const;
		const header_t& getHeader() const;
        const std::string& getBody() const;

		virtual void setStartLine() = 0;
		void addHeader(const std::string& key, const std::list<std::string>& value);
		void appendBody(const std::string& str);
};
#endif