/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/17 17:23:31 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/15 16:51:21 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPRESPONSE_HPP
# define HTTPRESPONSE_HPP
# include <string>
# include <ctime>
# include <list>
# include "HttpMessage.hpp"
# include "HttpRequest.hpp"
# include "HttpRequestTarget.hpp"

class HttpResponse: public HttpMessage{
	private:
		std::string _version;
		std::string _status_code;
		std::string _reason_phrase;

		bool setDateField();
		bool setConnectionfield(std::string& type);
		bool setContentType(); // Sth about a MIME table
		bool setAllow();
		bool setLocation();
		bool setContentLength();
		bool setTransferEncoding();
	public:
		HttpResponse(unsigned int instance);
		HttpResponse(HttpRequest& req);
		~HttpResponse();

		const std::string& getVersion() const;
		const std::string& getStatusCode() const;
		const std::string& getReasonPhrase() const;
		
		void setVersion(const std::string& version);
		void setStatusCode(const std::string& status_code);
		void setReasonPhrase(const std::string& reason_phrase);

		void setDefaultHeader();

		virtual void setStartLine();
};

#endif
