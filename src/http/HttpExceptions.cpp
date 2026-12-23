/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpExceptions.cpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 15:21:52 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/23 21:17:20 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpExceptions.hpp"

BadRequestException::BadRequestException()
	: _value("400")
	, _res(HttpResponse(400))
{}

BadRequestException::~BadRequestException() throw()
{}

const char *BadRequestException::what() const throw(){
	return "400: Bad Request\n";
}

const std::string& BadRequestException::getValue() const{
	return _value;
}

const HttpResponse& BadRequestException::getResponse() const{
	return _res;
}

ForbiddenException::ForbiddenException()
	: _value("403")
	, _res(HttpResponse(403))
{}

ForbiddenException::~ForbiddenException() throw()
{} 

const char *ForbiddenException::what() const throw(){
	return "403: Forbidden\n";
}

const std::string& ForbiddenException::getValue() const{
	return _value;
}

const HttpResponse& ForbiddenException::getResponse() const{
	return _res;
}

NotFoundException::NotFoundException()
	: _value("404")
	, _res(HttpResponse(404))
{}

NotFoundException::~NotFoundException() throw()
{}

const char *NotFoundException::what() const throw(){
	return "404: Not Found\n";
}

const std::string& NotFoundException::getValue() const{
	return _value;
}

const HttpResponse& NotFoundException::getResponse() const{
	return _res;
}

MethodNotAllowedException::MethodNotAllowedException()
	: _value("405")
	, _res(HttpResponse(405))
{}

MethodNotAllowedException::~MethodNotAllowedException() throw()
{}

const char *MethodNotAllowedException::what() const throw(){
	return "405: Method Not Allowed\n";
}

const std::string& MethodNotAllowedException::getValue() const{
	return _value;
}

const HttpResponse& MethodNotAllowedException::getResponse() const{
	return _res;
}

RequestTimeoutException::RequestTimeoutException()
	: _value("408")
	, _res(HttpResponse(408))
{}

RequestTimeoutException::~RequestTimeoutException() throw() {}

const char *RequestTimeoutException::what() const throw(){
	return "408: Request Timeout\n";
}

const std::string& RequestTimeoutException::getValue() const{
	return _value;
}

const HttpResponse& RequestTimeoutException::getResponse() const{
	return _res;
}

ContentTooLargeException::ContentTooLargeException()
	: _value("413")
	, _res(HttpResponse(413))
{}

ContentTooLargeException::~ContentTooLargeException() throw(){}

const char *ContentTooLargeException::what() const throw(){
	return "413: Content Too Large\n";
}

const std::string& ContentTooLargeException::getValue() const{
	return _value;
}

const HttpResponse& ContentTooLargeException::getResponse() const{
	return _res;
}

URITooLongException::URITooLongException()
	: _value("414")
	, _res(HttpResponse(414))
{}

URITooLongException::~URITooLongException() throw() {}

const char *URITooLongException::what() const throw(){
	return "414: URI Too Long\n";
}

const std::string& URITooLongException::getValue() const{
	return _value;
}

const HttpResponse& URITooLongException::getResponse() const{
	return _res;
}

ExpectationFailedException::ExpectationFailedException()
	: _value("417")
	, _res(HttpResponse(417))
{}

ExpectationFailedException::~ExpectationFailedException()throw() {}

const char *ExpectationFailedException::what() const throw(){
	return "417: Expectation Failed\n";
}

const std::string& ExpectationFailedException::getValue() const{
	return _value;
}

const HttpResponse& ExpectationFailedException::getResponse() const{
	return _res;
}

InternalServerErrorException::InternalServerErrorException()
	: _value("500")
	, _res(HttpResponse(500))
{}

InternalServerErrorException::~InternalServerErrorException() throw() {}

const char *InternalServerErrorException::what() const throw(){
	return "500: Internal Server Error\n";
}

const std::string& InternalServerErrorException::getValue() const{
	return _value;
}

const HttpResponse& InternalServerErrorException::getResponse() const{
	return _res;
}

NotImplementedException::NotImplementedException()
	: _value("501")
	, _res(HttpResponse(501))
{}

NotImplementedException::~NotImplementedException() throw(){}

const char *NotImplementedException::what() const throw(){
	return "501: Not Implemented\n";
}

const std::string& NotImplementedException::getValue() const{
	return _value;
}

const HttpResponse& NotImplementedException::getResponse() const{
	return _res;
}

BadGatewayException::BadGatewayException()
	: _value("502")
	, _res(HttpResponse(502))
{}

BadGatewayException::~BadGatewayException() throw(){}

const char *BadGatewayException::what() const throw(){
	return "502: Bad Gateway\n";
}

const std::string& BadGatewayException::getValue() const{
	return _value;
}

const HttpResponse& BadGatewayException::getResponse() const{
	return _res;
}

GatewayTimeoutException::GatewayTimeoutException()
	: _value("504")
	, _res(HttpResponse(504))
{}

GatewayTimeoutException::~GatewayTimeoutException() throw(){}

const char *GatewayTimeoutException::what() const throw(){
	return "504: Gateway Timeout\n";
}

const std::string& GatewayTimeoutException::getValue() const{
	return _value;
}

const HttpResponse& GatewayTimeoutException::getResponse() const{
	return _res;
}

HttpVersionNotSupportedException::HttpVersionNotSupportedException()
	: _value("505")
	, _res(HttpResponse(505))
{}

HttpVersionNotSupportedException::~HttpVersionNotSupportedException() throw(){}

const char *HttpVersionNotSupportedException::what() const throw(){
	return "505: HTTP Version Not Supported\n";
}

const std::string& HttpVersionNotSupportedException::getValue() const{
	return _value;
}

const HttpResponse& HttpVersionNotSupportedException::getResponse() const{
	return _res;
}
