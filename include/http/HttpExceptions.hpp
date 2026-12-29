/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpExceptions.hpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 21:39:55 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/29 14:04:30 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPEXCEPTIONS_HPP
# define HTTPEXCEPTIONS_HPP
# include <exception>
# include <string>
# include "HttpResponse.hpp"
# include "HttpRequest.hpp"

struct ServerConfig;

//Abstract base class to make catch blocks for errors smaller
class HttpException: public std::exception{
	protected:
		HttpException();
	public:
		virtual ~HttpException() throw();
		virtual const HttpResponse& getResponse() const = 0;
};

class BadRequestException: public HttpException{
	private:
		std::string 	_value;
		HttpResponse	_res;
	public:
		BadRequestException(const ServerConfig& config);
		~BadRequestException() throw();

		const char *what() const throw();
		
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class ForbiddenException: public HttpException{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		ForbiddenException(const ServerConfig& config);
		~ForbiddenException() throw();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class NotFoundException: public HttpException{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		NotFoundException(const ServerConfig& config);
		~NotFoundException() throw();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class MethodNotAllowedException: public HttpException{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		MethodNotAllowedException(const ServerConfig& config);
		~MethodNotAllowedException() throw();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class RequestTimeoutException: public HttpException{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		RequestTimeoutException(const ServerConfig& config);
		~RequestTimeoutException() throw();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class ContentTooLargeException: public HttpException{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		ContentTooLargeException(const ServerConfig& config);
		~ContentTooLargeException() throw();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class URITooLongException: public HttpException{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		URITooLongException(const ServerConfig& config);
		~URITooLongException() throw();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class ExpectationFailedException: public HttpException{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		ExpectationFailedException(const ServerConfig& config);
		~ExpectationFailedException() throw();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class InternalServerErrorException: public HttpException{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		InternalServerErrorException(const ServerConfig& config);
		~InternalServerErrorException() throw();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class NotImplementedException: public HttpException{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		NotImplementedException(const ServerConfig& config);
		~NotImplementedException() throw();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class BadGatewayException: public HttpException{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		BadGatewayException(const ServerConfig& config);
		~BadGatewayException() throw();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class GatewayTimeoutException: public HttpException{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		GatewayTimeoutException(const ServerConfig& config);
		~GatewayTimeoutException() throw();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};

class HttpVersionNotSupportedException: public HttpException{
	private:
		std::string		_value;
		HttpResponse	_res;
	public:
		HttpVersionNotSupportedException(const ServerConfig& config);
		~HttpVersionNotSupportedException() throw();

		const char *what() const throw();
		const std::string& getValue() const;
		const HttpResponse& getResponse() const;
};
#endif
