/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequestTarget.cpp                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 16:40:32 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/28 10:55:43 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpRequestTarget.hpp"
#include <iostream>

HttpRequestTarget::HttpRequestTarget(){}

HttpRequestTarget::~HttpRequestTarget(){}

const std::string& HttpRequestTarget::getScheme() const{
	return _scheme;
}

const std::string& HttpRequestTarget::getHost() const{
	return _host;
}

const std::string& HttpRequestTarget::getPort() const{
	return _port;
}

const std::string& HttpRequestTarget::getPath() const{
	return _path;
}

const std::string& HttpRequestTarget::getQuery() const{
	return _query;
}

const std::string& HttpRequestTarget::getTarget() const{
	return _target;
}

void HttpRequestTarget::setScheme(const std::string& scheme){
	_scheme = scheme;
}

void HttpRequestTarget::setHost(const std::string& host){
	_host = host;
}

void HttpRequestTarget::setPort(const std::string& port){
	_port = port;
}

void HttpRequestTarget::setPath(const std::string& path){
	_path = path;
}

void HttpRequestTarget::setQuery(const std::string& query){
	_query = query;
}

void HttpRequestTarget::setTarget(const std::string& target){
	_target = target;
}

void HttpRequestTarget::normalizePath(){
	size_t prev_dir_start = 1;
	size_t i = 1;
	int depth = 0;
	while (i < _path.size()){
		if (depth < 0)
			throw (std::exception());

		size_t dir_start = i;
		size_t dir_end = _path.find('/', i);
		if (dir_end == std::string::npos)
			dir_end = _path.size();
		std::string cur_dir = _path.substr(dir_start, dir_end - dir_start);
		if (cur_dir.empty() || cur_dir == "")
			++i;
		else if (cur_dir == "../"){
			_path.erase(prev_dir_start, cur_dir.size());
			depth -= 1;
			continue;
		}
		else if (cur_dir == "./" || cur_dir == "/"){
			_path.erase(prev_dir_start, cur_dir.size());
			continue;
		}
		else{
			i = dir_end + 1;
			depth += 1;
		}
	}
	std::cout << "Normalized path: " << _path;
}
