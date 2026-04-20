#pragma once

#include <QWidget>

class QLabel;
class QPushButton;
class QTableWidget;
class QComboBox;
class QTimer;

class WorkoutSessionWidget : public QWidget {
    Q_OBJECT
public:
    explicit WorkoutSessionWidget(QWidget* parent = nullptr);
    void refresh();

    // Start a session linked to routineId if none is active; otherwise show a message.
    void startWithRoutine(int routineId);

private slots:
    void onStart();
    void onStop();
    void onAddSet();
    void onRemoveSet();
    void onTimerTick();

private:
    QComboBox* m_routineCombo = nullptr;
    QPushButton* m_startBtn = nullptr;
    QPushButton* m_stopBtn = nullptr;
    QLabel* m_startedAtLabel = nullptr;
    QLabel* m_endedAtLabel = nullptr;
    QLabel* m_elapsedLabel = nullptr;
    QLabel* m_activeLabel = nullptr;
    QTableWidget* m_setsTable = nullptr;
    QPushButton* m_addSetBtn = nullptr;
    QPushButton* m_removeSetBtn = nullptr;
    QLabel* m_summary = nullptr;
    QLabel* m_status = nullptr;
    QTimer* m_timer = nullptr;

    int m_currentSessionId = 0;

    void reloadSets();
    void updateControlsForActive(bool active);
    void populateRoutineCombo();
};
