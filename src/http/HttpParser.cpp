#include "../../include/http/HttpParser.hpp"

/*
rawData:
"GET /index.html HTTP/1.1\r\nHost: localhost\r\n\r\n"

requestLine:
"GET /index.html HTTP/1.1"
*/

void HttpParser::setBodyParsingProtocol(BodyParsingProtocol protocol){
	_body_parsing_protocol.set(static_cast<size_t>(protocol));
}

void HttpParser::setParsingStatus(ParseState state){
	_parsing_status.set(static_cast<size_t>(state));
}

void HttpParser::setEncodingStatus(EncodingState state){
	_encoding_status.set(static_cast<size_t>(state));
}

bool HttpParser::checkBodyParsingProtocol() const{
	return (_body_parsing_protocol.count() == 1);
}

bool HttpParser::checkParsingStatus(ParseState state) const{
	return _parsing_status.test(static_cast<size_t>(state));
}

bool HttpParser::checkEncodingStatus(EncodingState state) const{
	return _encoding_status.test(static_cast<size_t>(state));
}

bool HttpParser::isValidMethod(const std::string& method) const{
	return (method == "GET" || method == "POST" || method == "DELETE");
}

bool HttpParser::isValidTarget(const std::string& target) const
{
	if(target.empty())
		return false;
	
	if(target[0] != '/') // target starts always with '/'
		return false;
	
		// no need for this, remove later!
		// check path traversel
	if(target.find("..") != std::string::npos)
		return false;

	for(size_t i = 0; i < target.size(); i++)
	{
		char c = target[i];

		if(c <= 32 || c == 127)
			return false;

		// check characteres that must not be in target
		if(c == '"' || c == '\'' || c == '<' || c == '>')
			return false;
	}

	// this can be remove later, i just wanted to limit the target lentgh
	if(target.length() > 2048)
		return false;
	
	return true;
}

bool HttpParser::isValidVersion(const std::string& version) const
{
	return (version == "HTTP/1.1" || version == "HTTP/1.0");
}

bool HttpParser::isToken(const unsigned char& c) const
{
	std::string special_characters = "!#$%&'\\*+-.^_`|~";
    return ((c >= '0' && c <= '9')
			|| (c >= 'A' && c <= 'Z')
        	|| (c >= 'a' && c <= 'z')
        	|| (special_characters.find(c) != std::string::npos));
}

bool HttpParser::isDelimeter(const unsigned char& c) const{
	return (c == '(' || c == ')' || c == ',' || c == '/' 
			|| c == ':' || c == ';' || c == '<' || c == '='
			|| c == '>' || c == '?' || c == '@' || c == '['
			|| c == '\\' || c == ']' || c == '{' || c == '}');
}

//Checks if it is a valid character for field-value 
bool HttpParser::isVchar(const unsigned char& c) const{
	return ((c >= 32 || c == '\t') && c != 127);
}

bool HttpParser::isHttpWhitespace(const unsigned char& c) const{
	return (c == ' ' || c == '\t');
}

void HttpParser::toLower(std::string& str){
	for (std::string::iterator it = str.begin(); it != str.end(); ++it){
    	if (*it >= 'A' && *it <= 'Z')
        	*it = static_cast<char>(*it + 'a' - 'A');
	}
}

HttpParser::HttpParser()
	: _start_line_size_limit(8162)
	, _header_size_limit(8162)
	, _body_size_limit(1048576)
	, _bytes_read(0)
	, _str_pos(0)
{
	_body_parsing_protocol.reset();
	_parsing_status.reset();
	_encoding_status.reset();
}

HttpParser::~HttpParser(){}

HttpMessageType HttpParser::determineMessageType(const std::string& rawData, HttpMessage& msg){
	size_t end = rawData.find(' ', 0);
	if (end == std::string::npos)
		throw (std::exception());
	
	const std::string& first_arg = rawData.substr(0, end);
	
	if (isValidMethod(first_arg) == true)
		return Request;
	else if (isValidVersion(first_arg) == true)
		return Response;
	else
		return Invalid;
}

bool HttpParser::extractStatusCode(const std::string& rawData, HttpResponse& res){

}

bool HttpParser::extractReasonPhrase(const std::string& rawData, HttpResponse& res){

}

bool HttpParser::parseStatusLine(std::string& rawData, HttpResponse& res){

}

bool HttpParser::parseStartLine(std::string& rawData, HttpMessage& msg){

}

bool HttpParser::extractMethod(const std::string& rawData, HttpRequest&  req){
	if (_str_pos >= rawData.size() || rawData[_str_pos] == ' '
		|| std::isprint(rawData[_str_pos]) == 0)
		return false;
	
	size_t end = rawData.find(' ', _str_pos);
	if (end == std::string::npos)
		return false;
	
	std::string method = rawData.substr(_str_pos, end - _str_pos);
	_str_pos = end + 1;
	if (isValidMethod(method) == true){
		req.setMethod(method);
		return true;
	}

	return false;
}

