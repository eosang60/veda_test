#pragma once

#include "models/exercise.h"

#include <QVector>
#include <QWidget>

class QLineEdit;
class QPushButton;
class QTableWidget;
class QLabel;
class QTextEdit;
class QDoubleSpinBox;

class ExercisePage : public QWidget {
    Q_OBJECT
public:
    explicit ExercisePage(QWidget* parent = nullptr);

    void refresh();

signals:
    void backRequested();

private slots:
    void onSearch();
    void onTableSelection();
    void onNew();
    void onSave();
    void onDelete();
    void onAddNewFromEmpty();

private:
    QLineEdit* m_searchEdit = nullptr;
    QPushButton* m_searchBtn = nullptr;
    QTableWidget* m_table = nullptr;
    QLabel* m_emptyLabel = nullptr;
    QPushButton* m_addFromEmptyBtn = nullptr;

    QLineEdit* m_nameEdit = nullptr;
    QLineEdit* m_shortDescEdit = nullptr;
    QTextEdit* m_howToEdit = nullptr;
    QDoubleSpinBox* m_metEdit = nullptr;
    QPushButton* m_newBtn = nullptr;
    QPushButton* m_saveBtn = nullptr;
    QPushButton* m_deleteBtn = nullptr;
    QLabel* m_status = nullptr;

    int m_currentId = 0;

    void doSearch(const QString& query);
    void clearForm();
    void fillTable(const QVector<Exercise>& items, const QString& query);
    void loadFormFromRow(int row);
    void updateButtons();
};
