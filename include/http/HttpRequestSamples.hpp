#ifndef HTTP_REQUEST_SAMPLES_HPP
# define HTTP_REQUEST_SAMPLES_HPP

# include <string>
# include <vector>

class HttpRequestSamples
{
	public:
		std::vector<std::string> valid_requests;
		std::vector<std::string> invalid_requests;

		HttpRequestSamples()
		{
			std::string valid_request_1 = "GET / HTTP/1.1\r\nHost: example.com\r\n\r\n";
			std::string valid_request_2 = "GET /index.html?view=full HTTP/1.1\r\nHost: www.example.com\r\n\r\n";
			std::string valid_request_3 = "POST /submit HTTP/1.1\r\nHost: example.com\r\nContent-Length: 11\r\n\r\nHello World";
			std::string valid_request_4 = "DELETE /items/42 HTTP/1.1\r\nHost: api.example.com\r\n\r\n";
			std::string valid_request_5 = "GET /about HTTP/1.0\r\n\r\n";
			std::string valid_request_6 = "POST /comment HTTP/1.1\r\nHost: forum.example.com\r\nContent-Length: 5\r\nContent-Type: text/plain\r\n\r\nHello";
			std::string valid_request_7 = "POST /upload HTTP/1.1\r\nHost: example.com\r\nTransfer-Encoding: chunked\r\n\r\n4\r\nWiki\r\n5\r\npedia\r\n0\r\n\r\n";
			std::string valid_request_8_large_content_length_body = "POST /upload HTTP/1.1\r\nHost: example.com\r\nContent-Length: 65537\r\n\r\n" + std::string(65537, 'a');
			std::string valid_request_9_large_chunked_body = "POST /upload HTTP/1.1\r\nHost: example.com\r\nTransfer-Encoding: chunked\r\n\r\n";

			for (int chunk = 0; chunk < 17; ++chunk)
				valid_request_9_large_chunked_body += "fff\r\n" + std::string(4095, 'a') + "\r\n";
			valid_request_9_large_chunked_body += "0\r\n\r\n";

			valid_requests.push_back(valid_request_1);
			valid_requests.push_back(valid_request_2);
			valid_requests.push_back(valid_request_3);
			valid_requests.push_back(valid_request_4);
			valid_requests.push_back(valid_request_5);
			valid_requests.push_back(valid_request_6);
			valid_requests.push_back(valid_request_7);
			valid_requests.push_back(valid_request_8_large_content_length_body);
			valid_requests.push_back(valid_request_9_large_chunked_body);

			//Request Number 0
			std::string unsupported_method = "PUT / HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 1
			std::string lowercase_method = "get / HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 2
			std::string missing_request_target = "GET  HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 3
			std::string unsupported_http_version = "GET / HTTP/2.0\r\nHost: example.com\r\n\r\n";
			//Request Number 4
			std::string lf_only_line_endings = "GET / HTTP/1.1\nHost: example.com\n\n";
			//Request Number 5
			std::string host_header_missing_colon = "GET / HTTP/1.1\r\nHost example.com\r\n\r\n";
			//Request Number 6
			std::string header_with_empty_name = "GET / HTTP/1.1\r\n: missing-name\r\n\r\n";
			//Request Number 7
			std::string nonnumeric_content_length = "GET / HTTP/1.1\r\nHost: example.com\r\nContent-Length: abc\r\n\r\n";
			//Request Number 8
			std::string body_shorter_than_content_length = "GET / HTTP/1.1\r\nHost: example.com\r\nContent-Length: 4\r\n\r\nabc";
			//Request Number 9
			std::string content_length_with_transfer_encoding = "GET / HTTP/1.1\r\nHost: example.com\r\nContent-Length: 0\r\nTransfer-Encoding: chunked\r\n\r\n";
			//Request Number 10
			std::string path_traversal_target = "GET /../secret HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 11
			std::string relative_request_target = "GET relative-path HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 12
			std::string whitespace_in_request_target = "GET /has space HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 13
			std::string forbidden_character_in_target = "GET /bad<path> HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 14
			std::string obsolete_folded_header = "GET / HTTP/1.1\r\nHost: example.com\r\n folded-value\r\n\r\n";
			//Request Number 15
			std::string whitespace_in_header_name = "GET / HTTP/1.1\r\nHost: example.com\r\nBad Header: value\r\n\r\n";
			//Request Number 16
			std::string unsupported_expect_continue = "GET / HTTP/1.1\r\nHost: example.com\r\nExpect: 100-continue\r\n\r\n";
			//Request Number 17
			std::string missing_request_body = "GET / HTTP/1.1\r\nHost: example.com\r\nContent-Length: 1\r\n\r\n";
			//Request Number 18
			std::string duplicate_content_length = "GET / HTTP/1.1\r\nHost: example.com\r\nContent-Length: 0\r\nContent-Length: 0\r\n\r\n";
			//Request Number 19
			std::string trailing_data_after_request = "GET / HTTP/1.1\r\nHost: example.com\r\n\r\nextra";
			//Request Number 20
			std::string oversized_start_line = "GET /" + std::string(8200, 'a');
			//Request Number 21
			std::string oversized_header_section = "GET / HTTP/1.1\r\nHost: example.com\r\nX-Oversized: " + std::string(8200, 'a') + "\r\n";
			//Request Number 22
			std::string oversized_request_body = "POST /upload HTTP/1.1\r\nHost: example.com\r\nContent-Length: 1048577\r\n\r\n" + std::string(1048577, 'a');

			invalid_requests.push_back(unsupported_method);
			invalid_requests.push_back(lowercase_method);
			invalid_requests.push_back(missing_request_target);
			invalid_requests.push_back(unsupported_http_version);
			invalid_requests.push_back(lf_only_line_endings);
			invalid_requests.push_back(host_header_missing_colon);
			invalid_requests.push_back(header_with_empty_name);
			invalid_requests.push_back(nonnumeric_content_length);
			invalid_requests.push_back(body_shorter_than_content_length);
			invalid_requests.push_back(content_length_with_transfer_encoding);
			invalid_requests.push_back(path_traversal_target);
			invalid_requests.push_back(relative_request_target);
			invalid_requests.push_back(whitespace_in_request_target);
			invalid_requests.push_back(forbidden_character_in_target);
			invalid_requests.push_back(obsolete_folded_header);
			invalid_requests.push_back(whitespace_in_header_name);
			invalid_requests.push_back(unsupported_expect_continue);
			invalid_requests.push_back(missing_request_body);
			invalid_requests.push_back(duplicate_content_length);
			invalid_requests.push_back(trailing_data_after_request);
			invalid_requests.push_back(oversized_start_line);
			invalid_requests.push_back(oversized_header_section);
			invalid_requests.push_back(oversized_request_body);
		}

		~HttpRequestSamples() {}
};

#endif
