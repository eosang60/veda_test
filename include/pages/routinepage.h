#pragma once

#include <QWidget>

class QListWidget;
class QLineEdit;
class QComboBox;
class QCheckBox;
class QPushButton;
class QTableWidget;
class QLabel;

class RoutinePage : public QWidget {
    Q_OBJECT
public:
    explicit RoutinePage(QWidget* parent = nullptr);
    void refresh();

    // External entry points used by dashboard routing.
    void enterNew();
    void enterExisting(int routineId);

signals:
    void backRequested();

private slots:
    void onRoutineSelectionChanged();
    void onNewRoutine();
    void onSaveRoutine();
    void onDeleteRoutine();
    void onAddItem();
    void onEditItem();
    void onRemoveItem();
    void onMoveUp();
    void onMoveDown();

private:
    QListWidget* m_routineList = nullptr;
    QPushButton* m_newRoutineBtn = nullptr;

    QLineEdit* m_nameEdit = nullptr;
    QComboBox* m_dayCombo = nullptr;
    QCheckBox* m_activeCheck = nullptr;
    QPushButton* m_saveRoutineBtn = nullptr;
    QPushButton* m_deleteRoutineBtn = nullptr;

    QTableWidget* m_itemsTable = nullptr;
    QPushButton* m_addItemBtn = nullptr;
    QPushButton* m_editItemBtn = nullptr;
    QPushButton* m_removeItemBtn = nullptr;
    QPushButton* m_upBtn = nullptr;
    QPushButton* m_downBtn = nullptr;
    QLabel* m_status = nullptr;

    int m_currentRoutineId = 0;

    void loadRoutines();
    void loadItems();
    void clearRoutineForm();
    void applyRoutineToForm(int id);
    int currentItemId() const;
    void updateButtons();
};
