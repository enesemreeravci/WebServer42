#ifndef HTTP_PARSER_HPP
# define HTTP_PARSER_HPP

# include <string>
# include <bitset>
# include <list>
# include <iterator>
# include <limits>
# include <cstdlib>
# include <algorithm>
# include <cctype>
# include <exception>
# include <iostream>
# include "HttpMessage.hpp"
# include "HttpRequest.hpp"
# include "HttpResponse.hpp"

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

		void setBodyParsingProtocol(BodyParsingProtocol protocol);
		void setParsingStatus(ParseState state);
		void setEncodingStatus(EncodingState state);

		bool checkBodyParsingProtocol() const;
		bool checkParsingStatus(ParseState state) const;
		bool checkEncodingStatus(EncodingState state) const;

		bool isValidMethod(const std::string& method) const;
		bool isValidTarget(const std::string& target) const;
		bool isValidVersion(const std::string& version) const;

		bool isToken(const unsigned char& c) const;
		bool isDelimeter(const unsigned char& c) const;
		bool isVchar(const unsigned char& c) const;
		bool isHttpWhitespace(const unsigned char& c) const;
		void toLower(std::string& str);

		HttpMessageType determineMessageType(const std::string& rawData, HttpMessage& msg);
		bool extractStatusCode(const std::string& rawData, HttpResponse& res);
		bool extractReasonPhrase(const std::string& rawData, HttpResponse& res);
		bool extractVersion(const std::string& rawData, HttpResponse& res);

		bool extractMethod(const std::string& rawData, HttpRequest& req);
		bool extractTarget(const std::string& rawData, HttpRequest& req);
		bool extractVersion(const std::string& rawData, HttpRequest& req);

		bool extractFieldName(const std::string& rawData, std::string& field_name);
		bool extractFieldValue(const std::string& rawData, std::list<std::string>& field_value);

		bool validateHostField(std::list<std::string>& value);
		bool validateContentLengthField(std::list<std::string>& value);
		bool validateTransferEncodingField(std::list<std::string>& value);
		bool validateConnectionField(std::list<std::string>& value);
		bool validateContentTypeField(std::list<std::string>& value);
		bool validateExpectField(std::list<std::string>& value);

		bool validateHeader(header_t& header);

		bool parseBodyLength(std::string& rawData, HttpMessage& msg, header_t header);
		bool extractHex(std::string& hex_str);
		bool parseChunkSize(std::string& rawData, HttpMessage& msg);
		bool parseChunkData(std::string& rawData, HttpMessage& msg);
		bool parseBodyEncoding(std::string& rawData, HttpMessage& msg);
		bool parseChunkDataCrlf(std::string& rawData, HttpMessage& msg);
		bool parseChunkTrailer(std::string& rawData, HttpMessage& msg);

	public:
		HttpParser();
		~HttpParser();
		
		bool parseStartLine(std::string& rawData, HttpMessage& msg);
		bool parseStatusLine(std::string& rawData, HttpResponse& res);
		bool parseRequestLine(std::string& rawData, HttpRequest& req);
		bool parseHeader(std::string& rawData, HttpMessage& msg);
		bool parseBody(std::string& rawData, HttpMessage& msg);
		bool parseHttpRequest(std::string& rawData, HttpRequest& req);
};

#endif