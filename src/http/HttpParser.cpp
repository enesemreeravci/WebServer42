/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpParser.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 16:03:47 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/30 16:32:58 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpParser.hpp"
#include "HttpExceptions.hpp"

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

void HttpParser::setClientServerPort(int client_server_port){
	_client_server_port = client_server_port;
}

bool HttpParser::checkBodyParsingProtocol(BodyParsingProtocol protocol) const{
	return (_body_parsing_protocol.test(static_cast<size_t>(protocol)) == 1);
}

bool HttpParser::checkParsingStatus(ParseState state) const{
	return _parsing_status.test(static_cast<size_t>(state));
}

bool HttpParser::checkEncodingStatus(EncodingState state) const{
	return _encoding_status.test(static_cast<size_t>(state));
}

//Unsupported status_codes should be handled as their x00 parent
// e.g. 523 is unrecognised so it treats it as a 500 
bool HttpParser::isValidStatusCode(const std::string& status_code) const{
	typedef std::string::const_iterator citer_t;

	if (status_code.size() != 3)
		return false;

	for (citer_t cit = status_code.begin(); cit != status_code.end(); ++cit){
		if (*cit < '1' || *cit > '5')
			return false;
	}
	return true;
}

bool HttpParser::isValidReasonPhrase(const std::string& reason_phrase) const{
	typedef std::string::const_iterator citer_t;

	for (citer_t cit = reason_phrase.begin(); cit != reason_phrase.end(); ++cit){
		unsigned char c = static_cast<unsigned char>(*cit);
		bool is_valid = ((c == 9) || (c >= 32 && c <= 126) || (c >= 128));

		if (!is_valid)
			return false;
	}
	return true;
}

bool HttpParser::isValidMethod(const std::string& method) const{
	return (method == "GET" || method == "POST" || method == "DELETE");
}

bool HttpParser::isValidOriginForm(const HttpRequestTarget& target){
	return(isValidPath(target.getPath()));
}

void HttpParser::decodeHex(std::string& hex_str){
    size_t res = 0;
	const size_t max_size_t = std::numeric_limits<size_t>::max();
    std::string allowed_chars = "-._~!$&'()*+,;=?:@";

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
			throw(BadRequestException(*_selected_config));
		
		if (res >= (max_size_t - digit) / 16)
			throw(BadRequestException(*_selected_config));
		
		res = res * 16 + digit;
	}

    unsigned char c = static_cast<unsigned char>(res);
    if (std::isalnum(c) == 0  && allowed_chars.find(c) == std::string::npos)
        throw (BadRequestException(*_selected_config));
    hex_str = c;
}

void HttpParser::decodePath(std::string& path){
    if (path.empty())
        return ;
    
    std::string allowed_chars = "-._~!$&'()*+,;=/?:@";
    bool    in_hex = false;
    size_t  hex_digits = 0;
    for (std::string::iterator it = path.begin(); it != path.end(); ++it){
        char c = *it;

        if (hex_digits == 2){
            std::string hex_str(it - 2, it);
            decodeHex(hex_str);
            path.replace(it - 2, it, hex_str);
            hex_digits = 0;
            in_hex = false;
        }
        if (in_hex == true){
            if (std::isdigit(c) == 0 && !(c >= 'a' && c <= 'f') && !(c >= 'A' && c <= 'F'))
				throw(BadRequestException(*_selected_config));
			hex_digits += 1;
			continue;
        }
        if (c == '%'){
            in_hex = true;
            continue;
        }
        if (std::isalnum(c) == 0  && allowed_chars.find(c) == std::string::npos)
			throw(BadRequestException(*_selected_config));
    }
}

