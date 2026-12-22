/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpExceptions.hpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 21:39:55 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/22 15:37:32 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPEXCEPTIONS_HPP
# define HTTPEXCEPTIONS_HPP
# include <exception>
# include <string>
# include "HttpResponse.hpp"
# include "HttpRequest.hpp"

class BadRequestException: public std::exception{
	private:
		std::string 	_value;
		HttpResponse	_res;
	public:
		BadRequestException();
		~BadRequestException();

		const char *what() const throw();
		
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class ForbiddenException: public std::exception{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		ForbiddenException();
		~ForbiddenException();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class NotFoundException: public std::exception{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		NotFoundException();
		~NotFoundException();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class MethodNotAllowed: public std::exception{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		MethodNotAllowed();
		~MethodNotAllowed();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class RequestTimeoutException: public std::exception{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		RequestTimeoutException();
		~RequestTimeoutException();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class ContentTooLargeException: public std::exception{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		ContentTooLargeException();
		~ContentTooLargeException();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class URITooLongException: public std::exception{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		URITooLongException();
		~URITooLongException();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class ExpectationFailedException: public std::exception{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		ExpectationFailedException();
		~ExpectationFailedException();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class InternalServerErrorException: public std::exception{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		InternalServerErrorException();
		~InternalServerErrorException();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class NotImplementedException: public std::exception{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		NotImplementedException();
		~NotImplementedException();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class BadGatewayException: public std::exception{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		BadGatewayException();
		~BadGatewayException();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class GatewayTimeoutException: public std::exception{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		GatewayTimeoutException();
		~GatewayTimeoutException();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class HttpVersionNotSupportedException: public std::exception{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		HttpVersionNotSupportedException();
		~HttpVersionNotSupportedException();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};
#endif
