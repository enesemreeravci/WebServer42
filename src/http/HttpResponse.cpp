/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 13:54:59 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/28 16:10:53 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpResponse.hpp"
#include "HttpRequest.hpp"

bool HttpResponse::setDate(){
	time_t ts;
	std::stringstream oss;
	struct tm* utc;

	time(&ts);
	utc = std::gmtime(&ts);
	if (utc == NULL)
		return false;

	switch(utc->tm_wday){
		case 0:
			oss << "Sun, ";
			break;
		case 1:
			oss << "Mon, ";
			break;
		case 2:
			oss << "Tue, ";
			break;
		case 3:
			oss << "Wed, ";
			break; 
		case 4: 
			oss << "Thu, ";
			break;
		case 5:
			oss << "Fri, ";
			break;
		case 6:
			oss << "Sat, ";
			break;
	}
	oss << utc->tm_mday << ' ';

	switch (utc->tm_mon){
		case 0:
			oss << "Jan ";
			break;
		case 1:
			oss << "Feb ";
			break;
		case 2:
			oss << "Mar ";
			break;
		case 3:
			oss << "Apr ";
			break;
		case 4:
			oss << "May ";
			break;
		case 5:
			oss << "Jun ";
			break;
		case 6:
			oss << "Jul ";
			break;
		case 7:
			oss << "Aug ";
			break;
		case 8:
			oss << "Sep ";
			break;
		case 9:
			oss << "Oct ";
			break;
		case 10:
			oss << "Nov ";
			break;
		case 11:
			oss << "Dec ";
			break;
	}
	oss << (1900 + utc->tm_year) << ' ' << utc->tm_hour << ':'
		<< utc->tm_min << ':' << utc->tm_sec << " GMT";
	std::list<std::string> date;

	date.push_front(oss.str());
	addHeader("Date", date);
	return true;
}

bool HttpResponse::setConnection(const std::string& type){
	std::list<std::string> value;

	value.push_back(type);
	addHeader("Connection", value);
	return true;
}

bool HttpResponse::setContentType(const std::string& filepath){
	MimeTable types;
	std::list<std::string> value;

	value.push_back(types.getType(filepath));
	addHeader("Content-Type", value);
	return true;
}

bool HttpResponse::setContentLength(){
	std::list<std::string> value;
	if (_body_fd == -1){
		value.push_back("0");
		addHeader("Content-Length", value);
		return true;
	}
	
	struct stat st;
	if (::fstat(_body_fd, &st) != 0)
		return false;
	std::stringstream oss;

	oss << st.st_size;
	value.push_back(oss.str());
	addHeader("Content-Length", value);
	return true;
}

void HttpResponse::setAllow(){
	std::list<std::string> value;

	value.push_back("POST");
	value.push_back("GET");
	value.push_back("DELETE");
	addHeader("Allow", value);
}

bool HttpResponse::setLocation(const std::string& filepath){
	std::list<std::string> value;

	value.push_back(filepath + "/");
	addHeader("Location", value);
	return true;
}

HttpResponse::HttpResponse(const ServerConfig& config)
	: HttpMessage()
{
	setSelectedConfig(config);
}

HttpResponse::HttpResponse(const ServerConfig& config, unsigned int status_code)
	: HttpMessage(status_code)
	, _version("HTTP/1.1")
{
	setSelectedConfig(config);
	setErrorResponse(status_code);
}

HttpResponse::HttpResponse(const ServerConfig& config, const HttpRequest& req, unsigned int status_code)
	: HttpMessage(status_code)
	, _version(req.getVersion())
{
	setSelectedConfig(config);
	setDefaultResponse(req, status_code);
}

HttpResponse::~HttpResponse(){}

const std::string& HttpResponse::getVersion() const{
	return _version;
}

const std::string& HttpResponse::getStatusCode() const{
	return _status_code;
}

const std::string& HttpResponse::getReasonPhrase() const{
	return _reason_phrase;
}

