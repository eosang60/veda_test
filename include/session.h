#pragma once

#include <QString>

class Session {
public:
    static Session& instance();

    void setUser(int id, const QString& loginId, const QString& name);
    void clear();

    bool loggedIn() const { return m_userId > 0; }
    int userId() const { return m_userId; }
    QString loginId() const { return m_loginId; }
    QString name() const { return m_name; }

private:
    Session() = default;
    int m_userId = 0;
    QString m_loginId;
    QString m_name;
};
