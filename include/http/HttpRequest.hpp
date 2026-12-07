/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 16:03:57 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/07 19:38:11 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTP_REQUEST_HPP
# define HTTP_REQUEST_HPP

# include <iostream>
# include <string>
# include <map>
# include "HttpMessage.hpp"

class HttpRequest: public HttpMessage{
	private:
		std::string _method;
		std::string _target;
		std::string _version; 
	public:
		HttpRequest(unsigned int instance);
		~HttpRequest();    

		//getters
		const std::string& getMethod() const;
		const std::string& getTarget() const;
		const std::string& getVersion() const;
		
		//setters
		void setMethod(const std::string& method);
		void setTarget(const std::string& target);
		void setVersion(const std::string& version);

		//functions
		virtual void setStartLine();
};

#endif