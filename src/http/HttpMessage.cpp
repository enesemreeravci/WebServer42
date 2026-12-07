/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpMessage.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/17 15:48:14 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/07 20:07:23 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/HttpMessage.hpp"

HttpMessage::HttpMessage(unsigned int instance)
	: _start_line(NULL)
	, _body(NULL)
	, _body_fd(-1)
	, _instance(instance)
{}

HttpMessage::HttpMessage(const HttpMessage& other)
	: _start_line(other._start_line)
	, _header(other._header)
	, _body(other._body)
	, _body_fd(-1)
{}

HttpMessage& HttpMessage::operator=(const HttpMessage& other){
	if (this != &other){
		this->_start_line = other._start_line;
		this->_header = other._header;
		this->_body = other._body;
	}
	return (*this);
}

HttpMessage::~HttpMessage(){
	if (_body_fd != -1){
		close(_body_fd);
		_body_fd = -1;
	}
}

const std::string& HttpMessage::getStartLine() const{
	return _start_line;
}

const header_t& HttpMessage::getHeader() const{
	return _header;
}

const std::string& HttpMessage::getBody() const{
	return _body;
}

const int& HttpMessage::getBodyFd() const{
	return _body_fd;
}

void HttpMessage::addHeader(const std::string& key, const std::list<std::string>& value){
    _header[key] = value;
}

void HttpMessage::appendBody(const std::string& str){
	if (_body_fd != -1){
		const char* c_str = str.c_str();
		size_t len = str.length();
		size_t total = 0;

		while (total < len){
			ssize_t written = write(_body_fd, c_str + total, len - total);
			if (written <= 0)
				throw (std::exception());// I/O error
			total += static_cast<size_t>(written);
		}
	}
	else
		_body.append(str);
}

void HttpMessage::openBodyFd(){
	std::string filename = "/tmp/webserv_body_" + _instance;
	_body_fd = open(filename.c_str(), O_RDWR | O_CREAT | O_EXCL);
	if (_body_fd < 0)
		throw(std::exception());
	else
		unlink(filename.c_str());
}

void HttpMessage::clearBody(){
	std::string().swap(_body);
}
