/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/17 17:23:31 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/16 18:29:11 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPRESPONSE_HPP
# define HTTPRESPONSE_HPP
# include <string>
# include <ctime>
# include <list>
# include <sys/stat.h>
# include "HttpMessage.hpp"
# include "HttpRequest.hpp"
# include "HttpRequestTarget.hpp"

class HttpResponse: public HttpMessage{
	private:
		std::string _version;
		std::string _status_code;
		std::string _reason_phrase;

		bool setDate();//Obligatory on 404 error responses
		bool setConnection(const std::string& type);//Recommended on 408 request timeout
		bool setContentType(); // Sth about a MIME table
		bool setContentLength();
		bool setAllow(const HttpRequest& req);//Mandatory on 405 method not allowed
	public:
		HttpResponse(unsigned int instance);
		HttpResponse(const HttpRequest& req);
		~HttpResponse();

		const std::string& getVersion() const;
		const std::string& getStatusCode() const;
		const std::string& getReasonPhrase() const;
		
		void setVersion(const std::string& version);
		void setStatusCode(const std::string& status_code);
		void setReasonPhrase(const std::string& reason_phrase);

		void setResponseHeader(unsigned int status_code);
		void openBodyFd(const std::string& filename);

		virtual void setStartLine();
};

#endif
