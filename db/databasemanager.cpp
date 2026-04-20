#include "databasemanager.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>

DatabaseManager& DatabaseManager::instance() {
    static DatabaseManager inst;
    return inst;
}

bool DatabaseManager::open(const QString& filePath) {
    if (filePath != QLatin1String(":memory:")) {
        const QFileInfo fi(filePath);
        QDir dir(fi.absolutePath());
        if (!dir.exists() && !dir.mkpath(".")) {
            qWarning() << "cannot create data dir:" << dir.absolutePath();
            return false;
        }
    }

    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(filePath);
    if (!m_db.open()) {
        qWarning() << "db open failed:" << m_db.lastError().text();
        return false;
    }

    QSqlQuery q(m_db);
    q.exec("PRAGMA foreign_keys = ON;");
    return true;
}

bool DatabaseManager::isOpen() const {
    return m_db.isOpen();
}

QSqlDatabase DatabaseManager::database() const {
    return m_db;
}

bool DatabaseManager::initSchema() {
    if (!m_db.isOpen()) return false;

    const QStringList statements = {
        "CREATE TABLE IF NOT EXISTS users ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  login_id TEXT UNIQUE NOT NULL,"
        "  name TEXT NOT NULL,"
        "  password_hash TEXT NOT NULL,"
        "  salt TEXT NOT NULL,"
        "  height_cm REAL,"
        "  created_at TEXT NOT NULL"
        ");",
        "CREATE TABLE IF NOT EXISTS exercises ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  name TEXT UNIQUE NOT NULL,"
        "  short_desc TEXT,"
        "  how_to TEXT,"
        "  met REAL"
        ");",
        "CREATE TABLE IF NOT EXISTS routines ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  user_id INTEGER NOT NULL REFERENCES users(id),"
        "  name TEXT NOT NULL,"
        "  day_of_week INTEGER,"
        "  is_active INTEGER NOT NULL DEFAULT 1,"
        "  created_at TEXT NOT NULL"
        ");",
        "CREATE TABLE IF NOT EXISTS routine_items ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  routine_id INTEGER NOT NULL REFERENCES routines(id) ON DELETE CASCADE,"
        "  exercise_id INTEGER NOT NULL REFERENCES exercises(id),"
        "  position INTEGER NOT NULL,"
        "  target_sets INTEGER,"
        "  target_reps INTEGER,"
        "  target_weight_kg REAL"
        ");",
        "CREATE TABLE IF NOT EXISTS workout_sessions ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  user_id INTEGER NOT NULL REFERENCES users(id),"
        "  routine_id INTEGER REFERENCES routines(id),"
        "  started_at TEXT NOT NULL,"
        "  ended_at TEXT,"
        "  total_kg REAL,"
        "  total_kcal REAL"
        ");",
        "CREATE TABLE IF NOT EXISTS workout_sets ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  session_id INTEGER NOT NULL REFERENCES workout_sessions(id) ON DELETE CASCADE,"
        "  exercise_id INTEGER NOT NULL REFERENCES exercises(id),"
        "  set_no INTEGER NOT NULL,"
        "  reps INTEGER,"
        "  weight_kg REAL"
        ");",
        "CREATE TABLE IF NOT EXISTS body_records ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  user_id INTEGER NOT NULL REFERENCES users(id),"
        "  recorded_at TEXT NOT NULL,"
        "  weight_kg REAL,"
        "  bmi REAL"
        ");",
        "CREATE TABLE IF NOT EXISTS daily_plans ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  user_id INTEGER NOT NULL REFERENCES users(id),"
        "  plan_date TEXT NOT NULL,"
        "  routine_id INTEGER NOT NULL REFERENCES routines(id) ON DELETE CASCADE,"
        "  UNIQUE(user_id, plan_date)"
        ");"
    };

    QSqlQuery q(m_db);
    for (const QString& sql : statements) {
        if (!q.exec(sql)) {
            qWarning() << "schema failed:" << q.lastError().text() << "\nSQL:" << sql;
            return false;
        }
    }
    return true;
}

bool DatabaseManager::verifySchema() const {
    if (!m_db.isOpen()) return false;
    const QStringList required = {
        "users", "exercises", "routines", "routine_items",
        "workout_sessions", "workout_sets", "body_records", "daily_plans"
    };
    QSqlQuery q(m_db);
    for (const QString& t : required) {
        q.prepare("SELECT 1 FROM sqlite_master WHERE type='table' AND name=:n");
        q.bindValue(":n", t);
        if (!q.exec() || !q.next()) {
            qWarning() << "missing table:" << t;
            return false;
        }
    }
    return true;
}
