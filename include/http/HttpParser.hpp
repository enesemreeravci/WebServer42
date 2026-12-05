#ifndef HTTP_PARSER_HPP
# define HTTP_PARSER_HPP

# include <string>
# include <bitset>
# include <list>
# include <cstdlib>
# include <algorithm>
# include <cctype>
# include <exception>
# include <iostream>
# include "HttpMessage.hpp"
# include "HttpRequest.hpp"
# include "HttpResponse.hpp"

enum ParseState {Start_line, Header, Body};
enum EncodingState {Chunk_size, Chunk_data, Chunk_data_crlf, Chunk_trailers, Complete};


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

		std::bitset<3> _parsing_status;
		std::bitset<5> _encoding_status;

		void setParsingStatus(ParseState state);
		void setEncodingStatus(EncodingState state);
		bool checkParsingStatus(ParseState state) const;
		bool checkEncodingStatus(EncodingState state) const;

		bool isValidMethod(const std::string& method) const;
		bool isValidTarget(const std::string& target) const;
		bool isValidVersion(const std::string& version) const;

		bool isToken(const unsigned char& c) const;
		bool isDelimeter(const unsigned char& c) const;
		bool isVchar(const unsigned char& c) const;
		bool isHttpWhitespace(const unsigned char& c) const;

		bool extractMethod(const std::string& rawData, HttpRequest& req);
		bool extractTarget(const std::string& rawData, HttpRequest& req);
		bool extractVersion(const std::string& rawData, HttpRequest& req);

		bool extractFieldName(const std::string& rawData, std::string& field_name);
		bool extractFieldValue(const std::string& rawData, std::list<std::string>& field_value);

		bool parseBodyLength(std::string& rawData, HttpMessage& msg, header_t header);
		bool parseChunkSize(std::string& rawData, HttpMessage& msg);
		bool parseChunkData(std::string& rawData, HttpMessage& msg);
		bool parseBodyEncoding(std::string& rawData, HttpMessage& msg);
		bool parseChunkDataCrlf(std::string& rawData, HttpMessage& msg);
		//bool validateHeader(HttpReq)
	public:
		HttpParser();
		~HttpParser();
		
		bool parseRequestLine(std::string& rawData, HttpRequest& req);
		bool parseHeader(std::string& rawData, HttpMessage& msg);
		bool parseBody(std::string& rawData, HttpMessage& msg);
};

#endif