#ifndef SESSION_MANAGER_HPP
#define SESSION_MANAGER_HPP

#include <string>
#include <map>
#include <ctime>
#include <cstddef>

struct Session
{
    std::string id;
    std::string username; // empty = not logged in
    int visits;
    time_t lastSeen;

    Session();
};

// Owns every session. Sessions live in memory, so they are lost when the server stops
class SessionManager
{
    private:
        std::map<std::string, Session> _sessions;
        time_t _lastCleanup;

        SessionManager(const SessionManager& other);
        SessionManager& operator=(const SessionManager& other);

        static std::string generateId();
        static bool isExpired(const Session& session, time_t now);
        void removeExpired(time_t now);
        void removeOldest();

    public:
        static const int TIMEOUT = 1800;         // seconds without a request
        static const size_t MAX_SESSIONS = 10000; // limits the memory usage

        SessionManager();
        ~SessionManager();

        // Both return NULL on failure. The pointer is valid until the next create() or destroy()
        Session* find(const std::string& id); // also refreshes lastSeen
        Session* create();
        void destroy(const std::string& id);
};

#endif
