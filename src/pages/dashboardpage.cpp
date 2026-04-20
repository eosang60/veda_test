#include "pages/dashboardpage.h"

#include "databasemanager.h"
#include "models/routine.h"
#include "services/dailyplanservice.h"
#include "services/routineservice.h"
#include "session.h"

#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QSqlQuery>
#include <QVBoxLayout>
#include <QVariant>

DashboardPage::DashboardPage(QWidget* parent) : QWidget(parent) {
    auto* outer = new QVBoxLayout(this);

    m_greeting = new QLabel(this);
    m_dayLabel = new QLabel(this);
    m_workoutDayLabel = new QLabel(this);
    outer->addWidget(m_greeting);
    outer->addWidget(m_dayLabel);
    outer->addWidget(m_workoutDayLabel);

    m_actionArea = new QVBoxLayout();
    outer->addLayout(m_actionArea);

    m_status = new QLabel(this);
    outer->addWidget(m_status);
    outer->addStretch();

    auto* footer = new QHBoxLayout();
    auto* manageBtn = new QPushButton(tr("Manage exercises"), this);
    auto* bodyBtn = new QPushButton(tr("Body / Workout"), this);
    auto* logoutBtn = new QPushButton(tr("Logout"), this);
    footer->addWidget(manageBtn);
    footer->addWidget(bodyBtn);
    footer->addStretch();
    footer->addWidget(logoutBtn);
    outer->addLayout(footer);

    connect(manageBtn, &QPushButton::clicked, this, &DashboardPage::manageExercisesRequested);
    connect(bodyBtn, &QPushButton::clicked, this, &DashboardPage::bodyWorkoutRequested);
    connect(logoutBtn, &QPushButton::clicked, this, &DashboardPage::logoutRequested);
}

void DashboardPage::clearActions() {
    while (QLayoutItem* item = m_actionArea->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }
}

int DashboardPage::computeWorkoutDayN(int userId) const {
    int count = 0;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare("SELECT COUNT(*) FROM workout_sessions "
              "WHERE user_id = :uid AND ended_at IS NOT NULL");
    q.bindValue(":uid", userId);
    if (q.exec() && q.next()) count = q.value(0).toInt();
    return count + 1;
}

int DashboardPage::plannedRoutineIdForToday(int userId) const {
    return DailyPlanService::routineIdForDate(userId, QDate::currentDate());
}

QString DashboardPage::plannedRoutineName(int routineId) const {
    Routine r;
    if (RoutineService::getRoutine(routineId, &r)) return r.name;
    return {};
}

void DashboardPage::renderHasRoutine() {
    auto* viewBtn = new QPushButton(tr("View today's detailed routine"), this);
    auto* editBtn = new QPushButton(tr("Edit routine"), this);
    auto* selectBtn = new QPushButton(tr("Select routine"), this);
    m_actionArea->addWidget(viewBtn);
    m_actionArea->addWidget(editBtn);
    m_actionArea->addWidget(selectBtn);
    connect(viewBtn, &QPushButton::clicked, this, &DashboardPage::viewTodayRequested);
    connect(editBtn, &QPushButton::clicked, this, &DashboardPage::editRoutineRequested);
    connect(selectBtn, &QPushButton::clicked, this, &DashboardPage::selectRoutineRequested);
}

void DashboardPage::renderNoRoutine() {
    auto* addBtn = new QPushButton(tr("Add a new routine"), this);
    auto* selectBtn = new QPushButton(tr("Select routine"), this);
    m_actionArea->addWidget(addBtn);
    m_actionArea->addWidget(selectBtn);
    connect(addBtn, &QPushButton::clicked, this, &DashboardPage::addRoutineRequested);
    connect(selectBtn, &QPushButton::clicked, this, &DashboardPage::selectRoutineRequested);
}

void DashboardPage::refresh() {
    const auto& s = Session::instance();
    const QDate today = QDate::currentDate();
    const int dow = today.dayOfWeek();
    const QString dayName = QLocale().dayName(dow, QLocale::LongFormat);

    if (s.loggedIn()) {
        m_greeting->setText(tr("Hello, %1.").arg(s.name()));
    } else {
        m_greeting->setText(tr("Not logged in."));
    }
    m_dayLabel->setText(tr("Today is %1.").arg(dayName));

    int n = s.loggedIn() ? computeWorkoutDayN(s.userId()) : 1;
    m_workoutDayLabel->setText(tr("Workout day %1! Keep going!").arg(n));

    clearActions();
    const int plannedId = s.loggedIn() ? plannedRoutineIdForToday(s.userId()) : 0;
    if (plannedId > 0) {
        renderHasRoutine();
        m_status->setText(tr("Today's routine: %1").arg(plannedRoutineName(plannedId)));
    } else {
        renderNoRoutine();
        m_status->setText(s.loggedIn()
                              ? tr("No routine selected for today yet.")
                              : QString());
    }
}
