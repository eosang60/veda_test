#include "services/workoutservice.h"

#include "databasemanager.h"
#include "models/bodyrecord.h"
#include "services/bodyservice.h"

#include <QDateTime>
#include <QMetaType>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

int nextSetNoForExercise(int sessionId, int exerciseId) {
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT COALESCE(MAX(set_no), 0) + 1 FROM workout_sets "
              "WHERE session_id = :sid AND exercise_id = :eid");
    q.bindValue(":sid", sessionId);
    q.bindValue(":eid", exerciseId);
    if (!q.exec() || !q.next()) return 1;
    return q.value(0).toInt();
}

WorkoutSet readSet(const QSqlQuery& q) {
    WorkoutSet s;
    s.id = q.value(0).toInt();
    s.sessionId = q.value(1).toInt();
    s.exerciseId = q.value(2).toInt();
    s.setNo = q.value(3).toInt();
    s.reps = q.value(4).toInt();
    s.weightKg = q.value(5).toDouble();
    return s;
}

double avgMetForSession(int sessionId) {
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(
        "SELECT AVG(e.met) FROM workout_sets ws "
        "JOIN exercises e ON e.id = ws.exercise_id "
        "WHERE ws.session_id = :sid");
    q.bindValue(":sid", sessionId);
    if (!q.exec() || !q.next()) return 0.0;
    return q.value(0).toDouble();
}

double sessionDurationSeconds(const WorkoutSession& s) {
    if (s.startedAt.isEmpty() || s.endedAt.isEmpty()) return 0.0;
    const auto start = QDateTime::fromString(s.startedAt, Qt::ISODate);
    const auto end = QDateTime::fromString(s.endedAt, Qt::ISODate);
    if (!start.isValid() || !end.isValid()) return 0.0;
    const double s1 = static_cast<double>(start.toSecsSinceEpoch());
    const double s2 = static_cast<double>(end.toSecsSinceEpoch());
    return std::max(0.0, s2 - s1);
}

} // namespace

namespace WorkoutService {

double totalLiftedKg(int sessionId) {
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT SUM(weight_kg * reps) FROM workout_sets WHERE session_id = :sid");
    q.bindValue(":sid", sessionId);
    if (!q.exec() || !q.next()) return 0.0;
    return q.value(0).toDouble();
}

double estimateKcal(int sessionId) {
    WorkoutSession s;
    if (!getSession(sessionId, &s)) return 0.0;
    const double hours = sessionDurationSeconds(s) / 3600.0;
    if (hours <= 0.0) return 0.0;
    const double met = avgMetForSession(sessionId);
    if (met <= 0.0) return 0.0;

    double bodyWeight = 70.0;
    BodyRecord latest;
    if (BodyService::latestRecord(s.userId, &latest) && latest.weightKg > 0.0) {
        bodyWeight = latest.weightKg;
    }
    // kcal = MET * body_weight_kg * hours
    return met * bodyWeight * hours;
}

int activeSessionId(int userId) {
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT id FROM workout_sessions "
              "WHERE user_id = :uid AND ended_at IS NULL "
              "ORDER BY id DESC LIMIT 1");
    q.bindValue(":uid", userId);
    if (!q.exec() || !q.next()) return 0;
    return q.value(0).toInt();
}

Result startSession(int userId, int routineIdOrZero) {
    Result r;
    if (userId <= 0) { r.error = QStringLiteral("invalid user"); return r; }
    if (activeSessionId(userId) > 0) {
        r.error = QStringLiteral("A workout session is already active.");
        return r;
    }
    const QString ts = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("INSERT INTO workout_sessions (user_id, routine_id, started_at) "
              "VALUES (:uid, :rid, :ts)");
    q.bindValue(":uid", userId);
    if (routineIdOrZero > 0) q.bindValue(":rid", routineIdOrZero);
    else q.bindValue(":rid", QVariant(QMetaType(QMetaType::Int)));
    q.bindValue(":ts", ts);
    if (!q.exec()) { r.error = q.lastError().text(); return r; }
    r.ok = true;
    r.id = q.lastInsertId().toInt();
    return r;
}

