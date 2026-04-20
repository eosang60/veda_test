#pragma once

#include <QWidget>

class QLabel;
class QPushButton;
class QVBoxLayout;

class DashboardPage : public QWidget {
    Q_OBJECT
public:
    explicit DashboardPage(QWidget* parent = nullptr);

    void refresh();

signals:
    void viewTodayRequested();
    void editRoutineRequested();
    void selectRoutineRequested();
    void addRoutineRequested();
    void manageExercisesRequested();
    void bodyWorkoutRequested();
    void logoutRequested();

private:
    QLabel* m_greeting = nullptr;
    QLabel* m_dayLabel = nullptr;
    QLabel* m_workoutDayLabel = nullptr;
    QLabel* m_status = nullptr;
    QVBoxLayout* m_actionArea = nullptr;

    void clearActions();
    void renderHasRoutine();
    void renderNoRoutine();

    int computeWorkoutDayN(int userId) const;
    int plannedRoutineIdForToday(int userId) const;
    QString plannedRoutineName(int routineId) const;
};
