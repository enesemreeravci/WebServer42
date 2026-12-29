/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpParsingTest.cpp                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 15:50:12 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/29 14:07:25 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpParser.hpp"
#include "HttpRequestSamples.hpp"
#include "HttpExceptions.hpp"
#include <ctime>

static void checkTimeout(std::time_t start)
{
	if (std::difftime(std::time(NULL), start) >= 1.0)
		throw HttpParser::parserException("timeout");
}

int main(void){

	HttpRequestSamples samples;

	std::vector<std::string>& valid = samples.valid_requests;
	std::vector<std::string>& invalid = samples.invalid_requests;
	typedef std::vector<std::string>::iterator vit_t;
	unsigned int count = 0;
	std::cout << "VALID REQUEST TESTS:\n\n";
	for (vit_t valid_it = valid.begin(); valid_it != valid.end(); ++valid_it){
		try{
			std::cout << "Request No " << count << std::endl;
			HttpParser parser = HttpParser();
			HttpRequest req = HttpRequest(count);
			++count;
			bool complete = false;
			std::time_t start = std::time(NULL);
			while (!complete){
				checkTimeout(start);
				complete = parser.parseHttpMessage(*valid_it, req);
			}
			std::cout << "Parsing status: " << complete << "\n";
			std::cout << "Request Leftovers: |" << *valid_it << "|\n";
			std::cout << "Request Received:\n" << req << std::endl;
		}
		catch (const HttpException& e){
			std::cerr << "Parsing error: " << e.what() << std::endl;
		}
	}

	count = 0;
	std::cout << "\nINVALID REQUEST TESTS:\n\n";
	for (vit_t invalid_it = invalid.begin(); invalid_it != invalid.end(); ++invalid_it){
		try{
			std::cout << "Request No " << count << std::endl;
			HttpParser parser = HttpParser();
			HttpRequest req = HttpRequest(count);
			++count;
			bool complete = false;
			std::time_t start = std::time(NULL);
			while (!complete){
				checkTimeout(start);
				complete = parser.parseHttpMessage(*invalid_it, req);
			}
			std::cout << "Parsing status: " << complete << '\n';
			std::cout << "Request Leftovers: |" << *invalid_it << "|\n";
			std::cout << "Request Received:\n" << req << std::endl;
		}
		catch (HttpParser::parserException& e){
			std::cerr << "Parsing error: " << e.what() << std::endl;
		}
	}
	std::cout << "END OF ALL TESTS" << std::endl;
	return 0;
}