bool getSession(int sessionId, WorkoutSession* out) {
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT id, user_id, routine_id, started_at, ended_at, total_kg, total_kcal "
              "FROM workout_sessions WHERE id = :id");
    q.bindValue(":id", sessionId);
    if (!q.exec() || !q.next()) return false;
    if (out) {
        out->id = q.value(0).toInt();
        out->userId = q.value(1).toInt();
        out->routineId = q.value(2).isNull() ? 0 : q.value(2).toInt();
        out->startedAt = q.value(3).toString();
        out->endedAt = q.value(4).toString();
        out->totalKg = q.value(5).toDouble();
        out->totalKcal = q.value(6).toDouble();
    }
    return true;
}

StopResult stopSession(int sessionId) {
    StopResult sr;
    WorkoutSession s;
    if (!getSession(sessionId, &s)) {
        sr.error = QStringLiteral("No such workout session."); return sr;
    }
    if (!s.endedAt.isEmpty()) {
        sr.error = QStringLiteral("Session already stopped."); return sr;
    }
    const QString ts = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    s.endedAt = ts;  // used by duration calc below

    const double kg = totalLiftedKg(sessionId);
    // compute duration using the fresh ended_at we'll persist
    WorkoutSession tmp = s;
    tmp.endedAt = ts;
    sr.durationSeconds = sessionDurationSeconds(tmp);

    double kcal = 0.0;
    const double met = avgMetForSession(sessionId);
    const double hours = sr.durationSeconds / 3600.0;
    if (met > 0.0 && hours > 0.0) {
        double bodyWeight = 70.0;
        BodyRecord latest;
        if (BodyService::latestRecord(s.userId, &latest) && latest.weightKg > 0.0) {
            bodyWeight = latest.weightKg;
        }
        kcal = met * bodyWeight * hours;
    }

    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("UPDATE workout_sessions SET ended_at = :ts, total_kg = :kg, total_kcal = :kcal "
              "WHERE id = :id");
    q.bindValue(":ts", ts);
    q.bindValue(":kg", kg);
    q.bindValue(":kcal", kcal);
    q.bindValue(":id", sessionId);
    if (!q.exec()) { sr.error = q.lastError().text(); return sr; }

    sr.ok = true;
    sr.totalKg = kg;
    sr.totalKcal = kcal;
    return sr;
}

Result addSet(int sessionId, int exerciseId, int reps, double weightKg) {
    Result r;
    if (sessionId <= 0 || exerciseId <= 0) { r.error = QStringLiteral("invalid ids"); return r; }
    if (reps < 0 || reps > 1000) { r.error = QStringLiteral("invalid reps"); return r; }
    if (weightKg < 0.0 || weightKg > 1000.0) { r.error = QStringLiteral("invalid weight"); return r; }

    const int setNo = nextSetNoForExercise(sessionId, exerciseId);
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("INSERT INTO workout_sets (session_id, exercise_id, set_no, reps, weight_kg) "
              "VALUES (:sid, :eid, :n, :r, :w)");
    q.bindValue(":sid", sessionId);
    q.bindValue(":eid", exerciseId);
    q.bindValue(":n", setNo);
    q.bindValue(":r", reps);
    q.bindValue(":w", weightKg);
    if (!q.exec()) { r.error = q.lastError().text(); return r; }
    r.ok = true;
    r.id = q.lastInsertId().toInt();
    return r;
}

Result removeSet(int setId) {
    Result r;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("DELETE FROM workout_sets WHERE id = :id");
    q.bindValue(":id", setId);
    if (!q.exec()) { r.error = q.lastError().text(); return r; }
    r.ok = true;
    r.id = setId;
    return r;
}

QVector<WorkoutSet> listSets(int sessionId) {
    QVector<WorkoutSet> out;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT id, session_id, exercise_id, set_no, reps, weight_kg "
              "FROM workout_sets WHERE session_id = :sid ORDER BY id");
    q.bindValue(":sid", sessionId);
    if (!q.exec()) return out;
    while (q.next()) out.push_back(readSet(q));
    return out;
}

}
