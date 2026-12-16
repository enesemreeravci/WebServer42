/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 13:54:59 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/16 18:36:07 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpResponse.hpp"

bool HttpResponse::setDate(){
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

bool HttpResponse::setConnection(const std::string& type){
	std::list<std::string> value;

	value.push_back(type);
	addHeader("Connection", value);
	return true;
}

bool HttpResponse::setContentType(){
	
}

bool HttpResponse::setContentLength(){
	struct stat st;
	if (::fstat(_body_fd, &st) != 0)
		return false;
	std::list<std::string> value;
	std::stringstream oss;

	oss << st.st_size;
	value.push_back(oss.str());
	addHeader("Content-Length", value);
	return true;
}

bool HttpResponse::setAllow(const HttpRequest& req){
	std::list<std::string> value;

	value.push_back("POST");
	value.push_back("GET");
	value.push_back("DELETE");
	addHeader("Allow", value);
}

HttpResponse::HttpResponse(unsigned int instance)
	: HttpMessage(instance)
	, _version("HTTP/1.1")
{}

HttpResponse::HttpResponse(const HttpRequest& req)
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

void HttpResponse::setResponseHeader(unsigned int status_code){
	std::stringstream oss;

	oss << status_code;
	setDate();
	setStatusCode(oss.str());
	switch(status_code){
		case 400:
			setReasonPhrase("Bad Request");
			setConnection("keep-alive");
			openBodyFd("errors/400.html");
			appendBody(getBodyStr());
			setContentType();
			setContentLength();
			close(_body_fd);
		case 403:
		case 404:
		case 408:
		case 413:
		case 414:
		case 500:
		case 501:
		case 502:
		case 504:
		case 505:
	}
	setConnection("keep-alive");
}

void HttpResponse::openBodyFd(const std::string& filename){
	_body_fd = open(filename.c_str(), O_RDONLY);
	if (_body_fd < 0)
		return ;
}

void HttpResponse::setStartLine(){
	if (_reason_phrase.empty() == true)
		_start_line = _version + " " + _status_code;
	else
		_start_line = _version + " " + _status_code + " " + _reason_phrase;
}
