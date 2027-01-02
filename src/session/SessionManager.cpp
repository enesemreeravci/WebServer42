#include "../../include/session/SessionManager.hpp"
#include <fstream>

Session::Session() : id(""), username(""), visits(0), lastSeen(0) {}

SessionManager::SessionManager() : _lastCleanup(0) {}

SessionManager::~SessionManager() {}

// 16 random bytes written as 32 hex characters.
// rand() is predictable, someone could guess the id of another user
std::string SessionManager::generateId()
{
    const char* hex = "0123456789abcdef";
    char bytes[16];

    std::ifstream random("/dev/urandom", std::ios::in | std::ios::binary);
    if(!random.read(bytes, sizeof(bytes)))
        return "";

    std::string id;
    for(size_t i = 0; i < sizeof(bytes); ++i)
    {
        unsigned char c = static_cast<unsigned char>(bytes[i]);
        id += hex[c / 16];
        id += hex[c % 16];
    }
    return id;
}

bool SessionManager::isExpired(const Session& session, time_t now)
{
    return (now - session.lastSeen) >= TIMEOUT;
}

void SessionManager::removeExpired(time_t now)
{
    std::map<std::string, Session>::iterator it = _sessions.begin();

    while(it != _sessions.end())
    {
        if(isExpired(it->second, now))
            _sessions.erase(it++); // move forward before the node is erased
        else
            ++it;
    }
    _lastCleanup = now;
}

void SessionManager::removeOldest()
{
    std::map<std::string, Session>::iterator oldest = _sessions.begin();
    std::map<std::string, Session>::iterator it;

    for(it = _sessions.begin(); it != _sessions.end(); ++it)
    {
        if(it->second.lastSeen < oldest->second.lastSeen)
            oldest = it;
    }
    if(oldest != _sessions.end())
        _sessions.erase(oldest);
}

Session* SessionManager::find(const std::string& id)
{
    std::map<std::string, Session>::iterator it = _sessions.find(id);
    if(it == _sessions.end())
        return NULL;

    time_t now = std::time(NULL);
    if(isExpired(it->second, now))
    {
        _sessions.erase(it);
        return NULL;
    }
    it->second.lastSeen = now;
    return &it->second;
}

Session* SessionManager::create()
{
    time_t now = std::time(NULL);

    if(now - _lastCleanup >= 60) // no need to scan all sessions on every request
        removeExpired(now);
    if(_sessions.size() >= MAX_SESSIONS)
        removeOldest();

    std::string id = generateId();
    if(id.empty())
        return NULL;

    Session& session = _sessions[id];
    session.id = id;
    session.lastSeen = now;
    return &session;
}

void SessionManager::destroy(const std::string& id)
{
    _sessions.erase(id);
}
