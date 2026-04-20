#include "services/exerciseservice.h"

#include "databasemanager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

void bindBasics(QSqlQuery& q, const QString& name, const QString& shortDesc,
                const QString& howTo, double met) {
    q.bindValue(":name", name.trimmed());
    q.bindValue(":sd", shortDesc);
    q.bindValue(":ht", howTo);
    q.bindValue(":met", met);
}

Exercise readRow(const QSqlQuery& q) {
    Exercise e;
    e.id = q.value(0).toInt();
    e.name = q.value(1).toString();
    e.shortDesc = q.value(2).toString();
    e.howTo = q.value(3).toString();
    e.met = q.value(4).toDouble();
    return e;
}

bool nameTakenBy(const QString& name, int excludeId) {
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT id FROM exercises WHERE name = :n");
    q.bindValue(":n", name.trimmed());
    if (!q.exec()) return false;
    while (q.next()) {
        if (q.value(0).toInt() != excludeId) return true;
    }
    return false;
}

QString validateFields(const QString& name, double met) {
    if (name.trimmed().isEmpty()) return QStringLiteral("empty name");
    if (!(met > 0.0 && met < 25.0)) return QStringLiteral("invalid MET");
    return {};
}

} // namespace

namespace ExerciseService {

Result create(const QString& name, const QString& shortDesc, const QString& howTo, double met) {
    Result r;
    const QString err = validateFields(name, met);
    if (!err.isEmpty()) { r.error = err; return r; }
    if (nameTakenBy(name, 0)) { r.error = QStringLiteral("duplicate name"); return r; }

    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("INSERT INTO exercises (name, short_desc, how_to, met) "
              "VALUES (:name, :sd, :ht, :met)");
    bindBasics(q, name, shortDesc, howTo, met);
    if (!q.exec()) { r.error = q.lastError().text(); return r; }
    r.ok = true;
    r.id = q.lastInsertId().toInt();
    return r;
}

Result update(int id, const QString& name, const QString& shortDesc, const QString& howTo, double met) {
    Result r;
    if (id <= 0) { r.error = QStringLiteral("invalid id"); return r; }
    const QString err = validateFields(name, met);
    if (!err.isEmpty()) { r.error = err; return r; }
    if (nameTakenBy(name, id)) { r.error = QStringLiteral("duplicate name"); return r; }

    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("UPDATE exercises SET name=:name, short_desc=:sd, how_to=:ht, met=:met WHERE id=:id");
    bindBasics(q, name, shortDesc, howTo, met);
    q.bindValue(":id", id);
    if (!q.exec()) { r.error = q.lastError().text(); return r; }
    r.ok = true;
    r.id = id;
    return r;
}

Result remove(int id) {
    Result r;
    if (id <= 0) { r.error = QStringLiteral("invalid id"); return r; }

    auto db = DatabaseManager::instance().database();
    QSqlQuery chk(db);
    chk.prepare("SELECT COUNT(*) FROM routine_items WHERE exercise_id=:id");
    chk.bindValue(":id", id);
    if (chk.exec() && chk.next() && chk.value(0).toInt() > 0) {
        r.error = QStringLiteral("Exercise is used by a routine; remove it from routines first.");
        return r;
    }
    chk.prepare("SELECT COUNT(*) FROM workout_sets WHERE exercise_id=:id");
    chk.bindValue(":id", id);
    if (chk.exec() && chk.next() && chk.value(0).toInt() > 0) {
        r.error = QStringLiteral("Exercise has logged sets; cannot delete.");
        return r;
    }

    QSqlQuery q(db);
    q.prepare("DELETE FROM exercises WHERE id=:id");
    q.bindValue(":id", id);
    if (!q.exec()) { r.error = q.lastError().text(); return r; }
    r.ok = true;
    r.id = id;
    return r;
}

bool findById(int id, Exercise* out) {
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT id, name, short_desc, how_to, met FROM exercises WHERE id=:id");
    q.bindValue(":id", id);
    if (!q.exec() || !q.next()) return false;
    if (out) *out = readRow(q);
    return true;
}

bool findByName(const QString& name, Exercise* out) {
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT id, name, short_desc, how_to, met FROM exercises WHERE name=:n");
    q.bindValue(":n", name.trimmed());
    if (!q.exec() || !q.next()) return false;
    if (out) *out = readRow(q);
    return true;
}

QVector<Exercise> search(const QString& query) {
    QVector<Exercise> items;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT id, name, short_desc, how_to, met FROM exercises "
              "WHERE name LIKE :q ORDER BY name COLLATE NOCASE");
    q.bindValue(":q", "%" + query.trimmed() + "%");
    if (!q.exec()) return items;
    while (q.next()) items.push_back(readRow(q));
    return items;
}

QVector<Exercise> listAll() {
    QVector<Exercise> items;
    QSqlQuery q(DatabaseManager::instance().database());
    if (!q.exec("SELECT id, name, short_desc, how_to, met FROM exercises "
                "ORDER BY name COLLATE NOCASE")) return items;
    while (q.next()) items.push_back(readRow(q));
    return items;
}

}
