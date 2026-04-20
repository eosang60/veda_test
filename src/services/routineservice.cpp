#include "services/routineservice.h"

#include "databasemanager.h"

#include <QDateTime>
#include <QMetaType>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

QString validateRoutineFields(const QString& name, int dayOfWeek) {
    if (name.trimmed().isEmpty()) return QStringLiteral("empty name");
    if (dayOfWeek < 0 || dayOfWeek > 7) return QStringLiteral("invalid day_of_week");
    return {};
}

QString validateItemFields(int sets, int reps, double weightKg) {
    if (sets < 0 || sets > 100) return QStringLiteral("invalid sets");
    if (reps < 0 || reps > 1000) return QStringLiteral("invalid reps");
    if (weightKg < 0.0 || weightKg > 1000.0) return QStringLiteral("invalid weight");
    return {};
}

Routine readRoutine(const QSqlQuery& q) {
    Routine r;
    r.id = q.value(0).toInt();
    r.userId = q.value(1).toInt();
    r.name = q.value(2).toString();
    r.dayOfWeek = q.value(3).isNull() ? 0 : q.value(3).toInt();
    r.isActive = q.value(4).toInt() != 0;
    r.createdAt = q.value(5).toString();
    return r;
}

RoutineItem readItem(const QSqlQuery& q) {
    RoutineItem it;
    it.id = q.value(0).toInt();
    it.routineId = q.value(1).toInt();
    it.exerciseId = q.value(2).toInt();
    it.position = q.value(3).toInt();
    it.targetSets = q.value(4).toInt();
    it.targetReps = q.value(5).toInt();
    it.targetWeightKg = q.value(6).toDouble();
    return it;
}

bool swapPositions(int itemA, int posA, int itemB, int posB) {
    auto db = DatabaseManager::instance().database();
    db.transaction();
    QSqlQuery q(db);
    q.prepare("UPDATE routine_items SET position=:p WHERE id=:id");
    q.bindValue(":p", posB); q.bindValue(":id", itemA);
    if (!q.exec()) { db.rollback(); return false; }
    q.bindValue(":p", posA); q.bindValue(":id", itemB);
    if (!q.exec()) { db.rollback(); return false; }
    return db.commit();
}

} // namespace

