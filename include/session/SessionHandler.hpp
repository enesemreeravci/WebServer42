#ifndef SESSION_HANDLER_HPP
#define SESSION_HANDLER_HPP

#include <string>
#include "SessionManager.hpp"
#include "../http/HttpRequest.hpp"

struct SessionResponse
{
    int statusCode;
    std::string body;         // JSON
    std::string extraHeaders; // Set-Cookie and Cache-Control

    SessionResponse();
};

// Answers requests for locations that have "session on;" in the config file
//   GET    -> show the session (creates one if the client has none) and count the visit
//   POST   -> log in, body is "username=<name>"
//   DELETE -> log out
class SessionHandler
{
    private:
        SessionManager _manager;

        SessionHandler(const SessionHandler& other);
        SessionHandler& operator=(const SessionHandler& other);

        static bool extractUsername(const std::string& body, std::string& username);
        static SessionResponse success(const Session& session);
        static SessionResponse failure(int statusCode, const std::string& message);

        SessionResponse show(const std::string& cookieId);
        SessionResponse login(const std::string& cookieId, const std::string& body);
        SessionResponse logout(const std::string& cookieId);

    public:
        SessionHandler();
        ~SessionHandler();

        SessionResponse handle(const HttpRequest& request);
};

#endif