bool HttpParser::isValidPath(const std::string& path){
	if (path.empty() || path == "" || path.find('?') != std::string::npos)
		return false;
	if (path == "/")
		return true;

	size_t cur_dir = 0;
	ssize_t depth = 0;
	size_t path_len = path.size();
	while (cur_dir < path_len){
		size_t next_dir = path.find('/', cur_dir + 1);
		if (next_dir == std::string::npos)
			next_dir = path_len;

		std::string dir_name = path.substr(cur_dir + 1, next_dir - cur_dir - 1);
		if (dir_name.empty() || dir_name == "")
			return false;
		if (dir_name != "..")
			depth += 1;
		else
			depth -= 1;
		if (depth < 0)
			return false;
		cur_dir = next_dir;
	}
	return true;
}

bool HttpParser::isValidPort(const std::string& port){
	if (port.empty() || port == "")
		return true;
	for (std::string::const_iterator cit = port.begin(); cit != port.end(); ++cit){
		char c = *cit;
		if (!std::isdigit(c))
			return false;
	}

	long port_num = std::strtol(port.c_str(), NULL, 10);
	if (port_num >= PORT_LIMIT)
		return false;
	return true;
}

bool HttpParser::checkHostUserinfo(const std::string& host){
	size_t at_char = host.find('@');
	if (at_char == std::string::npos)
		return true;
	return false;
}

bool HttpParser::checkHostIpv6(const std::string& host){
	size_t bracket_open = host.find('[');
	size_t bracket_close = host.find(']');
	if (bracket_open == std::string::npos){
		if (bracket_close == std::string::npos && host.find(':') == std::string::npos)
			return true;
		return false;
	}
	else{
		if (bracket_close == std::string::npos)
			return false;
		size_t colon_count = 0;
		for (size_t i = bracket_open; i < bracket_close; ++i){
			char c = host[i];
			if (c == ':'){
				colon_count += 1;
				continue;
			}
			if (std::isdigit(c) == 0 && !(c >= 'a' && c <= 'f') && !(c >= 'A' && c <= 'F'))
				return false;
		}
		return (colon_count == 2);
	}
}

bool HttpParser::isValidAbsoluteForm(const HttpRequestTarget& target){
	if (target.getScheme() != "http")
		return false;

	std::string host = target.getHost();
	if (host.empty() || host == "" || !checkHostUserinfo(host) || !checkHostIpv6(host))
		return false;
	if (isValidPort(target.getPort()) == false)
		return false;
	return true;
}

