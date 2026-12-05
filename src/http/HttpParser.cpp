#include "../../include/http/HttpParser.hpp"

/*
rawData:
"GET /index.html HTTP/1.1\r\nHost: localhost\r\n\r\n"

requestLine:
"GET /index.html HTTP/1.1"
*/

void HttpParser::setParsingStatus(ParseState state){
	_parsing_status.set(static_cast<size_t>(state));
}

void HttpParser::setEncodingStatus(EncodingState state){
	_encoding_status.set(static_cast<size_t>(state));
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
    return ((c >= '0' && c <= '9')
			|| (c >= 'A' && c <= 'Z')
        	|| (c >= 'a' && c <= 'z')
        	|| c == '!' || c == '#' || c == '$' || c == '%'
        	|| c == '&' || c == '\'' || c == '*' || c == '+'
        	|| c == '-' || c == '.' || c == '^' || c == '_'
        	|| c == '`' || c == '|' || c == '~');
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

HttpParser::HttpParser()
	: _start_line_size_limit(8162)
	, _header_size_limit(8162)
	, _body_size_limit(1048576)
	, _bytes_read(0)
	, _str_pos(0)
{
	_parsing_status.reset();
	_encoding_status.reset();
}

HttpParser::~HttpParser(){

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
	for (std::string::iterator it = field_name.begin(); it != field_name.end(); ++it){
    if (*it >= 'a' && *it <= 'z')
        *it = static_cast<char>(*it + 'A' - 'a');
	}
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

bool HttpParser::parseBodyLength(std::string& rawData, HttpMessage& msg, header_t header){
	size_t content_length = std::atoll((header.at("CONTENT-LENGTH").front().c_str()));
		
	if (content_length > _body_size_limit)
		throw (std::exception());
		
	size_t bytes_remaining = content_length - _bytes_read;
	size_t bytes_to_read = std::min(rawData.size(), bytes_remaining);

	std::string str = rawData.substr(0, bytes_to_read);
	msg.appendBody(str);
	_bytes_read += bytes_to_read;
	rawData.erase(0, bytes_to_read);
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

	size_t extension_start = rawData.find(";");
	if (extension_start != std::string::npos){
		if (rawData.find('\n') != std::string::npos
			|| (rawData.find('\r') != size_line_end && rawData.find('\r') != std::string::npos)
			|| rawData.find('-', 0, extension_start) != std::string::npos)
			throw(std::exception());
		rawData.erase(extension_start, size_line_end - extension_start);
		size_line_end = rawData.find("\r\n");
	}

	_chunk_size = static_cast<size_t>(std::strtoul(rawData.c_str(), nullptr, 16));
	if (_chunk_size >= _body_size_limit - _bytes_read
		|| _chunk_size >= _chunk_size_limit - _bytes_read)
		throw (std::exception());
	setEncodingStatus(Chunk_size);
	rawData.erase(0, size_line_end + 2);
	return true;
}

bool HttpParser::parseChunkData(std::string& rawData, HttpMessage& msg){
	if (checkEncodingStatus(Chunk_data) == true)
		return true;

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

bool HttpParser::parseChunkTrailer(std::string& rawData, HttpMessage& msg){

}

bool HttpParser::parseBodyEncoding(std::string& rawData, HttpMessage& msg){
	parseChunkSize(rawData, msg);
	parseChunkData(rawData, msg);
	parseChunkDataCrlf(rawData, msg);
}

bool HttpParser::parseBody(std::string& rawData, HttpMessage& msg)
{
	if (checkParsingStatus(Start_line) == false
		|| checkParsingStatus(Header) == false)
		return false;
	if (checkParsingStatus(Body) == true)
		return true;

	header_t header = msg.getHeader();

	if (header.find("CONTENT-LENGTH") != header.end())
		parseBodyLength(rawData, msg, header);
	else if (header.find("TRANSFER-ENCODING") != header.end())
		parseBodyEncoding(rawData, msg);

	_bytes_read = 0;
}