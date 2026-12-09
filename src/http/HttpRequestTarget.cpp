/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequestTarget.cpp                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 16:40:32 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/09 16:43:21 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpRequestTarget.hpp"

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
