/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpMessage.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/17 15:48:14 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/30 15:53:33 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpMessage.hpp"

HttpMessage::HttpMessage()
	: _start_line("")
	, _body_fd(-1)
	, _instance(0)
{}

HttpMessage::HttpMessage(unsigned int instance)
	: _start_line("")
	, _body_fd(-1)
	, _instance(instance)
{}

HttpMessage::HttpMessage(const HttpMessage& other)
	: _start_line(other._start_line)
	, _header(other._header)
	, _body(other._body)
	, _body_fd(other._body_fd)
	, _instance(other._instance)
	, _trailer(other._trailer)
	, _selected_config(other._selected_config)
{}

HttpMessage& HttpMessage::operator=(const HttpMessage& other){
	if (this != &other){
		this->_start_line = other._start_line;
		this->_header = other._header;
		this->_body = other._body;
		this->_body_fd = other._body_fd;
		this->_instance = other._instance;
		this->_trailer = other._trailer;
		this->_selected_config = other._selected_config;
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

header_t& HttpMessage::getHeader(){
	return _header;
}

const header_t& HttpMessage::getHeader() const{
	return _header;
}

const std::string HttpMessage::getHeaderStr() const{
	std::string header_str;

	typedef std::list<std::string>::const_iterator list_citer_t;
	typedef header_t::const_iterator map_citer_t;

	for (map_citer_t mcit = _header.begin(); mcit != _header.end(); ++mcit){
		std::string cur_field = "";
		const std::string& field_name = mcit->first;
		const std::list<std::string>& field_values = mcit->second;
		cur_field.append(field_name);
		cur_field += ": ";

		for (list_citer_t lcit = field_values.begin(); lcit != field_values.end(); ++lcit){
			cur_field.append(*lcit);
			if (*lcit != *field_values.rbegin())
				cur_field.append(", ");
		}
		header_str.append(cur_field + "\n");
	}
	return header_str;
}

const std::string HttpMessage::getFormatedHeaderStr() const{
	std::string header_str;

	typedef std::list<std::string>::const_iterator list_citer_t;
	typedef header_t::const_iterator map_citer_t;

	for (map_citer_t mcit = _header.begin(); mcit != _header.end(); ++mcit){
		std::string cur_field;
		const std::string& field_name = mcit->first;
		const std::list<std::string>& field_values = mcit->second;
		cur_field.append(field_name);
		cur_field += ": ";

		for (list_citer_t lcit = field_values.begin(); lcit != field_values.end(); ++lcit){
			cur_field.append(*lcit);
			if (*lcit != *field_values.rbegin())
				cur_field.append(", ");
		}
		header_str.append(cur_field + "\r\n");
	}
	return header_str;
}

const std::string HttpMessage::getBody() const{
	return _body;
}

const int& HttpMessage::getBodyFd() const{
	return _body_fd;
}

const unsigned int& HttpMessage::getInstance() const{
	return _instance;
}

const header_t& HttpMessage::getTrailer() const{
	return _trailer;
}

const ServerConfig& HttpMessage::getSelectedConfig() const{
	return *_selected_config;
}

void HttpMessage::addHeader(const std::string& key, const std::list<std::string>& value)
{
    std::list<std::string>& values = _header[key];
    values.insert(values.end(), value.begin(), value.end());
}

void HttpMessage::replaceHeader(const std::string& key, const std::list<std::string>& value){
	header_t::iterator it = _header.find(key);
	if (it == _header.end())
		return ;
	it->second = value;
}

void HttpMessage::appendBody(const std::string& raw){
	if (_body_fd != -1){
		size_t size = raw.size();
		size_t total = 0;

		while (total < size){
			ssize_t written = write(_body_fd, raw.c_str() + total, size - total);
			if (written <= 0)
				throw (std::exception());// I/O error
			total += static_cast<size_t>(written);
		}
	}
	else
		_body.insert(_body.end(), raw.begin(), raw.end());
}

void HttpMessage::openBodyFd(){
	std::ostringstream oss;
	oss << "/tmp/webserv_body_" << _instance;

	std::string filename = oss.str();
	_body_fd = open(filename.c_str(), O_RDWR | O_CREAT | O_EXCL);
	if (_body_fd < 0)
		throw(std::exception());
	else
		unlink(filename.c_str());
}

void HttpMessage::clearBody(){
	std::string().swap(_body);
}

std::string HttpMessage::getBodyStr() const{
	if (_body_fd == -1){
		if (!_body.empty())
			return std::string(reinterpret_cast<const char*>(_body.data()), _body.size());
		else
			return "";
	}
	std::string out;

	struct stat st;
	if (::fstat(_body_fd, &st) == 0 && st.st_size >= 0)
		out.reserve(static_cast<size_t>(st.st_size));
	else
		throw std::exception();

	char buf[8192];
	off_t offset = 0;
	while (true){
		ssize_t n = ::pread(_body_fd, buf, sizeof(buf), offset);
		if (n > 0){
			out.append(buf, static_cast<size_t>(n));
			offset += n;
		}
		else if (n == 0)
			return out;
		else
			throw (std::exception());
	}
}

void HttpMessage::setSelectedConfig(const ServerConfig& config){
	_selected_config = &config;
}
