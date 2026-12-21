/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/17 17:23:31 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/21 18:10:48 by akonstan         ###   ########.fr       */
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
# include "utils/Utils.hpp"
# include "HttpRequestTarget.hpp"
# include "MimeTable.hpp"

class HttpResponse: public HttpMessage{
	private:
		std::string _version;
		std::string _status_code;
		std::string _reason_phrase;

		bool setDate();//Obligatory on 404 error responses
		bool setConnection(const std::string& type);//Recommended on 408 request timeout
		bool setContentType(const std::string& filepath); // Sth about a MIME table
		bool setContentLength();
		bool setAllow();//Mandatory on 405 method not allowed
		bool setLocation(const std::string& filepath);//Readirects on req targets that are directories

		HttpResponse();
	public:
		HttpResponse(unsigned int status_code);
		HttpResponse(const HttpRequest& req, unsigned int status_code);
		~HttpResponse();

		const std::string& getVersion() const;
		const std::string& getStatusCode() const;
		const std::string& getReasonPhrase() const;
		
		void setVersion(const std::string& version);
		void setStatusCode(const std::string& status_code);
		void setReasonPhrase(const std::string& reason_phrase);

		bool setErrorResponse(unsigned int status_code);
		bool setDefaultResponse(const HttpRequest& req, unsigned int status_code);
		void openBodyFd(const std::string& filename);

		std::string generateFormatedResponse();
		static std::string generateFormatedResponse(const std::string& cgi_output);
		virtual void setStartLine();
};

#endif
