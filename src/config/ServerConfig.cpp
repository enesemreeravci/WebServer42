#include "../../include/config/ServerConfig.hpp"

ServerConfig::ServerConfig()
	: host("0.0.0.0")
	, port(8080)
	, root("./www")
	, index("index.html")
	, clientMaxBodySize(1048576)
{

}