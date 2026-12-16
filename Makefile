NAME = webserv
PARSER_TEST = parser_test
CXX = c++
CXXFLAGS = -g -Wall -Wextra -Werror -std=c++98

INCLUDES = -Iinclude -Iinclude/network -Iinclude/http

PARSER_OBJS_DIR = parser_objs
SRCS = src/main.cpp \
	   src/network/Server.cpp \
	   src/network/Client.cpp \
	   src/http/HttpMessage.cpp \
	   src/http/HttpRequest.cpp \
	   src/http/HttpRequestTarget.cpp \
	   src/http/HttpResponse.cpp \
	   src/http/HttpParser.cpp \
	   src/cgi/CgiHandler.cpp \
	   src/utils/Utils.cpp \
	   src/config/ServerConfig.cpp \
	   src/config/ConfigParser.cpp \
	   src/config/Router.cpp
	   
PARSER_SRCS = src/http/HttpMessage.cpp \
			  src/http/HttpParser.cpp \
			  src/http/HttpRequest.cpp \
			  src/http/HttpResponse.cpp \
			  src/tests/HttpParsingTest.cpp \
			  src/http/HttpRequestTarget.cpp

OBJS = $(SRCS:.cpp=.o)
PARSER_OBJS = $(patsubst %.cpp, $(PARSER_OBJS_DIR)/%.o, $(PARSER_SRCS))

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)
	@echo "Compiled $(NAME) successfully"

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(PARSER_OBJS_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJS) $(PARSER_OBJS)

fclean: clean
	rm -f $(NAME) $(PARSER_TEST)

re: fclean all

test_parser: $(PARSER_TEST)

$(PARSER_TEST): $(PARSER_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@
	@echo "Parser Tests ready"

.PHONY: all clean fclean re test_parser