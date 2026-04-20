#pragma once

#include <QString>

namespace PasswordHash {
QString makeSaltHex();
QString hash(const QString& password, const QString& saltHex);
bool verify(const QString& password, const QString& saltHex, const QString& expectedHashHex);
}
