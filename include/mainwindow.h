#pragma once

#include <QMainWindow>

class QStackedWidget;
class LoginPage;
class SignupPage;
class DashboardPage;
class ExercisePage;
class RoutinePage;
class BodyWorkoutPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    enum PageIndex {
        LoginPageIndex = 0,
        SignupPageIndex,
        DashboardPageIndex,
        ExercisePageIndex,
        RoutinePageIndex,
        BodyWorkoutPageIndex,
    };

    explicit MainWindow(QWidget* parent = nullptr);

public slots:
    void showPage(int index);

private slots:
    void onLoggedIn(int userId, const QString& loginId, const QString& name);
    void onLogout();
    void onViewToday();
    void onEditRoutine();
    void onSelectRoutine();
    void onAddRoutine();

private:
    void buildPages();
    void wireRouting();

    QStackedWidget* m_stack = nullptr;
    LoginPage* m_login = nullptr;
    SignupPage* m_signup = nullptr;
    DashboardPage* m_dashboard = nullptr;
    ExercisePage* m_exercise = nullptr;
    RoutinePage* m_routine = nullptr;
    BodyWorkoutPage* m_body = nullptr;
};
