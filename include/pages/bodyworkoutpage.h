#pragma once

#include <QWidget>

class QTabWidget;
class BodyMetricsWidget;
class WorkoutSessionWidget;

class BodyWorkoutPage : public QWidget {
    Q_OBJECT
public:
    explicit BodyWorkoutPage(QWidget* parent = nullptr);
    void refresh();

    // Switch to workout tab and start a session linked to this routine.
    void startWithRoutine(int routineId);

signals:
    void backRequested();

private:
    QTabWidget* m_tabs = nullptr;
    BodyMetricsWidget* m_body = nullptr;
    WorkoutSessionWidget* m_workout = nullptr;
};
