/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 13:54:59 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/15 16:48:30 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpResponse.hpp"

bool HttpResponse::setDateField(){
	time_t ts;
	std::stringstream oss;
	struct tm* utc;

	time(&ts);
	utc = std::gmtime(&ts);
	if (utc == NULL)
		return false;

	switch(utc->tm_wday){
		case 0:
			oss << "Sun, ";
			break;
		case 1:
			oss << "Mon, ";
			break;
		case 2:
			oss << "Tue, ";
			break;
		case 3:
			oss << "Wed, ";
			break; 
		case 4: 
			oss << "Thu, ";
			break;
		case 5:
			oss << "Fri, ";
			break;
		case 6:
			oss << "Sat, ";
			break;
	}
	oss << utc->tm_mday << ' ';

	switch (utc->tm_mon){
		case 0:
			oss << "Jan ";
			break;
		case 1:
			oss << "Feb ";
			break;
		case 2:
			oss << "Mar ";
			break;
		case 3:
			oss << "Apr ";
			break;
		case 4:
			oss << "May ";
			break;
		case 5:
			oss << "Jun ";
			break;
		case 6:
			oss << "Jul ";
			break;
		case 7:
			oss << "Aug ";
			break;
		case 8:
			oss << "Sep ";
			break;
		case 9:
			oss << "Oct ";
			break;
		case 10:
			oss << "Nov ";
			break;
		case 11:
			oss << "Dec ";
			break;
	}
	oss << (1900 + utc->tm_year) << ' ' << utc->tm_hour << ':'
		<< utc->tm_min << ':' << utc->tm_sec << " GMT";
	std::list<std::string> date;
	date.push_front(oss.str());
	addHeader("Date", date);
	return true;
}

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

void HttpResponse::setDefaultHeader(){
	setDateField();
	setConnectionField("keep-alive");
}

void HttpResponse::setStartLine(){
	if (_reason_phrase.empty() == true)
		_start_line = _version + " " + _status_code;
	else
		_start_line = _version + " " + _status_code + " " + _reason_phrase;
}
