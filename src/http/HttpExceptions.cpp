/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpExceptions.cpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 15:21:52 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/15 16:11:04 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpExceptions.hpp"

BadRequestException::BadRequestException()
	: _value("400")
	, _reason_phrase("Bad Request")
{}

const char *BadRequestException::what() const throw(){
	return "400: Bad Request\n";
}

const std::string& BadRequestException::getValue() const{
	return _value;
}

const std::string& BadRequestException::getReasonPhrase() const{
	return _reason_phrase;
}

HttpResponse BadRequestException::generateResponse() {
	HttpResponse res = HttpResponse(400);

	res.setVersion("HTTP/1.1");
	res.setStatusCode("400");
	res.setReasonPhrase("Bad Request");
	res.setStartLine();
}
