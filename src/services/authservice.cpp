#include "services/authservice.h"

#include "databasemanager.h"
#include "util/passwordhash.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

bool loginIdExists(const QString& loginId) {
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT 1 FROM users WHERE login_id = :lid LIMIT 1");
    q.bindValue(":lid", loginId);
    if (!q.exec()) return false;
    return q.next();
}

} // namespace

namespace AuthService {

AuthResult signUp(const QString& loginId,
                  const QString& password,
                  const QString& name,
                  double heightCm) {
    AuthResult r;
    if (loginId.trimmed().isEmpty() || password.isEmpty() || name.trimmed().isEmpty()) {
        r.error = QStringLiteral("Login id, password, and name must not be empty.");
        return r;
    }
    if (!(heightCm > 30.0 && heightCm < 300.0)) {
        r.error = QStringLiteral("Height must be between 30 and 300 cm.");
        return r;
    }
    if (loginIdExists(loginId)) {
        r.error = QStringLiteral("That login id is already taken.");
        return r;
    }

    const QString salt = PasswordHash::makeSaltHex();
    const QString pwdHash = PasswordHash::hash(password, salt);
    const QString createdAt = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(
        "INSERT INTO users (login_id, name, password_hash, salt, height_cm, created_at)"
        " VALUES (:lid, :name, :hash, :salt, :h, :ts)");
    q.bindValue(":lid", loginId);
    q.bindValue(":name", name);
    q.bindValue(":hash", pwdHash);
    q.bindValue(":salt", salt);
    q.bindValue(":h", heightCm);
    q.bindValue(":ts", createdAt);

    if (!q.exec()) {
        r.error = q.lastError().text();
        return r;
    }

    r.ok = true;
    r.userId = q.lastInsertId().toInt();
    r.loginId = loginId;
    r.name = name;
    return r;
}

AuthResult login(const QString& loginId, const QString& password) {
    AuthResult r;
    if (loginId.trimmed().isEmpty() || password.isEmpty()) {
        r.error = QStringLiteral("Enter both login id and password.");
        return r;
    }

    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT id, name, password_hash, salt FROM users WHERE login_id = :lid");
    q.bindValue(":lid", loginId);
    if (!q.exec() || !q.next()) {
        r.error = QStringLiteral("Login failed.");
        return r;
    }

    const int id = q.value(0).toInt();
    const QString name = q.value(1).toString();
    const QString expected = q.value(2).toString();
    const QString salt = q.value(3).toString();

    if (!PasswordHash::verify(password, salt, expected)) {
        r.error = QStringLiteral("Login failed.");
        return r;
    }

    r.ok = true;
    r.userId = id;
    r.loginId = loginId;
    r.name = name;
    return r;
}

}
