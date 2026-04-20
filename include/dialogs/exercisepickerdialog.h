#pragma once

#include <QDialog>

class QLineEdit;
class QTableWidget;
class QLabel;
class QPushButton;

class ExercisePickerDialog : public QDialog {
    Q_OBJECT
public:
    explicit ExercisePickerDialog(QWidget* parent = nullptr);
    int selectedExerciseId() const { return m_selectedId; }

private slots:
    void onSearch();
    void onAddNew();
    void onAccept();
    void onRowActivated();

private:
    QLineEdit* m_searchEdit = nullptr;
    QTableWidget* m_table = nullptr;
    QLabel* m_empty = nullptr;
    QPushButton* m_addNewBtn = nullptr;
    QPushButton* m_okBtn = nullptr;

    int m_selectedId = 0;

    void refresh(const QString& query);
};
