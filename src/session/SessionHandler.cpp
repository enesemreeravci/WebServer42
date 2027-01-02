#include "../../include/session/SessionHandler.hpp"
#include "../../include/session/Cookie.hpp"
#include "../../include/utils/Utils.hpp"
#include <cctype>

static const char* const COOKIE_NAME = "session_id";
static const size_t MAX_USERNAME = 32;

SessionResponse::SessionResponse()
    : statusCode(200), body(""), extraHeaders("Cache-Control: no-store\r\n") {}

SessionHandler::SessionHandler() {}

SessionHandler::~SessionHandler() {}

// Only letters, digits, '_' and '-' are accepted, so the name is safe to print in JSON and HTML
bool SessionHandler::extractUsername(const std::string& body, std::string& username)
{
    const std::string key = "username=";
    if(body.compare(0, key.size(), key) != 0)
        return false;

    username = body.substr(key.size());
    if(username.empty() || username.size() > MAX_USERNAME)
        return false;

    for(size_t i = 0; i < username.size(); ++i)
    {
        unsigned char c = static_cast<unsigned char>(username[i]);
        if(!std::isalnum(c) && c != '_' && c != '-')
            return false;
    }
    return true;
}

SessionResponse SessionHandler::success(const Session& session)
{
    SessionResponse response;

    response.body = "{\"logged_in\": " + std::string(session.username.empty() ? "false" : "true")
                  + ", \"username\": \"" + session.username + "\""
                  + ", \"visits\": " + Utils::toString(session.visits) + "}\n";
    // sent every time, so the browser cookie expires together with our session
    response.extraHeaders += Cookie::build(COOKIE_NAME, session.id, SessionManager::TIMEOUT);
    return response;
}

SessionResponse SessionHandler::failure(int statusCode, const std::string& message)
{
    SessionResponse response;

    response.statusCode = statusCode;
    response.body = "{\"error\": \"" + message + "\"}\n";
    return response;
}

SessionResponse SessionHandler::show(const std::string& cookieId)
{
    Session* session = _manager.find(cookieId);

    // never reuse an unknown id sent by the client, always generate our own
    if(session == NULL)
        session = _manager.create();
    if(session == NULL)
        return failure(500, "could not create session");

    ++session->visits;
    return success(*session);
}

SessionResponse SessionHandler::login(const std::string& cookieId, const std::string& body)
{
    std::string username;
    if(!extractUsername(body, username))
        return failure(400, "username must be 1-32 letters, digits, _ or -");

    int visits = 0;
    Session* old = _manager.find(cookieId);
    if(old != NULL)
        visits = old->visits;

    // new id after login: an id that was known before login becomes useless (session fixation)
    _manager.destroy(cookieId);
    Session* session = _manager.create();
    if(session == NULL)
        return failure(500, "could not create session");

    session->username = username;
    session->visits = visits;
    return success(*session);
}

SessionResponse SessionHandler::logout(const std::string& cookieId)
{
    SessionResponse response;

    _manager.destroy(cookieId);
    response.body = "{\"logged_in\": false, \"username\": \"\", \"visits\": 0}\n";
    response.extraHeaders += Cookie::build(COOKIE_NAME, "", 0);
    return response;
}

SessionResponse SessionHandler::handle(const HttpRequest& request)
{
    Cookie::cookies_t cookies = Cookie::parse(request);
    const std::string cookieId = cookies[COOKIE_NAME]; // empty if there is no cookie

    if(request.getMethod() == "GET")
        return show(cookieId);
    if(request.getMethod() == "POST")
        return login(cookieId, request.getBodyStr());
    if(request.getMethod() == "DELETE")
        return logout(cookieId);
    return failure(405, "method not allowed");
}
