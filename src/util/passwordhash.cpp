#include "util/passwordhash.h"

#include <QByteArray>
#include <QCryptographicHash>
#include <QRandomGenerator>

namespace {
constexpr int kSaltBytes = 16;
constexpr int kIterations = 10000;
}

namespace PasswordHash {

QString makeSaltHex() {
    QByteArray salt(kSaltBytes, 0);
    for (int i = 0; i < kSaltBytes; ++i) {
        salt[i] = static_cast<char>(QRandomGenerator::global()->bounded(256));
    }
    return QString::fromLatin1(salt.toHex());
}

QString hash(const QString& password, const QString& saltHex) {
    const QByteArray salt = QByteArray::fromHex(saltHex.toLatin1());
    QByteArray h = salt + password.toUtf8();
    for (int i = 0; i < kIterations; ++i) {
        h = QCryptographicHash::hash(h, QCryptographicHash::Sha256);
    }
    return QString::fromLatin1(h.toHex());
}

bool verify(const QString& password, const QString& saltHex, const QString& expectedHashHex) {
    return hash(password, saltHex).compare(expectedHashHex, Qt::CaseInsensitive) == 0;
}

}