bool HttpParser::extractTarget(const std::string& rawData, HttpRequest& req){
	if (_str_pos >= rawData.size() || rawData[_str_pos] == ' '
		|| std::isprint(rawData[_str_pos]) == 0)
		return false;

	size_t end = rawData.find(' ', _str_pos);
	if (end == std::string::npos)
		return false;
	
	std::string target = rawData.substr(_str_pos, end - _str_pos);
	_str_pos = end + 1;
	if (isValidTarget(target) == true){
		req.setTarget(target);
		return true;
	}

	return false;
}

bool HttpParser::extractVersion(const std::string& rawData, HttpResponse& res){
	if (_str_pos >= rawData.size() || rawData[_str_pos] == ' '
		|| std::isprint(rawData[_str_pos]) == 0)
		return false;

	size_t end = rawData.find("\r\n", _str_pos);
	if (end == std::string::npos)
		return false;
	
	std::string version = rawData.substr(_str_pos, end - _str_pos);
	_str_pos = end + 2;
	if (isValidVersion(version) == true){
		res.setVersion(version);
		return true;
	}
	return false;
}

bool HttpParser::extractVersion(const std::string& rawData, HttpRequest& req){
	if (_str_pos >= rawData.size() || rawData[_str_pos] == ' '
		|| std::isprint(rawData[_str_pos]) == 0)
		return false;

	size_t end = rawData.find("\r\n", _str_pos);
	if (end == std::string::npos)
		return false;
	
	std::string version = rawData.substr(_str_pos, end - _str_pos);
	_str_pos = end + 2;
	if (isValidVersion(version) == true){
		req.setVersion(version);
		return true;
	}

	return false;
}

bool HttpParser::parseRequestLine(std::string& rawData, HttpRequest& req){

	if (checkParsingStatus(Start_line) == true)
		return true;

	size_t cr_lf = rawData.find("\r\n");
	if (cr_lf == std::string::npos){
		if (rawData.size() >= _start_line_size_limit)
			throw (std::exception()); //protection against ram filling attack
		return false;
	}

	if (extractMethod(rawData, req) && extractTarget(rawData, req) && extractVersion(rawData, req)){
		req.setStartLine();
		rawData.erase(0, cr_lf + 2);
		_str_pos = 0;
		setParsingStatus(Start_line);
		return true;
	}
	return false;
}

bool HttpParser::extractFieldName(const std::string& rawData, std::string& field_name){
	if (_str_pos >= rawData.size())
		return false;

	size_t colon = rawData.find(':', _str_pos);
	if (colon == std::string::npos || colon == _str_pos)
		return false;

	for (size_t cur = _str_pos; cur < colon; ++cur){
		if (isToken(static_cast<unsigned char>(rawData[cur])) == false)
			return false;
	}

	field_name = rawData.substr(_str_pos, colon - _str_pos);
	_str_pos = colon + 1;
	toLower(field_name);
	return true;
}

bool HttpParser::extractFieldValue(const std::string& rawData, std::list<std::string>& field_value){
	field_value.clear();

	if (_str_pos >= rawData.size())
		return false;

	size_t field_end = rawData.find("\r\n", _str_pos);
	if (field_end == std::string::npos)
		return false;

	size_t start = _str_pos;
	bool in_quotes = false;
	bool escaped = false;

	for (size_t cur = _str_pos; cur < field_end; ++cur){
		unsigned char c = static_cast<unsigned char>(rawData[cur]);

		if (isVchar(c) == false)
			return false;
		if (escaped == true){
			escaped = false;
			continue;
		}
		if (in_quotes){
			if (c == '\\')
				escaped = true;
			else if (c == '"')
				in_quotes = false;
			continue;
		}

		switch (c){
			case '"':
				in_quotes = true;
				continue;
			case ',':{
				size_t end = cur;

				while (start < end && isHttpWhitespace(static_cast<unsigned char>(rawData[start])))
					++start;
				while (end > start && isHttpWhitespace(static_cast<unsigned char>(rawData[end - 1])))
					--end;
				field_value.push_back(rawData.substr(start, end - start));
				start = cur + 1;
				break;
			}
			default:
				break;
		}
	}

	if (in_quotes || escaped)
			return false;
		
	size_t end = field_end;

	while (start < end && isHttpWhitespace(static_cast<unsigned char>(rawData[start])))
		++start;
	while (end > start && isHttpWhitespace(static_cast<unsigned char>(rawData[end - 1])))
		--end;
	field_value.push_back(rawData.substr(start, end - start));
	_str_pos = field_end + 2;

	return true;
}

