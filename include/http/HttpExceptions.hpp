/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpExceptions.hpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 21:39:55 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/07 21:52:42 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPEXCEPTIONS_HPP
# define HTTPEXCEPTIONS_HPP
# include <exception>

class BadRequestException: public std::exception{
	int value = 400;
};

class ForbiddenException: public std::exception{
	int value = 403;
};

class NotFoundException: public std::exception{
	int value = 404;
};

class RequestTimeoutException: public std::exception{
	int value = 408;
};

class ContentTooLargeException: public std::exception{
	int value = 413;
};

class URITooLongException: public std::exception{
	int value = 414;
};

class InternalServerErrorException: public std::exception{
	int value = 500;
};

class NotImplementedException: public std::exception{
	int value = 501;
};

class BadGatewayException: public std::exception{
	int value = 502;
};

class GatewayTimeoutException: public std::exception{
	int value = 504;
};

class HttpVersionNotSupportedException: public std::exception{
	int value = 505;
};
#endif
