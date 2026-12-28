NAME = webserv
PARSER_TEST = parser_test
CXX = c++
CXXFLAGS = -g -Wall -Wextra -Werror -std=c++98

INCLUDES = -Iinclude -Iinclude/network -Iinclude/http -Iinclude/config -Iinclude/cgi -Iinclude/utils

OBJS_DIR = objs
PARSER_OBJS_DIR = parser_objs

# ANSI color codes
GREEN  = \033[0;32m
CYAN   = \033[0;36m
YELLOW = \033[0;33m
RED    = \033[0;31m
RESET  = \033[0m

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
	   src/config/LocationConfig.cpp \
	   src/config/ServerConfig.cpp \
	   src/config/ConfigParser.cpp \
	   src/config/Router.cpp \
	   src/http/MimeTable.cpp \
	   src/http/HttpExceptions.cpp

PARSER_SRCS = src/http/HttpMessage.cpp \
			  src/http/HttpParser.cpp \
			  src/http/HttpRequest.cpp \
			  src/http/HttpResponse.cpp \
			  src/tests/HttpParsingTest.cpp \
			  src/http/HttpRequestTarget.cpp

OBJS = $(patsubst %.cpp, $(OBJS_DIR)/%.o, $(SRCS))
PARSER_OBJS = $(patsubst %.cpp, $(PARSER_OBJS_DIR)/%.o, $(PARSER_SRCS))

all: $(NAME)

$(NAME): $(OBJS)
	@$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)
	@echo "$(GREEN)✓ Compiled $(NAME) successfully!$(RESET)"

$(OBJS_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	@echo "$(CYAN)Compiling $<...$(RESET)"
	@$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(PARSER_OBJS_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	@echo "$(CYAN)Compiling (test) $<...$(RESET)"
	@$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	@rm -rf $(OBJS_DIR) $(PARSER_OBJS_DIR)
	@echo "$(YELLOW)Cleaned object directories.$(RESET)"

fclean: clean
	@rm -f $(NAME) $(PARSER_TEST)
	@echo "$(RED)Removed $(NAME) and $(PARSER_TEST).$(RESET)"

re: fclean all

test_parser: $(PARSER_TEST)

$(PARSER_TEST): $(PARSER_OBJS)
	@$(CXX) $(CXXFLAGS) $^ -o $@
	@echo "$(GREEN)✓ Parser Tests ready!$(RESET)"

.PHONY: all clean fclean re test_parser