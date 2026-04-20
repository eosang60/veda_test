#pragma once

#include <QDialog>

class QLabel;
class QTableWidget;
class QPushButton;

class RoutineDetailDialog : public QDialog {
    Q_OBJECT
public:
    explicit RoutineDetailDialog(int routineId, QWidget* parent = nullptr);

    int routineId() const { return m_routineId; }
    bool startWorkoutRequested() const { return m_startRequested; }

private slots:
    void onStartWorkout();

private:
    int m_routineId = 0;
    bool m_startRequested = false;

    QLabel* m_nameLabel = nullptr;
    QLabel* m_dayLabel = nullptr;
    QLabel* m_activeLabel = nullptr;
    QTableWidget* m_itemsTable = nullptr;
    QPushButton* m_startBtn = nullptr;

    void loadData();
};
