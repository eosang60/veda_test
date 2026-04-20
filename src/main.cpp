#include "databasemanager.h"
#include "mainwindow.h"
#include "models/exercise.h"
#include "models/routineitem.h"
#include "models/bodyrecord.h"
#include "models/dailyplan.h"
#include "services/authservice.h"
#include "services/bodyservice.h"
#include "services/dailyplanservice.h"
#include "services/exerciseservice.h"
#include "services/routineservice.h"
#include "services/workoutservice.h"
#include "util/apppaths.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDate>
#include <QDebug>
#include <QString>
#include <QStringList>
#include <QThread>

#include <cmath>

namespace {

int runSelfTest() {
    auto& db = DatabaseManager::instance();
    if (!db.open(":memory:")) { qCritical() << "open failed"; return 1; }
    if (!db.initSchema()) { qCritical() << "schema init failed"; return 2; }
    if (!db.verifySchema()) { qCritical() << "schema verify failed"; return 3; }

    auto r1 = AuthService::signUp("alice", "secret", "Alice", 170.0);
    if (!r1.ok) { qCritical() << "signUp alice failed:" << r1.error; return 4; }

    auto r2 = AuthService::signUp("alice", "x", "Alice2", 175.0);
    if (r2.ok) { qCritical() << "duplicate signUp should fail"; return 5; }

    auto r3 = AuthService::signUp("bob", "pw", "Bob", -5.0);
    if (r3.ok) { qCritical() << "invalid height should fail"; return 6; }

    auto r4 = AuthService::signUp("", "pw", "Empty", 170.0);
    if (r4.ok) { qCritical() << "empty login id should fail"; return 7; }

    auto r5 = AuthService::login("alice", "secret");
    if (!r5.ok || r5.userId <= 0) { qCritical() << "login correct failed:" << r5.error; return 8; }

    auto r6 = AuthService::login("alice", "wrong");
    if (r6.ok) { qCritical() << "login wrong password should fail"; return 9; }

    auto r7 = AuthService::login("nouser", "x");
    if (r7.ok) { qCritical() << "login unknown user should fail"; return 10; }

    const int aliceId = r5.userId;

    // Exercise CRUD/search
    auto e1 = ExerciseService::create("Squat", "barbell squat", "keep back neutral", 5.0);
    if (!e1.ok) { qCritical() << "create Squat failed:" << e1.error; return 20; }
    auto e1dup = ExerciseService::create("Squat", "dup", "", 5.0);
    if (e1dup.ok) { qCritical() << "duplicate exercise should fail"; return 21; }
    auto eBad = ExerciseService::create("X", "", "", -1.0);
    if (eBad.ok) { qCritical() << "invalid MET should fail"; return 22; }
    auto e2 = ExerciseService::create("Bench Press", "flat bench", "lower to chest", 6.0);
    if (!e2.ok) { qCritical() << "create Bench failed"; return 23; }
    auto e3 = ExerciseService::create("Push Up", "bodyweight", "plank to chest", 3.8);
    if (!e3.ok) { qCritical() << "create PushUp failed"; return 24; }

    auto sq = ExerciseService::search("squ");
    if (sq.size() != 1 || sq.first().name != "Squat") {
        qCritical() << "search 'squ' wrong:" << sq.size(); return 25;
    }
    auto none = ExerciseService::search("zzzz");
    if (!none.isEmpty()) { qCritical() << "search zzzz not empty"; return 26; }

    auto upd = ExerciseService::update(e1.id, "Squat", "back squat", "bar on upper back", 5.5);
    if (!upd.ok) { qCritical() << "update squat failed:" << upd.error; return 27; }
    Exercise squatCheck;
    if (!ExerciseService::findById(e1.id, &squatCheck) || squatCheck.shortDesc != "back squat") {
        qCritical() << "updated short_desc mismatch"; return 28;
    }

    auto del = ExerciseService::remove(e2.id);
    if (!del.ok) { qCritical() << "delete bench failed:" << del.error; return 29; }
    if (ExerciseService::findById(e2.id, nullptr)) {
        qCritical() << "bench still exists after delete"; return 30;
    }

    // Routine CRUD + items + reorder
    auto ro1 = RoutineService::createRoutine(aliceId, "Push Day", 1, true);
    if (!ro1.ok) { qCritical() << "create routine failed:" << ro1.error; return 40; }

    auto badName = RoutineService::createRoutine(aliceId, "  ", 1, true);
    if (badName.ok) { qCritical() << "empty routine name should fail"; return 41; }

    auto i1 = RoutineService::addItem(ro1.id, e1.id, 3, 10, 60.0);
    if (!i1.ok) { qCritical() << "add item squat failed:" << i1.error; return 42; }
    auto i2 = RoutineService::addItem(ro1.id, e3.id, 4, 15, 0.0);
    if (!i2.ok) { qCritical() << "add item pushup failed:" << i2.error; return 43; }

    auto items = RoutineService::listItems(ro1.id);
    if (items.size() != 2 || items[0].id != i1.id || items[1].id != i2.id) {
        qCritical() << "initial item order wrong"; return 44;
    }
    if (items[0].position != 1 || items[1].position != 2) {
        qCritical() << "positions not 1,2"; return 45;
    }

    auto mv = RoutineService::moveItemUp(i2.id);
    if (!mv.ok) { qCritical() << "moveItemUp failed:" << mv.error; return 46; }

    items = RoutineService::listItems(ro1.id);
    if (items.size() != 2 || items[0].id != i2.id || items[1].id != i1.id) {
        qCritical() << "after moveUp order wrong"; return 47;
    }
    if (items[0].position != 1 || items[1].position != 2) {
        qCritical() << "positions not contiguous after swap"; return 48;
    }

    auto mvTop = RoutineService::moveItemUp(i2.id);
    if (mvTop.ok) { qCritical() << "moveItemUp at top should fail"; return 49; }

    auto uItem = RoutineService::updateItem(i1.id, 4, 8, 65.0);
    if (!uItem.ok) { qCritical() << "updateItem failed:" << uItem.error; return 50; }

    auto rmItem = RoutineService::removeItem(i2.id);
    if (!rmItem.ok) { qCritical() << "removeItem failed:" << rmItem.error; return 51; }
    items = RoutineService::listItems(ro1.id);
    if (items.size() != 1 || items.first().id != i1.id) {
        qCritical() << "after remove wrong items"; return 52;
    }

    auto rDel = RoutineService::deleteRoutine(ro1.id);
    if (!rDel.ok) { qCritical() << "deleteRoutine failed:" << rDel.error; return 53; }
    auto listAfter = RoutineService::listForUser(aliceId);
    if (!listAfter.isEmpty()) { qCritical() << "routines not cleared"; return 54; }
    auto orphanItems = RoutineService::listItems(ro1.id);
    if (!orphanItems.isEmpty()) { qCritical() << "cascade delete missed items"; return 55; }

    // Body metrics
    // Alice signed up with height 170 cm.
    if (std::abs(BodyService::getHeight(aliceId) - 170.0) > 0.001) {
        qCritical() << "initial height mismatch"; return 60;
    }
    auto b1 = BodyService::addRecord(aliceId, 70.0);
    if (!b1.ok) { qCritical() << "addRecord failed:" << b1.error; return 61; }
    // BMI = 70 / 1.7^2 = 24.22145...
    if (std::abs(b1.bmi - 24.2214) > 0.01) {
        qCritical() << "BMI value wrong:" << b1.bmi; return 62;
    }
    if (BodyService::bmiStatus(b1.bmi) != "Normal") {
        qCritical() << "BMI status not Normal"; return 63;
    }
    auto bBad = BodyService::addRecord(aliceId, 0.0);
    if (bBad.ok) { qCritical() << "invalid weight should fail"; return 64; }

    BodyRecord latest;
    if (!BodyService::latestRecord(aliceId, &latest) || std::abs(latest.weightKg - 70.0) > 0.001) {
        qCritical() << "latestRecord wrong"; return 65;
    }
    if (BodyService::listRecords(aliceId).size() != 1) {
        qCritical() << "listRecords size wrong"; return 66;
    }

    // Workout session
    // Need exercises to log sets against; create fresh ones (Squat still exists with met=5.5).
    Exercise squatNow;
    if (!ExerciseService::findById(e1.id, &squatNow)) { qCritical() << "squat gone"; return 70; }
    auto eOhp = ExerciseService::create("Overhead Press", "standing press", "press bar overhead", 5.0);
    if (!eOhp.ok) { qCritical() << "create OHP failed"; return 71; }

    auto ws1 = WorkoutService::startSession(aliceId, 0);
    if (!ws1.ok) { qCritical() << "startSession failed:" << ws1.error; return 72; }
    auto wsDup = WorkoutService::startSession(aliceId, 0);
    if (wsDup.ok) { qCritical() << "duplicate start should fail"; return 73; }

    auto s1 = WorkoutService::addSet(ws1.id, e1.id, 10, 60.0);
    if (!s1.ok) { qCritical() << "addSet 1 failed:" << s1.error; return 74; }
    auto s2 = WorkoutService::addSet(ws1.id, e1.id, 8, 65.0);
    if (!s2.ok) { qCritical() << "addSet 2 failed"; return 75; }
    auto s3 = WorkoutService::addSet(ws1.id, eOhp.id, 10, 40.0);
    if (!s3.ok) { qCritical() << "addSet 3 failed"; return 76; }

    const double expectedKg = 60.0 * 10 + 65.0 * 8 + 40.0 * 10;  // 1520.0
    if (std::abs(WorkoutService::totalLiftedKg(ws1.id) - expectedKg) > 0.001) {
        qCritical() << "running totalLiftedKg wrong"; return 77;
    }

    // Sleep long enough that started_at / ended_at differ by >=1 second.
    QThread::msleep(1200);

    auto stop1 = WorkoutService::stopSession(ws1.id);
    if (!stop1.ok) { qCritical() << "stopSession failed:" << stop1.error; return 78; }
    if (std::abs(stop1.totalKg - expectedKg) > 0.001) {
        qCritical() << "stopped totalKg wrong:" << stop1.totalKg; return 79;
    }
    if (stop1.totalKcal < 0.0) { qCritical() << "negative kcal"; return 80; }
    // Duration >= 1s; met > 0; weight > 0 -> kcal must be > 0.
    if (stop1.durationSeconds < 1.0) { qCritical() << "duration <1s"; return 81; }
    if (stop1.totalKcal <= 0.0) { qCritical() << "kcal should be > 0"; return 82; }

    if (WorkoutService::activeSessionId(aliceId) != 0) {
        qCritical() << "active session still reported after stop"; return 83;
    }
    auto stopDup = WorkoutService::stopSession(ws1.id);
    if (stopDup.ok) { qCritical() << "double stop should fail"; return 84; }

    // No active session -> stop is meaningless
    auto stopNone = WorkoutService::stopSession(99999);
    if (stopNone.ok) { qCritical() << "stop nonexistent should fail"; return 85; }

    // Daily plan + today-flow exceptions (Final step)
    auto planRoutine = RoutineService::createRoutine(aliceId, "Leg Day", 0, true);
    if (!planRoutine.ok) { qCritical() << "plan routine create failed"; return 90; }

    const QDate today = QDate::currentDate();

    // No plan yet for today.
    if (DailyPlanService::routineIdForDate(aliceId, today) != 0) {
        qCritical() << "expected no plan for today"; return 91;
    }

    auto dp1 = DailyPlanService::selectForDate(aliceId, today, planRoutine.id);
    if (!dp1.ok) { qCritical() << "select daily plan failed:" << dp1.error; return 92; }
    if (DailyPlanService::routineIdForDate(aliceId, today) != planRoutine.id) {
        qCritical() << "plan lookup wrong"; return 93;
    }

    // Duplicate selection replaces (does not error), then verify it points at new routine.
    auto planRoutine2 = RoutineService::createRoutine(aliceId, "Upper Day", 0, true);
    if (!planRoutine2.ok) { qCritical() << "plan2 create failed"; return 94;}
    auto dp2 = DailyPlanService::selectForDate(aliceId, today, planRoutine2.id);
    if (!dp2.ok) { qCritical() << "second select failed:" << dp2.error; return 95; }
    if (DailyPlanService::routineIdForDate(aliceId, today) != planRoutine2.id) {
        qCritical() << "plan not replaced"; return 96;
    }

    // Foreign routine cannot be planned for this user.
    auto bob = AuthService::signUp("bob2", "pw", "Bob", 180.0);
    if (!bob.ok) { qCritical() << "bob2 signup failed"; return 97; }
    auto dpBad = DailyPlanService::selectForDate(bob.userId, today, planRoutine.id);
    if (dpBad.ok) { qCritical() << "foreign routine should fail"; return 98; }

    // Start workout from the selected daily plan routine.
    const int plannedId = DailyPlanService::routineIdForDate(aliceId, today);
    auto startFromPlan = WorkoutService::startSession(aliceId, plannedId);
    if (!startFromPlan.ok) { qCritical() << "start from plan failed:" << startFromPlan.error; return 99; }
    WorkoutSession sess;
    if (!WorkoutService::getSession(startFromPlan.id, &sess) || sess.routineId != plannedId) {
        qCritical() << "session routine id mismatch"; return 100;
    }
    // Duplicate active start must be rejected.
    auto dupStart = WorkoutService::startSession(aliceId, plannedId);
    if (dupStart.ok) { qCritical() << "duplicate start should fail"; return 101; }
    auto stopFromPlan = WorkoutService::stopSession(startFromPlan.id);
    if (!stopFromPlan.ok) { qCritical() << "stop from plan failed"; return 102; }

    // Clear plan for today.
    auto clr = DailyPlanService::clearForDate(aliceId, today);
    if (!clr.ok) { qCritical() << "clear plan failed"; return 103; }
    if (DailyPlanService::routineIdForDate(aliceId, today) != 0) {
        qCritical() << "plan not cleared"; return 104;
    }

    // Delete-exercise-in-use: planRoutine references Squat via addItem? Not yet. Add one.
    auto itemLink = RoutineService::addItem(planRoutine.id, e1.id, 3, 10, 50.0);
    if (!itemLink.ok) { qCritical() << "plan item add failed:" << itemLink.error; return 105; }
    auto delUsed = ExerciseService::remove(e1.id);
    if (delUsed.ok) { qCritical() << "delete referenced exercise should fail"; return 106; }

    // Duplicate signup login id rejected.
    auto dupSignup = AuthService::signUp("alice", "x", "Another", 160.0);
    if (dupSignup.ok) { qCritical() << "duplicate login should fail"; return 107; }

    qInfo() << "selftest: all passed";
    return 0;
}

bool hasFlag(int argc, char* argv[], const QString& flag) {
    for (int i = 1; i < argc; ++i) {
        if (QString::fromLocal8Bit(argv[i]) == flag) return true;
    }
    return false;
}

} // namespace

int main(int argc, char* argv[]) {
    if (hasFlag(argc, argv, QStringLiteral("--selftest"))) {
        QCoreApplication app(argc, argv);
        return runSelfTest();
    }

    QApplication app(argc, argv);
    app.setApplicationName("Routine into Body VEDA");
    app.setOrganizationName("VEDA");

    auto& db = DatabaseManager::instance();
    if (!db.open(AppPaths::dbFilePath())) {
        qCritical() << "cannot open DB at" << AppPaths::dbFilePath();
        return 1;
    }
    if (!db.initSchema() || !db.verifySchema()) {
        qCritical() << "schema init/verify failed";
        return 2;
    }

    MainWindow w;
    w.show();
    return app.exec();
}
