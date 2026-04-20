#include "services/bodyservice.h"

#include "databasemanager.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace BodyService {

QString bmiStatus(double bmi) {
    if (bmi <= 0.0) return QStringLiteral("Unknown");
    if (bmi < 18.5) return QStringLiteral("Underweight");
    if (bmi < 25.0) return QStringLiteral("Normal");
    if (bmi < 30.0) return QStringLiteral("Overweight");
    return QStringLiteral("Obese");
}

double computeBmi(double weightKg, double heightCm) {
    if (heightCm <= 0.0) return 0.0;
    const double m = heightCm / 100.0;
    return weightKg / (m * m);
}

bool setHeight(int userId, double heightCm) {
    if (userId <= 0) return false;
    if (!(heightCm > 30.0 && heightCm < 300.0)) return false;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("UPDATE users SET height_cm = :h WHERE id = :id");
    q.bindValue(":h", heightCm);
    q.bindValue(":id", userId);
    return q.exec();
}

double getHeight(int userId) {
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT height_cm FROM users WHERE id = :id");
    q.bindValue(":id", userId);
    if (!q.exec() || !q.next()) return 0.0;
    return q.value(0).toDouble();
}

Result addRecord(int userId, double weightKg) {
    Result r;
    if (userId <= 0) { r.error = QStringLiteral("Not logged in."); return r; }
    if (!(weightKg > 20.0 && weightKg < 500.0)) {
        r.error = QStringLiteral("Weight must be between 20 and 500 kg.");
        return r;
    }
    const double h = getHeight(userId);
    const double bmi = computeBmi(weightKg, h);
    const QString ts = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("INSERT INTO body_records (user_id, recorded_at, weight_kg, bmi) "
              "VALUES (:uid, :ts, :w, :bmi)");
    q.bindValue(":uid", userId);
    q.bindValue(":ts", ts);
    q.bindValue(":w", weightKg);
    q.bindValue(":bmi", bmi);
    if (!q.exec()) { r.error = q.lastError().text(); return r; }
    r.ok = true;
    r.id = q.lastInsertId().toInt();
    r.bmi = bmi;
    return r;
}

QVector<BodyRecord> listRecords(int userId) {
    QVector<BodyRecord> out;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT id, user_id, recorded_at, weight_kg, bmi FROM body_records "
              "WHERE user_id = :uid ORDER BY recorded_at ASC");
    q.bindValue(":uid", userId);
    if (!q.exec()) return out;
    while (q.next()) {
        BodyRecord b;
        b.id = q.value(0).toInt();
        b.userId = q.value(1).toInt();
        b.recordedAt = q.value(2).toString();
        b.weightKg = q.value(3).toDouble();
        b.bmi = q.value(4).toDouble();
        out.push_back(b);
    }
    return out;
}

bool latestRecord(int userId, BodyRecord* out) {
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT id, user_id, recorded_at, weight_kg, bmi FROM body_records "
              "WHERE user_id = :uid ORDER BY recorded_at DESC LIMIT 1");
    q.bindValue(":uid", userId);
    if (!q.exec() || !q.next()) return false;
    if (out) {
        out->id = q.value(0).toInt();
        out->userId = q.value(1).toInt();
        out->recordedAt = q.value(2).toString();
        out->weightKg = q.value(3).toDouble();
        out->bmi = q.value(4).toDouble();
    }
    return true;
}

}