//Need to add header field length limits, to cover vulnerability from insanely long header attacks
//We only check in the header in case we don't find the cr lf. Recv already has
// a layer of protection by reading the data received in chunks
bool HttpParser::parseHeader(std::string& rawData, HttpMessage& msg){
	if (checkParsingStatus(Header) == true)
		return true;
	if (checkParsingStatus(Start_line) == false || _str_pos >= rawData.size())
		return false;

	size_t header_end = rawData.find("\r\n\r\n", _str_pos);
	if (header_end == std::string::npos){
		if (rawData.size() >= _header_size_limit)
			throw (std::exception());
		return false;
	}
	
	while (_str_pos < header_end){
		std::string field_name;
		std::list<std::string> field_value;

		if (!extractFieldName(rawData, field_name) ||
			!extractFieldValue(rawData, field_value))
			return false;
		msg.addHeader(field_name, field_value);
	}
	rawData.erase(0, header_end + 4);
	_str_pos = 0;
	setParsingStatus(Header);
	return true;
}

bool HttpParser::validateHostField(std::list<std::string>& value){
	if (value.size() != 1)
		throw(std::exception());
	return true;
}

bool HttpParser::validateContentLengthField(std::list<std::string>& value){
	typedef std::string::const_iterator citer_t;
	if (value.size() != 1)
				throw (std::exception());
			
	const std::string& clen_str = value.front();
	for (citer_t cit = clen_str.begin(); cit != clen_str.end(); ++cit){
		if (!(*cit >= '0' && *cit <= '9'))
			throw (std::exception());
	}
	setBodyParsingProtocol(Content_length);
	if (checkBodyParsingProtocol() == false)
		throw (std::exception());
	return true;
}

bool HttpParser::validateTransferEncodingField(std::list<std::string>& value){
	if (value.size() != 1)
		throw (std::exception());
	toLower(value.front());
	if (value.front() != "chunked")
		throw(std::exception());
	setBodyParsingProtocol(Transfer_encoding);
	if (checkBodyParsingProtocol() == false);
		throw (std::exception());
	return true;
}

bool HttpParser::validateConnectionField(std::list<std::string>& value){
	if (value.size() != 1)
		throw (std::exception());
	toLower(value.front());
	if (value.front() != "close" || value.front() != "keep-alive")
		throw (std::exception());
	return true;
}

bool HttpParser::validateContentTypeField(std::list<std::string>& value){
	if (value.size() != 1)
		throw(std::exception());
	return true;
}

bool HttpParser::validateExpectField(std::list<std::string>& value){
	toLower(value.front());
	if (value.front() == "100-continue")
		throw (std::exception());//100 Continue\r\n\r\n response
	return true;
}

bool HttpParser::validateHeader(header_t& header){
	for (header_t::iterator it = header.begin(); it != header.end(); ++it){
		const std::string& key =  it->first;
		std::list<std::string>& value = it->second;

		if (key == "host")
			validateHostField(value);
		else if (key == "content-length")
			validateContentLengthField(value);
		else if (key == "transfer-encoding")
			validateTransferEncodingField(value);
		else if (key == "connection")
			validateConnectionField(value);
		else if (key == "content-type")	
			validateContentTypeField(value);
		else if (key =="expect")
			validateExpectField(value);
	}
	if (checkBodyParsingProtocol() == false)
		throw (std::exception());
}

bool HttpParser::parseBodyLength(std::string& rawData, HttpMessage& msg, header_t header){
	if (checkParsingStatus(Body) == true)
		return true;

	size_t content_length = std::atoll((header.at("CONTENT-LENGTH").front().c_str()));
		
	if (content_length > _body_size_limit)
		throw (std::exception());
		
	size_t bytes_remaining = content_length - _bytes_read;
	if (bytes_remaining == 0){
		setParsingStatus(Body);
		return true;
	}
	size_t bytes_to_read = std::min(rawData.size(), bytes_remaining);

	std::string str = rawData.substr(0, bytes_to_read);
	msg.appendBody(str);
	_bytes_read += bytes_to_read;
	rawData.erase(0, bytes_to_read);
	return true;
}

bool HttpParser::extractHex(std::string& hex_str){
	size_t res = 0;
	const size_t max_size_t = std::numeric_limits<size_t>::max();

	for (size_t i = 0; i < hex_str.size(); ++i){
		char c = hex_str[i];
		size_t digit;

		if (c >= '0' && c <= '9')
			digit = static_cast<size_t>(c - '0');
		else if (c >= 'a' && c <= 'f')
			digit = static_cast<size_t>(c - 'a' + 10);
		else if (c >= 'A' && c <= 'F')
			digit = static_cast<size_t>(c - 'A' + 10);
		else
			throw(std::exception());
		
		if (res >= (max_size_t - digit) / 16)
			throw(std::exception());
		
		res = res * 16 + digit;
	}

	_chunk_size = res;
	if (_chunk_size >= _body_size_limit - _bytes_read
		|| _chunk_size >= _chunk_size_limit - _bytes_read)
		throw (std::exception());

	return true;
}