void HttpResponse::setVersion(const std::string& version){
	_version = version;
}

void HttpResponse::setStatusCode(const std::string& status_code){
	_status_code = status_code;
}

void HttpResponse::setReasonPhrase(const std::string& reason_phrase){
	_reason_phrase = reason_phrase;
}

bool HttpResponse::setErrorResponse(unsigned int status_code){
	std::stringstream oss;
	std::string reason_phrase;
	std::string filepath;
	unsigned int response_status = status_code;

	if (status_code >= 400 && status_code < 500){
		reason_phrase = "Bad Request";
		filepath = getSelectedConfig().errorPages.at(400);
		switch(status_code){
			case 400:
				break;
			case 403:
				reason_phrase = "Forbidden";
				filepath = getSelectedConfig().errorPages.at(403);
				break;
			case 404:
				reason_phrase = "Not Found";
				filepath = getSelectedConfig().errorPages.at(404);
				break;
			case 405:
				reason_phrase = "Method Not Allowed";
				filepath = getSelectedConfig().errorPages.at(405);
				setAllow();
				break;
			case 408:
				reason_phrase = "Request Timeout";
				filepath = getSelectedConfig().errorPages.at(408);
				break;
			case 413:
				reason_phrase = "Content Too Large";
				filepath = getSelectedConfig().errorPages.at(413);
				break;
			case 414:
				reason_phrase = "URI Too Long";
				filepath = getSelectedConfig().errorPages.at(414);
				break;
			case 417:
				reason_phrase = "Expectation Failed";
				filepath = getSelectedConfig().errorPages.at(417);
				break;
			default:
				response_status = 400;
				break;
		}
	}
	else if (status_code >= 500 && status_code < 600){
		reason_phrase = "Internal Server Error";
		filepath = getSelectedConfig().errorPages.at(500);
		switch(status_code){
			case 500:
				break;
			case 501:
				reason_phrase = "Not Implemented";
				filepath = getSelectedConfig().errorPages.at(501);
				break;
			case 502:
				reason_phrase = "Bad Gateway";
				filepath = getSelectedConfig().errorPages.at(502);
				break;
			case 504:
				reason_phrase = "Gateway Timeout";
				filepath = getSelectedConfig().errorPages.at(504);
				break;
			case 505:
				reason_phrase = "HTTP Version Not Supported";
				filepath = getSelectedConfig().errorPages.at(505);
				break;
			default:
				response_status = 500;
				break;
		}
	}
	else
		return false;
	oss << response_status;
	setDate();
	setStatusCode(oss.str());
	setReasonPhrase(reason_phrase);
	setStartLine();
	(status_code == 408 || status_code == 413)
		? setConnection("close")
		: setConnection("keep-alive");
	_body_fd = ::open(filepath.c_str(), O_RDONLY);
	if (_body_fd < 0)
		return false;
	_body = getBodyStr();
	setContentType(filepath);
	setContentLength();
	close(_body_fd);
	_body_fd = -1;
	return true;
}

bool HttpResponse::setDefaultResponse(const HttpRequest& req, unsigned int status_code){
	std::stringstream oss;
	std::string reason_phrase;
	
	if (status_code >= 100 && status_code < 200){
		switch (status_code){
			case 100:
				reason_phrase = "Continue";
				break;
		}
	}
	else if (status_code >= 200 && status_code < 300){
		switch (status_code){
			case 200:
				reason_phrase = "OK";//On successful GET or POST returning a response body
				break;
			case 201:
				reason_phrase = "Created";//On successfull POST writing a new reasource
				break;
			case 204:
				reason_phrase = "No Content";//On Successfull DELETE
				break;
		}
		if (status_code != 204){
			const std::string& filepath = req.getRoute().resolvedPath;
			_body_fd = ::open(filepath.c_str(), O_RDONLY);
			if (_body_fd < 0)
				return false;
			_body = getBodyStr();
			setContentType(filepath);
			setContentLength();
			close(_body_fd);
			_body_fd = -1;
		}
	}
	else if (status_code >= 300 && status_code < 400){
		switch (status_code){
			case 301://Requires a Location header in the response. CGI returns a header like that 
				reason_phrase = "Moved Permanently";
				break;
			case 302:
				reason_phrase = "Found";
				break;
			case 303:
				reason_phrase = "See Other";
				break;
			case 307:
				reason_phrase = "Temporary Redirect";
				break;
		}
		setDate();
		setContentLength();
		setLocation(req.getTarget().getPath());
		(status_code == 301 || status_code == 303) 
			? setConnection("keep-alive")
			: setConnection("close");
	}
	else
		return false;
	oss << status_code;
	setReasonPhrase(reason_phrase);
	setStatusCode(oss.str());
	setStartLine();
	return true;
}

