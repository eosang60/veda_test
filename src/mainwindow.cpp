#include "mainwindow.h"

#include "dialogs/routinedetaildialog.h"
#include "dialogs/selectroutinedialog.h"
#include "pages/bodyworkoutpage.h"
#include "pages/dashboardpage.h"
#include "pages/exercisepage.h"
#include "pages/loginpage.h"
#include "pages/routinepage.h"
#include "pages/signuppage.h"
#include "services/dailyplanservice.h"
#include "session.h"

#include <QDate>
#include <QMessageBox>
#include <QStackedWidget>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(tr("Routine into Body VEDA"));
    m_stack = new QStackedWidget(this);
    setCentralWidget(m_stack);
    buildPages();
    wireRouting();
    showPage(LoginPageIndex);
    resize(960, 640);
}

void MainWindow::buildPages() {
    m_login = new LoginPage(this);
    m_signup = new SignupPage(this);
    m_dashboard = new DashboardPage(this);
    m_exercise = new ExercisePage(this);
    m_routine = new RoutinePage(this);
    m_body = new BodyWorkoutPage(this);

    m_stack->insertWidget(LoginPageIndex, m_login);
    m_stack->insertWidget(SignupPageIndex, m_signup);
    m_stack->insertWidget(DashboardPageIndex, m_dashboard);
    m_stack->insertWidget(ExercisePageIndex, m_exercise);
    m_stack->insertWidget(RoutinePageIndex, m_routine);
    m_stack->insertWidget(BodyWorkoutPageIndex, m_body);
}

void MainWindow::wireRouting() {
    connect(m_login, &LoginPage::loginSucceeded, this, &MainWindow::onLoggedIn);
    connect(m_login, &LoginPage::signupRequested, this, [this]{ showPage(SignupPageIndex); });

    connect(m_signup, &SignupPage::signupSucceeded, this, [this]{ showPage(LoginPageIndex); });
    connect(m_signup, &SignupPage::backRequested, this, [this]{ showPage(LoginPageIndex); });

    connect(m_dashboard, &DashboardPage::logoutRequested, this, &MainWindow::onLogout);
    connect(m_dashboard, &DashboardPage::viewTodayRequested, this, &MainWindow::onViewToday);
    connect(m_dashboard, &DashboardPage::editRoutineRequested, this, &MainWindow::onEditRoutine);
    connect(m_dashboard, &DashboardPage::selectRoutineRequested, this, &MainWindow::onSelectRoutine);
    connect(m_dashboard, &DashboardPage::addRoutineRequested, this, &MainWindow::onAddRoutine);
    connect(m_dashboard, &DashboardPage::manageExercisesRequested, this, [this]{ showPage(ExercisePageIndex); });
    connect(m_dashboard, &DashboardPage::bodyWorkoutRequested, this, [this]{ showPage(BodyWorkoutPageIndex); });

    connect(m_exercise, &ExercisePage::backRequested, this, [this]{ showPage(DashboardPageIndex); });
    connect(m_routine, &RoutinePage::backRequested, this, [this]{ showPage(DashboardPageIndex); });
    connect(m_body, &BodyWorkoutPage::backRequested, this, [this]{ showPage(DashboardPageIndex); });
}

void MainWindow::showPage(int index) {
    if (!m_stack) return;
    m_stack->setCurrentIndex(index);
    if (index == DashboardPageIndex && m_dashboard) {
        m_dashboard->refresh();
    } else if (index == ExercisePageIndex && m_exercise) {
        m_exercise->refresh();
    } else if (index == RoutinePageIndex && m_routine) {
        m_routine->refresh();
    } else if (index == BodyWorkoutPageIndex && m_body) {
        m_body->refresh();
    }
}

void MainWindow::onLoggedIn(int userId, const QString& loginId, const QString& name) {
    Session::instance().setUser(userId, loginId, name);
    showPage(DashboardPageIndex);
}

void MainWindow::onLogout() {
    Session::instance().clear();
    showPage(LoginPageIndex);
}

void MainWindow::onViewToday() {
    const auto& s = Session::instance();
    if (!s.loggedIn()) return;
    const int rid = DailyPlanService::routineIdForDate(s.userId(), QDate::currentDate());
    if (rid <= 0) {
        QMessageBox::information(this, tr("Today's routine"),
                                 tr("No routine is selected for today."));
        return;
    }
    RoutineDetailDialog dlg(rid, this);
    const int res = dlg.exec();
    if (res == QDialog::Accepted && dlg.startWorkoutRequested()) {
        showPage(BodyWorkoutPageIndex);
        m_body->startWithRoutine(rid);
    }
}

void MainWindow::onEditRoutine() {
    const auto& s = Session::instance();
    if (!s.loggedIn()) return;
    const int rid = DailyPlanService::routineIdForDate(s.userId(), QDate::currentDate());
    showPage(RoutinePageIndex);
    if (rid > 0) m_routine->enterExisting(rid);
}

void MainWindow::onSelectRoutine() {
    const auto& s = Session::instance();
    if (!s.loggedIn()) return;
    SelectRoutineDialog dlg(s.userId(), this);
    if (dlg.exec() != QDialog::Accepted) return;
    const int rid = dlg.selectedRoutineId();
    if (rid <= 0) return;
    const auto r = DailyPlanService::selectForDate(s.userId(), QDate::currentDate(), rid);
    if (!r.ok) {
        QMessageBox::warning(this, tr("Select routine"), r.error);
        return;
    }
    showPage(DashboardPageIndex);
}

void MainWindow::onAddRoutine() {
    showPage(RoutinePageIndex);
    m_routine->enterNew();
}
