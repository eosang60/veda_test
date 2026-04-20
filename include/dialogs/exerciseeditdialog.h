#pragma once

#include "models/exercise.h"

#include <QDialog>

class QLineEdit;
class QTextEdit;
class QDoubleSpinBox;
class QLabel;

class ExerciseEditDialog : public QDialog {
    Q_OBJECT
public:
    explicit ExerciseEditDialog(QWidget* parent = nullptr);
    void setExercise(const Exercise& e);
    Exercise exercise() const;
    int resultId() const { return m_resultId; }

private slots:
    void onSave();

private:
    QLineEdit* m_name = nullptr;
    QLineEdit* m_shortDesc = nullptr;
    QTextEdit* m_howTo = nullptr;
    QDoubleSpinBox* m_met = nullptr;
    QLabel* m_status = nullptr;
    int m_editingId = 0;
    int m_resultId = 0;
};