void HttpResponse::openBodyFd(const std::string& filename){
	_body_fd = open(filename.c_str(), O_RDONLY);
	if (_body_fd < 0)
		return ;
}

std::string HttpResponse::generateFormatedResponse() const{
	std::stringstream res_str;

	res_str << getStartLine() << "\r\n" << getFormatedHeaderStr() << "\r\n" << getBodyStr();
	return res_str.str();
}

std::string HttpResponse::generateFormatedResponse(const std::string& cgi_output){
	size_t sepPos = cgi_output.find("\r\n\r\n");
    size_t sepLen = 4;

    // Fallback to LF-only separator if script printed "\n\n" instead of "\r\n\r\n"
    if (sepPos == std::string::npos)
    {
        sepPos = cgi_output.find("\n\n");
        sepLen = 2;
    }

    // RFC 3875: If there is no header-body separator, the CGI output is invalid
    if (sepPos == std::string::npos){
		HttpResponse res = HttpResponse(getSelectedConfig(), 502);
		return res.generateFormatedResponse();
    }

    std::string rawHeaders = cgi_output.substr(0, sepPos);
    std::string body = cgi_output.substr(sepPos + sepLen);

    std::string statusLine = "200 OK";
    bool hasContentLength = false;
    std::string cleanHeaders = "";

    // Parse rawHeaders line by line
    size_t start = 0;
    while (start < rawHeaders.size())
    {
        size_t end = rawHeaders.find('\n', start);
        std::string line;

        if (end == std::string::npos)
        {
            line = rawHeaders.substr(start);
            start = rawHeaders.size();
        }
        else
        {
            line = rawHeaders.substr(start, end - start);
            start = end + 1;
        }

        // Strip trailing '\r' if the line ended with CRLF
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);

        if (line.empty())
            continue;

        // Check if CGI script specified a custom "Status:" header (e.g., "Status: 404 Not Found")
        if (line.compare(0, 7, "Status:") == 0 || line.compare(0, 7, "status:") == 0)
        {
            size_t valStart = line.find_first_not_of(" \t", 7);
            if (valStart != std::string::npos)
                statusLine = line.substr(valStart);
            // Do not add "Status:" to HTTP response headers; it goes into the HTTP status line
        }
        else
        {
            if (line.compare(0, 15, "Content-Length:") == 0 || line.compare(0, 15, "content-length:") == 0)
                hasContentLength = true;

            cleanHeaders += line + "\r\n";
        }
    }

    // Add Content-Length if the CGI script did not provide one
    if (!hasContentLength)
        cleanHeaders += "Content-Length: " + Utils::toString(body.size()) + "\r\n";

    cleanHeaders += "Connection: close\r\n";

    return "HTTP/1.1 " + statusLine + "\r\n" + cleanHeaders + "\r\n" + body;
}

void HttpResponse::setStartLine(){
	if (_reason_phrase.empty() == true || _reason_phrase == "")
		_start_line = _version + " " + _status_code;
	else
		_start_line = _version + " " + _status_code + " " + _reason_phrase;
}
