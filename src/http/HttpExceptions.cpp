/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpExceptions.cpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/14 15:21:52 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/14 15:29:46 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpExceptions.hpp"

BadRequestException::BadRequestException()
	: _value(400)
	, _reason_phrase("Bad Request")
{}

const char *BadRequestException::what() const throw(){
	return "400: Bad Request\n";
}

