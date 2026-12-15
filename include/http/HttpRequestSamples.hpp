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
			std::string valid_request_10_absolute_form = "GET http://example.com/ HTTP/1.1\r\nHost: example.com\r\n\r\n";
			std::string valid_request_11_absolute_form_with_port_and_path = "GET http://example.com:8080/items/42 HTTP/1.1\r\nHost: example.com:8080\r\n\r\n";
			std::string valid_request_12_absolute_form_with_query_only = "GET http://example.com?view=full HTTP/1.1\r\nHost: example.com\r\n\r\n";
			std::string valid_request_13_absolute_form_case_insensitive = "GET HTTP://EXAMPLE.COM/search?q=blue%20sky HTTP/1.1\r\nHost: example.com\r\n\r\n";
			std::string valid_request_14_absolute_form_without_path_or_query = "GET http://example.com HTTP/1.1\r\nHost: example.com\r\n\r\n";
			std::string valid_request_15_absolute_form_with_nested_path_and_query = "GET http://api.example.com:8443/v1/users/42?include=roles&sort=created HTTP/1.1\r\nHost: api.example.com:8443\r\n\r\n";
			std::string valid_request_16_absolute_form_with_nested_path_only = "GET http://downloads.example.com/archive/2026/12/report.tar.gz HTTP/1.1\r\nHost: downloads.example.com\r\n\r\n";
			std::string valid_request_17_absolute_form_with_multiple_query_parameters = "GET http://search.example.com/find?q=web%20server&lang=en&page=2 HTTP/1.1\r\nHost: search.example.com\r\n\r\n";
			std::string valid_request_18_header_with_multiple_values = "GET / HTTP/1.1\r\nHost: example.com\r\nAccept: text/html, application/json\r\n\r\n";
			std::string valid_request_19_repeated_header_field = "GET / HTTP/1.1\r\nHost: example.com\r\nAccept: text/html\r\nAccept: application/json\r\n\r\n";
			std::string valid_request_20_content_length_with_null_bytes =
				"POST /upload HTTP/1.1\r\nHost: example.com\r\nContent-Length: 5\r\nContent-Type: application/octet-stream\r\n\r\n"
				+ std::string("A\0B\0C", 5);
			std::string valid_request_21_chunked_with_null_bytes =
				"POST /upload HTTP/1.1\r\nHost: example.com\r\nTransfer-Encoding: chunked\r\nContent-Type: application/octet-stream\r\n\r\n"
				"3\r\n" + std::string("A\0B", 3) + "\r\n"
				"2\r\n" + std::string("\0C", 2) + "\r\n"
				"0\r\n\r\n";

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
			valid_requests.push_back(valid_request_10_absolute_form);
			valid_requests.push_back(valid_request_11_absolute_form_with_port_and_path);
			valid_requests.push_back(valid_request_12_absolute_form_with_query_only);
			valid_requests.push_back(valid_request_13_absolute_form_case_insensitive);
			valid_requests.push_back(valid_request_14_absolute_form_without_path_or_query);
			valid_requests.push_back(valid_request_15_absolute_form_with_nested_path_and_query);
			valid_requests.push_back(valid_request_16_absolute_form_with_nested_path_only);
			valid_requests.push_back(valid_request_17_absolute_form_with_multiple_query_parameters);
			valid_requests.push_back(valid_request_18_header_with_multiple_values);
			valid_requests.push_back(valid_request_19_repeated_header_field);
			valid_requests.push_back(valid_request_20_content_length_with_null_bytes);
			valid_requests.push_back(valid_request_21_chunked_with_null_bytes);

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
			//Request Number 23
			std::string absolute_form_with_unsupported_scheme = "GET https://example.com/path HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 24
			std::string absolute_form_with_empty_host = "GET http:///path HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 25
			std::string absolute_form_with_userinfo = "GET http://user@example.com/path HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 26
			std::string absolute_form_with_nonnumeric_port = "GET http://example.com:abc/path HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 27
			std::string absolute_form_with_invalid_path_character = "GET http://example.com/bad<path>?view=full HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 28
			std::string absolute_form_with_invalid_query_character = "GET http://example.com/search?q=one#fragment HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 29
			std::string absolute_form_with_invalid_query_escape = "GET http://example.com/search?q=%GG HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 30
			std::string origin_form_traversal_without_query = "GET /images/../../secret HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 31
			std::string origin_form_traversal_with_query = "GET /images/../../secret?download=1 HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 32
			std::string absolute_form_traversal_without_query = "GET http://example.com/../secret HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 33
			std::string absolute_form_traversal_with_query = "GET http://example.com/images/../../secret?download=1 HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 34
			std::string absolute_form_with_invalid_host_character = "GET http://exa^mple.com/path HTTP/1.1\r\nHost: example.com\r\n\r\n";
			//Request Number 35
			std::string duplicate_host_header = "GET / HTTP/1.1\r\nHost: example.com\r\nHost: other.example.com\r\n\r\n";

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
			invalid_requests.push_back(absolute_form_with_unsupported_scheme);
			invalid_requests.push_back(absolute_form_with_empty_host);
			invalid_requests.push_back(absolute_form_with_userinfo);
			invalid_requests.push_back(absolute_form_with_nonnumeric_port);
			invalid_requests.push_back(absolute_form_with_invalid_path_character);
			invalid_requests.push_back(absolute_form_with_invalid_query_character);
			invalid_requests.push_back(absolute_form_with_invalid_query_escape);
			invalid_requests.push_back(origin_form_traversal_without_query);
			invalid_requests.push_back(origin_form_traversal_with_query);
			invalid_requests.push_back(absolute_form_traversal_without_query);
			invalid_requests.push_back(absolute_form_traversal_with_query);
			invalid_requests.push_back(absolute_form_with_invalid_host_character);
			invalid_requests.push_back(duplicate_host_header);
		}

		~HttpRequestSamples() {}
};

#endif
