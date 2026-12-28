/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpParser.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 16:03:53 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/28 13:30:30 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTP_PARSER_HPP
# define HTTP_PARSER_HPP
# ifndef RAM_LIMIT
#  define RAM_LIMIT 65536
# endif
# ifndef PORT_LIMIT
#  define PORT_LIMIT 65535
# endif
# include <string>
# include <bitset>
# include <fcntl.h>
# include <list>
# include <iterator>
# include <limits>
# include <cstdlib>
# include <cctype>
# include <exception>
# include <iostream>
# include "HttpMessage.hpp"
# include "HttpRequest.hpp"
# include "HttpResponse.hpp"
# include "HttpRequestTarget.hpp"
# include "ServerConfig.hpp"
# include "Router.hpp"

enum RequestTargetType {Origin_form, Absolute_form, Invalid_form};
enum HttpMessageType {Request, Response, Invalid};
enum BodyParsingProtocol {Content_length, Transfer_encoding};
enum ParseState {Start_line, Header, Body, Complete};
enum EncodingState {Chunk_size, Chunk_data, Chunk_data_crlf, Chunk_trailers};

class HttpParser{
	private:
		size_t _start_line_size_limit;
		size_t _header_size_limit;
		size_t _body_size_limit;
		size_t _chunk_size_limit;
		size_t _bytes_read;
		size_t _str_pos;

		size_t _chunk_size;
		size_t _chunk_bytes_read;

		std::bitset<2> _body_parsing_protocol;
		std::bitset<4> _parsing_status;
		std::bitset<4> _encoding_status;

		int _client_server_port;
		const std::vector<ServerConfig>& _configs;
		ServerConfig const* _selected_config;

		void setBodyParsingProtocol(BodyParsingProtocol protocol);
		void setParsingStatus(ParseState state);
		void setEncodingStatus(EncodingState state);

		bool checkBodyParsingProtocol(BodyParsingProtocol protocol) const;
		bool checkParsingStatus(ParseState state) const;
		bool checkEncodingStatus(EncodingState state) const;

		bool isValidStatusCode(const std::string& status_code) const;
		bool isValidReasonPhrase(const std::string& reason_phrase) const;
		
		bool isValidOriginForm(const HttpRequestTarget& target);
		void decodeHex(std::string& hex_str);
		void decodePath(std::string& path);
		bool isValidPath(const std::string& path);
		bool isValidPort(const std::string& port);
		bool checkHostUserinfo(const std::string& host);
		bool checkHostIpv6(const std::string& host);
		bool isValidAbsoluteForm(const HttpRequestTarget& target);
		bool isValidMethod(const std::string& method) const;
		bool isValidTarget(const std::string& targe);
		bool isValidVersion(const std::string& version) const;

		bool isToken(const unsigned char& c) const;
		bool isDelimeter(const unsigned char& c) const;
		bool isVchar(const unsigned char& c) const;
		bool isHttpWhitespace(const unsigned char& c) const;
		void toLower(std::string& str);

		bool extractStatusCode(const std::string& rawData, HttpResponse& res);
		bool extractReasonPhrase(const std::string& rawData, HttpResponse& res);
		bool extractVersion(const std::string& rawData, HttpResponse& res);

		bool extractMethod(const std::string& rawData, HttpRequest& req);
		RequestTargetType determineTargetForm(const std::string& target);
		bool extractOriginForm(const std::string& target, HttpRequest& req);
		bool extractAbsoluteForm(const std::string& target, HttpRequest& req);
		bool extractTarget(const std::string& rawData, HttpRequest& req);
		bool extractVersion(const std::string& rawData, HttpRequest& req);

		HttpMessageType determineMessageType(const std::string& rawData);
		bool parseStatusLine(std::string& rawData, HttpResponse& res);
		bool parseRequestLine(std::string& rawData, HttpRequest& req);
		bool parseStartLine(std::string& rawData, HttpMessage& msg);

		bool extractFieldName(const std::string& rawData, std::string& field_name);
		bool extractFieldValue(const std::string& rawData, std::list<std::string>& field_value);

		bool validateHostField(std::list<std::string>& value);
		bool validateContentLengthField(std::list<std::string>& value);
		bool validateTransferEncodingField(std::list<std::string>& value);
		bool validateConnectionField(std::list<std::string>& value);
		bool validateContentTypeField(std::list<std::string>& value);
		bool validateExpectField(std::list<std::string>& value);

		bool validateHeader(header_t& header);
		bool parseHeader(std::string& rawData, HttpRequest& req);

		bool parseBodyLength(std::string& rawData, HttpMessage& msg, header_t header);
		bool extractHex(std::string& hex_str);
		bool parseChunkSize(std::string& rawData);
		bool parseChunkData(std::string& rawData, HttpMessage& msg);
		bool parseBodyEncoding(std::string& rawData, HttpMessage& msg);
		bool parseChunkDataCrlf(std::string& rawData);
		bool parseChunkTrailer(std::string& rawData);
		bool parseBody(std::string& rawData, HttpMessage& msg);

	public:
		HttpParser(const std::vector<ServerConfig>& configs);
		HttpParser(const HttpParser& other);
		~HttpParser();
		
		void setClientServerPort(int client_server_port);
		bool parseHttpMessage(std::string& rawData, HttpMessage& msg);
		bool reset();

		class parserException: public std::exception{
			private:
				std::string _value;
			public:
				parserException(const char* value): _value(value){};
				~parserException() throw() {};
				
				const char* what() const throw(){
					return _value.c_str();
				}
		};
};

#endif