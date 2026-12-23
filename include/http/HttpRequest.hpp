/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 16:03:57 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/23 21:08:11 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTP_REQUEST_HPP
# define HTTP_REQUEST_HPP


# include <iostream>
# include <string>
# include <map>
# include "HttpMessage.hpp"
# include "HttpRequestTarget.hpp"
# include "Router.hpp"

class HttpRequest: public HttpMessage{
	private:
		std::string 		_method;
		HttpRequestTarget	_target;
		std::string			_version;
		RouteResult			_route;
	public:
		HttpRequest(unsigned int instance);
		~HttpRequest();    

		//getters
		const std::string& getMethod() const;
		const HttpRequestTarget& getTarget() const;
		const std::string& getVersion() const;
		const RouteResult& getRoute() const;
		
		//setters
		void setMethod(const std::string& method);
		void setTarget(std::map<std::string, std::string>& parsed_target);
		void setVersion(const std::string& version);
		void setRoute(const RouteResult& route);

		//functions
		virtual void setStartLine();
};

std::ostream& operator<<(std::ostream& os, const HttpRequest& req);
#endif