bool HttpParser::isValidTarget(const std::string& target){
	if (target.empty())
		return false;
	
	std::string allowed_chars = "-._~!$&'()*+,;=/?:@";
	bool in_hex = false;
	size_t hex_digits = 0;
	for (std::string::const_iterator cit = target.begin(); cit != target.end(); ++cit){
		char c = *cit;

		if (hex_digits == 2){
			in_hex = false;
			hex_digits = 0;
		}
		if (in_hex == true){
			if (std::isdigit(c) == 0 && !(c >= 'a' && c <= 'f') && !(c >= 'A' && c <= 'F'))
				return false;
			hex_digits += 1;
			continue;
		}
		if (c == '%'){
			in_hex = true;
			continue;
		}
		if (std::isalnum(c) == 0  && allowed_chars.find(c) == std::string::npos)
			return false;
	}
	if (in_hex == true)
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

bool HttpParser::extractStatusCode(const std::string& rawData, HttpResponse& res){
	if (_str_pos >= rawData.size() || rawData[_str_pos] == ' ')
		return false;

	size_t end = rawData.find(' ', _str_pos);
	if (end == std::string::npos)
		end = rawData.find("\r\n", _str_pos);
	
	if (end == std::string::npos)
		throw (BadRequestException(*_selected_config));
	
	std::string status_code = rawData.substr(_str_pos, end - _str_pos);
	_str_pos = end;
	if (isValidStatusCode(status_code) == false)
		throw (BadRequestException(*_selected_config));
	res.setStatusCode(status_code);
	return true;
}

bool HttpParser::extractReasonPhrase(const std::string& rawData, HttpResponse& res){
	if (_str_pos >= rawData.size() || rawData[_str_pos] == ' ')
		return false;

	size_t end = rawData.find("\r\n");
	if (end == std::string::npos)
		throw(BadRequestException(*_selected_config));

	if (_str_pos == end){
		_str_pos = end + 2;
		return true;
	}
	_str_pos += 1;

	std::string reason_phrase = rawData.substr(_str_pos, end - _str_pos);
	_str_pos = end + 2;
	if (isValidReasonPhrase(reason_phrase) == false)
		throw (BadRequestException(*_selected_config));
	res.setReasonPhrase(reason_phrase);
	return true;
}

bool HttpParser::extractVersion(const std::string& rawData, HttpResponse& res){
	if (_str_pos >= rawData.size() || rawData[_str_pos] == ' ')
		return false;

	size_t end = rawData.find(' ', _str_pos);
	if (end == std::string::npos)
		return false;
	
	std::string version = rawData.substr(_str_pos, end - _str_pos);
	_str_pos = end + 1;
	if (isValidVersion(version) == false)
		throw (HttpVersionNotSupportedException(*_selected_config));
	res.setVersion(version);
	return true;
}

bool HttpParser::extractMethod(const std::string& rawData, HttpRequest&  req){
	if (_str_pos >= rawData.size() || rawData[_str_pos] == ' ')
		throw(NotImplementedException(*_selected_config));
	
	size_t end = rawData.find(' ', _str_pos);
	if (end == std::string::npos)
		return false;
	
	std::string method = rawData.substr(_str_pos, end - _str_pos);
	_str_pos = end + 1;
	if (isValidMethod(method) == false)
		throw(NotImplementedException(*_selected_config));
	req.setMethod(method);
	return true;
}

RequestTargetType HttpParser::determineTargetForm(const std::string& target){
	if (target[0] == '/')
		return Origin_form;
	std::string target_copy = std::string(target);
	if (target_copy.empty() == true)
		return Invalid_form;

	toLower(target_copy);
	size_t http_patern = target_copy.find("http://");
	size_t https_patern = target_copy.find("https://");
	if (http_patern == std::string::npos && https_patern == std::string::npos)
		return Invalid_form;
	else
		return Absolute_form;
}

bool HttpParser::extractOriginForm(const std::string& target, HttpRequest& req){
	std::map<std::string, std::string> target_map;
	target_map["target"] = target.substr(0, target.length());
	
	size_t path_end = target.find("?");
	std::string path;
	std::string query;
	if (path_end == std::string::npos){
		path = target.substr(0, target.length());
		query = "";
	}
	else{
		path = target.substr(0, path_end);
		query = target.substr(path_end + 1, target.length() - path_end - 1);
	}
	decodePath(path);
	target_map["path"] = path;
	target_map["query"] = query;
	req.setTarget(target_map);
	if (isValidOriginForm(req.getTarget()) == false)
		throw(BadRequestException(*_selected_config));
	return true;
}

//I'm sorry for that :/
bool HttpParser::extractAbsoluteForm(const std::string& target, HttpRequest& req){
	std::map<std::string, std::string> target_map;
	target_map["target"] = target.substr(0, target.length());

	size_t scheme_end = target.find("://");
	if (scheme_end == std::string::npos)
		throw(BadRequestException(*_selected_config));
	
	target_map["scheme"] = target.substr(0, scheme_end);
	toLower(target_map["scheme"]);
	size_t authority_start = scheme_end + 3;
	size_t authority_end = target.find_first_of("/?", authority_start);
	if (authority_end == std::string::npos)
		authority_end = target.size();

	std::string authority = target.substr(authority_start, authority_end - authority_start);
	size_t port_start = authority.rfind(':');
	size_t last_bracket = authority.rfind(']');
	if (last_bracket != std::string::npos && port_start < last_bracket)
		port_start = std::string::npos;
	if (port_start == std::string::npos){
		target_map["host"] = authority;
		target_map["port"] = "";
	}
	else{
		target_map["host"] = authority.substr(0, port_start);
		target_map["port"] = authority.substr(port_start + 1);
	}
	toLower(target_map["host"]);

	size_t path_start = target.find('/', authority_end);
	size_t query_start = target.find('?', authority_end);
	if (path_start == std::string::npos){
		target_map["path"] = "/";
		if (query_start == std::string::npos)
			target_map["query"] = "";
		else
			target_map["query"] = target.substr(query_start + 1);
	}
	else if (query_start == std::string::npos){
		target_map["path"] = target.substr(path_start);
		target_map["query"] = "";
	}
	else{
		if (query_start < path_start)
			target_map["path"] = "/";
		else
			target_map["path"] = target.substr(path_start, query_start - path_start);
		target_map["query"] = target.substr(query_start + 1);
	}
	decodePath(target_map["path"]);
	req.setTarget(target_map);
	if (isValidAbsoluteForm(req.getTarget()) == false)
		throw(BadRequestException(*_selected_config));
	return true;
}

bool HttpParser::extractTarget(const std::string& rawData, HttpRequest& req){
	if (_str_pos >= rawData.size() || rawData[_str_pos] == ' ')
		throw(URITooLongException(*_selected_config));

	size_t end = rawData.find(' ', _str_pos);
	if (end == std::string::npos)
		return false;
	
	std::string target = rawData.substr(_str_pos, end - _str_pos);
	_str_pos = end + 1;
	if (isValidTarget(target) == false)
		throw(BadRequestException(*_selected_config));
	
	switch(determineTargetForm(target)){
		case Origin_form:
			extractOriginForm(target, req);
			break ;
		case Absolute_form:
			extractAbsoluteForm(target, req);
			break ;
		case Invalid_form:
			throw(BadRequestException(*_selected_config));
	}
	return true;
}

bool HttpParser::extractVersion(const std::string& rawData, HttpRequest& req){
	if (_str_pos >= rawData.size() || rawData[_str_pos] == ' ')
		throw(HttpVersionNotSupportedException(*_selected_config));

	size_t end = rawData.find("\r\n", _str_pos);
	if (end == std::string::npos)
		return false;
	
	std::string version = rawData.substr(_str_pos, end - _str_pos);
	_str_pos = end + 2;
	if (isValidVersion(version) == false)
		throw(HttpVersionNotSupportedException(*_selected_config));
	req.setVersion(version);
	return true;
}

HttpMessageType HttpParser::determineMessageType(const std::string& rawData){
	size_t end = rawData.find(' ', 0);
	if (end == std::string::npos)
		throw (BadRequestException(*_selected_config));
	
	const std::string& first_arg = rawData.substr(0, end);
	
	if (isValidMethod(first_arg) == true)
		return Request;
	else if (isValidVersion(first_arg) == true)
		return Response;
	else
		return Invalid;
}

bool HttpParser::parseStatusLine(std::string& rawData, HttpResponse& res){
	if (checkParsingStatus(Start_line) == true)
		return true;
	
	size_t cr_lf = rawData.find("\r\n");
	if (cr_lf == std::string::npos){
		if (rawData.size() >= _start_line_size_limit)
			throw (BadRequestException(*_selected_config)); //protection against ram filling attack
		return false;
	}

	if (!extractVersion(rawData, res) 
		|| !extractStatusCode(rawData, res) 
		|| !extractReasonPhrase(rawData, res))
		throw(BadRequestException(*_selected_config));
	
	res.setStartLine();
	rawData.erase(0, cr_lf + 2);
	_str_pos = 0;
	setParsingStatus(Start_line);
	return true;
}

bool HttpParser::parseRequestLine(std::string& rawData, HttpRequest& req){

	if (checkParsingStatus(Start_line) == true)
		return true;

	size_t cr_lf = rawData.find("\r\n");
	if (cr_lf == std::string::npos){
		if (rawData.size() >= _start_line_size_limit)
			throw (BadRequestException(*_selected_config)); //protection against ram filling attack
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

bool HttpParser::parseStartLine(std::string& rawData, HttpMessage& msg){
	if (checkParsingStatus(Complete) == true 
		|| checkParsingStatus(Start_line) == true)
		return (true);

	switch (determineMessageType(rawData)){
		case Response:
			parseStatusLine(rawData, dynamic_cast<HttpResponse&>(msg));
			break;
		case Request:
			parseRequestLine(rawData, dynamic_cast<HttpRequest&>(msg));
			break;
		case Invalid:
			throw(BadRequestException(*_selected_config));//Invalid Method
	}
	return true;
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

bool HttpParser::validateHostField(std::list<std::string>& value){
	if (value.size() != 1)
		throw(BadRequestException(*_selected_config));
	return true;
}

bool HttpParser::validateContentLengthField(std::list<std::string>& value){
	typedef std::string::const_iterator citer_t;
	if (value.size() != 1)
				throw (BadRequestException(*_selected_config));
			
	const std::string& clen_str = value.front();
	for (citer_t cit = clen_str.begin(); cit != clen_str.end(); ++cit){
		if (!(*cit >= '0' && *cit <= '9'))
			throw (BadRequestException(*_selected_config));
	}
	setBodyParsingProtocol(Content_length);
	if (checkBodyParsingProtocol(Transfer_encoding) == true)
		throw (BadRequestException(*_selected_config));
	return true;
}

bool HttpParser::validateTransferEncodingField(std::list<std::string>& value){
	if (value.size() != 1)
		throw (BadRequestException(*_selected_config));
	toLower(value.front());
	if (value.front() != "chunked")
		throw(BadRequestException(*_selected_config));
	setBodyParsingProtocol(Transfer_encoding);
	if (checkBodyParsingProtocol(Content_length) == true)
		throw (BadRequestException(*_selected_config));
	return true;
}

bool HttpParser::validateConnectionField(std::list<std::string>& value){
	if (value.size() != 1)
		throw (BadRequestException(*_selected_config));
	toLower(value.front());
	if (value.front() != "close" && value.front() != "keep-alive")
		throw (BadRequestException(*_selected_config));
	return true;
}

bool HttpParser::validateContentTypeField(std::list<std::string>& value){
	if (value.size() != 1)
		throw(BadRequestException(*_selected_config));
	return true;
}

bool HttpParser::validateExpectField(std::list<std::string>& value){
	toLower(value.front());
	if (value.front() == "100-continue")
		throw (parserException("100"));//100 Continue\r\n\r\n response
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
	if (checkBodyParsingProtocol(Content_length) == false
		&& checkBodyParsingProtocol(Transfer_encoding) == false)
		setParsingStatus(Body);
	
	return true;
}

//Need to add header field length limits, to cover vulnerability from insanely long header attacks
//We only check in the header in case we don't find the cr lf. Recv already has
// a layer of protection by reading the data received in chunks
bool HttpParser::parseHeader(std::string& rawData, HttpRequest& req){
	if (checkParsingStatus(Header) == true)
		return true;
	if (checkParsingStatus(Start_line) == false || _str_pos >= rawData.size())
		return false;

	size_t header_end = rawData.find("\r\n\r\n", _str_pos);
	if (header_end == std::string::npos){
		if (rawData.size() >= _header_size_limit)
			throw (BadRequestException(*_selected_config));
		if (rawData.find("\r\n", _str_pos) == 0){
			setParsingStatus(Header);
			setParsingStatus(Body);
			setParsingStatus(Complete);
			rawData.erase(0, 2);
			return true;
		}
		std::cout << "HERE\n";
		return false;
	}
	
	while (_str_pos < header_end){
		std::string field_name;
		std::list<std::string> field_value;

		if (!extractFieldName(rawData, field_name) ||
			!extractFieldValue(rawData, field_value))
			throw(BadRequestException(*_selected_config));
		req.addHeader(field_name, field_value);
	}
	rawData.erase(0, header_end + 4);
	_str_pos = 0;
	if (validateHeader(req.getHeader()) == true){
		Router router;
		router.resolve(_configs, _client_server_port, req);
		_selected_config = &(router.matchServer(_configs, _client_server_port, req.getHeader().find("host")->second.front()));
		setParsingStatus(Header);
	}
	return checkParsingStatus(Header);
}

bool HttpParser::parseBodyLength(std::string& rawData, HttpMessage& msg, header_t header){
	size_t content_length = std::atoll((header.at("content-length").front().c_str()));
	if (content_length > _body_size_limit)
		throw (ContentTooLargeException(*_selected_config));
	
	if (content_length > RAM_LIMIT && msg.getBodyFd() == -1)
		msg.openBodyFd();
		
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
			throw(BadRequestException(*_selected_config));
		
		if (res >= (max_size_t - digit) / 16)
			throw(BadRequestException(*_selected_config));
		
		res = res * 16 + digit;
	}

	_chunk_size = res;
	if (_chunk_size >= _body_size_limit - _bytes_read
		|| _chunk_size >= _chunk_size_limit)
		throw (ContentTooLargeException(*_selected_config));

	return true;
}

bool HttpParser::parseChunkSize(std::string& rawData){
	if (checkEncodingStatus(Chunk_size) == true)
		return true;

	size_t size_line_end = rawData.find("\r\n");
	if (size_line_end == std::string::npos){
		if (rawData.size() >= _chunk_size_limit || _bytes_read >= _body_size_limit)
			throw (ContentTooLargeException(*_selected_config));
		return false;
	}

	_bytes_read += size_line_end;
	std::string hex_str;
	
	size_t extension_start = rawData.find(";");
	if (extension_start != std::string::npos){
		if (rawData.find('\n') != size_line_end + 1
			|| (rawData.find('\r') != size_line_end && rawData.find('\r') != std::string::npos))
			throw(BadRequestException(*_selected_config));
		hex_str = rawData.substr(0, extension_start);
		rawData.erase(extension_start, size_line_end - extension_start);
		size_line_end = rawData.find("\r\n");
	}
	else
		hex_str = rawData.substr(0, size_line_end);

	if (hex_str.empty())
		throw(BadRequestException(*_selected_config));
	
	extractHex(hex_str);
	setEncodingStatus(Chunk_size);
	if (_chunk_size == 0){
		setEncodingStatus(Chunk_data);
		setEncodingStatus(Chunk_data_crlf);
	}
	rawData.erase(0, size_line_end + 2);
	return true;
}

bool HttpParser::parseChunkData(std::string& rawData, HttpMessage& msg){
	if (checkEncodingStatus(Chunk_data) == true)
		return true;
	if (checkEncodingStatus(Chunk_size) == false)
		return false;

	size_t chunk_remaining = _chunk_size - _chunk_bytes_read;
	if (chunk_remaining == 0)
		setEncodingStatus(Chunk_data);
	size_t bytes_to_read = std::min(rawData.size(), chunk_remaining);
	
	std::string str = rawData.substr(0, bytes_to_read);
	msg.appendBody(str);
	_chunk_bytes_read += bytes_to_read;
	_bytes_read += bytes_to_read;
	rawData.erase(0, bytes_to_read);
	return checkEncodingStatus(Chunk_data);
}

bool HttpParser::parseChunkDataCrlf(std::string& rawData){
	if (checkEncodingStatus(Chunk_data_crlf) == true)
		return true;
	if (checkEncodingStatus(Chunk_data) == false)
		return false;
	if (rawData.size() < 2)
		return false;

	std::string data_crlf = rawData.substr(0, 2);
	if (data_crlf != "\r\n")
		throw (BadRequestException(*_selected_config));
	_bytes_read += 2;
	_chunk_bytes_read = 0;
	rawData.erase(0, 2);
	_encoding_status.reset();
	return true;
}

//We will be discarding the trailer. As per RFC 9112 we can ignore and discard them.
bool HttpParser::parseChunkTrailer(std::string& rawData){
	if (checkEncodingStatus(Chunk_trailers) == true)
		return true;
	if (checkEncodingStatus(Chunk_data_crlf) == false)
		return false;

	if (rawData.size() >= _body_size_limit - _bytes_read)
		throw (ContentTooLargeException(*_selected_config));
	size_t trailer_end = rawData.find("\r\n");
	if (trailer_end == std::string::npos)
		return false;
	if (trailer_end == 0){
		rawData.erase(0, 2);
		setEncodingStatus(Chunk_trailers);
		return true;
	}
	_bytes_read += rawData.size();
	rawData.erase(0, trailer_end + 2);
	return false;
}

bool HttpParser::parseBodyEncoding(std::string& rawData, HttpMessage& msg){
	if (msg.getBodyFd() == -1 && _bytes_read > RAM_LIMIT){
		msg.openBodyFd();
		msg.appendBody(msg.getBody());
		msg.clearBody();
	}
	
	parseChunkSize(rawData);
	parseChunkData(rawData, msg);
	parseChunkDataCrlf(rawData);
	parseChunkTrailer(rawData);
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
	if (checkParsingStatus(Body) == true){
		setParsingStatus(Complete);
		return true;
	}
	header_t header = msg.getHeader();

	if (checkBodyParsingProtocol(Content_length) == true){
		parseBodyLength(rawData, msg, header);
	}
	else if (checkBodyParsingProtocol(Transfer_encoding) == true)
		parseBodyEncoding(rawData, msg);
	else
		setParsingStatus(Body);
	return true;
}

HttpParser::HttpParser(const std::vector<ServerConfig>& configs)
	: _start_line_size_limit(8162)
	, _header_size_limit(8162)
	, _body_size_limit(1048576)
	, _chunk_size_limit(4096)
	, _bytes_read(0)
	, _str_pos(0)
	, _chunk_size(0)
	, _chunk_bytes_read(0)
	, _client_server_port(-1)
	, _configs(configs)
	, _selected_config(NULL)
{
	_body_parsing_protocol.reset();
	_parsing_status.reset();
	_encoding_status.reset();
}

HttpParser::HttpParser(const HttpParser& other)
	: _start_line_size_limit(other._start_line_size_limit)
	, _header_size_limit(other._header_size_limit)
	, _body_size_limit(other._body_size_limit)
	, _chunk_size_limit(other._chunk_size_limit)
	, _bytes_read(other._bytes_read)
	, _str_pos(other._str_pos)
	, _chunk_size(other._chunk_size)
	, _chunk_bytes_read(other._chunk_bytes_read)
	, _client_server_port(other._client_server_port)
	, _configs(other._configs)
	, _selected_config(NULL)
{}

HttpParser::~HttpParser(){}

bool HttpParser::parseHttpMessage(std::string& rawData, HttpMessage& msg){
	if (checkParsingStatus(Complete) == true)
		return true;
	if (_selected_config == NULL){
		Router router;
		_selected_config = &router.matchServer(_configs, _client_server_port, "");
	}
	parseStartLine(rawData, msg);
	parseHeader(rawData, dynamic_cast<HttpRequest&>(msg));
	parseBody(rawData, msg);
	return checkParsingStatus(Complete);
}

bool HttpParser::reset(){
	_bytes_read = 0;
	_str_pos = 0;
	_chunk_size = 0;
	_chunk_bytes_read = 0;
	_body_parsing_protocol.reset();
	_parsing_status.reset();
	_encoding_status.reset();
	return true;
}
