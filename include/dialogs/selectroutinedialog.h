#pragma once

#include <QDialog>

class QListWidget;
class QPushButton;

class SelectRoutineDialog : public QDialog {
    Q_OBJECT
public:
    explicit SelectRoutineDialog(int userId, QWidget* parent = nullptr);

    int selectedRoutineId() const { return m_selectedRoutineId; }

private slots:
    void onAccept();
    void onSelectionChanged();

private:
    int m_userId = 0;
    int m_selectedRoutineId = 0;
    QListWidget* m_list = nullptr;
    QPushButton* m_okBtn = nullptr;

    void loadRoutines();
};