namespace RoutineService {

Result createRoutine(int userId, const QString& name, int dayOfWeek, bool isActive) {
    Result r;
    if (userId <= 0) { r.error = QStringLiteral("invalid user"); return r; }
    const QString err = validateRoutineFields(name, dayOfWeek);
    if (!err.isEmpty()) { r.error = err; return r; }

    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("INSERT INTO routines (user_id, name, day_of_week, is_active, created_at) "
              "VALUES (:uid, :name, :dow, :act, :ts)");
    q.bindValue(":uid", userId);
    q.bindValue(":name", name.trimmed());
    if (dayOfWeek == 0) q.bindValue(":dow", QVariant(QMetaType(QMetaType::Int)));
    else q.bindValue(":dow", dayOfWeek);
    q.bindValue(":act", isActive ? 1 : 0);
    q.bindValue(":ts", QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    if (!q.exec()) { r.error = q.lastError().text(); return r; }
    r.ok = true;
    r.id = q.lastInsertId().toInt();
    return r;
}

Result updateRoutine(int id, const QString& name, int dayOfWeek, bool isActive) {
    Result r;
    if (id <= 0) { r.error = QStringLiteral("invalid id"); return r; }
    const QString err = validateRoutineFields(name, dayOfWeek);
    if (!err.isEmpty()) { r.error = err; return r; }

    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("UPDATE routines SET name=:name, day_of_week=:dow, is_active=:act WHERE id=:id");
    q.bindValue(":name", name.trimmed());
    if (dayOfWeek == 0) q.bindValue(":dow", QVariant(QMetaType(QMetaType::Int)));
    else q.bindValue(":dow", dayOfWeek);
    q.bindValue(":act", isActive ? 1 : 0);
    q.bindValue(":id", id);
    if (!q.exec()) { r.error = q.lastError().text(); return r; }
    r.ok = true;
    r.id = id;
    return r;
}

Result deleteRoutine(int id) {
    Result r;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("DELETE FROM routines WHERE id=:id");
    q.bindValue(":id", id);
    if (!q.exec()) { r.error = q.lastError().text(); return r; }
    r.ok = true;
    r.id = id;
    return r;
}

QVector<Routine> listForUser(int userId) {
    QVector<Routine> out;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT id, user_id, name, day_of_week, is_active, created_at FROM routines "
              "WHERE user_id=:uid ORDER BY created_at DESC");
    q.bindValue(":uid", userId);
    if (!q.exec()) return out;
    while (q.next()) out.push_back(readRoutine(q));
    return out;
}

bool getRoutine(int id, Routine* out) {
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT id, user_id, name, day_of_week, is_active, created_at FROM routines WHERE id=:id");
    q.bindValue(":id", id);
    if (!q.exec() || !q.next()) return false;
    if (out) *out = readRoutine(q);
    return true;
}

Result addItem(int routineId, int exerciseId, int sets, int reps, double weightKg) {
    Result r;
    if (routineId <= 0 || exerciseId <= 0) { r.error = QStringLiteral("invalid ids"); return r; }
    const QString err = validateItemFields(sets, reps, weightKg);
    if (!err.isEmpty()) { r.error = err; return r; }

    auto db = DatabaseManager::instance().database();
    int nextPos = 1;
    {
        QSqlQuery q(db);
        q.prepare("SELECT COALESCE(MAX(position), 0) + 1 FROM routine_items WHERE routine_id=:rid");
        q.bindValue(":rid", routineId);
        if (q.exec() && q.next()) nextPos = q.value(0).toInt();
    }

    QSqlQuery q(db);
    q.prepare("INSERT INTO routine_items "
              "(routine_id, exercise_id, position, target_sets, target_reps, target_weight_kg) "
              "VALUES (:rid, :eid, :pos, :s, :r, :w)");
    q.bindValue(":rid", routineId);
    q.bindValue(":eid", exerciseId);
    q.bindValue(":pos", nextPos);
    q.bindValue(":s", sets);
    q.bindValue(":r", reps);
    q.bindValue(":w", weightKg);
    if (!q.exec()) { r.error = q.lastError().text(); return r; }
    r.ok = true;
    r.id = q.lastInsertId().toInt();
    return r;
}

Result updateItem(int itemId, int sets, int reps, double weightKg) {
    Result r;
    if (itemId <= 0) { r.error = QStringLiteral("invalid id"); return r; }
    const QString err = validateItemFields(sets, reps, weightKg);
    if (!err.isEmpty()) { r.error = err; return r; }

    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("UPDATE routine_items SET target_sets=:s, target_reps=:r, target_weight_kg=:w WHERE id=:id");
    q.bindValue(":s", sets);
    q.bindValue(":r", reps);
    q.bindValue(":w", weightKg);
    q.bindValue(":id", itemId);
    if (!q.exec()) { r.error = q.lastError().text(); return r; }
    r.ok = true;
    r.id = itemId;
    return r;
}

Result removeItem(int itemId) {
    Result r;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("DELETE FROM routine_items WHERE id=:id");
    q.bindValue(":id", itemId);
    if (!q.exec()) { r.error = q.lastError().text(); return r; }
    r.ok = true;
    r.id = itemId;
    return r;
}

QVector<RoutineItem> listItems(int routineId) {
    QVector<RoutineItem> out;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT id, routine_id, exercise_id, position, target_sets, target_reps, target_weight_kg "
              "FROM routine_items WHERE routine_id=:rid ORDER BY position");
    q.bindValue(":rid", routineId);
    if (!q.exec()) return out;
    while (q.next()) out.push_back(readItem(q));
    return out;
}

Result moveItemUp(int itemId) {
    Result r;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT routine_id, position FROM routine_items WHERE id=:id");
    q.bindValue(":id", itemId);
    if (!q.exec() || !q.next()) { r.error = QStringLiteral("item not found"); return r; }
    const int rid = q.value(0).toInt();
    const int pos = q.value(1).toInt();

    q.prepare("SELECT id, position FROM routine_items "
              "WHERE routine_id=:rid AND position < :p ORDER BY position DESC LIMIT 1");
    q.bindValue(":rid", rid);
    q.bindValue(":p", pos);
    if (!q.exec() || !q.next()) { r.error = QStringLiteral("already at top"); return r; }
    const int otherId = q.value(0).toInt();
    const int otherPos = q.value(1).toInt();
    if (!swapPositions(itemId, pos, otherId, otherPos)) {
        r.error = QStringLiteral("swap failed"); return r;
    }
    r.ok = true;
    r.id = itemId;
    return r;
}

Result moveItemDown(int itemId) {
    Result r;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT routine_id, position FROM routine_items WHERE id=:id");
    q.bindValue(":id", itemId);
    if (!q.exec() || !q.next()) { r.error = QStringLiteral("item not found"); return r; }
    const int rid = q.value(0).toInt();
    const int pos = q.value(1).toInt();

    q.prepare("SELECT id, position FROM routine_items "
              "WHERE routine_id=:rid AND position > :p ORDER BY position ASC LIMIT 1");
    q.bindValue(":rid", rid);
    q.bindValue(":p", pos);
    if (!q.exec() || !q.next()) { r.error = QStringLiteral("already at bottom"); return r; }
    const int otherId = q.value(0).toInt();
    const int otherPos = q.value(1).toInt();
    if (!swapPositions(itemId, pos, otherId, otherPos)) {
        r.error = QStringLiteral("swap failed"); return r;
    }
    r.ok = true;
    r.id = itemId;
    return r;
}

}
