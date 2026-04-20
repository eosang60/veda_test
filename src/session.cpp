#include "session.h"

Session& Session::instance() {
    static Session s;
    return s;
}

void Session::setUser(int id, const QString& loginId, const QString& name) {
    m_userId = id;
    m_loginId = loginId;
    m_name = name;
}

void Session::clear() {
    m_userId = 0;
    m_loginId.clear();
    m_name.clear();
}
