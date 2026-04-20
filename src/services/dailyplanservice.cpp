#include "services/dailyplanservice.h"

#include "databasemanager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace DailyPlanService {

namespace {
QString dateKey(const QDate& d) { return d.toString(Qt::ISODate); }
}

Result selectForDate(int userId, const QDate& planDate, int routineId) {
    if (userId <= 0) return {false, 0, QObject::tr("Not logged in.")};
    if (routineId <= 0) return {false, 0, QObject::tr("No routine chosen.")};
    if (!planDate.isValid()) return {false, 0, QObject::tr("Invalid date.")};

    auto db = DatabaseManager::instance().database();
    QSqlQuery ownership(db);
    ownership.prepare("SELECT id FROM routines WHERE id = :r AND user_id = :u");
    ownership.bindValue(":r", routineId);
    ownership.bindValue(":u", userId);
    if (!ownership.exec() || !ownership.next()) {
        return {false, 0, QObject::tr("Routine does not belong to this user.")};
    }

    const QString dk = dateKey(planDate);
    QSqlQuery existing(db);
    existing.prepare("SELECT id FROM daily_plans WHERE user_id = :u AND plan_date = :d");
    existing.bindValue(":u", userId);
    existing.bindValue(":d", dk);
    if (!existing.exec()) {
        return {false, 0, existing.lastError().text()};
    }
    if (existing.next()) {
        const int id = existing.value(0).toInt();
        QSqlQuery upd(db);
        upd.prepare("UPDATE daily_plans SET routine_id = :r WHERE id = :id");
        upd.bindValue(":r", routineId);
        upd.bindValue(":id", id);
        if (!upd.exec()) return {false, 0, upd.lastError().text()};
        return {true, id, {}};
    }

    QSqlQuery ins(db);
    ins.prepare("INSERT INTO daily_plans(user_id, plan_date, routine_id) "
                "VALUES(:u, :d, :r)");
    ins.bindValue(":u", userId);
    ins.bindValue(":d", dk);
    ins.bindValue(":r", routineId);
    if (!ins.exec()) return {false, 0, ins.lastError().text()};
    return {true, ins.lastInsertId().toInt(), {}};
}

Result clearForDate(int userId, const QDate& planDate) {
    if (userId <= 0) return {false, 0, QObject::tr("Not logged in.")};
    if (!planDate.isValid()) return {false, 0, QObject::tr("Invalid date.")};

    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("DELETE FROM daily_plans WHERE user_id = :u AND plan_date = :d");
    q.bindValue(":u", userId);
    q.bindValue(":d", dateKey(planDate));
    if (!q.exec()) return {false, 0, q.lastError().text()};
    return {true, 0, {}};
}

bool getForDate(int userId, const QDate& planDate, DailyPlan* out) {
    if (userId <= 0 || !planDate.isValid()) return false;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT id, user_id, plan_date, routine_id FROM daily_plans "
              "WHERE user_id = :u AND plan_date = :d");
    q.bindValue(":u", userId);
    q.bindValue(":d", dateKey(planDate));
    if (!q.exec() || !q.next()) return false;
    if (out) {
        out->id = q.value(0).toInt();
        out->userId = q.value(1).toInt();
        out->planDate = QDate::fromString(q.value(2).toString(), Qt::ISODate);
        out->routineId = q.value(3).toInt();
    }
    return true;
}

int routineIdForDate(int userId, const QDate& planDate) {
    DailyPlan p;
    if (getForDate(userId, planDate, &p)) return p.routineId;
    return 0;
}

} // namespace DailyPlanService