bool HttpParser::parseChunkSize(std::string& rawData, HttpMessage& msg){
	if (checkEncodingStatus(Chunk_size) == true)
		return true;

	size_t size_line_end = rawData.find("\r\n");
	if (size_line_end == std::string::npos){
		if (rawData.size() >= _chunk_size_limit || _bytes_read >= _body_size_limit)
			throw (std::exception());
		return false;
	}

	_bytes_read += size_line_end;
	std::string hex_str;
	
	size_t extension_start = rawData.find(";");
	if (extension_start != std::string::npos){
		if (rawData.find('\n') != size_line_end + 1
			|| (rawData.find('\r') != size_line_end && rawData.find('\r') != std::string::npos))
			throw(std::exception());
		hex_str = rawData.substr(0, extension_start);
		rawData.erase(extension_start, size_line_end - extension_start);
		size_line_end = rawData.find("\r\n");
	}
	else
		hex_str = rawData.substr(0, size_line_end);

	if (hex_str.empty())
		throw(std::exception());
	
	extractHex(hex_str);
	setEncodingStatus(Chunk_size);
	rawData.erase(0, size_line_end + 2);
	return true;
}

bool HttpParser::parseChunkData(std::string& rawData, HttpMessage& msg){
	if (checkEncodingStatus(Chunk_data) == true)
		return true;
	if (checkEncodingStatus(Chunk_size) == false)
		return false;

	size_t chunk_remaining = _chunk_size - _chunk_bytes_read;
	size_t bytes_to_read = std::min(rawData.size(), chunk_remaining);
	
	std::string str = rawData.substr(0, bytes_to_read);
	msg.appendBody(str);
	_chunk_bytes_read += bytes_to_read;
	_bytes_read += bytes_to_read;
	rawData.erase(0, bytes_to_read);

	if (chunk_remaining == 0)
		setEncodingStatus(Chunk_data);
	return checkEncodingStatus(Chunk_data);
}

bool HttpParser::parseChunkDataCrlf(std::string& rawData, HttpMessage& msg){
	if (checkEncodingStatus(Chunk_data_crlf) == true)
		return true;
	if (checkEncodingStatus(Chunk_data) == false)
		return false;
	if (rawData.size() < 2)
		return false;

	std::string data_crlf = rawData.substr(0, 2);
	if (data_crlf != "\r\n")
		throw (std::exception());
	_chunk_bytes_read += 2;
	_bytes_read += 2;
	rawData.erase(0, 2);
	setEncodingStatus(Chunk_data_crlf);
	return true;
}

//We will be discarding the trailer. As per RFC 9112 we can ignore and discard them.
bool HttpParser::parseChunkTrailer(std::string& rawData, HttpMessage& msg){
	if (checkEncodingStatus(Chunk_trailers) == true)
		return true;
	if (checkEncodingStatus(Chunk_data_crlf) == false)
		return false;

	if (rawData.size() >= _body_size_limit - _bytes_read)
		throw (std::exception());
	size_t trailer_end = rawData.find("\r\n");
	if (trailer_end == std::string::npos)
		return false;
	if (trailer_end == 0){
		rawData.erase(0, 2);
		setEncodingStatus(Chunk_trailers);
		return true;
	}

	rawData.erase(0, trailer_end + 2);
	return false;
}

bool HttpParser::parseBodyEncoding(std::string& rawData, HttpMessage& msg){
	if (checkParsingStatus(Body) == true)
		return false;

	parseChunkSize(rawData, msg);
	parseChunkData(rawData, msg);
	parseChunkDataCrlf(rawData, msg);
	parseChunkTrailer(rawData, msg);
	if (_encoding_status.all() == true){
		setParsingStatus(Body);
		return true;
	}
	return false;
}

bool HttpParser::parseBody(std::string& rawData, HttpMessage& msg)
{
	if (checkParsingStatus(Header) == false)
		return false;
	if (checkParsingStatus(Body) == true)
		return true;

	header_t header = msg.getHeader();

	if (header.find("CONTENT-LENGTH") != header.end())
		parseBodyLength(rawData, msg, header);
	else if (header.find("TRANSFER-ENCODING") != header.end())
		parseBodyEncoding(rawData, msg);

	setParsingStatus(Complete);
	return true;
}

bool HttpParser::parseHttpRequest(std::string& rawData, HttpRequest& req){
	if (checkParsingStatus(Complete) == true)
		return true;
	
	parseRequestLine(rawData, req);
	parseHeader(rawData, req);
	parseBody(rawData, req);
}
