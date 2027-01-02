#include "../../include/config/ServerConfig.hpp"

LocationConfig::LocationConfig() : path(""), root(""), ownRoot(false), index(""), autoindex(false), uploadStore(""), session(false), redirectCode(0)
{

}

ServerConfig::ServerConfig() : host("0.0.0.0"), port(8080), root("./www"), index("index.html"), clientMaxBodySize(1048576)
{

}