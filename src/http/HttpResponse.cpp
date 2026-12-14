/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 13:54:59 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/14 15:30:07 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpResponse.hpp"

HttpResponse::HttpResponse(unsigned int instance)
	: HttpMessage(instance)
	, _version("HTTP/1.1")
{}

HttpResponse::HttpResponse(HttpRequest& req)
	: HttpMessage(req.getInstance())
	, _version(req.getVersion())
{}

HttpResponse::~HttpResponse(){}

const std::string& HttpResponse::getVersion() const{
	return _version;
}

const std::string& HttpResponse::getStatusCode() const{
	return _status_code;
}

const std::string& HttpResponse::getReasonPhrase() const{
	return _reason_phrase;
}

void HttpResponse::setVersion(const std::string& version){
	_version = version;
}

void HttpResponse::setStatusCode(const std::string& status_code){
	_status_code = status_code;
}

void HttpResponse::setReasonPhrase(const std::string& reason_phrase){
	_reason_phrase = reason_phrase;
}

void HttpResponse::setStartLine(){
	if (_reason_phrase.empty() == true)
		_start_line = _version + " " + _status_code;
	else
		_start_line = _version + " " + _status_code + " " + _reason_phrase;
}
