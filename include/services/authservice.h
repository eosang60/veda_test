#pragma once

#include <QString>

struct AuthResult {
    bool ok = false;
    int userId = 0;
    QString loginId;
    QString name;
    QString error;
};

namespace AuthService {
AuthResult signUp(const QString& loginId,
                  const QString& password,
                  const QString& name,
                  double heightCm);

AuthResult login(const QString& loginId, const QString& password);
}
